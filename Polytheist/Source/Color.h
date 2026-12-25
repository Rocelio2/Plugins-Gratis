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

    // Pedales: empuje, corte de graves antes de romper, techo despues, cuanto se hunden los medios y donde, sonido limpio que se cuela
    struct Pedal { float from, range, low, high, scoop, scoopHz, clean, level; };
    static constexpr int kFirstPedal = 6;
    static const Pedal& pedalOf (int type)
    {
        static constexpr Pedal p[] = { { 8, 30, 700, 5200, 0, 700, 0.45f, 0.95f },     // Verde: medios al frente
                                       { 14, 40, 90, 9000, 0, 700, 0, 0.4f },          // Rasposo: chato y rasposa
                                       { 14, 40, 110, 5200, 0.72f, 900, 0, 0.42f },     // Muro: dos etapas y medios hundidos
                                       { 10, 36, 60, 8000, 0.45f, 550, 0, 0.5f },      // Naranja: dura y con filo
                                       { 16, 40, 130, 7000, 0, 700, 0, 0.4f } };       // Fuzz roto: se ahoga entre notas
        return p[type - kFirstPedal];
    }

    void process (float* x, int type, float drive, float tone, float lowCut, float outDb, float mix)
    {
        const bool pedal = type >= kFirstPedal;
        const Pedal none {}, &voicing = pedal ? pedalOf (type) : none;
        const float gain = std::pow (10.f, 0.05f * (pedal ? voicing.from + voicing.range * drive : type == 1 || type == 2 ? 6.f + 42.f * drive : 36.f * drive));
        const float trim = (pedal ? voicing.level * std::pow (gain, -0.12f) : std::pow (gain, -0.55f)) * std::pow (10.f, 0.05f * outDb);
        const float preK = pedal ? 1.f - std::exp (-6.2831853f * voicing.low / fs) : 0.f, topK = pedal ? 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, voicing.high) / fs) : 1.f;
        const float clean = 0.5f * std::pow (10.f, 0.05f * outDb) / trim;
        const float scoopG = pedal ? std::tan (3.1415927f * voicing.scoopHz / fs) : 0.f, scoopA = 1.f / (1.f + scoopG * (scoopG + 1.4f));
        const float hpK = 1.f - std::exp (-6.2831853f * lowCut / fs), dcK = 1.f - std::exp (-6.2831853f * 8.f / fs);
        const float lpK = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, 900.f * std::pow (20.f, tone)) / fs);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[(size_t) c];
            s.dry[(size_t) s.pos] = x[c];
            const float dry = s.dry[(size_t) ((s.pos + 32 - kLatency) & 31)];
            s.hp += hpK * (x[c] - s.hp);
            float into = x[c] - s.hp;
            if (pedal) { s.pre += preK * (into - s.pre); into -= s.pre; }
            s.up[(size_t) s.pos] = into * gain;
            for (int p = 0; p < 4; ++p)
            {
                float v = 0.f;
                for (int i = p, k = 0; i < kTaps; i += 4, ++k) v += h[(size_t) i] * s.up[(size_t) ((s.pos - k) & 31)];
                s.over[(size_t) s.overPos] = pedal ? s.smooth (4.f * v, type) : shape (4.f * v, type);
                s.overPos = (s.overPos + 1) & 127;
            }
            float y = 0.f;
            for (int i = 0; i < kTaps; ++i) y += h[(size_t) i] * s.over[(size_t) ((s.overPos - 4 - i) & 127)];
            s.pos = (s.pos + 1) & 31;
            s.dc += dcK * (y - s.dc);
            y -= s.dc;
            if (pedal)
            {
                s.top += topK * (y - s.top);
                y = s.top;
                const float v3 = y - s.z2, v1 = scoopA * (s.z1 + scoopG * v3), v2 = s.z2 + scoopG * v1;
                s.z1 = 2.f * v1 - s.z1; s.z2 = 2.f * v2 - s.z2;
                y += voicing.clean * dry * clean - voicing.scoop * 1.4f * v1;
            }
            s.lp += lpK * (y * trim - s.lp);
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
    // Los pedales se calculan como el promedio de la curva entre una muestra y la siguiente: asi casi no hay aliasing
    static double pedalCurve (double v, int type)
    {
        const double a = std::abs (v), s = v < 0 ? -1.0 : 1.0;
        switch (type)
        {
            case 6:  return v / (1.0 + a);                                             // Verde
            case 7:  return a < 1.5 ? v - 4.0 / 27.0 * v * v * v : s;                  // Rasposo
            case 8:  return std::tanh (2.0 * v + 0.1) - 0.0996680;                     // Muro
            case 9:  return std::max (-0.65, std::min (0.85, v));                      // Naranja
            default: return s * std::min (1.0, std::max (0.0, a - 0.5));               // Fuzz roto: lo flojo no pasa
        }
    }
    static double pedalArea (double v, int type)
    {
        const double a = std::abs (v);
        switch (type)
        {
            case 6:  return a - std::log1p (a);
            case 7:  return a < 1.5 ? 0.5 * v * v - v * v * v * v / 27.0 : a - 0.5625;
            case 8:  { const double u = std::abs (2.0 * v + 0.1); return 0.5 * (u + std::log1p (std::exp (-2.0 * u))) - 0.0996680 * v; }
            case 9:  return v > 0.85 ? 0.85 * v - 0.36125 : v < -0.65 ? -0.65 * v - 0.21125 : 0.5 * v * v;
            default: { const double t = std::max (0.0, a - 0.5); return t < 1.0 ? 0.5 * t * t : t - 0.5; }
        }
    }
    struct Channel { std::array<float, 32> up {}, dry {}; std::array<float, 128> over {}; int pos = 0, overPos = 0; float hp = 0.f, dc = 0.f, lp = 0.f, pre = 0.f, top = 0.f, z1 = 0.f, z2 = 0.f;
        double was = 0, area = 0;
        float smooth (float v, int type)
        {
            if (type != kind) { kind = type; area = pedalArea (was, type); }
            const double now = pedalArea (v, type), d = v - was, y = std::abs (d) > 1.0e-4 ? (now - area) / d : pedalCurve (0.5 * (v + was), type);
            was = v; area = now;
            return (float) y;
        }
        int kind = -1;
    };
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
            else if (type == 5) // Disco de 78: crujido denso y una banda aspera en los medios
            {
                if (random.uni() < 60.f / fs) s.click = random.bi() * (0.4f + 0.6f * random.uni()) * 2.6f;
                s.click *= 0.88f;
                s.band += 0.35f * (white - s.band);
                v = s.click + 0.55f * (s.band - s.slow);
            }
            else if (type == 6) // Radio mal sintonizada: la senal se va, vuelve y silba
            {
                if (c == 0) { if (--count <= 0) { count = (int) ((0.1f + 0.5f * random.uni()) * fs); target = random.uni(); } fading += (6.f / fs) * (target - fading); whistle += (700.f + 1500.f * fading) / fs; whistle -= std::floor (whistle); }
                v = (0.25f + 0.75f * fading) * 0.7f * white + 0.12f * (1.f - fading) * std::sin (6.2831853f * whistle);
            }
            else for (int n = 1; n <= 7; n += 2) v += std::sin (6.2831853f * hum * (float) n) / (float) n; // Zumbido
            s.last = white;
            s.lp += k * (v - s.lp);
            x[c] += amp * s.lp;
        }
    }

private:
    struct Channel { float slow = 0.f, click = 0.f, last = 0.f, lp = 0.f, band = 0.f; } ch[2];
    Random random;
    float fs = 48000.f, hum = 0.f, fading = 0.5f, target = 0.5f, whistle = 0.f;
    int count = 0;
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
    void reset() { phase = 1.f; for (int c = 0; c < 2; ++c) held[c] = lp[c] = lp2[c] = before[c] = size[c] = 0.f; }
    void process (float* x, float bits, float rate, float smooth, float mix, int type = 0)
    {
        phase += std::min (1.f, rate / fs);
        const bool take = phase >= 1.f;
        if (take) phase -= 1.f;
        const float levels = std::pow (2.f, bits - 1.f);
        const float cut = rate * 0.5f * std::pow (8.f, 1.f - smooth);
        const float k = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, cut) / fs);
        for (int c = 0; c < 2; ++c)
        {
            if (type > 0)
            {
                if (take) { before[c] = held[c]; held[c] = convert (x[c], c, levels, bits, type); }
                // La consola de 16 bits une las muestras; las demas las sostienen
                const float now = type == 3 ? before[c] + phase * (held[c] - before[c]) : held[c];
                lp[c] += k * (now - lp[c]);
                lp2[c] += k * (lp[c] - lp2[c]);
                x[c] += mix * ((type == 2 ? lp[c] : lp2[c]) - x[c]);
                continue;
            }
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
    float convert (float v, int c, float levels, float bits, int type)
    {
        auto steps = [] (float a, float n) { return std::floor (a * n + 0.5f) / n; };
        if (type == 1) return steps (std::max (-1.f, std::min (1.f, v)), levels);                     // Lineal, como los samplers de los 80
        if (type == 2)                                                                                // Delta: solo puede subir o bajar un escalon
        {
            const float step = std::pow (2.f, -0.5f * bits) * 0.7f;
            if (std::abs (v) < 1.0e-5f) return 0.98f * held[c];
            return std::max (-1.f, std::min (1.f, held[c] + std::max (-4.f * step, std::min (4.f * step, step * std::floor ((v - held[c]) / step + 0.5f)))));
        }
        if (type == 3)                                                                                // Escalones que crecen y encogen con el volumen
        {
            size[c] = std::max (std::abs (v), 0.97f * size[c]);
            return size[c] < 1.0e-5f ? 0.f : size[c] * steps (v / size[c], std::pow (2.f, 0.5f * bits - 1.f));
        }
        const float a = std::log1p (255.f * std::min (1.f, std::abs (v))) / 5.5451774f, q = steps (a, levels); // Telefonia digital
        return std::copysign ((std::exp (q * 5.5451774f) - 1.f) / 255.f, v);
    }
    float fs = 48000.f, phase = 1.f, held[2] {}, lp[2] {}, lp2[2] {}, before[2] {}, size[2] {};
};

class Magnetic
{
public:
    void prepare (float sampleRate) { fs = sampleRate; reset(); }
    void reset() { for (auto& c : ch) c = {}; }
    // 0 cinta de carrete, 1 casete, 2 microcasete
    void process (float* x, float wear, float drops, float rate, int type = 0)
    {
        struct Format { float low, high, push; };
        static constexpr Format formats[] = { { 0, 18000, 1 }, { 45, 11500, 2.2f }, { 320, 3600, 4.5f } };
        const auto& f = formats[type];
        const float lowK = type == 0 ? 0.f : 1.f - std::exp (-6.2831853f * f.low / fs);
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
            const float hz = f.high * std::pow (type == 0 ? 0.14f : 0.35f, wear) * (0.4f + 0.6f * s.gain);
            const float k = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, hz) / fs), g = f.push * (1.f + 3.f * wear);
            s.lp1 += k * (std::tanh (g * x[c]) / g - s.lp1);
            s.lp2 += k * (s.lp1 - s.lp2);
            if (type == 0) { x[c] = s.lp2 * s.gain; continue; }
            s.hp1 += lowK * (s.lp2 - s.hp1);
            const float y = s.lp2 - s.hp1;
            s.hp2 += lowK * (y - s.hp2);
            x[c] = (type == 2 ? 3.f : 1.25f) * (y - s.hp2) * s.gain;
        }
    }

private:
    struct Channel { float gain = 1.f, target = 1.f, lp1 = 0.f, lp2 = 0.f, hp1 = 0.f, hp2 = 0.f; int count = 0; } ch[2];
    Random random { 777 };
    float fs = 48000.f;
};
