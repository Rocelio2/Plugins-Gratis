#pragma once
// Efectos lo-fi de movimiento y caracter: tremolo, filtro, altavoz, bombeo, phaser y freno de cinta.
#include "Master.h"

class Tremolo
{
public:
    void reset() { phase = 0.f; smooth[0] = smooth[1] = 1.f; }
    // beatPhase >= 0: sigue el tempo; si no, va libre a "hz"
    void gains (float* g, float fs, float hz, float beatPhase, float depth, int shape, float pan)
    {
        phase += hz / fs;
        phase -= std::floor (phase);
        const float k = 1.f - std::exp (-1.f / (0.0015f * fs));
        for (int c = 0; c < 2; ++c)
        {
            float p = (beatPhase >= 0.f ? beatPhase : phase) + (c == 0 ? 0.f : 0.5f * pan);
            p -= std::floor (p);
            const float wave = shape == 0 ? 0.5f + 0.5f * std::cos (6.2831853f * p)
                             : shape == 1 ? std::abs (1.f - 2.f * p)
                                          : (p < 0.5f ? 1.f : 0.f);
            smooth[c] += k * (1.f - depth * (1.f - wave) - smooth[c]);
            g[c] = smooth[c];
        }
    }

private:
    float phase = 0.f, smooth[2] { 1.f, 1.f };
};

class LofiFilter
{
public:
    void reset() { for (auto& c : ch) c = {}; phase = 0.f; }
    void process (float* x, float fs, int type, float hz, float resonance, float lfoDepth, float lfoHz)
    {
        phase += lfoHz / fs;
        phase -= std::floor (phase);
        const float moved = hz * std::pow (2.f, 2.f * lfoDepth * std::sin (6.2831853f * phase));
        const float g = std::tan (3.1415927f * std::min (std::max (moved, 20.f), 0.45f * fs) / fs), k = 1.41f - 1.29f * resonance;
        const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            const float v3 = x[c] - s.b, v1 = a1 * s.a + a2 * v3, v2 = s.b + a2 * s.a + a3 * v3;
            s.a = 2.f * v1 - s.a;
            s.b = 2.f * v2 - s.b;
            x[c] = type == 0 ? v2 : type == 1 ? x[c] - k * v1 - v2 : k * v1;
        }
    }

private:
    struct Channel { float a = 0.f, b = 0.f; } ch[2];
    float phase = 0.f;
};

class Speaker
{
public:
    void reset() { for (auto& b : bands) b.clear(); lastType = -1; }
    void process (float* x, float fs, int type, float drive, float mono, float mix)
    {
        struct Voicing { float low, high, peakHz, peakDb, q; };
        static constexpr Voicing v[] = { { 280, 4200, 1600, 6, 1.0f },    // Radio
                                         { 420, 3100, 1900, 5, 1.2f },    // Telefono
                                         { 110, 7000, 900, 3, 0.7f },     // Tocadiscos
                                         { 550, 5200, 2300, 11, 1.6f },   // Megafono
                                         { 160, 9000, 500, 4, 0.9f } };   // Altavoz pequeño
        type = std::max (0, std::min (4, type));
        if (type != lastType)
        {
            lastType = type;
            const auto& s = v[type];
            bands[0].highPass (s.low, fs);
            bands[1] = bands[0];
            bands[2].peak (s.peakHz, s.peakDb, s.q, fs);
            bands[3].lowPass (s.high, fs);
            bands[4] = bands[3];
            for (auto& b : bands) b.clear();
        }
        const float centre = 0.5f * (x[0] + x[1]), g = 1.f + 9.f * drive, trim = std::pow (g, -0.7f);
        for (int c = 0; c < 2; ++c)
        {
            float y = x[c] + mono * (centre - x[c]);
            y = bands[2].run (bands[1].run (bands[0].run (y, c), c), c);
            y = std::tanh (g * y) * trim;
            y = bands[4].run (bands[3].run (y, c), c);
            x[c] += mix * (y - x[c]);
        }
    }

private:
    std::array<Biquad, 5> bands;
    int lastType = -1;
};

// Sidechain al tempo: baja el volumen en cada pulso y lo deja volver segun la forma elegida
class Pump
{
public:
    void reset() { smooth = 1.f; }
    // Volumen (0..1) en el punto p del ciclo. La interfaz la usa para dibujar la forma.
    static float shapeAt (int shape, float p, float length)
    {
        const float span = 0.25f + 0.75f * length;
        auto classic = [span] (float t) { const float q = 1.f - std::min (1.f, t / span); return 1.f - q * q; };
        switch (shape)
        {
            case 1: return std::pow (std::min (1.f, p / span), 2.2f);                                              // Bombeo largo
            case 2: { const float q = std::min (1.f, p / (0.4f * span)); return q * q * (3.f - 2.f * q); }           // Corta y seca
            case 3: return std::pow (0.5f - 0.5f * std::cos (6.2831853f * p), 0.4f + 1.2f * length);                // Onda suave
            case 4: return p < 0.7f * span ? 0.f : 1.f;                                                          // Entrecortada
            case 5: return p < 0.5f ? classic (2.f * p) : 0.45f + 0.55f * classic (2.f * p - 1.f);                 // Doble golpe
            default: return classic (p);                                                                        // Clasica
        }
    }
    float gain (float fs, float beatPhase, float depth, int shape, float length)
    {
        const float want = 1.f - depth * (1.f - shapeAt (shape, beatPhase, length));
        smooth += (1.f - std::exp (-1.f / (0.003f * fs))) * (want - smooth);
        return smooth;
    }

private:
    float smooth = 1.f;
};

class Phaser
{
public:
    void reset() { for (auto& c : ch) c = {}; phase = 0.f; }
    void process (float* x, float fs, float hz, float depth, float feedback, float mix)
    {
        phase += hz / fs;
        phase -= std::floor (phase);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            const float lfo = std::sin (6.2831853f * (phase + 0.2f * (float) c));
            const float t = std::tan (3.1415927f * std::min (0.45f * fs, 900.f * std::pow (2.f, 1.8f * depth * lfo)) / fs), a = (t - 1.f) / (t + 1.f);
            float y = x[c] + feedback * s.last;
            for (auto& z : s.z)
            {
                const float out = a * y + z;
                z = y - a * out;
                y = out;
            }
            s.last = std::tanh (y);
            x[c] += 0.5f * mix * (y - x[c]);
        }
    }

private:
    struct Channel { std::array<float, 6> z {}; float last = 0.f; } ch[2];
    float phase = 0.f;
};

// Frena la cinta hasta parar; al soltar, arranca y vuelve al sonido en vivo
class TapeStop
{
public:
    void prepare (float sampleRate) { fs = sampleRate; for (auto& l : line) l.allocate ((int) (4.2f * fs) + 8); reset(); }
    void reset() { for (auto& l : line) l.clear(); speed = 1.f; delay = 1.f; live = 1.f; braking = false; }
    void process (float* x, bool stop, float stopSec, float startSec)
    {
        for (int c = 0; c < 2; ++c) line[(size_t) c].push (x[c]);
        const float fade = 1.f / (0.02f * fs);
        if (stop && ! braking) { braking = true; if (live >= 1.f) { delay = 1.f; speed = 1.f; } }
        if (! stop && braking) { braking = false; if (speed <= 0.f) delay = 1.f; }
        if (braking) speed = std::max (0.f, speed - 1.f / (stopSec * fs));
        else speed = std::min (1.f, speed + 1.f / (startSec * fs));
        if (speed > 0.f) delay = std::min (delay + 1.f - speed, 4.f * fs);
        live += (! braking && speed >= 1.f ? fade : -fade);
        live = std::max (0.f, std::min (1.f, live));
        if (live >= 1.f) return;
        const float level = std::min (1.f, 6.f * speed);
        for (int c = 0; c < 2; ++c)
        {
            const float y = level * line[(size_t) c].read (delay);
            x[c] = y + live * (x[c] - y);
        }
    }

private:
    std::array<ReverbEngine::Delay, 2> line;
    float fs = 48000.f, speed = 1.f, delay = 1.f, live = 1.f;
    bool braking = false;
};
