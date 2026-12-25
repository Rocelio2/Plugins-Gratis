#pragma once
// Pestaña Master: supresor de resonancias -> EQ -> compresor -> limitador. Actua sobre todo el sonido.
#include "Models.h"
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
    void highPass (float hz, float fs, float q = 0.70710678f)
    {
        const float w = 6.2831853f * hz / fs, al = std::sin (w) / (2.f * q), c = std::cos (w);
        set (0.5f * (1.f + c), -(1.f + c), 0.5f * (1.f + c), 1.f + al, -2.f * c, 1.f - al);
    }
    void lowPass (float hz, float fs, float q = 0.70710678f)
    {
        const float w = 6.2831853f * std::min (hz, 0.45f * fs) / fs, al = std::sin (w) / (2.f * q), c = std::cos (w);
        set (0.5f * (1.f - c), 1.f - c, 0.5f * (1.f - c), 1.f + al, -2.f * c, 1.f - al);
    }
    // Pendientes suaves, de 6 dB por octava
    void highPass1 (float hz, float fs) { const float k = std::tan (3.1415927f * hz / fs); set (1.f, -1.f, 0.f, 1.f + k, k - 1.f, 0.f); }
    void lowPass1 (float hz, float fs) { const float k = std::tan (3.1415927f * std::min (hz, 0.45f * fs) / fs); set (k, k, 0.f, 1.f + k, k - 1.f, 0.f); }
    void shelf1 (float hz, float db, float dir, float fs)
    {
        const float A = std::pow (10.f, db / 40.f), k = std::tan (3.1415927f * std::min (hz, 0.45f * fs) / fs);
        if (dir < 0.f) set (1.f + k * A, k * A - 1.f, 0.f, 1.f + k / A, k / A - 1.f, 0.f);
        else set (A + k, k - A, 0.f, 1.f / A + k, k - 1.f / A, 0.f);
    }
    void bandPass (float hz, float q, float fs)
    {
        const float w = 6.2831853f * std::min (hz, 0.45f * fs) / fs, al = std::sin (w) / (2.f * q);
        set (al, 0.f, -al, 1.f + al, -2.f * std::cos (w), 1.f - al);
    }
    float magnitudeDb (float hz, float fs) const
    {
        const double w = 6.283185307179586 * hz / fs, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2. * w), s2 = std::sin (2. * w);
        const double nr = b0 + b1 * c1 + b2 * c2, ni = b1 * s1 + b2 * s2, dr = 1. + a1 * c1 + a2 * c2, di = a1 * s1 + a2 * s2;
        return (float) (10. * std::log10 (std::max (1.0e-12, (nr * nr + ni * ni) / (dr * dr + di * di))));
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
    { 1.f,   10.f,  10.f,  60.f,  60.f,   10.f, 20.f,  0.5f,  2.5f, 0.f, 0.30f, 0.30f }, // Optico: suelta la mitad rapido y el resto despacio
    { 1.f,   0.1f,  30.f,  100.f, 1200.f, 4.f,  10.f,  0.45f, 1.2f, 0.f, 0.12f, 0.10f }, // Consola VCA: soltar automatico, casi sin color
    { 0.05f, 0.4f,  0.4f,  300.f, 5000.f, 12.f, 20.f,  0.4f,  2.0f, 1.f, 0.45f, 0.30f }, // Valvulas: cuanto mas entra, mas comprime
    { 1.f,   5.f,   5.f,   80.f,  80.f,   0.f,  100.f, 0.f,   1.0f, 0.f, 0.10f, 0.10f }, // VCA de golpe: codo duro y soltar constante en dB
    { 1.f,   4.f,   4.f,   100.f, 1500.f, 8.f,  6.f,   0.2f,  1.5f, 0.f, 0.45f, 0.22f }, // Puente de diodos
    { 1.f,   0.5f,  100.f, 50.f,  2000.f, 10.f, 10.f,  0.3f,  2.0f, 0.f, 0.22f, 0.30f }, // Optico de valvulas con tiempos a mano
    { 0.3f,  0.05f, 30.f,  50.f,  2000.f, 12.f, 100.f, 0.1f,  1.0f, 0.f, 0.30f, 0.22f }, // Multicaracter: el codo depende de la relacion
    { 1.f,   0.03f, 30.f,  50.f,  2000.f, 3.f,  100.f, 0.1f,  1.0f, 0.f, 0.14f, 0.06f }, // Bus americano
};
class ModelComp
{
public:
    bool allIn = false; // FET con todos los botones apretados
    void reset() { env = slow = 0.f; side[0] = side[1] = 0.f; for (auto& d : dc) d = 0.f; }
    // Lo que oye el compresor; con el filtro, los graves lo disparan menos
    float sense (float l, float r, float ignoreHz, float fs)
    {
        if (ignoreHz <= 20.5f) return std::max (std::abs (l), std::abs (r));
        const float k = 1.f - std::exp (-6.2831853f * ignoreHz / fs);
        side[0] += k * (l - side[0]);
        side[1] += k * (r - side[1]);
        return std::max (std::abs (l - side[0]), std::abs (r - side[1]));
    }
    // over: dB por encima del umbral. Devuelve cuantos dB hay que bajar.
    float reduce (float over, float ratio, float attackMs, float releaseMs, float analog, int model, float fs)
    {
        const auto& m = kCompModels[model];
        if (attackMs != lastAttack || releaseMs != lastRelease || model != lastModel || fs != lastFs)
        {
            lastAttack = attackMs; lastRelease = releaseMs; lastModel = model; lastFs = fs;
            attackMs = modelSnap (cAttack, model, attackMs);
            releaseMs = modelSnap (cRelease, model, releaseMs);
            automatic = autoRelease (model, releaseMs);
            attack = 1.f - std::exp (-1000.f / (std::min (m.attackMax, std::max (m.attackMin, attackMs * m.attackMul)) * fs));
            release = 1.f - std::exp (-1000.f / ((automatic ? 100.f : std::min (m.releaseMax, std::max (m.releaseMin, releaseMs))) * fs));
            slowUp = 1.f - std::exp (-1.f / (0.4f * fs));
            slowDown = 1.f - std::exp (-1.f / (m.slowRelease * fs));
            dcCoef = 1.f - std::exp (-6.2831853f * 5.f / fs);
        }
        const bool pushed = allIn && model == cmFet, optical = model == cmMulti && ratio > 9.f && ratio < 11.f;
        float slope = pushed ? 0.97f : 1.f - 1.f / std::min (ratio, m.maxRatio);
        if (pushed) over += 4.f;
        if (m.vari > 0.f) slope *= 0.35f + 0.65f * std::min (1.f, std::max (0.f, over) / 12.f);
        const float knee = model == cmMulti ? (ratio < 3.5f ? 24.f : ratio < 7.f ? 10.f : ratio < 15.f ? 8.f : 1.f) : pushed ? 1.f : m.knee, half = 0.5f * knee;
        const float want = over <= -half ? 0.f : over >= half ? slope * over : slope * (over + half) * (over + half) / (2.f * knee);
        // Tras un golpe corto suelta rapido; tras comprimir un rato, suelta despacio
        slow += (want > slow ? slowUp : slowDown) * (want - slow);
        const float share = model == cmConsole ? (automatic ? 0.6f : 0.f) : automatic ? 0.6f : optical ? 0.6f : m.slowShare;
        const float goal = std::max (want, std::max (share, 0.6f * analog) * slow);
        if (model == cmPunch)
        {
            // Cuanto mas se pasa, antes llega: 15 ms con 10 dB, 5 con 20. Al soltar, siempre 120 dB por segundo.
            env = goal > env ? env + (1.f - std::exp (-std::max (4.f, goal - env) / (0.06f * fs))) * (goal - env) : std::max (goal, env - 120.f / fs);
            return env;
        }
        env += (goal > env ? attack : release) * (goal - env);
        return env;
    }
    // La calidez crece con la cantidad de compresion
    float colour (float y, int c, float analog, int model, float)
    {
        const auto& m = kCompModels[model];
        const float warmth = std::min (1.f, std::max (analog, m.colour) + (allIn && model == cmFet ? 0.4f : 0.f)) * std::min (1.f, env / 8.f + (model == cmMulti ? 0.35f : 0.f));
        if (warmth < 0.0005f) return y;
        const float added = analogCurve (y, 0.3f + 1.2f * warmth, m.bias) - y;
        dc[c] += dcCoef * (added - dc[c]);
        return y + warmth * (added - dc[c]);
    }

private:
    bool automatic = false;
    float env = 0.f, slow = 0.f, side[2] {}, dc[4] {}, attack = 1.f, release = 1.f, slowUp = 0.f, slowDown = 0.f, dcCoef = 0.f;
    float lastAttack = -1.f, lastRelease = -1.f, lastFs = 0.f;
    int lastModel = -1;
};

inline constexpr float kEqColour[] = { 0.f, 0.35f, 0.45f, 0.30f, 0.12f };

// Valores de una EQ completa. Lo que el modelo no tiene llega apagado.
struct EqState
{
    int model = 0;
    float hp = 0.f, lp = 0.f, lowF = 100.f, low = 0.f, lowAtt = 0.f, highF = 8000.f, high = 0.f, highAtt = 0.f, highAttF = 20000.f, highWidth = 0.5f;
    float midF[2] { 400.f, 2000.f }, mid[2] {}, midQ[2] { 0.7f, 0.7f };
    int hpSlope = 0, lpSlope = 0; // 0 la del modelo, 1 a 4: 6, 12, 24 y 48 dB por octava
    bool lowBell = false, highBell = false, bandpass = false;
};
// get(p) da el valor de un parametro. Sirve igual para el motor y para el dibujo.
template <typename Get>
EqState eqStateOf (int module, Get&& get)
{
    EqState s;
    const bool row = module == mEq, master = module == mMEq, reverb = module == mReverb;
    s.model = std::min (kEqModels - 1, std::max (0, (int) (get (row ? pEqModel : master ? pQModel : reverb ? pREqModel : pDEqModel) + 0.5f)));
    auto at = [&] (int p) { return modelSnap (modelLink (p).role, s.model, get (p)); };
    auto use = [&] (int p, float off) { return modelShows (modelLink (p).role, s.model) ? at (p) : off; };
    s.hp = at (row ? pEqHp : master ? pQCut : reverb ? pRHp : pDHp);
    s.lp = at (row ? pEqLp : master ? pQLp : reverb ? pRLp : pDLp);
    s.hpSlope = (int) (get (row ? pEqHpS : master ? pQHpS : reverb ? pRHpS : pDHpS) + 0.5f);
    s.lpSlope = (int) (get (row ? pEqLpS : master ? pQLpS : reverb ? pRLpS : pDLpS) + 0.5f);
    if (! row && ! master)
    {
        const int first = reverb ? pRLowG : pDLowG;
        s.low = at (first); s.lowF = at (first + 1); s.mid[1] = at (first + 2); s.midF[1] = at (first + 3); s.high = at (first + 4); s.highF = at (first + 5);
        return s;
    }
    auto both = [&] (int a, int b) { return row ? a : b; };
    s.lowF = at (both (pLowF, pQLowF)); s.low = at (both (pLow, pQLow)); s.lowAtt = use (both (pEqAttLow, pQAttLow), 0.f);
    s.lowBell = use (both (pEqLowBell, pQLowBell), 0.f) > 0.5f; s.highBell = use (both (pEqHighBell, pQHighBell), 0.f) > 0.5f;
    s.midF[0] = at (both (pEqM2F, pQM1F)); s.mid[0] = use (both (pEqM2, pQM1), 0.f); s.midQ[0] = use (both (pEqM2Q, pQM1Q), 0.7f);
    s.midF[1] = at (both (pMidF, pQM2F)); s.mid[1] = at (both (pMid, pQM2)); s.midQ[1] = use (both (pMidQ, pQM2Q), 0.7f);
    s.highF = at (both (pHighF, pQHighF)); s.high = at (both (pHigh, pQHigh)); s.highWidth = 0.01f * use (both (pEqHighQ, pQHighQ), 50.f);
    s.highAtt = use (both (pEqAttHigh, pQAttHigh), 0.f); s.highAttF = at (both (pEqAttHighF, pQAttHighF));
    s.bandpass = use (both (pEqBand, pQBand), 0.f) > 0.5f;
    return s;
}

// Los filtros de una EQ completa. Solo trabajan los que hacen algo.
class EqSet
{
public:
    void clear() { for (auto& f : filters) f.clear(); }
    void build (const EqState& s, float fs)
    {
        std::uint32_t used = 0;
        auto take = [&] (int i) -> Biquad& { used |= 1u << i; return filters[(size_t) i]; };
        const int m = s.model;
        if (s.hp > 10.5f)
        {
            if (s.hpSlope > 0) steep (s.hpSlope, [&] (int i, float q) { auto& f = take (i == 0 ? 0 : 10 + i); if (q > 0.f) f.highPass (s.hp, fs, q); else f.highPass1 (s.hp, fs); });
            else if (m == eqBritish || m == eqConsole) { take (0).highPass (s.hp, fs, 1.f); take (1).highPass1 (s.hp, fs); } // 18 dB por octava
            else take (0).highPass (s.hp, fs);
        }
        if (s.lp > 0.f && s.lp < 21900.f)
            steep (s.lpSlope > 0 ? s.lpSlope : 2, [&] (int i, float q) { auto& f = take (i == 0 ? 2 : 13 + i); if (q > 0.f) f.lowPass (s.lp, fs, q); else f.lowPass1 (s.lp, fs); });
        if (s.bandpass) { take (17).highPass (50.f, fs); take (18).lowPass (15000.f, fs); }
        // Americana: la campana se estrecha al subir o bajar mas
        auto width = [] (float db) { return 0.55f + 1.2f * std::abs (db) / 12.f; };

        const float lowUp = m == eqPassive ? std::max (0.f, s.low) : s.low, lowDown = s.lowAtt + (m == eqPassive ? std::max (0.f, -s.low) : 0.f);
        if (std::abs (lowUp) > 0.001f)
        {
            if (m == eqPassive) take (3).shelf1 (1.5f * s.lowF, lowUp, -1.f, fs);
            else if (s.lowBell) take (3).peak (s.lowF, lowUp, m == eqAmerican ? width (lowUp) : 1.1f, fs);
            else if (m == eqConsole) take (3).shelf1 (s.lowF, lowUp, -1.f, fs);
            else take (3).shelf (s.lowF, lowUp, -1.f, fs);
            if (m == eqBritish) take (4).peak (2.4f * s.lowF, -0.18f * lowUp, 0.9f, fs);
        }
        // Valvula pasiva: atenuar actua algo mas arriba que subir; juntos dan peso abajo y un hueco encima
        const float shared = 0.45f * std::min (std::max (0.f, lowUp), lowDown);
        if (lowDown > 0.001f) take (5).shelf1 (5.5f * s.lowF, shared - lowDown, -1.f, fs);
        if (shared > 0.001f) take (4).peak (4.5f * s.lowF, -0.7f * shared, 0.7f, fs);

        for (int i = 0; i < 2; ++i)
            if (std::abs (s.mid[i]) > 0.001f)
                take (6 + i).peak (s.midF[i], s.mid[i], m == eqPassive ? 0.8f : m == eqBritish ? 0.75f + 0.05f * std::abs (s.mid[i]) : m == eqAmerican ? width (s.mid[i]) : s.midQ[i], fs);

        const float highUp = m == eqPassive ? std::max (0.f, s.high) : s.high, highDown = s.highAtt + (m == eqPassive ? std::max (0.f, -s.high) : 0.f);
        if (std::abs (highUp) > 0.001f)
        {
            if (m == eqPassive) take (8).peak (s.highF, highUp, 1.8f * std::pow (0.16f, s.highWidth), fs);
            else if (s.highBell) take (8).peak (s.highF, highUp, m == eqAmerican ? width (highUp) : 1.1f, fs);
            else if (m == eqConsole) take (8).shelf1 (s.highF, highUp, 1.f, fs);
            else take (8).shelf (s.highF, highUp, 1.f, fs);
            if (m == eqBritish) take (9).peak (0.42f * s.highF, -0.18f * highUp, 0.9f, fs);
        }
        if (highDown > 0.001f) take (10).shelf1 (0.6f * s.highAttF, -highDown, 1.f, fs);
        for (int i = 0; i < kFilters; ++i) if (((active & ~used) >> i & 1u) != 0) filters[(size_t) i].clear();
        active = used;
    }
    float run (float x, int c)
    {
        for (int i = 0; i < kFilters; ++i) if ((active >> i & 1u) != 0) x = filters[(size_t) i].run (x, c);
        return x;
    }
    float magnitudeDb (float hz, float fs) const
    {
        float db = 0.f;
        for (int i = 0; i < kFilters; ++i) if ((active >> i & 1u) != 0) db += filters[(size_t) i].magnitudeDb (hz, fs);
        return db;
    }

private:
    // Butterworth: planos hasta el corte, con una seccion cada 12 dB. q = 0: seccion de 6 dB
    template <typename Section>
    static void steep (int slope, Section&& section)
    {
        if (slope == 1) section (0, 0.f);
        else if (slope == 2) section (0, 0.70710678f);
        else if (slope == 3) { section (0, 0.54119610f); section (1, 1.3065630f); }
        else { section (0, 0.50979558f); section (1, 0.60134489f); section (2, 0.89997622f); section (3, 2.5629154f); }
    }
    static constexpr int kFilters = 19;
    std::array<Biquad, kFilters> filters;
    std::uint32_t active = 0;
};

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
    void process (float* x, float fs, float thresholdDb, float ratio, float attackMs, float releaseMs, float makeupDb, float mix, float analog, int model, float ignoreHz, bool allIn)
    {
        comp.allIn = allIn;
        const float peak = comp.sense (x[0], x[1], ignoreHz, fs);
        reduction = comp.reduce (20.f * std::log10 (std::max (peak, 1.0e-6f)) - thresholdDb, modelSnap (cRatio, model, ratio), attackMs, releaseMs, analog, model, fs);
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
        for (auto& b : buffer) b.assign ((size_t) (length + kPeakDelay), 0.f);
        for (int p = 0; p < 3; ++p)
            for (int i = 0; i < 12; ++i)
            {
                const float d = 3.1415927f * ((float) i - 5.f - 0.25f * (float) (p + 1)); // entre dos muestras
                between[p][i] = std::sin (d) / d * (0.5f + 0.5f * std::cos (d / 6.5f));
            }
        gains.assign ((size_t) length, 1.f);
        smooth.assign ((size_t) length, 1.f);
        reset();
    }
    void reset()
    {
        for (auto& b : buffer) std::fill (b.begin(), b.end(), 0.f);
        std::fill (gains.begin(), gains.end(), 1.f);
        std::fill (smooth.begin(), smooth.end(), 1.f);
        for (auto& r : recent) r.fill (0.f);
        write = 0; pos = 0; sum = (double) length; held = 1.f; lowest = 1.f; age = 0; reduction = 0.f;
    }
    int latency (bool truePeak = false) const { return length - 1 + (truePeak ? kPeakDelay : 0); }
    // style: 0 limpio, 1 con pegada, 2 agresivo, 3 seguro
    void process (float* x, float gainDb, float ceilingDb, float releaseMs, int style = 0, bool truePeak = false)
    {
        static constexpr float releaseMul[] = { 1.f, 0.5f, 0.25f, 3.f }, clip[] = { 0.f, 1.6f, 1.15f, 0.f };
        const float pre = std::pow (10.f, 0.05f * gainDb), ceiling = std::pow (10.f, 0.05f * ceilingDb);
        releaseMs *= releaseMul[style];
        float in[2] = { pre * x[0], pre * x[1] };
        // Redondear las puntas deja mas volumen y golpe a cambio de algo de crujido
        if (clip[style] > 0.f)
            for (auto& v : in)
            {
                const float top = clip[style] * ceiling, knee = 0.7f * top, a = std::abs (v);
                if (a > knee) v = std::copysign (knee + (top - knee) * std::tanh ((a - knee) / (top - knee)), v);
            }
        float peak = std::max (std::abs (in[0]), std::abs (in[1]));
        if (truePeak)
        {
            peak = 0.f;
            for (size_t c = 0; c < 2; ++c)
            {
                auto& r = recent[c];
                for (size_t i = 11; i > 0; --i) r[i] = r[i - 1];
                r[0] = in[c];
                peak = std::max (peak, std::abs (r[5]));
                for (auto& phase : between) { float v = 0.f; for (size_t i = 0; i < 12; ++i) v += phase[i] * r[i]; peak = std::max (peak, std::abs (v)); }
            }
        }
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
        const int size = length + kPeakDelay;
        for (int c = 0; c < 2; ++c)
        {
            buffer[(size_t) c][(size_t) write] = in[c];
            x[c] = std::max (-ceiling, std::min (ceiling, g * buffer[(size_t) c][(size_t) ((write + size - latency (truePeak)) % size)]));
        }
        write = (write + 1) % size;
        pos = (pos + 1) % length;
    }
    float reduction = 0.f;

private:
    static constexpr int kPeakDelay = 6;
    float between[3][12] {};
    std::array<std::array<float, 12>, 2> recent {};
    int write = 0;
    std::array<std::vector<float>, 2> buffer;
    std::vector<float> gains, smooth;
    double sum = 1.0;
    float fs = 48000.f, held = 1.f, lowest = 1.f;
    int length = 192, pos = 0, age = 0;
};
