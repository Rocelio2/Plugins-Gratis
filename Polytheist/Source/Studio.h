#pragma once
// Efectos de estudio: exprimidor, ensanchador, aire, de-esser, aplastador, cristales y voz con formantes.
#include "Bands.h"
#include "Color.h"
#include "Tuner.h"

inline float decibels (float v) { return 20.f * std::log10 (std::max (v, 1.0e-6f)); }
inline float fromDecibels (float db) { return std::pow (10.f, 0.05f * db); }

// Compresion hacia arriba y hacia abajo en tres bandas: lo flojo sube y lo fuerte baja
class UpDown
{
public:
    struct Settings { float depth, time, up, down, gain[3], out; };
    void reset() { splitter.reset(); for (auto& e : env) e = 0.f; }
    void process (float* x, const Settings& s, float fs)
    {
        static constexpr float above[3] = { -33.8f, -30.2f, -35.5f }, below[3] = { -40.8f, -41.8f, -40.8f }, makeup[3] = { 10.3f, 5.7f, 10.3f };
        static constexpr float attack[3] = { 47.8f, 22.4f, 13.5f }, release[3] = { 282.f, 282.f, 132.f };
        splitter.set (88.3f, 2500.f, fs);
        if (s.time != lastTime || fs != lastFs)
        {
            lastTime = s.time; lastFs = fs;
            for (int b = 0; b < 3; ++b)
            {
                rise[b] = 1.f - std::exp (-1000.f / (std::max (0.3f, attack[b] * s.time) * fs));
                fall[b] = 1.f - std::exp (-1000.f / (std::max (2.f, release[b] * s.time) * fs));
            }
        }
        float bands[2][3];
        for (int c = 0; c < 2; ++c) splitter.split (x[c], c, bands[c]);
        x[0] = x[1] = 0.f;
        for (int b = 0; b < 3; ++b)
        {
            const float power = 0.5f * (bands[0][b] * bands[0][b] + bands[1][b] * bands[1][b]);
            env[b] += (power > env[b] ? rise[b] : fall[b]) * (power - env[b]);
            const float level = 10.f * std::log10 (std::max (env[b], 1.0e-12f)) + 5.2f;
            float change = 5.2f + makeup[b];
            if (level > above[b]) change -= s.down * (1.f - 1.f / 66.7f) * (level - above[b]);
            // El silencio no se sube: por debajo de -75 dB la ayuda se va retirando
            if (level < below[b]) change += s.up * (1.f - 1.f / 4.17f) * std::min (36.f, below[b] - level) * std::min (1.f, std::max (0.f, (level + 95.f) / 20.f));
            const float g = fromDecibels (s.depth * (change + s.gain[b]));
            for (int c = 0; c < 2; ++c) x[c] += g * bands[c][b];
        }
        const float out = fromDecibels (s.out);
        x[0] *= out;
        x[1] *= out;
    }

private:
    BandSplitter splitter;
    float env[3] {}, rise[3] {}, fall[3] {}, lastTime = -1.f, lastFs = 0.f;
};

// Abre el sonido creando lados a partir del centro. Entran con signo contrario en cada canal: al pasar a mono desaparecen.
class Widener
{
public:
    void prepare (float sampleRate) { fs = sampleRate; for (auto& d : line) d.allocate ((int) (0.012f * fs) + 8); reset(); }
    void reset() { for (auto& d : line) d.clear(); hp[0] = hp[1] = 0.f; }
    void process (float* x, float width, float ownSide, float lowHz, bool mono)
    {
        static constexpr float ms[4] = { 1.31f, 2.77f, 4.93f, 8.39f };
        const float mid = 0.5f * (x[0] + x[1]);
        float y = mid;
        for (size_t k = 0; k < 4; ++k)
        {
            const float z = line[k].read (0.001f * ms[k] * fs), w = y - 0.62f * z;
            line[k].push (w);
            y = z + 0.62f * w;
        }
        const float a = 1.f - std::exp (-6.2831853f * lowHz / fs);
        float side = y;
        for (auto& h : hp) { h += a * (side - h); side -= h; }
        side = ownSide * 0.5f * (x[0] - x[1]) + 0.7f * width * side;
        if (mono) side = 0.f;
        x[0] = mid + side;
        x[1] = mid - side;
    }

private:
    float fs = 48000.f, hp[2] {};
    std::array<ReverbEngine::Delay, 4> line;
};

// Brillo que sube lo flojo de los agudos y deja en paz lo que ya brilla, como los excitadores hechos con reductores de ruido
class AirBoost
{
public:
    void reset() { for (auto& f : filters) f.clear(); env[0] = env[1] = 0.f; lastFs = 0.f; }
    void process (float* x, float fs, float mid, float high, float trimDb)
    {
        if (fs != lastFs)
        {
            lastFs = fs;
            filters[0].highPass (2600.f, fs);
            filters[1].lowPass (std::min (8500.f, 0.4f * fs), fs);
            filters[2].highPass (9000.f, fs);
            rise = 1.f - std::exp (-1.f / (0.002f * fs));
            fall = 1.f - std::exp (-1.f / (0.06f * fs));
        }
        float band[2][2];
        for (int c = 0; c < 2; ++c)
        {
            band[0][c] = filters[1].run (filters[0].run (x[c], c), c);
            band[1][c] = filters[2].run (x[c], c);
        }
        const float amount[2] = { mid, high }, most[2] = { 3.2f, 5.f }, knee[2] = { 0.045f, 0.025f }, trim = fromDecibels (trimDb);
        float gain[2];
        for (int b = 0; b < 2; ++b)
        {
            const float level = std::max (std::abs (band[b][0]), std::abs (band[b][1]));
            env[b] += (level > env[b] ? rise : fall) * (level - env[b]);
            gain[b] = amount[b] * most[b] / (1.f + env[b] / knee[b]);
        }
        for (int c = 0; c < 2; ++c) x[c] = trim * (x[c] + gain[0] * band[0][c] + gain[1] * band[1][c]);
    }

private:
    std::array<Biquad, 3> filters;
    float env[2] {}, rise = 0.f, fall = 0.f, lastFs = 0.f;
};

// Baja las eses. Compara los agudos con el resto, asi que funciona igual con voces flojas y fuertes.
class DeEsser
{
public:
    void reset() { for (auto& f : filters) f.clear(); whole = high = reduction = 0.f; lastHz = 0.f; }
    void process (float* x, float fs, float hz, float thresholdDb, float maximumDb, bool wide, bool listen)
    {
        if (std::abs (hz - lastHz) > 0.5f)
        {
            lastHz = hz;
            for (size_t i = 0; i < 2; ++i) { filters[i].highPass (hz, fs); filters[2 + i].lowPass (hz, fs); }
            rise = 1.f - std::exp (-1.f / (0.001f * fs));
            fall = 1.f - std::exp (-1.f / (0.03f * fs));
        }
        // Cruce de 24 dB por octava: las dos partes quedan en fase y al sumarlas vuelve el sonido entero
        float top[2], rest[2];
        for (int c = 0; c < 2; ++c) { top[c] = filters[1].run (filters[0].run (x[c], c), c); rest[c] = filters[3].run (filters[2].run (x[c], c), c); }
        const float a = std::max (std::abs (x[0]), std::abs (x[1])), b = std::max (std::abs (top[0]), std::abs (top[1]));
        whole += (a > whole ? rise : fall) * (a - whole);
        high += (b > high ? rise : fall) * (b - high);
        const float over = decibels (high) - decibels (whole) - thresholdDb;
        const float want = high < 0.0006f ? 0.f : std::min (maximumDb, std::max (0.f, 2.f * over));
        reduction += (want > reduction ? rise : fall) * (want - reduction);
        const float cut = 1.f - fromDecibels (-reduction);
        for (int c = 0; c < 2; ++c)
            x[c] = listen ? cut * (wide ? x[c] : top[c]) : wide ? x[c] - cut * x[c] : rest[c] + top[c] - cut * top[c];
    }
    float reduction = 0.f;

private:
    std::array<Biquad, 4> filters;
    float whole = 0.f, high = 0.f, rise = 0.f, fall = 0.f, lastHz = 0.f;
};

// Limitador bruto de microfono: todo queda al mismo volumen, bombea y cruje
class Crusher
{
public:
    void prepare (float sampleRate) { fs = sampleRate; dirt.prepare (fs); reset(); }
    void reset() { dirt.reset(); env = 0.f; reduction = 0.f; pos = 0; for (auto& c : dry) c.fill (0.f); }
    void process (float* x, float crush, float crunch, float dark, bool slow, float mix)
    {
        float y[2] = { x[0], x[1] };
        const float drive = fromDecibels (42.f * crush), level = drive * std::max (std::abs (x[0]), std::abs (x[1]));
        env += (level > env ? 1.f - std::exp (-1.f / (0.0015f * fs)) : 1.f - std::exp (-1.f / ((slow ? 0.55f : 0.09f) * fs))) * (level - env);
        const float over = env / 0.22f, g = over > 1.f ? 1.f / over : 1.f;
        reduction = -decibels (g);
        // Con todo apagado no sube nada; al apretar, el volumen final queda parecido
        for (auto& v : y) v *= drive * g * (1.f + 0.6f * crush);
        dirt.process (y, 3, crunch, 1.f - 0.8f * dark, 20.f, 5.f * crunch, 1.f);
        for (int c = 0; c < 2; ++c)
        {
            dry[(size_t) c][(size_t) pos] = x[c];
            const float d = dry[(size_t) c][(size_t) ((pos + 32 - Distortion::kLatency) & 31)];
            x[c] = d + mix * (y[c] - d);
        }
        pos = (pos + 1) & 31;
    }
    float reduction = 0.f;

private:
    Distortion dirt;
    std::array<std::array<float, 32>, 2> dry {};
    float fs = 48000.f, env = 0.f;
    int pos = 0;
};

// Eco de cristales: trozos del sonido, al reves y en otro tono, que vuelven a entrar y se siguen moviendo
class Crystals
{
public:
    void prepare (float sampleRate) { fs = sampleRate; for (auto& l : line) l.allocate ((int) (kSeconds * fs) + 8); reset(); }
    void reset() { for (auto& l : line) l.clear(); for (auto& ch : grains) for (auto& g : ch) g = {}; for (int c = 0; c < 2; ++c) { back[c] = 0.f; clock[c] = c == 0 ? 0.f : 0.25f; turn[c] = 0; } started = false; }
    void process (float* x, float semitones, float spliceMs, float delayMs, float feedback, bool reverse, float tone, float direct, float level)
    {
        const float ratio = std::pow (2.f, semitones / 12.f), wait = 0.001f * delayMs * fs + 2.f;
        const float longest = (kSeconds * fs - wait - 16.f) / (1.f + ratio), length = std::min (longest, 0.001f * spliceMs * fs);
        const float k = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, 900.f * std::pow (20.f, tone)) / fs);
        float wet[2] = { 0.f, 0.f };
        for (size_t c = 0; c < 2; ++c)
        {
            line[c].push (x[c] + feedback * std::tanh (back[1 - c]));
            clock[c] += 2.f / length;
            if (! started || clock[c] >= 1.f)
            {
                if (started) clock[c] -= 1.f;
                auto& g = grains[c][(size_t) turn[c]];
                turn[c] ^= 1;
                g.length = length;
                g.age = started ? 0.f : 0.5f * length;
                g.start = reverse ? wait : wait + std::max (0.f, (ratio - 1.f) * length);
                g.speed = reverse ? 1.f + ratio : 1.f - ratio;
            }
            for (auto& g : grains[c])
            {
                if (g.age >= g.length) continue;
                wet[c] += std::sin (3.1415927f * g.age / g.length) * line[c].read (std::max (1.f, g.start + g.speed * g.age));
                g.age += 1.f;
            }
        }
        started = true;
        for (size_t c = 0; c < 2; ++c)
        {
            back[c] += k * (wet[c] - back[c]);
            x[c] = direct * x[c] + level * back[c];
        }
    }

private:
    static constexpr float kSeconds = 6.f;
    struct Grain { float age = 0.f, length = 0.f, start = 1.f, speed = 0.f; };
    std::array<ReverbEngine::Delay, 2> line;
    std::array<std::array<Grain, 2>, 2> grains;
    float fs = 48000.f, back[2] {}, clock[2] {};
    int turn[2] {};
    bool started = false;
};

// Una sola voz: recorta un periodo cada vez y lo vuelve a colocar. El tono depende de cada cuanto se coloca
// y el tamaño de la garganta de lo rapido que se lee, asi que se mueven por separado.
class VoiceShifter
{
public:
    void prepare (float sampleRate) { fs = sampleRate; detector.prepare (fs); for (auto& l : line) l.allocate ((int) (0.12f * fs) + 8); reset(); }
    void reset() { detector.reset(); for (auto& l : line) l.clear(); for (auto& g : grains) g.left = 0; next = 0.f; centre = 0.f; }
    // robotHz > 0: todas las notas salen iguales
    void process (float* x, float semitones, float formant, float robotHz)
    {
        float probe[2] = { x[0], x[1] };
        detector.process (probe, silent);
        for (int c = 0; c < 2; ++c) line[(size_t) c].push (x[c]);
        x[0] = x[1] = 0.f;
        centre += 1.f;
        next -= 1.f;
        if (next <= 0.f)
        {
            const bool voiced = detector.isVoiced();
            const float period = voiced ? std::min (0.02f * fs, std::max (0.0008f * fs, detector.periodSamples())) : 0.006f * fs;
            const float throat = std::pow (2.f, formant / 12.f);
            const float spacing = robotHz > 0.f ? fs / robotHz : voiced ? period * std::pow (2.f, -semitones / 12.f) : period;
            place (period, throat, spacing);
            next += std::max (4.f, spacing);
        }
        for (auto& g : grains)
        {
            if (g.left <= 0) continue;
            const float w = g.gain * (0.5f - 0.5f * std::cos (6.2831853f * g.age / g.length));
            for (int c = 0; c < 2; ++c) x[c] += w * line[(size_t) c].read (std::max (1.f, g.delay));
            g.delay += 1.f - g.speed;
            g.age += 1.f;
            --g.left;
        }
    }

private:
    struct Grain { float delay = 1.f, speed = 1.f, age = 0.f, length = 1.f, gain = 0.f; int left = 0; };
    float mid (int d) const { const auto& l = line[0]; const auto& r = line[1]; return l.buf[(size_t) ((l.w - d) & l.mask)] + r.buf[(size_t) ((r.w - d) & r.mask)]; }
    void place (float period, float throat, float spacing)
    {
        // centre: a cuantas muestras quedo el ultimo recorte. El nuevo va un numero entero de periodos despues.
        const float half = period / throat, goal = 1.13f * period + 4.f + 2.f * period * std::max (0.f, 1.f - 1.f / throat);
        const float ideal = centre - std::floor ((centre - goal) / period) * period; // nunca antes de goal: correrlo romperia la fase
        float best = ideal;
        if (centre < 0.08f * fs && centre > 1.f)
        {
            float score = -1.0e9f;
            const int reach = std::max (1, (int) (0.12f * period)), step = std::max (1, (int) (fs / 24000.f)), span = (int) (0.5f * period);
            for (int o = -reach; o <= reach; o += step)
            {
                const int p = (int) centre, q = (int) ideal + o;
                if (q - span < 1) continue;
                float s = 0.f, e = 1.0e-9f;
                for (int i = -span; i <= span; i += 2 * step) { const float a = mid (std::max (0, p + i)), b = mid (q + i); s += a * b; e += b * b; }
                s = s / std::sqrt (e) * (1.f - 0.1f * std::abs ((float) o) / (float) reach);
                if (s > score) { score = s; best = (float) q; }
            }
        }
        // Lleva poco a poco el centro del recorte al golpe de la voz: descentrado, los trozos se anulan entre si
        auto energy = [&] (float at) { float e = 0.f; for (int k = -8; k <= 8; ++k) { const float v = mid ((int) std::max (1.f, at + (float) k * period / 32.f)); e += v * v; } return e; };
        float most = 1.2f * energy (best) + 1.0e-9f, away = 0.f;
        for (int j = -8; j <= 8; ++j)
            if (const float e = energy (best + (float) j * period / 16.f); e > most) { most = e; away = (float) j * period / 16.f; }
        best = std::floor (best + std::min (0.02f * period, std::max (-0.02f * period, 0.2f * away)) + 0.5f);
        centre = std::max (period + 2.f, best);
        auto* g = &grains[0];
        for (auto& k : grains) if (k.left < g->left) g = &k;
        g->length = 2.f * half;
        g->left = (int) g->length;
        g->age = 0.f;
        g->speed = throat;
        g->delay = centre + period;
        g->gain = std::min (1.6f, std::max (0.35f, std::sqrt (spacing / half)));
    }
    const TunerSettings silent { 0, 0, 0.f, 50.f, 0.f, 0.f };
    Tuner detector;
    std::array<ReverbEngine::Delay, 2> line;
    std::array<Grain, 20> grains;
    float fs = 48000.f, next = 0.f, centre = 0.f;
};
