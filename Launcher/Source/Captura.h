#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <array>
#include <atomic>
#include <cmath>

namespace olimpo
{
// El microfono o la interfaz, abierto por Olimpo. Va aparte de la salida: igual en el programa que dentro del DAW.
// Los dos relojes nunca van exactamente igual, asi que el sonido se reajusta un poco mientras se lee
class Captura : private juce::AudioIODeviceCallback
{
public:
    Captura()
    {
        for (int f = 0; f <= kFases; ++f)
        {
            double suma = 0; for (int i = 0; i < kPuntos; ++i)
            {
                const double x = i - kPuntos / 2 + 1 - (double) f / kFases, w = 0.42 + 0.5 * std::cos (juce::MathConstants<double>::pi * x / (kPuntos / 2)) + 0.08 * std::cos (juce::MathConstants<double>::twoPi * x / (kPuntos / 2));
                const double y = std::abs (x) >= kPuntos / 2 ? 0.0 : (std::abs (x) < 1e-9 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x)) * w; tabla[(size_t) f][(size_t) i] = (float) y; suma += y;
            }
            for (auto& v : tabla[(size_t) f]) v /= (float) suma;
        }
    }
    ~Captura() override { cerrar(); }

    // Todo esto, desde la ventana
    juce::StringArray lista() { preparar(); auto* t = aparatos->getCurrentDeviceTypeObject(); if (t == nullptr) return {}; t->scanForDevices(); return t->getDeviceNames (true); }
    juce::String abrir (const juce::String& cual, double sr) // devuelve el error, o vacio si bien
    {
        preparar(); if (abierta() && nombre == cual) return {}; cerrar(); preparar();
        juce::AudioDeviceManager::AudioDeviceSetup s; s.inputDeviceName = cual; s.sampleRate = sr; s.useDefaultInputChannels = true; const auto l = lista(); if (l.isEmpty()) return juce::String::fromUTF8 ("No hay ningún micrófono conectado.");
        if (! l.contains (cual)) { auto* t = aparatos->getCurrentDeviceTypeObject(); s.inputDeviceName = l[juce::jlimit (0, l.size() - 1, t->getDefaultDeviceIndex (true))]; }
        const auto error = aparatos->setAudioDeviceSetup (s, true); if (aparatos->getCurrentAudioDevice() == nullptr) return error.isNotEmpty() ? error : juce::String::fromUTF8 ("No se pudo abrir el micrófono.");
        nombre = cual; aparatos->addAudioCallback (this); return {};
    }
    void cerrar() { if (aparatos != nullptr) { aparatos->removeAudioCallback (this); aparatos->closeAudioDevice(); aparatos.reset(); } activa = false; }
    bool abierta() const { return activa.load(); }
    juce::String actual() const { auto* d = aparatos != nullptr ? aparatos->getCurrentAudioDevice() : nullptr; return d != nullptr ? d->getName() : juce::String(); }
    double latencia() const { return retraso.load() + espera.load(); } // segundos entre cantar y llegar al motor
    std::atomic<float> pico { 0 };

    // Hilo de audio del motor: n muestras a la frecuencia del motor
    void leer (juce::AudioBuffer<float>& b, int n, double sr)
    {
        b.clear (0, n); if (! activa.load()) { corriendo = false; return; }
        const double fs = frecuencia.load(), r = fs / sr; const auto hay = escrito.load (std::memory_order_acquire); const double meta = bloque.load() + n * r + kPuntos;
        if (vuelta != vueltas.load()) { vuelta = vueltas.load(); corriendo = false; }
        if (! corriendo) { if ((double) hay < meta * 1.5) return; lee = (double) hay - meta; corriendo = true; deriva = 0; }
        const double sobra = (double) hay - lee; if (sobra < n * r * 1.003 + kPuntos || sobra > meta * 2 + 4096) { if (sobra < n * r * 1.003 + kPuntos) { corriendo = false; return; } lee = (double) hay - meta; }
        // Lo que se acumula de mas o de menos se corrige despacio, sin que se note en el tono
        deriva += 0.01 * (sobra - meta - bloque.load() * 0.5 - deriva); const double libre = bloque.load() + 64.0, exceso = deriva > libre ? deriva - libre : deriva < -libre ? deriva + libre : 0.0, paso = r * (1.0 + juce::jlimit (-0.002, 0.002, exceso * 2.0e-6));
        for (int i = 0; i < n; ++i)
        {
            const auto k = (juce::int64) std::floor (lee); const double f = (lee - (double) k) * kFases; const int a = (int) f; const float q = (float) (f - a); const auto& u = tabla[(size_t) a]; const auto& v = tabla[(size_t) juce::jmin (a + 1, (int) kFases)];
            float x[2] {}; for (int p = 0; p < kPuntos; ++p) { const float c = u[(size_t) p] + q * (v[(size_t) p] - u[(size_t) p]); const auto en = (size_t) ((k + p - kPuntos / 2 + 1) & (kLargo - 1)); x[0] += c * anillo[0][en]; x[1] += c * anillo[1][en]; }
            b.setSample (0, i, x[0]); b.setSample (1, i, x[1]); lee += paso;
        }
        espera = juce::jmax (0.0, ((double) escrito.load() - lee) / fs);
    }

    // Lo que llega del aparato. Las pruebas lo llaman directamente
    void empezar (double fs, int n, double lat) { activa = false; frecuencia = fs; bloque = n; retraso = lat; escrito = 0; ++vueltas; activa = true; }
    void llega (const float* const* x, int canales, int n)
    {
        const auto e = escrito.load (std::memory_order_relaxed); const float* c[2] { nullptr, nullptr }; int hay = 0; for (int i = 0; i < canales && hay < 2; ++i) if (x[i] != nullptr) c[hay++] = x[i]; if (hay == 1) c[1] = c[0];
        float m = 0; for (int i = 0; i < n; ++i) { const auto en = (size_t) ((e + i) & (kLargo - 1)); for (int k = 0; k < 2; ++k) { const float v = hay > 0 && std::isfinite (c[k][i]) ? c[k][i] : 0.f; anillo[(size_t) k][en] = v; m = juce::jmax (m, std::abs (v)); } }
        escrito.store (e + n, std::memory_order_release); if (m > pico.load()) pico = m;
    }

private:
    enum { kPuntos = 32, kFases = 256, kLargo = 1 << 16 };
    void preparar() { if (aparatos == nullptr) { aparatos = std::make_unique<juce::AudioDeviceManager>(); aparatos->initialise (2, 0, nullptr, false, {}, &vacio); aparatos->closeAudioDevice(); } }
    void audioDeviceIOCallbackWithContext (const float* const* x, int ni, float* const* y, int no, int n, const juce::AudioIODeviceCallbackContext&) override { for (int i = 0; i < no; ++i) if (y[i] != nullptr) juce::FloatVectorOperations::clear (y[i], n); llega (x, ni, n); }
    void audioDeviceAboutToStart (juce::AudioIODevice* d) override { empezar (d->getCurrentSampleRate(), d->getCurrentBufferSizeSamples(), d->getInputLatencyInSamples() / juce::jmax (1.0, d->getCurrentSampleRate())); }
    void audioDeviceStopped() override { activa = false; }

    std::unique_ptr<juce::AudioDeviceManager> aparatos; juce::AudioDeviceManager::AudioDeviceSetup vacio; juce::String nombre; std::array<std::array<float, kPuntos>, kFases + 1> tabla {}; std::array<std::array<float, kLargo>, 2> anillo {};
    std::atomic<juce::int64> escrito { 0 }; std::atomic<int> bloque { 480 }, vueltas { 0 }; std::atomic<double> frecuencia { 48000 }, retraso { 0 }, espera { 0 }; std::atomic<bool> activa { false };
    double lee = 0, deriva = 0; int vuelta = -1; bool corriendo = false; // solo del hilo de audio
};
}
