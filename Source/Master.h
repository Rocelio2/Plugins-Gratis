#pragma once
// Pestaña Master: supresor de resonancias -> EQ -> compresor -> limitador. Actua sobre todo el sonido.
#include "ReverbEngine.h"

struct Biquad
{
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1[2] {}, z2[2] {};
    float run (float x, int c)
    {
        const float y = b0 * x + z1[c];
        z1[c] = b1 * x - a1 * y + z2[c];
        z2[c] = b2 * x - a2 * y;
        return y;
    }
    void set (float n0, float n1, float n2, float d0, float d1, float d2)
    { b0 = n0 / d0; b1 = n1 / d0; b2 = n2 / d0; a1 = d1 / d0; a2 = d2 / d0; }
    void clear() { z1[0] = z1[1] = z2[0] = z2[1] = 0.f; }
    // dir: -1 estante grave, +1 estante agudo (formulas RBJ)
    void shelf (float hz, float db, float dir, float fs)
    {
        const float A = std::pow (10.f, db / 40.f), w = 6.2831853f * std::min (hz, 0.45f * fs) / fs;
        const float c = -dir * std::cos (w), k = 2.f * std::sqrt (A) * std::sin (w) * 0.70710678f;
        set (A * ((A + 1.f) - (A - 1.f) * c + k), -dir * 2.f * A * ((A - 1.f) - (A + 1.f) * c), A * ((A + 1.f) - (A - 1.f) * c - k),
             (A + 1.f) + (A - 1.f) * c + k, dir * 2.f * ((A - 1.f) + (A + 1.f) * c), (A + 1.f) + (A - 1.f) * c - k);
    }
    void peak (float hz, float db, float q, float fs)
    {
        const float A = std::pow (10.f, db / 40.f), w = 6.2831853f * std::min (hz, 0.45f * fs) / fs, al = std::sin (w) / (2.f * q), c = std::cos (w);
        set (1.f + al * A, -2.f * c, 1.f - al * A, 1.f + al / A, -2.f * c, 1.f - al / A);
    }
    void highPass (float hz, float fs)
    {
        const float w = 6.2831853f * hz / fs, al = std::sin (w) * 0.70710678f, c = std::cos (w);
        set (0.5f * (1.f + c), -(1.f + c), 0.5f * (1.f + c), 1.f + al, -2.f * c, 1.f - al);
    }
    void lowPass (float hz, float fs)
    {
        const float w = 6.2831853f * std::min (hz, 0.45f * fs) / fs, al = std::sin (w) * 0.70710678f, c = std::cos (w);
        set (0.5f * (1.f - c), 1.f - c, 0.5f * (1.f - c), 1.f + al, -2.f * c, 1.f - al);
    }
    float magnitudeDb (float hz, float fs) const
    {
        const float w = 6.2831853f * hz / fs, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2.f * w), s2 = std::sin (2.f * w);
        const float nr = b0 + b1 * c1 + b2 * c2, ni = b1 * s1 + b2 * s2, dr = 1.f + a1 * c1 + a2 * c2, di = a1 * s1 + a2 * s2;
        return 10.f * std::log10 (std::max (1.0e-12f, (nr * nr + ni * ni) / (dr * dr + di * di)));
    }
};

// Busca frecuencias que sobresalen de sus vecinas y baja solo esas, solo mientras molestan.
class ResonanceTamer
{
public:
    static constexpr int N = 2048, kHop = 512, kLatency = N;

    void prepare (float sampleRate)
    {
        fs = sampleRate;
        for (int i = 0; i < N; ++i)
        {
            window[(size_t) i] = std::sqrt (0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N));
            twC[(size_t) i] = std::cos (6.2831853f * (float) i / (float) N);
            twS[(size_t) i] = -std::sin (6.2831853f * (float) i / (float) N);
        }
        reset();
    }
    void reset()
    {
        for (auto* b : { &inL, &inR, &outL, &outR }) b->fill (0.f);
        power.fill (0.f);
        cutDb.fill (0.f);
        pos = count = 0;
    }

    void process (float* x, float depth, float sharp, float sens, float speedMs, float lowHz, float highHz, float mix, bool delta)
    {
        inL[(size_t) pos] = x[0];
        inR[(size_t) pos] = x[1];
        x[0] = outL[(size_t) pos];
        x[1] = outR[(size_t) pos];
        outL[(size_t) pos] = outR[(size_t) pos] = 0.f;
        pos = (pos + 1) & (N - 1);
        if (++count >= kHop) { count = 0; frame (depth, sharp, sens, speedMs, lowHz, highHz, mix, delta); }
    }
    float reductionAt (int bin) const { return cutDb[(size_t) bin]; }

private:
    void frame (float depth, float sharp, float sens, float speedMs, float lowHz, float highHz, float mix, bool delta)
    {
        // Los dos canales viajan en una sola FFT compleja; la ganancia es real y simetrica
        for (int i = 0; i < N; ++i)
        {
            const int j = (pos + i) & (N - 1);
            re[(size_t) i] = inL[(size_t) j] * window[(size_t) i];
            im[(size_t) i] = inR[(size_t) j] * window[(size_t) i];
        }
        fft (false);

        const float frameMs = 1000.f * (float) kHop / fs, half = (float) N / 2.f;
        const float averaging = 1.f - std::exp (-frameMs / 30.f);
        std::array<float, N / 2 + 1> db;
        prefix[0] = 0.f;
        for (int k = 0; k <= N / 2; ++k)
        {
            const size_t a = (size_t) k, b = (size_t) ((N - k) & (N - 1));
            const float p = re[a] * re[a] + im[a] * im[a] + re[b] * re[b] + im[b] * im[b];
            power[a] += averaging * (p - power[a]);
            db[a] = 10.f * std::log10 (power[a] + 1.0e-9f);
            prefix[a + 1] = prefix[a] + db[a];
        }
        const float spread = std::pow (2.f, 0.75f - 0.5f * sharp), limitDb = 11.f - 8.f * sens;
        const float down = 1.f - std::exp (-frameMs / std::max (2.f, 0.3f * speedMs)), up = 1.f - std::exp (-frameMs / std::max (2.f, speedMs));
        std::array<float, N / 2 + 1> want {};
        for (int k = 2; k < N / 2; ++k)
        {
            const float hz = (float) k * fs / (float) N;
            if (hz < lowHz || hz > highHz || power[(size_t) k] < 1.0e-5f) continue;
            const int a = std::max (1, std::min (k - 4, (int) ((float) k / spread)));
            const int b = std::min ((int) half, std::max (k + 4, (int) ((float) k * spread)));
            const float around = (prefix[(size_t) (b + 1)] - prefix[(size_t) a]) / (float) (b + 1 - a);
            const float excess = db[(size_t) k] - around - limitDb;
            if (excess > 0.f) want[(size_t) k] = std::min (24.f, 1.4f * depth * excess);
        }
        for (int k = 0; k <= N / 2; ++k)
        {
            const float side = std::max (want[(size_t) std::max (0, k - 1)], want[(size_t) std::min (N / 2, k + 1)]);
            const float t = std::max (want[(size_t) k], 0.6f * side);
            float& c = cutDb[(size_t) k];
            c += (t > c ? down : up) * (t - c);
            float g = std::pow (10.f, -0.05f * c);
            g = delta ? 1.f - g : 1.f + mix * (g - 1.f);
            re[(size_t) k] *= g; im[(size_t) k] *= g;
            if (k > 0 && k < N / 2) { re[(size_t) (N - k)] *= g; im[(size_t) (N - k)] *= g; }
        }
        fft (true);
        for (int i = 0; i < N; ++i)
        {
            const size_t j = (size_t) ((pos + i) & (N - 1));
            outL[j] += 0.5f * window[(size_t) i] * re[(size_t) i];
            outR[j] += 0.5f * window[(size_t) i] * im[(size_t) i];
        }
    }

    void fft (bool inverse)
    {
        for (int i = 1, j = 0; i < N; ++i)
        {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
        }
        for (int len = 2; len <= N; len *= 2)
            for (int i = 0; i < N; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const size_t t = (size_t) (k * (N / len)), a = (size_t) (i + k), b = (size_t) (i + k + len / 2);
                    const float c = twC[t], s = inverse ? -twS[t] : twS[t];
                    const float x = re[b] * c - im[b] * s, y = re[b] * s + im[b] * c;
                    re[b] = re[a] - x; im[b] = im[a] - y;
                    re[a] += x; im[a] += y;
                }
        if (inverse)
            for (int i = 0; i < N; ++i) { re[(size_t) i] /= (float) N; im[(size_t) i] /= (float) N; }
    }

    std::array<float, N> window {}, twC {}, twS {}, re {}, im {}, inL {}, inR {}, outL {}, outR {};
    std::array<float, N / 2 + 1> power {}, cutDb {};
    std::array<float, N / 2 + 2> prefix {};
    float fs = 48000.f;
    int pos = 0, count = 0;
};

// Curva suave y algo asimetrica: armonicos 2 y 3. No cambia el volumen de lo que suena flojo.
inline float analogCurve (float x, float drive, float bias = 0.25f)
{
    const float offset = std::tanh (bias);
    return (std::tanh (drive * x + bias) - offset) / (drive * (1.f - offset * offset));
}

// Compresores: aproximaciones al comportamiento publicado de cada familia, no copias de un circuito
struct CompModel { float attackMul, attackMin, attackMax, releaseMin, releaseMax, knee, maxRatio, slowShare, slowRelease, vari, colour, bias; };
inline constexpr CompModel kCompModels[] = {
    { 1.f,   0.05f, 200.f, 5.f,   3000.f, 6.f,  100.f, 0.f,   1.2f, 0.f, 0.f,   0.25f }, // Limpio
    { 0.05f, 0.02f, 0.8f,  50.f,  1100.f, 2.f,  20.f,  0.35f, 1.0f, 0.f, 0.35f, 0.05f }, // FET: ataque en microsegundos, armonicos impares
    { 1.f,   10.f,  10.f,  60.f,  60.f,   10.f, 4.f,   0.5f,  2.5f, 0.f, 0.30f, 0.30f }, // Optico: suelta la mitad rapido y el resto despacio
    { 1.f,   0.1f,  30.f,  100.f, 1200.f, 4.f,  10.f,  0.45f, 1.2f, 0.f, 0.12f, 0.10f }, // Consola VCA: soltar automatico, casi sin color
    { 0.05f, 0.2f,  0.8f,  300.f, 5000.f, 12.f, 20.f,  0.4f,  2.0f, 1.f, 0.45f, 0.30f }, // Valvulas: cuanto mas entra, mas comprime
};
class ModelComp
{
public:
    void reset() { env = slow = 0.f; for (auto& d : dc) d = 0.f; }
    // over: dB por encima del umbral. Devuelve cuantos dB hay que bajar.
    float reduce (float over, float ratio, float attackMs, float releaseMs, float analog, int model, float fs)
    {
        const auto& m = kCompModels[model];
        if (attackMs != lastAttack || releaseMs != lastRelease || model != lastModel || fs != lastFs)
        {
            lastAttack = attackMs; lastRelease = releaseMs; lastModel = model; lastFs = fs;
            attack = 1.f - std::exp (-1000.f / (std::min (m.attackMax, std::max (m.attackMin, attackMs * m.attackMul)) * fs));
            release = 1.f - std::exp (-1000.f / (std::min (m.releaseMax, std::max (m.releaseMin, releaseMs)) * fs));
            slowUp = 1.f - std::exp (-1.f / (0.4f * fs));
            slowDown = 1.f - std::exp (-1.f / (m.slowRelease * fs));
            dcCoef = 1.f - std::exp (-6.2831853f * 5.f / fs);
        }
        float slope = 1.f - 1.f / std::min (ratio, m.maxRatio);
        if (m.vari > 0.f) slope *= 0.35f + 0.65f * std::min (1.f, std::max (0.f, over) / 12.f);
        const float half = 0.5f * m.knee;
        const float want = over <= -half ? 0.f : over >= half ? slope * over : slope * (over + half) * (over + half) / (2.f * m.knee);
        // Tras un golpe corto suelta rapido; tras comprimir un rato, suelta despacio
        slow += (want > slow ? slowUp : slowDown) * (want - slow);
        const float goal = std::max (want, std::max (m.slowShare, 0.6f * analog) * slow);
        env += (goal > env ? attack : release) * (goal - env);
        return env;
    }
    // La calidez crece con la cantidad de compresion
    float colour (float y, int c, float analog, int model, float)
    {
        const auto& m = kCompModels[model];
        const float warmth = std::max (analog, m.colour) * std::min (1.f, env / 8.f);
        if (warmth < 0.0005f) return y;
        const float added = analogCurve (y, 0.3f + 1.2f * warmth, m.bias) - y;
        dc[c] += dcCoef * (added - dc[c]);
        return y + warmth * (added - dc[c]);
    }

private:
    float env = 0.f, slow = 0.f, dc[4] {}, attack = 1.f, release = 1.f, slowUp = 0.f, slowDown = 0.f, dcCoef = 0.f;
    float lastAttack = -1.f, lastRelease = -1.f, lastFs = 0.f;
    int lastModel = -1;
};

// Ecualizadores: cada banda usa dos filtros; el segundo da la forma propia del modelo.
// type: 0 corte de graves, 1 graves, 2 campana, 3 agudos
enum EqModel { eqClean, eqPassive, eqBritish, eqAmerican, eqConsole };
inline constexpr float kEqColour[] = { 0.f, 0.35f, 0.45f, 0.30f, 0.12f };
inline void makeEqBand (Biquad& a, Biquad& b, int type, float hz, float db, float q, int model, float fs)
{
    b.set (1.f, 0.f, 0.f, 1.f, 0.f, 0.f);
    if (type == 0) { a.highPass (hz, fs); return; }
    if (type == 2)
    {
        // Americana: la campana se estrecha al subir o bajar mas
        const float width = model == eqPassive ? 0.7f : model == eqBritish ? 0.85f : model == eqAmerican ? 0.55f + 1.2f * std::abs (db) / 12.f : model == eqConsole ? 1.2f : 1.f;
        a.peak (hz, db, q * width, fs);
        return;
    }
    const bool low = type == 1;
    // Valvula pasiva: los agudos suben con una campana ancha, y los graves dejan un hueco justo encima
    if (! low && model == eqPassive && db > 0.f) a.peak (hz, db, 0.5f, fs);
    else a.shelf (hz, db, low ? -1.f : 1.f, fs);
    if (model == eqPassive && low) b.peak (hz * 3.5f, -0.35f * std::max (0.f, db), 0.7f, fs);
    if (model == eqBritish) b.peak (hz * (low ? 2.4f : 0.42f), -0.18f * db, 0.9f, fs);
    if (model == eqConsole) b.peak (hz * (low ? 1.8f : 0.55f), -0.28f * db, 1.3f, fs);
}

// Color de transformador: satura mas los graves, menos los medios, y deja limpios los agudos
class TransformerColour
{
public:
    void reset() { for (auto& c : ch) c = {}; }
    void process (float* x, float fs, float amount)
    {
        if (amount < 0.0005f) return;
        const float kLow = 1.f - std::exp (-6.2831853f * 180.f / fs), kMid = 1.f - std::exp (-6.2831853f * 3500.f / fs);
        const float kDc = 1.f - std::exp (-6.2831853f * 5.f / fs);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            s.low += kLow * (x[c] - s.low);
            s.mid += kMid * (x[c] - s.mid);
            const float mid = s.mid - s.low;
            const float added = analogCurve (s.low, 0.3f + 1.5f * amount) - s.low + analogCurve (mid, 0.2f + 0.6f * amount) - mid;
            s.dc += kDc * (added - s.dc);
            x[c] += amount * (added - s.dc);
        }
    }

private:
    struct Channel { float low = 0.f, mid = 0.f, dc = 0.f; } ch[2];
};

class MasterCompressor
{
public:
    void reset() { comp.reset(); reduction = 0.f; }
    void process (float* x, float fs, float thresholdDb, float ratio, float attackMs, float releaseMs, float makeupDb, float mix, float analog, int model)
    {
        const float peak = std::max (std::abs (x[0]), std::abs (x[1]));
        reduction = comp.reduce (20.f * std::log10 (std::max (peak, 1.0e-6f)) - thresholdDb, ratio, attackMs, releaseMs, analog, model, fs);
        const float g = std::pow (10.f, 0.05f * (makeupDb - reduction));
        for (int c = 0; c < 2; ++c) x[c] += mix * (comp.colour (x[c] * g, c, analog, model, fs) - x[c]);
    }
    float reduction = 0.f;

private:
    ModelComp comp;
};

// Mira 4 ms hacia adelante, asi que ninguna muestra pasa del techo
class Limiter
{
public:
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        length = std::max (8, (int) (0.004f * fs));
        for (auto& b : buffer) b.assign ((size_t) length, 0.f);
        gains.assign ((size_t) length, 1.f);
        smooth.assign ((size_t) length, 1.f);
        reset();
    }
    void reset()
    {
        for (auto& b : buffer) std::fill (b.begin(), b.end(), 0.f);
        std::fill (gains.begin(), gains.end(), 1.f);
        std::fill (smooth.begin(), smooth.end(), 1.f);
        pos = 0; sum = (double) length; held = 1.f; lowest = 1.f; age = 0; reduction = 0.f;
    }
    int latency() const { return length - 1; }
    void process (float* x, float gainDb, float ceilingDb, float releaseMs)
    {
        const float pre = std::pow (10.f, 0.05f * gainDb), ceiling = std::pow (10.f, 0.05f * ceilingDb);
        const float peak = pre * std::max (std::abs (x[0]), std::abs (x[1]));
        const float need = peak > ceiling ? ceiling / peak : 1.f;
        gains[(size_t) pos] = need;
        // Minimo de la ventana; solo se recalcula cuando el minimo anterior sale
        if (need <= lowest) { lowest = need; age = 0; }
        else if (++age >= length)
        {
            lowest = 1.f;
            for (int i = 0; i < length; ++i)
            {
                const float v = gains[(size_t) ((pos + 1 + i) % length)];
                if (v <= lowest) { lowest = v; age = length - 1 - i; }
            }
        }
        held = lowest < held ? lowest : held + (1.f - std::exp (-1000.f / (releaseMs * fs))) * (lowest - held);
        sum += (double) held - (double) smooth[(size_t) pos];
        smooth[(size_t) pos] = held;
        const float g = (float) (sum / (double) length);
        reduction = -20.f * std::log10 (std::max (g, 1.0e-6f));
        const int next = (pos + 1) % length;
        for (int c = 0; c < 2; ++c)
        {
            buffer[(size_t) c][(size_t) pos] = pre * x[c];
            x[c] = std::max (-ceiling, std::min (ceiling, g * buffer[(size_t) c][(size_t) next]));
        }
        pos = next;
    }
    float reduction = 0.f;

private:
    std::array<std::vector<float>, 2> buffer;
    std::vector<float> gains, smooth;
    double sum = 1.0;
    float fs = 48000.f, held = 1.f, lowest = 1.f;
    int length = 192, pos = 0, age = 0;
};
