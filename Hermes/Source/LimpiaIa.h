#pragma once
#include "Voz.h"

// Limpiar con IA: la red DeepFilterNet3 (Hermes/ia), que va dentro del programa y no usa internet.
// Siempre limpia del todo y "Limpiar" mezcla despues: mover la perilla no obliga a repetir el trabajo.
extern "C" { struct Ia; Ia* hermes_ia_crear (unsigned canales); bool hermes_ia_pasar (Ia*, const float* entra, float* sale); void hermes_ia_soltar (Ia*); }

namespace hermes
{
enum { kIaTrozo = 480, kIaTarda = 1440 }; // a 48 kHz: lo que come de una vez y lo que atrasa el sonido
struct IaSuelta { void operator() (Ia* x) const { hermes_ia_soltar (x); } }; using IaPtr = std::unique_ptr<Ia, IaSuelta>;
// Cuanto ruido se deja: de 0 a 1 quita de 6 a 48 dB, y al tope todo
inline float restoIa (float s) { return s >= 0.995f ? 0.f : std::pow (10.f, -(6.f + 42.f * s) / 20.f); }

// Lee entre muestras para pasar de una frecuencia a otra. veces: muestras de origen por cada una de destino
class Filo
{
public:
    void preparar (double v) { veces = v; corte = juce::jmin (1.0, 1 / v); justo = std::abs (v - 1) < 1e-9; if (! justo && tabla.empty()) { tabla.resize (kPasos * 16 + 2); for (size_t i = 0; i < tabla.size(); ++i) { const double x = (double) i / kPasos, c = std::cos (juce::MathConstants<double>::pi * x / 32); tabla[i] = x >= 16 ? 0.f : x == 0 ? 1.f : (float) (std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x) * c * c); } } }
    int lado() const { return justo ? 0 : (int) std::ceil (16 / corte) + 1; }
    template <class F> float leer (F&& en, juce::int64 destino) const
    {
        if (justo) return en (destino); const double p = (double) destino * veces, w = 16 / corte; double y = 0;
        for (auto i = (juce::int64) std::ceil (p - w); i <= (juce::int64) std::floor (p + w); ++i) { const double x = std::abs (p - (double) i) * corte * kPasos; const auto k = juce::jmin ((size_t) x, tabla.size() - 2); y += en (i) * (tabla[k] + (x - (double) k) * (tabla[k + 1] - tabla[k])); }
        return (float) (y * corte);
    }
private:
    enum { kPasos = 512 }; double veces = 1, corte = 1; bool justo = true; std::vector<float> tabla;
};

// Una grabacion entera, limpia del todo. Nulo si se corta o si la red falla
inline std::shared_ptr<juce::AudioBuffer<float>> limpiarIa (const Cinta& c, double fs, const std::function<bool()>& sigue)
{
    const auto n = c.escritas, n48 = (juce::int64) std::ceil ((double) n * 48000 / fs) + 40; int canales = 1; for (juce::int64 i = 0; i < n && canales == 1; ++i) if (c.en (0, i) != c.en (1, i)) canales = 2;
    IaPtr ia (hermes_ia_crear ((unsigned) canales)); if (ia == nullptr) return nullptr; Filo baja, sube; baja.preparar (fs / 48000); sube.preparar (48000 / fs); juce::AudioBuffer<float> y (canales, (int) n48); y.clear(); std::vector<float> e ((size_t) (kIaTrozo * canales)), s (e.size());
    for (juce::int64 t = 0; t < n48 + kIaTarda; t += kIaTrozo)
    {
        if (! sigue()) return nullptr; for (int k = 0; k < canales; ++k) for (int i = 0; i < kIaTrozo; ++i) e[(size_t) (k * kIaTrozo + i)] = baja.leer ([&] (juce::int64 q) { return c.en (k, q); }, t + i);
        if (! hermes_ia_pasar (ia.get(), e.data(), s.data())) return nullptr; for (int k = 0; k < canales; ++k) for (int i = 0; i < kIaTrozo; ++i) if (const auto q = t + i - kIaTarda; q >= 0 && q < n48) y.setSample (k, (int) q, s[(size_t) (k * kIaTrozo + i)]);
    }
    auto o = std::make_shared<juce::AudioBuffer<float>> (2, (int) n); for (int k = 0; k < 2; ++k) { const auto* r = y.getReadPointer (juce::jmin (k, canales - 1)); auto* w = o->getWritePointer (k); for (juce::int64 i = 0; i < n; ++i) { if ((i & 65535) == 0 && ! sigue()) return nullptr; w[i] = sube.leer ([&] (juce::int64 q) { return q < 0 || q >= n48 ? 0.f : r[q]; }, i); } } return o;
}

// El microfono en directo. La red trabaja en su propio hilo: si no llega a tiempo suena sin limpiar, nunca se corta
class IaVivo : private juce::Thread
{
public:
    IaVivo() : Thread ("Limpiar con IA") {} ~IaVivo() override { parar(); }
    void preparar (double s, int bloque) // con el sonido parado
    {
        parar(); fs = s; const double r = fs / 48000; baja.preparar (r); sube.preparar (1 / r); int n = 1; while (n < 4 * bloque + (int) (0.6 * fs)) n *= 2; masc = n - 1; for (auto* q : { &entra, &sale }) for (auto& c : *q) c.assign ((size_t) n, 0.f);
        int m = 1; while (m < 96000) m *= 2; masc48 = m - 1; for (auto& c : medio) c.assign ((size_t) m, 0.f); tarda = (int) std::ceil ((kIaTrozo + kIaTarda) * r + baja.lado() + (sube.lado() + 1) * r) + bloque + (int) (0.015 * fs); entro = 0; salio = 0; desde = 0; rota = false;
    }
    void arrancar() { if (fs > 0 && ! rota && ! isThreadRunning()) startThread (Priority::highest); }
    void parar() { signalThreadShouldExit(); notify(); stopThread (20000); }
    void reiniciar() { desde = entro.load(); }
    int retraso() const { return tarda; }
    // a y b: cuanto se oye de lo limpio y de lo que entro. espera: al exportar no hay prisa
    void pasar (float* l, float* r, int n, float s, float a, float b, bool espera)
    {
        const auto t = entro.load(); for (int i = 0; i < n; ++i) { const auto k = (size_t) ((t + i) & masc); entra[0][k] = l[i]; entra[1][k] = r[i]; } entro = t + n; notify(); const auto falta = t + n - tarda;
        if (espera && falta > desde) for (int i = 0; i < 20000 && salio < falta && isThreadRunning() && ! rota; ++i) juce::Thread::sleep (1);
        const auto hay = salio.load(); const float resto = restoIa (s);
        for (int i = 0; i < n; ++i) { const auto q = t + i - tarda; if (q < desde) { l[i] = r[i] = 0; continue; } const auto k = (size_t) (q & masc); for (int c = 0; c < 2; ++c) { const float seco = entra[(size_t) c][k], limpio = q < hay ? sale[(size_t) c][k] : seco; (c == 0 ? l : r)[i] = a * (limpio + resto * (seco - limpio)) + b * seco; } }
    }
private:
    void run() override
    {
        juce::ScopedNoDenormals nd; int canales = 1; IaPtr ia (hermes_ia_crear (1)); if (ia == nullptr) { rota = true; return; } std::vector<float> e (kIaTrozo * 2), s (kIaTrozo * 2); const double r = fs / 48000; auto hecho = salio.load(); auto t = (juce::int64) std::floor ((double) hecho / r) / kIaTrozo * kIaTrozo;
        while (! threadShouldExit())
        {
            const auto tengo = entro.load(); if ((double) (t + kIaTrozo) * r + baja.lado() >= (double) tengo) { wait (20); continue; }
            for (int c = 0; c < 2; ++c) for (int i = 0; i < kIaTrozo; ++i) e[(size_t) (c * kIaTrozo + i)] = baja.leer ([&] (juce::int64 q) { return q < 0 ? 0.f : entra[(size_t) c][(size_t) (q & masc)]; }, t + i);
            // El microfono suele ser mono y cuesta la mitad: solo se pasa a dos canales si de verdad son distintos
            if (canales == 1 && ! std::equal (e.begin(), e.begin() + kIaTrozo, e.begin() + kIaTrozo)) { ia.reset (hermes_ia_crear (2)); canales = 2; if (ia == nullptr) { rota = true; return; } }
            if ((double) tengo - (double) t * r > tarda + 0.1 * fs) std::copy (e.begin(), e.end(), s.begin()); // va tarde y ya no se oiria: se salta para alcanzar
            else if (! hermes_ia_pasar (ia.get(), e.data(), s.data())) { rota = true; return; }
            for (int c = 0; c < 2; ++c) for (int i = 0; i < kIaTrozo; ++i) if (const auto q = t + i - kIaTarda; q >= 0) medio[(size_t) c][(size_t) (q & masc48)] = s[(size_t) (juce::jmin (c, canales - 1) * kIaTrozo + i)];
            t += kIaTrozo; const auto hasta = (juce::int64) std::floor ((double) (t - kIaTarda - sube.lado() - 1) * r);
            for (; hecho < hasta; ++hecho) for (int c = 0; c < 2; ++c) sale[(size_t) c][(size_t) (hecho & masc)] = sube.leer ([&] (juce::int64 q) { return q < 0 ? 0.f : medio[(size_t) c][(size_t) (q & masc48)]; }, hecho); salio = hecho;
        }
    }
    double fs = 0; int tarda = 0; juce::int64 masc = 0, masc48 = 0, desde = 0; std::atomic<juce::int64> entro { 0 }, salio { 0 }; std::atomic<bool> rota { false }; Filo baja, sube; std::array<std::vector<float>, 2> entra, sale, medio;
};
}
