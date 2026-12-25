#pragma once
// Efectos lo-fi de movimiento y caracter: tremolo, filtro, altavoz, bombeo, phaser y freno de cinta.
#include "Versions.h"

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

// Filtro con movimiento: modos clasicos, peine y vocales que se encadenan como palabras
class MovingFilter
{
public:
    enum Type { kLow, kHigh, kBand, kNotch, kLow24, kHigh24, kComb, kVowel, kClassic };   // desde kClassic, los de ClassicFilter
    struct Settings { int type; float hz, resonance, depth, rate, beat; int shape; float stereo, follow, release; int word; float vowel, mix; };

    void prepare (float fs) { for (auto& c : ch) c.comb.allocate ((int) (fs / 20.f) + 8); }
    void reset()
    {
        for (auto& c : ch) { for (auto& s : c.stage) s = {}; c.comb.clear(); c.move = 0.f; c.delay = 0.f; c.last = 0.f; c.held = 0.f; }
        classic.reset();
        phase = env = 0.f;
        tick = 0;
        lastType = -1;
    }
    void process (float* x, float fs, const Settings& s)
    {
        if (s.type != lastType)
        {
            // Al cambiar de modo entra poco a poco, sin clic
            lastType = s.type;
            fade = 0.f;
            tick = 0;
            for (auto& c : ch) { for (auto& f : c.stage) f = {}; c.comb.clear(); }
            classic.reset();
        }
        fade += (1.f - std::exp (-1.f / (0.005f * fs))) * (1.f - fade);
        phase += s.rate / fs;
        phase -= std::floor (phase);
        const float loud = std::max (std::abs (x[0]), std::abs (x[1]));
        env += (1.f - std::exp (-1000.f / ((loud > env ? 3.f : std::max (5.f, s.release)) * fs))) * (loud - env);
        const float slew = 1.f - std::exp (-1.f / (0.002f * fs));
        // -48 dB o menos no mueve nada; 0 dB lo mueve entero
        if (tick == 0) follow = s.follow * std::min (1.f, std::max (0.f, 1.f + 20.f * std::log10 (std::max (env, 1.0e-6f)) / 48.f));
        for (int c = 0; c < 2; ++c)
        {
            auto& h = ch[c];
            float p = (s.beat >= 0.f ? s.beat : phase) + (c == 0 ? 0.f : 0.5f * s.stereo);
            p -= std::floor (p);
            if (p < h.last) { seed = seed * 1664525u + 1013904223u; h.held = (float) (seed >> 8) / 8388608.f - 1.f; }
            h.last = p;
            const float wave = s.shape == 0 ? std::sin (6.2831853f * p) : s.shape == 1 ? 1.f - 4.f * std::abs (p - 0.5f) : s.shape == 2 ? 2.f * p - 1.f
                             : s.shape == 3 ? 1.f - 2.f * p : s.shape == 4 ? (p < 0.5f ? 1.f : -1.f) : h.held;
            h.move += slew * (wave - h.move);
            if (tick == 0) tune (h, fs, s);

            const float in = x[c];
            float y = 0.f;
            if (s.type == kComb)
            {
                h.delay += slew * (h.wantedDelay - h.delay);
                const float fb = 0.4f + 0.55f * s.resonance;
                const float v = in + fb * h.comb.read (h.delay);
                h.comb.push (v);
                y = v * std::sqrt (1.f - fb * fb);
            }
            else if (s.type >= kClassic) y = classic.process (in, c, fs, h.hz, s.resonance, s.type - kClassic);
            else if (s.type == kVowel)
                for (int i = 0; i < 3; ++i) { h.stage[i].run (in); y += h.gain[i] * h.stage[i].band; }
            else
            {
                auto& a = h.stage[0];
                a.run (in);
                y = s.type == kLow || s.type == kLow24 ? a.low : s.type == kHigh || s.type == kHigh24 ? a.high : s.type == kBand ? a.band : in - a.band;
                if (s.type == kLow24 || s.type == kHigh24) { auto& b = h.stage[1]; b.run (y); y = s.type == kLow24 ? b.low : b.high; }
            }
            x[c] = in + fade * s.mix * (y - in);
        }
        tick = (tick + 1) & 7;
    }

private:
    struct Stage
    {
        float a = 0.f, b = 0.f, g = 0.1f, k = 1.f, low = 0.f, band = 0.f, high = 0.f;
        void set (float hz, float damping, float fs) { g = std::tan (3.1415927f * std::min (std::max (hz, 20.f), 0.45f * fs) / fs); k = damping; }
        void run (float x)
        {
            const float a1 = 1.f / (1.f + g * (g + k)), v3 = x - b, v1 = a1 * (a + g * v3), v2 = b + g * v1;
            a = 2.f * v1 - a;
            b = 2.f * v2 - b;
            low = v2; band = k * v1; high = x - band - v2;
        }
    };
    struct Channel { Stage stage[3]; ReverbEngine::Delay comb; float move = 0.f, delay = 0.f, wantedDelay = 100.f, last = 0.f, held = 0.f, hz = 1000.f, gain[3] {}; };

    void tune (Channel& h, float fs, const Settings& s)
    {
        if (s.type == kVowel) { speak (h, fs, s); return; }
        const float hz = std::min (0.45f * fs, std::max (20.f, s.hz * std::pow (2.f, 2.f * s.depth * h.move + 5.f * follow)));
        h.hz = hz;
        if (s.type >= kClassic) return;
        if (s.type == kComb)
        {
            h.wantedDelay = std::max (2.f, fs / hz);
            if (h.delay < 2.f) h.delay = h.wantedDelay;
            return;
        }
        const bool steep = s.type == kLow24 || s.type == kHigh24;
        h.stage[0].set (hz, steep ? 1.848f : 1.41f - 1.29f * s.resonance, fs);
        if (steep) h.stage[1].set (hz, 0.765f * (1.f - 0.88f * s.resonance), fs);
    }
    // Cada vocal son tres resonancias de la boca; entre una y otra se pasa poco a poco
    void speak (Channel& h, float fs, const Settings& s)
    {
        static constexpr float hz[5][3] = { { 750, 1300, 2600 }, { 480, 2000, 2650 }, { 290, 2300, 3000 }, { 490, 880, 2500 }, { 330, 700, 2400 } };
        static constexpr float gain[5][3] = { { 1.f, 0.7f, 0.35f }, { 1.f, 0.6f, 0.4f }, { 1.f, 0.5f, 0.4f }, { 1.f, 0.6f, 0.15f }, { 1.f, 0.4f, 0.08f } };
        enum { A, E, I, O, U };
        struct Word { int length, vowels[5]; };
        static constexpr Word words[] = { { 5, { A, E, I, O, U } }, { 3, { U, A, U } }, { 2, { I, A } }, { 2, { E, I } }, { 3, { O, I, E } }, { 2, { A, I } }, { 4, { I, A, O, U } } };
        const auto& w = words[s.word];
        const float at = std::min (1.f, std::max (0.f, s.vowel + 0.5f * s.depth * h.move + follow)) * (float) (w.length - 1);
        const int i = std::min (w.length - 2, (int) at);
        const float f = at - (float) i;
        const int from = w.vowels[i], to = w.vowels[i + 1];
        // Corte cambia el tamano de la voz: bajo, mas grande; alto, mas pequena
        const float size = std::min (1.7f, std::max (0.6f, std::sqrt (s.hz / 2500.f))), width = 1.6f * std::pow (0.25f, s.resonance);
        static constexpr float bandwidth[] = { 110.f, 140.f, 200.f };
        for (int n = 0; n < 3; ++n)
        {
            const float centre = size * hz[from][n] * std::pow (hz[to][n] / hz[from][n], f);
            h.stage[n].set (centre, width * bandwidth[n] / centre * size, fs);
            h.gain[n] = (n == 1 ? -1.f : 1.f) * 3.4f * std::pow (width, -0.35f) * (gain[from][n] + f * (gain[to][n] - gain[from][n]));
        }
    }

    Channel ch[2];
    ClassicFilter classic;
    float phase = 0.f, env = 0.f, follow = 0.f, fade = 0.f;
    unsigned seed = 7;
    int tick = 0, lastType = -1;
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
                                         { 160, 9000, 500, 4, 0.9f },     // Altavoz pequeño
                                         { 85, 4800, 2600, 6, 0.9f },     // Ampli de guitarra
                                         { 520, 2700, 1500, 9, 1.4f },    // Walkie-talkie
                                         { 190, 5600, 1150, 5, 1.f },     // Tele de los 70
                                         { 35, 320, 90, 4, 0.8f } };      // Detras de la pared
        type = std::max (0, std::min (8, type));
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
    void process (float* x, float fs, float hz, float depth, float feedback, float mix, int stages = 6, float synced = -1.f)
    {
        phase = synced >= 0.f ? synced : phase + hz / fs;
        phase -= std::floor (phase);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            const float lfo = std::sin (6.2831853f * (phase + 0.2f * (float) c));
            const float t = std::tan (3.1415927f * std::min (0.45f * fs, 900.f * std::pow (2.f, 1.8f * depth * lfo)) / fs), a = (t - 1.f) / (t + 1.f);
            float y = x[c] + feedback * s.last;
            for (int n = 0; n < stages; ++n)
            {
                float& z = s.z[(size_t) n];
                const float out = a * y + z;
                z = y - a * out;
                y = out;
            }
            s.last = std::tanh (y);
            x[c] += 0.5f * mix * (y - x[c]);
        }
    }

private:
    struct Channel { std::array<float, 12> z {}; float last = 0.f; } ch[2];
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
