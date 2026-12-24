#pragma once
// Efectos de color: distorsion con sobremuestreo, ruido, vaiven, digital y desgaste magnetico.
#include "ReverbEngine.h"

class Distortion
{
public:
    static constexpr int kTaps = 97, kLatency = 24; // en muestras, ida y vuelta
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        float sum = 0.f;
        for (int i = 0; i < kTaps; ++i)
        {
            const float n = (float) i - 48.f, x = 6.2831853f * 0.112f * n, w = 6.2831853f * (float) i / 96.f;
            h[(size_t) i] = (n == 0.f ? 1.f : std::sin (x) / x) * (0.42f - 0.5f * std::cos (w) + 0.08f * std::cos (2.f * w));
            sum += h[(size_t) i];
        }
        for (auto& v : h) v /= sum;
        reset();
    }
    void reset() { for (auto& c : ch) c = {}; }

    void process (float* x, int type, float drive, float tone, float lowCut, float outDb, float mix)
    {
        const float gain = std::pow (10.f, 0.05f * (type == 1 || type == 2 ? 6.f + 42.f * drive : 36.f * drive));
        const float trim = std::pow (gain, -0.55f) * std::pow (10.f, 0.05f * outDb);
        const float hpK = 1.f - std::exp (-6.2831853f * lowCut / fs), dcK = 1.f - std::exp (-6.2831853f * 8.f / fs);
        const float lpK = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, 900.f * std::pow (20.f, tone)) / fs);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[(size_t) c];
            s.dry[(size_t) s.pos] = x[c];
            const float dry = s.dry[(size_t) ((s.pos + 32 - kLatency) & 31)];
            s.hp += hpK * (x[c] - s.hp);
            s.up[(size_t) s.pos] = (x[c] - s.hp) * gain;
            for (int p = 0; p < 4; ++p)
            {
                float v = 0.f;
                for (int i = p, k = 0; i < kTaps; i += 4, ++k) v += h[(size_t) i] * s.up[(size_t) ((s.pos - k) & 31)];
                s.over[(size_t) s.overPos] = shape (4.f * v, type);
                s.overPos = (s.overPos + 1) & 127;
            }
            float y = 0.f;
            for (int i = 0; i < kTaps; ++i) y += h[(size_t) i] * s.over[(size_t) ((s.overPos - 4 - i) & 127)];
            s.pos = (s.pos + 1) & 31;
            s.dc += dcK * (y - s.dc);
            s.lp += lpK * ((y - s.dc) * trim - s.lp);
            x[c] = dry + mix * (s.lp - dry);
        }
    }

private:
    static float shape (float v, int type)
    {
        switch (type)
        {
            case 0: return v / std::sqrt (1.f + v * v);                                   // Overdrive
            case 1: return std::tanh (v + 0.4f * std::abs (v));                             // Fuzz
            case 2: return std::max (-0.8f, std::min (0.8f, v));                            // Metal
            case 3: return v > 0.f ? 1.f - std::exp (-v) : -0.7f * (1.f - std::exp (v / 0.7f)); // Tubo
            case 4: return std::sin (1.5f * v);                                             // Pliegue
            default: return std::tanh (std::abs (v)) * 1.3f - 0.3f;                         // Octava
        }
    }
    struct Channel { std::array<float, 32> up {}, dry {}; std::array<float, 128> over {}; int pos = 0, overPos = 0; float hp = 0.f, dc = 0.f, lp = 0.f; };
    std::array<float, kTaps> h {};
    std::array<Channel, 2> ch;
    float fs = 48000.f;
};

struct Random
{
    std::uint32_t state = 22222;
    float uni() { state = state * 1664525u + 1013904223u; return (float) (state >> 8) / 16777216.f; }
    float bi() { return 2.f * uni() - 1.f; }
};

class NoiseMaker
{
public:
    void prepare (float sampleRate) { fs = sampleRate; reset(); }
    void reset() { for (auto& c : ch) c = {}; hum = 0.f; }
    void process (float* x, int type, float level, float tone, float follow, float envelope)
    {
        const float amp = level <= 0.0001f ? 0.f
            : std::pow (10.f, 0.05f * (-64.f + 46.f * level)) * (1.f + follow * (std::min (1.f, 5.f * envelope) - 1.f));
        const float k = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, 800.f * std::pow (20.f, tone)) / fs);
        hum += 50.f / fs;
        hum -= std::floor (hum);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            const float white = random.bi();
            s.slow += 0.02f * (white - s.slow);
            float v = 0.f;
            if (type == 0 || type == 3) // Vinilo: pocos clics; Lluvia: muchisimos
            {
                const float rate = type == 0 ? 9.f : 700.f;
                if (random.uni() < rate / fs) s.click = random.bi() * (0.3f + 0.7f * random.uni()) * (type == 0 ? 5.f : 2.f);
                s.click *= type == 0 ? 0.93f : 0.8f;
                v = s.click + (type == 0 ? 0.12f * white + 1.5f * s.slow : 0.2f * white);
            }
            else if (type == 1) v = 0.5f * white + 3.f * s.slow;                              // Cinta
            else if (type == 2) v = white - s.last;                                           // Siseo
            else for (int n = 1; n <= 7; n += 2) v += std::sin (6.2831853f * hum * (float) n) / (float) n; // Zumbido
            s.last = white;
            s.lp += k * (v - s.lp);
            x[c] += amp * s.lp;
        }
    }

private:
    struct Channel { float slow = 0.f, click = 0.f, last = 0.f, lp = 0.f; } ch[2];
    Random random;
    float fs = 48000.f, hum = 0.f;
};

// Velocidad inestable de cinta: vaiven lento, temblor rapido y una deriva al azar
class Wobble
{
public:
    void prepare (float sampleRate) { fs = sampleRate; for (auto& l : line) l.allocate ((int) (0.04f * fs) + 8); reset(); }
    void reset() { for (auto& l : line) l.clear(); wow = flutter = drift = driftTarget = 0.f; count = 0; }
    void process (float* x, float hz, float depth, float flutterAmount, float width)
    {
        wow += hz / fs;             wow -= std::floor (wow);
        flutter += 7.3f / fs;       flutter -= std::floor (flutter);
        if (--count <= 0) { count = (int) (0.35f * fs); driftTarget = random.bi(); }
        drift += (4.f / fs) * (driftTarget - drift);
        // A menor velocidad hace falta mas recorrido para que suene igual de desafinado
        const float travel = std::min (0.009f, 0.004f / std::max (0.3f, hz));
        for (int c = 0; c < 2; ++c)
        {
            const float ph = c == 0 ? 0.f : 0.25f * width;
            const float d = 0.013f + depth * (travel * std::sin (6.2831853f * (wow + ph)) + 0.0025f * drift)
                          + flutterAmount * 0.00025f * std::sin (6.2831853f * (flutter + ph));
            line[(size_t) c].push (x[c]);
            x[c] = line[(size_t) c].read (d * fs);
        }
    }

private:
    std::array<ReverbEngine::Delay, 2> line;
    Random random;
    float fs = 48000.f, wow = 0.f, flutter = 0.f, drift = 0.f, driftTarget = 0.f;
    int count = 0;
};

class Digital
{
public:
    void prepare (float sampleRate) { fs = sampleRate; reset(); }
    void reset() { phase = 1.f; held[0] = held[1] = lp[0] = lp[1] = 0.f; }
    void process (float* x, float bits, float rate, float smooth, float mix)
    {
        phase += std::min (1.f, rate / fs);
        const bool take = phase >= 1.f;
        if (take) phase -= 1.f;
        const float levels = std::pow (2.f, bits - 1.f);
        const float cut = rate * 0.5f * std::pow (8.f, 1.f - smooth);
        const float k = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, cut) / fs);
        for (int c = 0; c < 2; ++c)
        {
            if (take)
            {
                // Cuantiza la raiz: asi los sonidos flojos no desaparecen de golpe
                const float q = std::floor (std::sqrt (std::abs (x[c])) * levels + 0.5f) / levels;
                held[c] = x[c] < 0.f ? -q * q : q * q;
            }
            lp[c] += k * (held[c] - lp[c]);
            x[c] += mix * (lp[c] - x[c]);
        }
    }

private:
    float fs = 48000.f, phase = 1.f, held[2] {}, lp[2] {};
};

class Magnetic
{
public:
    void prepare (float sampleRate) { fs = sampleRate; reset(); }
    void reset() { for (auto& c : ch) c = {}; }
    void process (float* x, float wear, float drops, float rate)
    {
        const float speed = 1.f - std::exp (-1.f / (0.012f * fs));
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            if (--s.count <= 0)
            {
                s.count = (int) ((0.05f + 0.3f * random.uni()) * fs / std::max (0.2f, rate));
                s.target = random.uni() < 0.45f * drops ? 1.f - drops * (0.4f + 0.6f * random.uni()) : 1.f;
            }
            s.gain += speed * (s.target - s.gain);
            const float hz = 18000.f * std::pow (0.14f, wear) * (0.4f + 0.6f * s.gain);
            const float k = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, hz) / fs), g = 1.f + 3.f * wear;
            s.lp1 += k * (std::tanh (g * x[c]) / g - s.lp1);
            s.lp2 += k * (s.lp1 - s.lp2);
            x[c] = s.lp2 * s.gain;
        }
    }

private:
    struct Channel { float gain = 1.f, target = 1.f, lp1 = 0.f, lp2 = 0.f; int count = 0; } ch[2];
    Random random { 777 };
    float fs = 48000.f;
};
