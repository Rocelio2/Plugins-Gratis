#pragma once
// Efectos raros: garganta, espectro, desplazador de frecuencias, resonador, nube de granos y glitch. C++17 puro, sin JUCE.
#include "Color.h"
#include "Master.h"

// Transformada rapida de ida y vuelta, sin reservar memoria mientras suena
class Fourier
{
public:
    void prepare (int size)
    {
        N = size;
        turn.resize ((size_t) N / 2);
        for (int i = 0; i < N / 2; ++i) turn[(size_t) i] = { std::cos (6.2831853f * (float) i / (float) N), -std::sin (6.2831853f * (float) i / (float) N) };
    }
    // La vuelta es lo mismo con las dos partes cambiadas; no divide por N
    void run (std::vector<float>& re, std::vector<float>& im) const
    {
        for (int i = 1, j = 0; i < N; ++i)
        {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
        }
        for (int len = 2; len <= N; len *= 2)
            for (int k = 0, step = N / len; k < len / 2; ++k)
            {
                const auto t = turn[(size_t) (k * step)];
                for (int i = k; i < N; i += len)
                {
                    const size_t a = (size_t) i, b = (size_t) (i + len / 2);
                    const float x = re[b] * t[0] - im[b] * t[1], y = re[b] * t[1] + im[b] * t[0];
                    re[b] = re[a] - x; im[b] = im[a] - y;
                    re[a] += x; im[a] += y;
                }
            }
    }
    int size() const { return N; }

private:
    int N = 0;
    std::vector<std::array<float, 2>> turn;
};

// Frecuencias de los dos canales en un instante
struct Bins
{
    std::vector<float> re[2], im[2];
    void allocate (int n) { for (int c = 0; c < 2; ++c) { re[c].assign ((size_t) n, 0.f); im[c].assign ((size_t) n, 0.f); } }
    float power (int c, int k) const { return re[c][(size_t) k] * re[c][(size_t) k] + im[c][(size_t) k] * im[c][(size_t) k]; }
    float total (int n) const { float s = 0.f; for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) s += power (c, k); return s; }
    void scale (int n, float g) { for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) { re[c][(size_t) k] *= g; im[c][(size_t) k] *= g; } }
};

// Parte el sonido en trozos solapados, los pasa a frecuencias, deja que alguien los cambie y los vuelve a unir.
class Slices
{
public:
    static int sizeFor (float fs) { return fs > 70000.f ? 4096 : 2048; }
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        N = sizeFor (fs); hop = N / 4;
        fourier.prepare (N);
        window.resize ((size_t) N);
        for (int i = 0; i < N; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N);
        re.assign ((size_t) N, 0.f); im.assign ((size_t) N, 0.f);
        for (int c = 0; c < 2; ++c) { in[c].assign ((size_t) N, 0.f); out[c].assign ((size_t) N, 0.f); }
        bins.allocate (N / 2 + 1);
        reset();
    }
    void reset() { for (int c = 0; c < 2; ++c) { std::fill (in[c].begin(), in[c].end(), 0.f); std::fill (out[c].begin(), out[c].end(), 0.f); } at = 0; count = 0; }
    int latency() const { return N - 1; }

    // x sale retrasado latency(); dry es lo mismo sin tocar y con el mismo retraso
    template <typename Change>
    void process (float* x, float* dry, Change&& change)
    {
        for (int c = 0; c < 2; ++c) in[c][(size_t) at] = x[c];
        if (++count >= hop)
        {
            count = 0;
            for (int i = 0; i < N; ++i)
            {
                const size_t j = (size_t) ((at + 1 + i) & (N - 1));
                re[(size_t) i] = window[(size_t) i] * in[0][j];
                im[(size_t) i] = window[(size_t) i] * in[1][j];
            }
            fourier.run (re, im);
            for (int k = 0; k <= N / 2; ++k)
            {
                const size_t a = (size_t) k, b = (size_t) ((N - k) & (N - 1));
                bins.re[0][a] = 0.5f * (re[a] + re[b]); bins.im[0][a] = 0.5f * (im[a] - im[b]);
                bins.re[1][a] = 0.5f * (im[a] + im[b]); bins.im[1][a] = 0.5f * (re[b] - re[a]);
            }
            change (bins);
            for (int c = 0; c < 2; ++c) bins.im[c][0] = bins.im[c][(size_t) (N / 2)] = 0.f;
            for (int k = 0; k <= N / 2; ++k)
            {
                const size_t a = (size_t) k, b = (size_t) ((N - k) & (N - 1));
                const float lr = bins.re[0][a], li = bins.im[0][a], rr = bins.re[1][a], ri = bins.im[1][a];
                re[a] = lr - ri; im[a] = li + rr;
                if (b != a) { re[b] = lr + ri; im[b] = rr - li; }
            }
            fourier.run (im, re);
            const float g = 1.f / (1.5f * (float) N);
            for (int i = 0; i < N; ++i)
            {
                const size_t j = (size_t) ((at + 1 + i) & (N - 1));
                out[0][j] += g * window[(size_t) i] * re[(size_t) i];
                out[1][j] += g * window[(size_t) i] * im[(size_t) i];
            }
        }
        at = (at + 1) & (N - 1);
        for (int c = 0; c < 2; ++c) { x[c] = out[c][(size_t) at]; out[c][(size_t) at] = 0.f; dry[c] = in[c][(size_t) at]; }
    }
    int points() const { return N / 2 + 1; }
    int size() const { return N; }
    int step() const { return hop; }
    float hz (int k) const { return (float) k * fs / (float) N; }
    const Fourier& transform() const { return fourier; }
    const std::vector<float>& shape() const { return window; }

private:
    Fourier fourier;
    Bins bins;
    std::vector<float> window, re, im, in[2], out[2];
    float fs = 48000.f;
    int N = 2048, hop = 512, at = 0, count = 0;
};

// El contorno del espectro sin los armonicos: la "garganta" del sonido, en logaritmo natural
class Contour
{
public:
    void prepare (const Slices& s, float sampleRate)
    {
        slices = &s; N = s.size();
        keep = (int) (0.0016f * sampleRate);
        re.assign ((size_t) N, 0.f); im.assign ((size_t) N, 0.f); level.assign ((size_t) (N / 2 + 1), 0.f); shape.assign ((size_t) (N / 2 + 1), 0.f);
    }
    // Tres vueltas: en cada una se queda con lo mas alto entre el sonido y el contorno, y asi pasa por encima de los armonicos
    const std::vector<float>& of (const Bins& b)
    {
        const int half = N / 2;
        for (int k = 0; k <= half; ++k) level[(size_t) k] = 0.5f * std::log (b.power (0, k) + b.power (1, k) + 1.0e-9f);
        for (int turn = 0; turn < 3; ++turn)
        {
            for (int k = 0; k <= half; ++k)
            {
                const float v = turn == 0 ? level[(size_t) k] : std::max (level[(size_t) k], shape[(size_t) k]);
                re[(size_t) k] = v; re[(size_t) ((N - k) & (N - 1))] = v;
            }
            std::fill (im.begin(), im.end(), 0.f);
            slices->transform().run (re, im);
            for (int i = 0; i < N; ++i)
            {
                const int d = std::min (i, N - i);
                const float w = d >= keep ? 0.f : 0.5f + 0.5f * std::cos (3.1415927f * (float) d / (float) keep);
                re[(size_t) i] *= w / (float) N; im[(size_t) i] = 0.f;
            }
            slices->transform().run (re, im);
            for (int k = 0; k <= half; ++k) shape[(size_t) k] = re[(size_t) k];
        }
        return shape;
    }

private:
    const Slices* slices = nullptr;
    int N = 2048, keep = 76;
    std::vector<float> re, im, level, shape;
};

// Vocales: tres picos cada una, con su nivel
inline float vowelAt (int vowel, float hz)
{
    static constexpr float f[5][3] = { { 730, 1220, 2600 }, { 480, 1900, 2600 }, { 280, 2350, 3050 }, { 480, 860, 2500 }, { 320, 740, 2350 } };
    static constexpr float db[5][3] = { { 0, -4, -14 }, { 0, -7, -11 }, { 0, -10, -13 }, { 0, -5, -22 }, { 0, -9, -26 } };
    float best = -34.f - 0.0012f * hz;
    for (int i = 0; i < 3; ++i)
    {
        const float away = (hz - f[vowel][i]) / (90.f + 0.09f * f[vowel][i]);
        best = std::max (best, db[vowel][i] - 3.f * away * away);
    }
    return 0.1151293f * best;
}

// Cambia el tamaño de la garganta sin tocar la nota ni la velocidad. Sirve con acordes y con cualquier sonido.
class Throat
{
public:
    struct Settings { float semitones = 0.f, character = 1.f, rate = 0.5f, depth = 0.f, vowelAmount = 0.f, dry = 0.f, wet = 1.f; int move = 0, vowel = 0; };
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        slices.prepare (fs);
        contour.prepare (slices, fs);
        reset();
    }
    void reset() { slices.reset(); phase = 0.f; env = 0.f; wander = goal = 0.f; count = 0; now = 0.f; fresh = true; }
    int latency() const { return slices.latency(); }

    void process (float* x, const Settings& s)
    {
        const float loud = std::max (std::abs (x[0]), std::abs (x[1]));
        env += (1.f - std::exp (-1.f / ((loud > env ? 0.008f : 0.12f) * fs))) * (loud - env);
        phase += s.rate / fs;
        if (phase >= 1.f) { phase -= 1.f; goal = random.bi(); }
        float dry[2];
        slices.process (x, dry, [&] (Bins& b) { shape (b, s); });
        for (int c = 0; c < 2; ++c) x[c] = s.dry * dry[c] + s.wet * x[c];
    }
    float position() const { return now; } // semitonos de ahora mismo, para dibujarlo

private:
    void shape (Bins& b, const Settings& s)
    {
        const int n = slices.points();
        const float follow = 1.f - std::exp (-s.rate * 5.f * (float) slices.step() / fs);
        wander += follow * (goal - wander);
        const float move = s.move == 1 ? std::sin (6.2831853f * phase) : s.move == 2 ? std::min (1.f, 3.f * env) : s.move == 3 ? 1.4f * wander : 0.f;
        const float want = std::max (-24.f, std::min (24.f, s.semitones + s.depth * move));
        now = fresh ? want : now + 0.5f * (want - now);
        fresh = false;
        const float before = b.total (n);
        if (before < 1.0e-9f) return;
        const auto& env0 = contour.of (b);
        const float ratio = std::pow (2.f, -now / 12.f);
        float centre = 0.f;
        for (int k = 1; k < n; ++k) centre += env0[(size_t) k];
        centre /= (float) (n - 1);
        // La vocal se cuelga de la altura media del sonido, para que no cambie el volumen
        float top = -1.0e9f;
        for (int k = 1; k < n; ++k) top = std::max (top, env0[(size_t) k]);
        for (int k = 1; k < n; ++k)
        {
            const float at = std::min ((float) (n - 2), (float) k * ratio);
            const int i = (int) at;
            float e = env0[(size_t) i] + (at - (float) i) * (env0[(size_t) i + 1] - env0[(size_t) i]);
            // Al encoger la garganta, lo que quedaria fuera de alcance se apaga
            if ((float) k * ratio > (float) (n - 2)) e -= 0.02f * ((float) k * ratio - (float) (n - 2));
            e = centre + s.character * (e - centre);
            if (s.vowel > 0) e += s.vowelAmount * (top + vowelAt (s.vowel - 1, slices.hz (k)) - e);
            const float g = std::exp (std::max (-9.f, std::min (3.5f, e - env0[(size_t) k])));
            for (int c = 0; c < 2; ++c) { b.re[c][(size_t) k] *= g; b.im[c][(size_t) k] *= g; }
        }
        b.scale (n, std::min (4.f, std::sqrt (before / std::max (1.0e-9f, b.total (n)))));
    }
    Slices slices;
    Contour contour;
    Random random { 4242 };
    float fs = 48000.f, phase = 0.f, env = 0.f, wander = 0.f, goal = 0.f, now = 0.f;
    int count = 0;
    bool fresh = true;
};

// Once maneras de estropear o derretir el espectro
class Spectral
{
public:
    enum Mode { kBlur, kWhisper, kRobot, kStretch, kFlip, kNotes, kHits, kMelt, kArp, kBroken, kSwap, kModes };
    struct Settings { int mode = 0; float amount = 0.5f, tone = 0.5f, rate = 1.f, note = 45.f; bool hold = false; float dry = 0.f, wet = 1.f; };
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        slices.prepare (fs);
        contour.prepare (slices, fs);
        const size_t n = (size_t) slices.points();
        for (int c = 0; c < 2; ++c)
            for (auto* v : { &mag[c], &hz[c], &last[c], &sum[c], &store[c], &storeHz[c], &frozen[c], &frozenHz[c], &made[c], &madeHz[c] }) v->assign (n, 0.f);
        for (auto& h : history) h.assign (n, 0.f);
        carrier.assign ((size_t) slices.size(), 0.f);
        carRe.assign ((size_t) slices.size(), 0.f); carIm.assign ((size_t) slices.size(), 0.f);
        reset();
    }
    void reset()
    {
        slices.reset();
        for (int c = 0; c < 2; ++c) for (auto* v : { &mag[c], &hz[c], &last[c], &sum[c], &store[c], &storeHz[c], &frozen[c], &frozenHz[c], &made[c], &madeHz[c] }) std::fill (v->begin(), v->end(), 0.f);
        for (auto& h : history) std::fill (h.begin(), h.end(), 0.f);
        std::fill (carrier.begin(), carrier.end(), 0.f);
        frames = 0; carAt = 0; carPhase = 0.f; lfo = 0.f; caught = false; skip = 0; loud = 0.f;
    }
    int latency() const { return slices.latency(); }

    void process (float* x, const Settings& s)
    {
        if (s.mode != mode) { mode = s.mode; for (int c = 0; c < 2; ++c) { std::fill (store[c].begin(), store[c].end(), 0.f); std::fill (storeHz[c].begin(), storeHz[c].end(), 0.f); } }
        if (s.mode == kRobot)
        {
            // Zumbido de sierra con la nota elegida: es la "voz" del robot
            const float f = 440.f * std::pow (2.f, (s.note - 69.f) / 12.f) / fs;
            carPhase += f;
            if (carPhase >= 1.f) carPhase -= 1.f;
            float saw = 2.f * carPhase - 1.f;
            if (carPhase < f) { const float t = carPhase / f; saw -= t + t - t * t - 1.f; }
            else if (carPhase > 1.f - f) { const float t = (carPhase - 1.f) / f; saw -= t * t + t + t + 1.f; }
            carrier[(size_t) carAt] = saw + 0.03f * random.bi();
        }
        lfo += s.rate / fs;
        lfo -= std::floor (lfo);
        float dry[2];
        slices.process (x, dry, [&] (Bins& b) { change (b, s); });
        carAt = (carAt + 1) & (slices.size() - 1);
        for (int c = 0; c < 2; ++c) x[c] = s.dry * dry[c] + s.wet * x[c];
    }

private:
    static float wrap (float p) { return p - 6.2831853f * std::floor (p / 6.2831853f + 0.5f); }
    void change (Bins& b, const Settings& s)
    {
        const int n = slices.points(), N = slices.size(), hop = slices.step();
        const float stepSec = (float) hop / fs, unit = fs / (float) N, expect = 6.2831853f * (float) hop / (float) N;
        // Volumen y frecuencia exacta de cada punto
        const float before = b.total (n);
        loud = std::max (before, 0.9f * loud);
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < n; ++k)
            {
                const size_t i = (size_t) k;
                const float ph = std::atan2 (b.im[c][i], b.re[c][i]), away = wrap (ph - last[c][i] - expect * (float) k);
                last[c][i] = ph;
                mag[c][i] = std::sqrt (b.power (c, k));
                hz[c][i] = unit * ((float) k + away / expect);
            }
        ++frames;
        const bool holding = s.hold;
        if (! holding) caught = false;
        else
        {
            if (! caught) { for (int c = 0; c < 2; ++c) { frozen[c] = mag[c]; frozenHz[c] = hz[c]; } caught = true; }
            // Congelado, cada punto respira un poco: si no, suena a maquina
            for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) { const size_t i = (size_t) k; mag[c][i] = frozen[c][i] * (0.75f + 0.5f * random.uni()); hz[c][i] = frozenHz[c][i]; }
        }
        // Hasta donde llegan los agudos
        const float roof = 700.f * std::pow (28.f, s.tone);
        bool rebuild = holding, level = true;
        switch (s.mode)
        {
            case kBlur:
            {
                const float sec = 0.15f * std::pow (60.f, s.amount);
                for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k)
                {
                    const size_t i = (size_t) k;
                    const float keep = std::exp (-6.9f * stepSec / (sec / (1.f + slices.hz (k) / roof)));
                    if (mag[c][i] >= store[c][i]) { store[c][i] += 0.6f * (mag[c][i] - store[c][i]); storeHz[c][i] = hz[c][i]; }
                    else store[c][i] *= keep;
                    mag[c][i] = store[c][i]; hz[c][i] = storeHz[c][i] + unit * 0.35f * random.bi();
                }
                rebuild = true; level = false;
                break;
            }
            case kWhisper:
                for (int c = 0; c < 2; ++c)
                {
                    // Ademas de mover la fase al azar se rellenan los huecos entre armonicos
                    const int wide = 1 + (int) (0.5f * 220.f / unit);
                    float run = 0.f;
                    for (int k = -wide; k <= wide; ++k) run += mag[c][(size_t) std::max (0, std::min (n - 1, k))];
                    for (int k = 0; k < n; ++k)
                    {
                        const size_t i = (size_t) k;
                        const float mean = run / (float) (2 * wide + 1), high = std::min (1.f, slices.hz (k) / (200.f + 1200.f * (1.f - s.tone)));
                        const float m = mag[c][i] + s.amount * (mean * (0.35f + 0.65f * high) - mag[c][i]);
                        const float ph = last[c][i] + s.amount * 3.1415927f * random.bi();
                        b.re[c][i] = m * std::cos (ph); b.im[c][i] = m * std::sin (ph);
                        run += mag[c][(size_t) std::min (n - 1, k + wide + 1)] - mag[c][(size_t) std::max (0, k - wide)];
                    }
                }
                if (holding) for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) mag[c][(size_t) k] = std::sqrt (b.power (c, k));
                break;
            case kRobot:
            {
                if (holding) for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) { b.re[c][(size_t) k] = mag[c][(size_t) k]; b.im[c][(size_t) k] = 0.f; }
                const auto& env = contour.of (b);
                const auto& w = slices.shape();
                for (int i = 0; i < N; ++i) { carRe[(size_t) i] = w[(size_t) i] * carrier[(size_t) ((carAt + 1 + i) & (N - 1))]; carIm[(size_t) i] = 0.f; }
                slices.transform().run (carRe, carIm);
                for (int k = 1; k < n; ++k)
                {
                    const size_t i = (size_t) k;
                    // La sierra cae 6 dB por octava: se compensa segun el Color
                    const float g = std::exp (env[i]) * std::pow (std::max (0.05f, slices.hz (k) / 1000.f), 0.4f + 0.6f * s.tone) * 0.02f;
                    for (int c = 0; c < 2; ++c)
                    {
                        const float side = std::sqrt (2.f * b.power (c, k) / (b.power (0, k) + b.power (1, k) + 1.0e-9f));
                        b.re[c][i] += s.amount * (side * g * carRe[i] - b.re[c][i]);
                        b.im[c][i] += s.amount * (side * g * carIm[i] - b.im[c][i]);
                    }
                }
                rebuild = false;
                break;
            }
            case kStretch: // Los armonicos se separan o se juntan como en una campana
            {
                const float bend = 0.55f * (s.amount - 0.5f);
                remap (n, unit, [&] (float f) { return f * std::pow (std::max (f, 40.f) / 180.f, bend); }, roof);
                rebuild = true;
                break;
            }
            case kFlip: // Lo grave arriba y lo agudo abajo
            {
                const float c0 = 300.f * std::pow (8.f, s.tone);
                remap (n, unit, [&] (float f) { const float flipped = c0 * c0 / std::max (f, 30.f); return std::exp (std::log (std::max (f, 30.f)) + s.amount * (std::log (flipped) - std::log (std::max (f, 30.f)))); }, 16000.f);
                rebuild = true;
                break;
            }
            case kNotes: case kHits: separate (b, n, s); level = false; break;
            case kMelt: // Lo que suena se va escurriendo hacia abajo o hacia arriba
            {
                const float slide = std::pow (2.f, (s.amount - 0.5f) * 8.f * stepSec * (0.25f + s.rate)), sec = 0.4f + 3.f * s.tone, keep = std::exp (-6.9f * stepSec / sec);
                for (int c = 0; c < 2; ++c)
                {
                    std::fill (made[c].begin(), made[c].end(), 0.f); std::fill (madeHz[c].begin(), madeHz[c].end(), 0.f);
                    for (int k = 1; k < n; ++k)
                    {
                        const size_t i = (size_t) k;
                        put (c, storeHz[c][i] * slide, store[c][i] * keep, unit, n);
                        put (c, hz[c][i], 0.55f * mag[c][i], unit, n);
                    }
                    store[c] = made[c]; storeHz[c] = madeHz[c]; mag[c] = made[c]; hz[c] = madeHz[c];
                }
                rebuild = true; level = false;
                break;
            }
            case kArp: // Una ventana salta por los armonicos
            {
                static constexpr float ladder[] = { 0.f, 0.34f, 0.62f, 0.2f, 0.8f, 0.48f, 1.f, 0.34f };
                const float centre = 130.f * std::pow (2.f, 5.2f * (0.35f + 0.65f * s.tone) * ladder[(int) (lfo * 8.f) & 7]), narrow = 0.35f + 3.5f * s.amount;
                for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k)
                {
                    const size_t i = (size_t) k;
                    const float d = narrow * std::log2 (std::max (20.f, slices.hz (k)) / centre), want = std::exp (-d * d);
                    store[c][i] += (want > store[c][i] ? 0.8f : 0.35f) * (want - store[c][i]);
                    const float g = 0.03f + 2.2f * store[c][i];
                    b.re[c][i] *= g; b.im[c][i] *= g; mag[c][i] *= g;
                }
                level = false;
                break;
            }
            case kBroken: // Como una llamada con mala señal: quedan pocos tonos y se atascan
            {
                if (--skip <= 0) { skip = 1 + (int) (s.amount * s.amount * (3.f + 14.f * random.uni())); for (int c = 0; c < 2; ++c) { store[c] = mag[c]; storeHz[c] = hz[c]; } }
                float top = 0.f;
                for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) top = std::max (top, store[c][(size_t) k]);
                const float floor0 = top * std::pow (10.f, -0.05f * (54.f - 40.f * s.amount));
                for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k)
                {
                    const size_t i = (size_t) k;
                    const float rounded = std::pow (2.f, std::floor (2.f * std::log2 (store[c][i] + 1.0e-9f) * (1.5f - s.amount)) / (2.f * (1.5f - s.amount)));
                    mag[c][i] = store[c][i] < floor0 || slices.hz (k) > roof ? 0.f : rounded; hz[c][i] = storeHz[c][i];
                }
                rebuild = true;
                break;
            }
            default: // kSwap: baraja las bandas del espectro
            {
                const int bands = 4 + (int) (12.f * s.amount), turn = (int) (lfo * 4.f);
                for (int c = 0; c < 2; ++c)
                {
                    std::fill (made[c].begin(), made[c].end(), 0.f); std::fill (madeHz[c].begin(), madeHz[c].end(), 0.f);
                    for (int k = 1; k < n; ++k)
                    {
                        const size_t i = (size_t) k;
                        const float f = std::max (60.f, hz[c][i]), place = (float) bands * std::log2 (f / 60.f) / 8.2f;
                        const int band = (int) place;
                        const int other = band < bands ? (int) (((unsigned) (band * 7 + 3 + 5 * turn)) % (unsigned) bands) : band;
                        const float moved = f * std::pow (2.f, 8.2f * (float) (other - band) / (float) bands);
                        // Al subir pierde fuerza y al bajar gana, como un sonido natural
                        put (c, moved, mag[c][i] * std::pow (f / moved, 0.6f), unit, n);
                    }
                    mag[c] = made[c]; hz[c] = madeHz[c];
                }
                rebuild = true;
                break;
            }
        }
        if (rebuild)
            for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k)
            {
                const size_t i = (size_t) k;
                sum[c][i] = wrap (sum[c][i] + 6.2831853f * hz[c][i] * stepSec);
                b.re[c][i] = mag[c][i] * std::cos (sum[c][i]);
                b.im[c][i] = mag[c][i] * std::sin (sum[c][i]);
            }
        else for (int c = 0; c < 2; ++c) sum[c] = last[c];
        // El cambio no debe subir ni bajar el volumen
        const float after = b.total (n);
        if (level && ! holding && after > 1.0e-9f) b.scale (n, std::min (8.f, std::sqrt (before / after)));
        else if (after > 1.5f * loud && ! holding && after > 1.0e-6f && loud > 1.0e-6f) b.scale (n, std::sqrt (1.5f * loud / after));
    }
    void put (int c, float f, float m, float unit, int n)
    {
        const int k = (int) (f / unit + 0.5f);
        if (k < 1 || k >= n || m < 1.0e-7f) return;
        const size_t i = (size_t) k;
        if (m > made[c][i]) madeHz[c][i] = f;
        made[c][i] = std::sqrt (made[c][i] * made[c][i] + m * m);
    }
    template <typename Where>
    void remap (int n, float unit, Where&& where, float roof)
    {
        for (int c = 0; c < 2; ++c)
        {
            std::fill (made[c].begin(), made[c].end(), 0.f); std::fill (madeHz[c].begin(), madeHz[c].end(), 0.f);
            for (int k = 1; k < n; ++k)
            {
                const float f = where (std::max (1.f, hz[c][(size_t) k]));
                put (c, f, mag[c][(size_t) k] / (1.f + (f / roof) * (f / roof)), unit, n);
            }
            mag[c] = made[c]; hz[c] = madeHz[c];
        }
    }
    // Lo que dura es nota y lo que ocupa todo el espectro de golpe es ruido: medianas a lo largo y a lo alto
    void separate (Bins& b, int n, const Settings& s)
    {
        auto& now = history[(size_t) (frames % kPast)];
        for (int k = 0; k < n; ++k) now[(size_t) k] = std::sqrt (mag[0][(size_t) k] * mag[0][(size_t) k] + mag[1][(size_t) k] * mag[1][(size_t) k]);
        const float power = 1.f + 3.f * s.amount;
        for (int k = 0; k < n; ++k)
        {
            float a[kPast], v[17];
            for (int i = 0; i < kPast; ++i) a[i] = history[(size_t) i][(size_t) k];
            for (int i = 0; i < 17; ++i) v[i] = now[(size_t) std::max (0, std::min (n - 1, k + i - 8))];
            std::nth_element (a, a + kPast / 2, a + kPast);
            std::nth_element (v, v + 8, v + 17);
            const float notes = std::pow (a[kPast / 2] + 1.0e-9f, power), hits = std::pow (v[8] + 1.0e-9f, power);
            float g = (s.mode == kNotes ? notes : hits) / (notes + hits);
            g = 1.f - s.amount + s.amount * g;
            for (int c = 0; c < 2; ++c) { b.re[c][(size_t) k] *= g; b.im[c][(size_t) k] *= g; mag[c][(size_t) k] *= g; }
        }
    }
    static constexpr int kPast = 11;
    Slices slices;
    Contour contour;
    Random random { 909 };
    std::vector<float> mag[2], hz[2], last[2], sum[2], store[2], storeHz[2], frozen[2], frozenHz[2], made[2], madeHz[2], carrier, carRe, carIm;
    std::array<std::vector<float>, kPast> history;
    float fs = 48000.f, carPhase = 0.f, lfo = 0.f, loud = 0.f;
    int frames = 0, carAt = 0, skip = 0, mode = 0;
    bool caught = false;
};

// Suma o resta los mismos hercios a todo el sonido: los armonicos dejan de encajar y suena a metal, a fantasma o a sirena
class FrequencyShifter
{
public:
    enum Mode { kUp, kDown, kSplit, kRing, kSpiral, kModes };
    void prepare (float sampleRate) { fs = sampleRate; for (auto& l : line) l.allocate ((int) (0.8f * fs) + 8); reset(); }
    void reset() { for (auto& c : ch) c = {}; for (auto& l : line) l.clear(); phase = 0.f; env = 0.f; delay = 0.01f * fs; }
    void process (float* x, int mode, float hz, float follow, float feedback, float delayMs, float mix)
    {
        const float loud = std::max (std::abs (x[0]), std::abs (x[1]));
        env += (1.f - std::exp (-1.f / ((loud > env ? 0.005f : 0.15f) * fs))) * (loud - env);
        const float now = std::max (0.f, hz * std::pow (2.f, 4.f * follow * std::min (1.f, 2.f * env)));
        phase += now / fs;
        phase -= std::floor (phase);
        delay += (1.f - std::exp (-1.f / (0.08f * fs))) * (std::max (2.f, 0.001f * delayMs * fs) - delay);
        const float co = std::cos (6.2831853f * phase), si = std::sin (6.2831853f * phase);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            const float back = line[(size_t) c].read (delay);
            s.dc += (1.f - std::exp (-6.2831853f * 20.f / fs)) * (back - s.dc);
            const float in = x[c] + 0.97f * feedback * std::tanh (back - s.dc);
            float i, q;
            s.split (in, i, q);
            const float up = i * co + q * si, down = i * co - q * si;
            float y;
            if (mode == kRing) y = 1.41421356f * in * si;
            else if (mode == kDown) y = down;
            else if (mode == kSplit) y = c == 0 ? up : down;
            else y = up;
            line[(size_t) c].push (y);
            // La espiral deja oir el original junto a sus copias: parece subir para siempre
            if (mode == kSpiral) y = 0.7071f * (y + i);
            x[c] += mix * (y / std::sqrt (1.f + 0.8f * feedback * feedback) - x[c]);
        }
    }

private:
    struct Channel
    {
        struct Pass { float x1 = 0.f, x2 = 0.f, y1 = 0.f, y2 = 0.f; float run (float x, float a) { const float y = a * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } };
        Pass a[4], b[4];
        float late = 0.f, dc = 0.f;
        // Dos copias a un cuarto de vuelta una de otra, de 20 Hz a casi 20 kHz
        void split (float x, float& i, float& q)
        {
            static constexpr float ka[] = { 0.47940086f, 0.87621849f, 0.97659759f, 0.99749926f }, kb[] = { 0.16175850f, 0.73302893f, 0.94534970f, 0.99059916f };
            float p = x, r = x;
            for (int k = 0; k < 4; ++k) { p = a[k].run (p, ka[k]); r = b[k].run (r, kb[k]); }
            i = late; late = p; q = r;
        }
    } ch[2];
    std::array<ReverbEngine::Delay, 2> line;
    float fs = 48000.f, phase = 0.f, env = 0.f, delay = 480.f;
};

// Objetos afinados que vibran con tu sonido, como si lo tocaras dentro de un piano, una campana o una botella
class Resonator
{
public:
    enum Type { kStrings, kSitar, kPipe, kBell, kWood, kMetal, kGlass, kCan, kTypes };
    static constexpr int kChords = 8;
    void prepare (float sampleRate) { fs = sampleRate; for (auto& v : string) for (auto& s : v) s.line.allocate ((int) (fs / 20.f) + 16); reset(); }
    void reset()
    {
        for (auto& v : string) for (auto& s : v) { s.line.clear(); s.low = s.dc = s.last = 0.f; }
        for (auto& c : mode) for (auto& m : c) m.y1 = m.y2 = 0.f;
        inside = outside = 0.f; gain = 1.f; count = 0; shown = -1;
    }
    void process (float* x, int type, float note, int chord, float seconds, float bright, float spread, float mix)
    {
        if (type != shown) { if (shown >= 0) reset(); shown = type; }
        if (--count <= 0) { count = 32; tune (type, note, chord, seconds, bright, spread); }
        float y[2] {};
        const float push = 0.5f * (x[0] + x[1]);
        if (type <= kPipe)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < voices; ++i)
            {
                auto& s = string[(size_t) c][(size_t) i];
                // En el sitar la cuerda roza el puente ancho: cuanto mas vibra, mas corta es, y zumba
                const float buzz = type == kSitar ? std::min (0.35f, 1.2f * std::abs (s.last)) * std::min (8.f, 0.05f * s.length) : 0.f;
                float v = s.line.read (std::max (2.f, s.length - buzz));
                s.low += s.damp * (v - s.low);
                s.dc += dcK * (s.low - s.dc);
                v = s.low - s.dc;
                s.last = v;
                s.line.push (std::tanh (0.5f * (0.6f * x[c] + 0.4f * push) * s.in + (type == kPipe ? -s.keep : s.keep) * v));
                y[c] += v;
            }
        }
        else
            for (int c = 0; c < 2; ++c) for (int i = 0; i < used; ++i)
            {
                auto& m = mode[(size_t) c][(size_t) i];
                const float v = m.b * (0.6f * x[c] + 0.4f * push) + m.a1 * m.y1 - m.a2 * m.y2;
                m.y2 = m.y1; m.y1 = v;
                y[c] += v;
            }
        // Iguala el volumen con el que entra; con silencio se queda como estaba y la cola muere sola
        const float in = x[0] * x[0] + x[1] * x[1], out = y[0] * y[0] + y[1] * y[1], k = slow;
        if (in > 1.0e-6f || inside > 1.0e-5f) { inside += k * (in - inside); outside += k * (out - outside); }
        if (inside > 1.0e-5f && outside > 1.0e-9f && in > 0.1f * inside) gain += 4.f * k * (std::min (12.f, std::max (0.05f, std::sqrt (inside / outside))) - gain);
        for (int c = 0; c < 2; ++c) { const float v = gain * y[c]; x[c] += mix * (1.2f * std::tanh (v / 1.2f) - x[c]); }
    }
    static const int* chordOf (int c)
    {
        static constexpr int all[kChords][4] = { { 0, 0, 0, 0 }, { 0, 12, 24, -12 }, { 0, 7, 12, 19 }, { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 5, 7, 12 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 } };
        return all[c];
    }

private:
    void tune (int type, float note, int chord, float seconds, float bright, float spread)
    {
        slow = 1.f - std::exp (-1.f / (0.25f * fs));
        dcK = 1.f - std::exp (-6.2831853f * 15.f / fs);
        voices = chord == 0 ? 1 : 4;
        const int* add = chordOf (chord);
        if (type <= kPipe)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < voices; ++i)
            {
                auto& s = string[(size_t) c][(size_t) i];
                const float cents = 9.f * spread * ((c == 0 ? -1.f : 1.f) + 0.4f * (float) (i - 1));
                const float hz = 440.f * std::pow (2.f, (note + (float) add[i] + 0.01f * cents - 69.f) / 12.f);
                const float top = hz * (2.f + 30.f * bright * bright) + 600.f * bright;
                s.damp = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, top) / fs);
                // El filtro de agudos retrasa un poco y el de graves adelanta: se descuenta para que la nota quede afinada
                const float w = 6.2831853f * hz / fs, p = 1.f - s.damp, late = (std::atan2 (p * std::sin (w), 1.f - p * std::cos (w)) - std::atan (15.f / hz)) / w;
                s.length = std::max (3.f, (type == kPipe ? 0.5f : 1.f) * fs / hz - late - 1.f);
                const float loss = s.damp / std::sqrt (1.f - 2.f * p * std::cos (w) + p * p);
                s.keep = std::min (0.9995f, std::pow (10.f, -3.f / (hz * (type == kPipe ? 2.f : 1.f) * seconds)) / std::max (0.5f, loss));
                s.in = std::pow (1.f - s.keep * s.keep, 0.6f);
            }
            return;
        }
        struct Object { float ratio[8], level[8], life[8]; };
        static constexpr Object objects[] = {
            { { 0.5f, 1.f, 1.183f, 1.506f, 2.f, 2.514f, 3.011f, 4.166f }, { 0.5f, 0.8f, 0.9f, 0.6f, 1.f, 0.55f, 0.5f, 0.35f }, { 1.6f, 1.2f, 0.9f, 0.7f, 0.7f, 0.45f, 0.35f, 0.25f } },    // Campana
            { { 1.f, 3.92f, 9.24f, 10.1f, 16.2f, 2.41f, 5.4f, 13.f }, { 1.f, 0.7f, 0.35f, 0.2f, 0.15f, 0.25f, 0.2f, 0.1f }, { 0.22f, 0.12f, 0.06f, 0.05f, 0.04f, 0.1f, 0.07f, 0.04f } },          // Madera
            { { 1.f, 1.594f, 2.136f, 2.296f, 2.653f, 3.156f, 3.6f, 4.602f }, { 0.9f, 1.f, 0.9f, 0.8f, 0.8f, 0.7f, 0.6f, 0.6f }, { 1.f, 0.9f, 0.8f, 0.8f, 0.7f, 0.6f, 0.5f, 0.5f } },              // Metal
            { { 1.f, 2.32f, 4.25f, 6.63f, 9.38f, 1.006f, 2.33f, 4.27f }, { 1.f, 0.7f, 0.45f, 0.3f, 0.2f, 0.7f, 0.4f, 0.25f }, { 1.2f, 0.8f, 0.5f, 0.3f, 0.2f, 1.2f, 0.8f, 0.5f } },               // Copa
            { { 1.f, 1.47f, 2.09f, 2.56f, 3.39f, 4.08f, 5.3f, 6.1f }, { 0.8f, 1.f, 0.8f, 0.9f, 0.7f, 0.6f, 0.5f, 0.4f }, { 0.16f, 0.14f, 0.12f, 0.1f, 0.09f, 0.08f, 0.07f, 0.06f } } };             // Lata
        const auto& o = objects[type - kBell];
        const int each = voices == 1 ? 8 : 6;
        used = 0;
        for (int i = 0; i < voices; ++i) for (int j = 0; j < each; ++j)
        {
            for (int c = 0; c < 2; ++c)
            {
                auto& m = mode[(size_t) c][(size_t) used];
                const float cents = 10.f * spread * (c == 0 ? -1.f : 1.f) * ((j & 1) ? 1.f : -0.6f);
                const float hz = 440.f * std::pow (2.f, (note + (float) add[i] + 0.01f * cents - 69.f) / 12.f) * o.ratio[j];
                if (hz > 0.42f * fs) { m.b = 0.f; continue; }
                const float r = std::pow (10.f, -3.f / (std::max (0.02f, seconds * o.life[j]) * fs)), w = 6.2831853f * hz / fs;
                m.a1 = 2.f * r * std::cos (w); m.a2 = r * r;
                m.b = o.level[j] * std::sin (w) * std::pow (1.f - r * r, 0.75f) * std::pow (std::max (1.f, o.ratio[j]), 2.f * bright - 1.2f);
            }
            ++used;
        }
    }
    struct String { ReverbEngine::Delay line; float length = 100.f, damp = 0.5f, keep = 0.9f, in = 0.1f, low = 0.f, dc = 0.f, last = 0.f; };
    struct Mode { float a1 = 0.f, a2 = 0.f, b = 0.f, y1 = 0.f, y2 = 0.f; };
    std::array<std::array<String, 4>, 2> string;
    std::array<std::array<Mode, 24>, 2> mode;
    float fs = 48000.f, inside = 0.f, outside = 0.f, gain = 1.f, slow = 0.f, dcK = 0.f;
    int voices = 1, used = 0, count = 0, shown = -1;
};

// Pica el sonido en granos y los suelta como una nube
class Cloud
{
public:
    struct Settings { float sizeMs = 90.f, density = 0.5f, scatterMs = 300.f, semitones = 0.f, tones = 0.f, reverse = 0.f, stereo = 0.7f, feedback = 0.f; bool hold = false; float mix = 0.5f; };
    void prepare (float sampleRate) { fs = sampleRate; for (auto& l : line) l.allocate ((int) (4.5f * fs)); reset(); }
    void reset() { for (auto& l : line) l.clear(); for (auto& g : grains) g.left = 0; next = 0.f; wet[0] = wet[1] = 0.f; held = 0.f; }
    void process (float* x, const Settings& s)
    {
        // Congelar deja de grabar: los granos salen siempre del mismo trozo
        held += (1.f - std::exp (-1.f / (0.01f * fs))) * ((s.hold ? 1.f : 0.f) - held);
        if (! s.hold) for (int c = 0; c < 2; ++c) line[(size_t) c].push (x[c] + 0.42f * s.feedback * std::tanh (wet[1 - c]));
        const float length = std::max (0.008f, 0.001f * s.sizeMs) * fs, overlap = 1.f + 15.f * s.density * s.density;
        next -= 1.f;
        if (next <= 0.f) { place (s, length); next += length / overlap * (0.6f + 0.8f * random.uni()); }
        wet[0] = wet[1] = 0.f;
        for (auto& g : grains)
        {
            if (g.left <= 0) continue;
            const float w = g.gain * (0.5f - 0.5f * std::cos (6.2831853f * g.age / g.length));
            for (int c = 0; c < 2; ++c) wet[c] += w * g.side[c] * line[(size_t) c].read (std::min (4.4f * fs, std::max (1.f, g.delay)));
            g.delay += (s.hold ? 0.f : 1.f) - g.speed;
            g.age += 1.f;
            --g.left;
        }
        const float level = 1.35f / std::sqrt (0.6f + 0.55f * overlap);
        for (int c = 0; c < 2; ++c) { wet[c] *= level; x[c] += s.mix * (wet[c] - x[c]); }
    }

private:
    struct Grain { float delay = 1.f, speed = 1.f, age = 0.f, length = 1.f, gain = 1.f, side[2] { 1.f, 1.f }; int left = 0; };
    void place (const Settings& s, float length)
    {
        static constexpr float steps[] = { 0.f, 12.f, 0.f, 7.f, -12.f, 12.f, 0.f, 5.f, 19.f, 0.f };
        Grain* g = nullptr;
        for (auto& k : grains) if (k.left <= 0) { g = &k; break; }
        if (g == nullptr) return;
        const float semis = s.semitones + (random.uni() < s.tones ? steps[(int) (random.uni() * 9.99f)] : 0.f);
        const bool back = random.uni() < s.reverse;
        g->speed = std::pow (2.f, semis / 12.f) * (back ? -1.f : 1.f);
        g->length = length;
        g->left = (int) length;
        g->age = 0.f;
        // Nunca puede alcanzar a lo que se esta grabando ni salirse de la memoria
        const float ahead = length * std::max (0.f, g->speed - (s.hold ? 0.f : 1.f));
        g->delay = 4.f + ahead + random.uni() * 0.001f * s.scatterMs * fs;
        const float pan = s.stereo * random.bi();
        g->side[0] = std::sqrt (1.f - pan); g->side[1] = std::sqrt (1.f + pan);
        g->gain = 0.8f + 0.4f * random.uni();
    }
    std::array<ReverbEngine::Delay, 2> line;
    std::array<Grain, 40> grains;
    Random random { 31337 };
    float fs = 48000.f, next = 0.f, wet[2] {}, held = 0.f;
};

// Trocea el ritmo al tempo: repite, da la vuelta, frena o se salta pedazos
class Glitch
{
public:
    enum Mode { kMix, kRepeat, kReverse, kBrake, kHalf, kCut, kJump, kModes };
    void prepare (float sampleRate) { fs = sampleRate; for (auto& l : line) l.allocate ((int) (9.f * fs)); reset(); }
    void reset() { for (auto& l : line) l.clear(); action = -1; delay = oldDelay = 1.f; fade = 0.f; gate = 1.f; lastPhase = 2.f; time = 0.f; filled = 0.f; }
    // phase: posicion 0..1 dentro del trozo; length: su duracion en muestras
    void process (float* x, int mode, float phase, float length, float chance, int parts, float mix)
    {
        for (int c = 0; c < 2; ++c) line[(size_t) c].push (x[c]);
        filled = std::min (8.8f * fs, filled + 1.f);
        length = std::min (length, 2.f * fs);
        if (phase < lastPhase - 0.5f || lastPhase > 1.5f)
        {
            time = 0.f;
            const int before = action;
            action = random.uni() < chance ? (mode == kMix ? kRepeat + (int) (random.uni() * 5.99f) : mode) : -1;
            pieces = mode == kMix ? 2 << (int) (random.uni() * 2.99f) : std::max (1, parts);
            back = 1.f + std::floor (random.uni() * 5.99f);
            if (action >= 0 || before >= 0) turn();
        }
        lastPhase = phase;
        const float part = length / (float) pieces, inside = std::fmod (time, part);
        const int now = (int) (time / part);
        float want = 1.f, open = 1.f;
        switch (action)
        {
            case kRepeat:  want = 1.f + (float) now * part; if (now != piece) turn(); break;
            case kReverse: want = 1.f + 2.f * time; break;
            case kBrake:   { const float t = std::min (1.f, time / length); want = 1.f + 0.5f * t * t * length; open = 1.f - t * t * t * t; break; }
            case kHalf:    want = 1.f + 0.5f * std::fmod (time, 0.5f * length) ; if (now != piece && std::fmod (time, 0.5f * length) < 2.f) turn(); break;
            case kCut:     open = inside < 0.5f * part ? 1.f : 0.f; break;
            case kJump:    want = 1.f + back * length; break;
            default: break;
        }
        piece = now;
        if (want > filled) { want = 1.f; } // todavia no hay tanto sonido grabado
        delay = want;
        gate += (1.f - std::exp (-1.f / (0.0015f * fs))) * (open - gate);
        for (int c = 0; c < 2; ++c)
        {
            float y = line[(size_t) c].read (delay);
            if (fade > 0.f) y += fade * (line[(size_t) c].read (oldDelay) - y);
            x[c] += mix * (gate * y - x[c]);
        }
        fade = std::max (0.f, fade - 1.f / (0.004f * fs));
        time += 1.f;
    }

private:
    void turn() { oldDelay = delay; fade = 1.f; }
    std::array<ReverbEngine::Delay, 2> line;
    Random random { 616 };
    float fs = 48000.f, delay = 1.f, oldDelay = 1.f, fade = 0.f, gate = 1.f, lastPhase = 2.f, time = 0.f, back = 1.f, filled = 0.f;
    int action = -1, pieces = 4, piece = 0;
};
