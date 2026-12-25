#pragma once
// Analisis corto de la cancion: volumen, tempo, golpes y reparto entre graves y agudos. C++17 puro, sin JUCE.
#include "Master.h"
#include <atomic>
#include <vector>

// Escucha la cancion entera en el hilo de audio: solo suma energias por banda cada 10 ms.
// La memoria (unos 2,5 MB) se pide desde la ventana la primera vez que se usa. Apagado no consume nada.
class SongListener
{
public:
    static constexpr int kBands = 6, kFrames = 72000; // hasta 12 minutos
    struct Frame { float band[kBands], loud, mid, side; };

    void prepare (float sampleRate)
    {
        // Muchos programas preparan de nuevo al parar o arrancar: lo escuchado sigue valiendo
        const bool changed = sampleRate != fs;
        fs = sampleRate;
        length = std::max (1, (int) (0.01f * fs));
        static constexpr float edges[] = { 60.f, 150.f, 500.f, 2000.f, 6000.f };
        for (int b = 0; b < kBands; ++b)
        {
            low[b].highPass (b == 0 ? 25.f : edges[b - 1], fs);
            high[b].lowPass (b == kBands - 1 ? 18000.f : edges[b], fs);
        }
        vocalLow.highPass (400.f, fs);
        vocalHigh.lowPass (4000.f, fs);
        // Ponderacion K: aproxima como el oido percibe el volumen
        weightHead.shelf (1500.f, 4.f, 1.f, fs);
        weightLow.highPass (38.f, fs, 0.5f);
        if (changed && state.load() == 1) command = 1; // si cambia la frecuencia, empieza otra vez
    }

    // Desde la ventana
    void start() { if (frames.empty()) frames.resize ((size_t) kFrames); command = 1; }
    void stop() { command = 2; }
    bool active() const { return command.load() == 1 || (command.load() == 0 && state.load() == 1); }
    // Cuadros ya escritos: no vuelven a cambiar hasta otro start(), asi que se pueden leer mientras sigue escuchando
    int heard() const { return command.load() != 0 ? 0 : count.load (std::memory_order_acquire); }
    const Frame* data() const { return frames.data(); }

    // Desde el audio
    void push (float l, float r)
    {
        if (command.load (std::memory_order_relaxed) != 0) begin();
        if (state.load (std::memory_order_relaxed) != 1) return;
        const float m = 0.5f * (l + r), s = 0.5f * (l - r);
        for (int b = 0; b < kBands; ++b) { const float y = high[b].run (low[b].run (m, 0), 0); now.band[b] += y * y; }
        const float vm = vocalHigh.run (vocalLow.run (m, 0), 0), vs = vocalHigh.run (vocalLow.run (s, 1), 1);
        now.mid += vm * vm;
        now.side += vs * vs;
        const float kl = weightLow.run (weightHead.run (l, 0), 0), kr = weightLow.run (weightHead.run (r, 1), 1);
        now.loud += kl * kl + kr * kr;
        if (++filled < length) return;
        const float scale = 1.f / (float) length;
        for (auto& b : now.band) b *= scale;
        now.mid *= scale; now.side *= scale; now.loud *= scale;
        quiet = now.loud < 1.e-6f || ! std::isfinite (now.loud) ? quiet + 1 : 0;
        const int n = count.load (std::memory_order_relaxed);
        // El silencio del principio y las pausas largas no cuentan
        if (std::isfinite (now.loud) && ! (quiet > 0 && n == 0) && quiet < 100)
        {
            frames[(size_t) n] = now;
            count.store (n + 1, std::memory_order_release);
            if (n + 1 == kFrames) state.store (2, std::memory_order_release);
        }
        now = {};
        filled = 0;
    }

private:
    void begin()
    {
        const int wanted = command.load();
        for (auto& f : low) f.clear();
        for (auto& f : high) f.clear();
        for (auto* f : { &vocalLow, &vocalHigh, &weightHead, &weightLow }) f->clear();
        now = {};
        filled = quiet = 0;
        count = 0;
        state = wanted == 1 ? 1 : 0;
        command = 0;
    }
    float fs = 48000.f;
    int length = 480, filled = 0, quiet = 0;
    Biquad low[kBands], high[kBands], vocalLow, vocalHigh, weightHead, weightLow;
    Frame now {};
    std::vector<Frame> frames;
    std::atomic<int> command { 0 }, state { 0 }, count { 0 };
};

struct SongTraits { float loudness = -70, bpm = 0, onsets = 0, low = 0, sub = 0, high = 0, vocal = 0, centred = 0, range = 0, loudest = -70; bool mono = false; };

inline SongTraits analyseSong (const SongListener::Frame* first, int n)
{
    SongTraits t;
    const std::vector<SongListener::Frame> f (first, first + n);
    const auto dB = [] (double x) { return (float) (10. * std::log10 (x + 1e-12)); };
    double sum[SongListener::kBands] {}, mid = 0, side = 0;
    for (const auto& x : f) { for (int b = 0; b < SongListener::kBands; ++b) sum[b] += x.band[b]; mid += x.mid; side += x.side; }

    // Volumen con puerta relativa: los trozos flojos no lo bajan
    std::vector<double> blocks;
    for (int i = 0; i + 40 <= n; i += 10) { double s = 0; for (int j = 0; j < 40; ++j) s += f[(size_t) (i + j)].loud; blocks.push_back (s / 40); }
    double limit = 1e-7;
    for (int pass = 0; pass < 2; ++pass)
    {
        double s = 0; int k = 0;
        for (double b : blocks) if (b > limit) { s += b; ++k; }
        if (k == 0) break;
        t.loudness = -0.691f + dB (s / k);
        limit = std::max (1e-7, 0.1 * s / k);
    }
    // Cuanto cambia de una parte a otra: trozos de 3 segundos, sin contar los casi callados
    std::vector<float> parts;
    for (int i = 0; i + 300 <= n; i += 100) { double s = 0; for (int j = 0; j < 300; ++j) s += f[(size_t) (i + j)].loud; if (const float x = -0.691f + dB (s / 300); x > t.loudness - 20.f) parts.push_back (x); }
    std::sort (parts.begin(), parts.end());
    t.loudest = parts.empty() ? t.loudness : parts[(size_t) (0.95f * (float) (parts.size() - 1))];
    t.range = parts.empty() ? 0.f : t.loudest - parts[(size_t) (0.1f * (float) (parts.size() - 1))];

    const double body = sum[2] + sum[3];
    t.low = dB ((sum[0] + sum[1]) / (body + 1e-12));
    t.sub = dB (sum[0] / (sum[1] + 1e-12));
    t.high = dB (sum[5] / (sum[3] + 1e-12));
    t.vocal = dB ((sum[3] + 0.5 * sum[4]) / (sum[0] + sum[1] + sum[2] + 1e-12));
    t.mono = side < 1e-4 * mid;
    t.centred = dB (mid / (side + 1e-12));

    // Golpes: subidas de energia en cualquier banda
    std::vector<float> rise ((size_t) n, 0.f);
    for (int b = 0; b < SongListener::kBands; ++b)
    {
        float top = -120.f, hold = -120.f, last[2] = { 0.f, 0.f };
        for (const auto& x : f) top = std::max (top, dB (x.band[b]));
        if (top < -75.f) continue;
        for (int i = 0; i < n; ++i)
        {
            hold = std::max (std::max (dB (f[(size_t) i].band[b]), top - 40.f), hold - 1.f);
            if (i >= 2) rise[(size_t) i] += std::max (0.f, hold - last[i & 1]) / (float) SongListener::kBands;
            last[i & 1] = hold;
        }
    }
    // Solo cuentan las partes con cuerpo: una intro floja no convierte en tranquila una cancion movida
    std::vector<char> strong ((size_t) n, 1);
    int counted = 0;
    for (int a = 0; a < n; a += 100)
    {
        const int end = std::min (n, a + 100);
        double s = 0;
        for (int i = a; i < end; ++i) s += f[(size_t) i].loud;
        const bool on = -0.691f + dB (s / (end - a)) > t.loudness - 9.f;
        for (int i = a; i < end; ++i) strong[(size_t) i] = on ? 1 : 0;
        if (on) counted += end - a;
    }
    int hits = 0;
    for (int i = 4, last = -100; i + 4 < n; ++i)
    {
        bool top = rise[(size_t) i] > 2.2f && i - last >= 8;
        for (int j = -4; top && j <= 4; ++j) top = rise[(size_t) i] >= rise[(size_t) (i + j)];
        if (top) { hits += strong[(size_t) i]; last = i; }
    }
    t.onsets = 100.f * (float) hits / (float) std::max (1, counted);

    // Tempo: cada cuanto se repite el patron de golpes
    float mean = 0.f;
    for (float x : rise) mean += x / (float) std::max (1, n);
    const auto repeat = [&] (float lag)
    {
        const int a = (int) lag; const float part = lag - (float) a; double s = 0;
        for (int i = 0; i + a + 1 < n; ++i)
            s += (rise[(size_t) i] - mean) * ((1.f - part) * rise[(size_t) (i + a)] + part * rise[(size_t) (i + a + 1)] - mean);
        return (float) (s / std::max (1, n - a - 1));
    };
    const float whole = repeat (0.f);
    float best = 0.f;
    if (whole > 0.05f)
        for (float bpm = 60.f; bpm <= 190.f; bpm += 0.5f)
        {
            const float lag = 6000.f / bpm, off = std::log2 (bpm / 115.f) / 0.9f;
            const float score = (repeat (lag) + 0.7f * repeat (2.f * lag) + 0.7f * repeat (4.f * lag)) / whole * std::exp (-0.5f * off * off);
            if (score > best) { best = score; if (score > 0.35f) t.bpm = bpm; }
        }
    return t;
}
