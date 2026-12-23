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
inline float analogCurve (float x, float drive)
{
    constexpr float bias = 0.25f, offset = 0.24491866f; // tanh (0.25)
    return (std::tanh (drive * x + bias) - offset) / (drive * (1.f - offset * offset));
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
    void reset() { env = slow = reduction = 0.f; dc[0] = dc[1] = 0.f; }
    void process (float* x, float fs, float thresholdDb, float ratio, float attackMs, float releaseMs, float makeupDb, float mix, float analog)
    {
        const float peak = std::max (std::abs (x[0]), std::abs (x[1]));
        const float over = 20.f * std::log10 (std::max (peak, 1.0e-6f)) - thresholdDb, slope = 1.f - 1.f / ratio;
        // Codo suave de 6 dB
        const float want = over <= -3.f ? 0.f : over >= 3.f ? slope * over : slope * (over + 3.f) * (over + 3.f) / 12.f;
        // Analogico: tras un golpe corto suelta rapido; tras comprimir un rato, suelta despacio
        slow += (1.f - std::exp (-1.f / ((want > slow ? 0.4f : 1.2f) * fs))) * (want - slow);
        const float goal = std::max (want, 0.6f * analog * slow);
        env += (1.f - std::exp (-1000.f / ((goal > env ? attackMs : releaseMs) * fs))) * (goal - env);
        reduction = env;
        const float g = std::pow (10.f, 0.05f * (makeupDb - env));
        // La calidez crece con la cantidad de compresion
        const float warmth = analog * std::min (1.f, env / 8.f), kDc = 1.f - std::exp (-6.2831853f * 5.f / fs);
        for (int c = 0; c < 2; ++c)
        {
            float y = x[c] * g;
            if (warmth > 0.0005f)
            {
                const float added = analogCurve (y, 0.3f + 1.2f * warmth) - y;
                dc[c] += kDc * (added - dc[c]);
                y += warmth * (added - dc[c]);
            }
            x[c] += mix * (y - x[c]);
        }
    }
    float reduction = 0.f;

private:
    float env = 0.f, slow = 0.f, dc[2] {};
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
