#pragma once
// Motor de la reverb. C++17 puro, sin dependencias de JUCE.
//
// Por que no suena metalica:
//  1. Difusor de 3 etapas x 16 canales: miles de ecos en vez de unos pocos repetidos.
//  2. Red de 16 retardos (FDN) mezclada con Hadamard: muchas resonancias repartidas.
//  3. Cada retardo se mueve lentamente a su propio ritmo: ninguna resonancia queda fija.
//  4. Los agudos se apagan antes que los graves, igual en todas las lineas.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

struct ReverbParams
{
    float decay = 2.5f;      // segundos (T60)
    float size = 0.55f;      // 0..1
    float preDelayMs = 15.f; // 0..200
    float warmth = 0.5f;     // 0..1, apaga agudos
    float motion = 0.5f;     // 0..1, modulacion
    float lowCutHz = 120.f;  // 20..500
    float width = 1.f;       // 0..1
    float attack = 0.4f;     // 0..1, cuanto tarda en florecer
    float motionRate = 1.f;  // velocidad de la modulacion
    float highCutHz = 12000.f;
    bool freeze = false;     // cola infinita, sin entrada nueva
    int type = 0;            // ver kReverbVoices
};

// Caracter de cada tipo. Los retardos nunca bajan de un tamaño seguro, para que no suene metalica.
enum VoiceField { vBase, vSpan, vDiffuse, vEarly, vBright, vMotion, vAttack, vSpring, kVoiceFields };
using ReverbVoice = std::array<float, kVoiceFields>;
inline constexpr int kReverbTypes = 9;
inline constexpr std::array<ReverbVoice, kReverbTypes> kReverbVoices {{
    //  base  tam.  difus. ecos  brillo mov.  suav. muelle
    { { 0.35f, 2.00f, 1.00f, 1.0f, 1.00f, 1.0f, 1.0f, 0.f } },  // Sala
    { { 0.55f, 0.70f, 0.35f, 1.4f, 1.40f, 0.8f, 0.4f, 0.f } },  // Plate: densa al instante y brillante
    { { 0.40f, 0.55f, 0.30f, 2.4f, 0.80f, 0.7f, 0.2f, 0.f } },  // Habitacion: manda el rebote cercano
    { { 0.45f, 1.00f, 0.55f, 1.7f, 0.90f, 0.6f, 0.5f, 0.f } },  // Camara
    { { 0.90f, 1.45f, 1.00f, 0.3f, 0.65f, 1.0f, 1.0f, 0.f } },  // Catedral: enorme y oscura
    { { 0.40f, 0.45f, 0.30f, 1.8f, 0.80f, 0.5f, 0.1f, 1.f } },  // Muelle
    { { 0.60f, 1.70f, 1.00f, 0.2f, 1.10f, 1.0f, 1.0f, 0.f } },  // Shimmer
    { { 0.35f, 2.00f, 1.00f, 1.0f, 1.00f, 1.0f, 1.0f, 0.f } },  // Vintage: la hace VintageReverb
    { { 1.20f, 1.20f, 2.00f, 0.0f, 0.95f, 1.5f, 1.0f, 0.f } },  // Agujero negro: tarda en nacer y no tiene paredes
}};

class ReverbEngine
{
public:
    static constexpr int N = 16;
    static constexpr int kSteps = 3;
    static constexpr int kControl = 16;

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        std::uint32_t rng = 12345;
        auto rand01 = [&rng] { rng = rng * 1664525u + 1013904223u; return (float) (rng >> 8) / 16777216.f; };

        for (int s = 0; s < kSteps; ++s)
            for (int c = 0; c < N; ++c)
            {
                // Un retardo por franja: nunca coinciden dos canales
                diffBase[s][c] = kStepMs[s] * 0.001f * fs * ((float) c + rand01()) / (float) N;
                diffSign[s][c] = rand01() < 0.5f ? -1.f : 1.f;
                diff[s][c].allocate ((int) (2.f * diffBase[s][c] * kMaxScale) + 8);
            }

        for (int c = 0; c < N; ++c)
        {
            lineBase[c] = kLineMs[c] * 0.001f * fs;
            line[c].allocate ((int) (lineBase[c] * kMaxScale + kMaxModSec * fs) + 8);
            const float rate = 0.13f + 0.6f * (float) ((c * 7) % N) / (float) N;
            baseRate[c] = 6.2831853f * rate / fs;
        }
        pre[0].allocate ((int) (0.2f * fs) + 8);
        pre[1].allocate ((int) (0.2f * fs) + 8);
        stretch = std::min (kMaxStretch, std::max (1, (int) (fs / 9600.f + 0.5f)));
        for (int c = 0; c < 2; ++c) springLine[c].allocate ((int) (0.05f * fs) + 8);
        springLpCoef = 1.f - std::exp (-6.2831853f * 4500.f / fs);
        rateNow = -1.f;
        slew = 1.f - std::exp (-1.f / (0.25f * fs));
        controlSlew = 1.f - std::exp (-(float) kControl / (0.05f * fs));
        reset();
    }

    void reset()
    {
        for (auto& st : diff) for (auto& d : st) d.clear();
        for (auto& d : line) d.clear();
        for (auto& d : pre) d.clear();
        lp.fill (0.f);
        for (auto& d : springLine) d.clear();
        for (auto& ch : springZ) for (auto& st : ch) st.fill (0.f);
        for (auto& ch : springLp) ch.fill (0.f);
        springPos = 0;
        voice = kReverbVoices[(size_t) target.type];
        hpState.fill (0.f);
        toneState.fill (0.f);
        for (int c = 0; c < N; ++c)
        {
            const float ph = 6.2831853f * (float) c / (float) N;
            oscC[c] = std::cos (ph);
            oscS[c] = std::sin (ph);
        }
        cur = target;
        frozen = target.freeze ? 1.f : 0.f;
        scale = scaleFor (target.size);
        diffScale = scale * voice[vDiffuse];
        preSamples = target.preDelayMs * 0.001f * fs;
        counter = 0;
        updateCoefficients();
    }

    void setParams (const ReverbParams& p) { target = p; }

    // Entra señal seca, sale SOLO la reverb.
    void process (float inL, float inR, float& outL, float& outR)
    {
        if (counter == 0) { smoothControls(); updateCoefficients(); }
        counter = (counter + 1) % kControl;

        scale += slew * (scaleFor (target.size) - scale);
        diffScale += slew * (scaleFor (target.size) * kReverbVoices[(size_t) target.type][vDiffuse] - diffScale);
        preSamples += slew * (target.preDelayMs * 0.001f * fs - preSamples);

        pre[0].push (inL);
        pre[1].push (inR);
        float l = (1.f - frozen) * pre[0].read (1.f + preSamples);
        float r = (1.f - frozen) * pre[1].read (1.f + preSamples);
        if (voice[vSpring] > 0.001f) runSpring (l, r);

        std::array<float, N> x;
        for (int c = 0; c < N; ++c)
            x[c] = ((c & 1) ? r : l) * 0.35355339f;

        for (int s = 0; s < kSteps; ++s)
        {
            for (int c = 0; c < N; ++c)
            {
                diff[s][c].push (x[c]);
                x[c] = diffSign[s][c] * diff[s][c].read (1.f + diffBase[s][c] * diffScale);
            }
            hadamard (x);
        }

        std::array<float, N> y, fb;
        for (int c = 0; c < N; ++c)
        {
            const float nc = oscC[c] * rotC[c] - oscS[c] * rotS[c];
            oscS[c] = oscS[c] * rotC[c] + oscC[c] * rotS[c];
            oscC[c] = nc;
            const float mod = modDepth * (1.f + oscS[c]);
            const float v = line[c].read (lineBase[c] * scale + mod);
            lp[c] = v + damp[c] * (lp[c] - v);
            y[c] = gain[c] * lp[c];
            fb[c] = y[c];
        }
        hadamard (fb);
        for (int c = 0; c < N; ++c)
            line[c].push (x[c] + fb[c]);

        const float early = 0.4f * voice[vEarly] * (1.f - cur.attack * voice[vAttack]);
        float wl = 0.f, wr = 0.f;
        for (int c = 0; c < N; c += 2)
        {
            const float sg = (c & 4) ? -1.f : 1.f;
            wl += sg * (y[c] + early * x[c]);
            wr += sg * (y[c + 1] + early * x[c + 1]);
        }
        wl = tone (wl * outGain, 0);
        wr = tone (wr * outGain, 1);

        const float mid = 0.5f * (wl + wr);
        const float side = 0.5f * (wl - wr) * cur.width;
        outL = mid + side;
        outR = mid - side;
    }

private:
    static constexpr float kMaxScale = 2.4f;
    static constexpr float kMaxModSec = 0.003f;
    static constexpr float kStepMs[kSteps] = { 23.f, 47.f, 79.f };
    static constexpr float kLineMs[N] = { 31.3f, 34.7f, 37.9f, 41.1f, 44.9f, 48.7f, 52.3f, 56.9f,
                                          60.7f, 65.3f, 69.1f, 74.3f, 79.7f, 84.1f, 90.1f, 96.7f };

public:
    struct Delay
    {
        std::vector<float> buf;
        int mask = 0, w = 0;
        void allocate (int samples)
        {
            int n = 16;
            while (n < samples + 4) n *= 2;
            buf.assign ((size_t) n, 0.f);
            mask = n - 1;
            w = 0;
        }
        void clear() { std::fill (buf.begin(), buf.end(), 0.f); w = 0; }
        void push (float v) { w = (w + 1) & mask; buf[(size_t) w] = v; }
        // Lectura cubica (Hermite). d >= 1; d = 0 seria la ultima muestra escrita.
        float read (float d) const
        {
            const int i = (int) d;
            const float f = d - (float) i;
            const float a = buf[(size_t) ((w - i + 1) & mask)];
            const float b = buf[(size_t) ((w - i) & mask)];
            const float c = buf[(size_t) ((w - i - 1) & mask)];
            const float e = buf[(size_t) ((w - i - 2) & mask)];
            const float c1 = 0.5f * (c - a);
            const float c2 = a - 2.5f * b + 2.f * c - 0.5f * e;
            const float c3 = 0.5f * (e - a) + 1.5f * (b - c);
            return ((c3 * f + c2) * f + c1) * f + b;
        }
    };

private:
    float scaleFor (float size) const { const auto& v = kReverbVoices[(size_t) target.type]; return v[vBase] + v[vSpan] * size; }

    // Muelle: los agudos viajan mas despacio que los graves, y en cada rebote se separan mas
    void runSpring (float& l, float& r)
    {
        const float in = 0.5f * (l + r);
        float* side[2] = { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            float x = in - springFb * springLine[c].read ((c == 0 ? 0.033f : 0.041f) * fs);
            for (auto& z : springLp[(size_t) c]) { z += springLpCoef * (x - z); x = z; }
            for (auto& stage : springZ[(size_t) c])
            {
                float& z = stage[(size_t) springPos];
                const float y = 0.6f * x + z;
                z = x - 0.6f * y;
                x = y;
            }
            springLine[c].push (x);
            *side[c] += voice[vSpring] * (1.6f * springTrim * x - *side[c]);
        }
        if (++springPos >= stretch) springPos = 0;
    }

    static void hadamard (std::array<float, N>& v)
    {
        for (int h = 1; h < N; h *= 2)
            for (int i = 0; i < N; i += 2 * h)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = v[j], b = v[j + h];
                    v[j] = a + b;
                    v[j + h] = a - b;
                }
        for (auto& e : v) e *= 0.25f;
    }

    void smoothControls()
    {
        auto go = [this] (float& c, float t) { c += controlSlew * (t - c); };
        go (cur.decay, target.decay);
        go (cur.warmth, target.warmth);
        go (cur.motion, target.motion);
        go (cur.lowCutHz, target.lowCutHz);
        go (cur.width, target.width);
        go (cur.attack, target.attack);
        go (cur.motionRate, target.motionRate);
        go (cur.highCutHz, target.highCutHz);
        go (frozen, target.freeze ? 1.f : 0.f);
        for (int i = 0; i < kVoiceFields; ++i) go (voice[(size_t) i], kReverbVoices[(size_t) target.type][(size_t) i]);
    }

    void updateCoefficients()
    {
        springFb = std::min (0.8f, std::pow (10.f, -0.18f / cur.decay));
        springTrim = std::sqrt (1.f - springFb * springFb);
        const float ratio = std::min (1.f, (1.f - 0.85f * cur.warmth) * voice[vBright]); // T60 a 6 kHz respecto a los graves
        const float cosRef = std::cos (6.2831853f * 6000.f / fs);
        for (int c = 0; c < N; ++c)
        {
            const float sec = lineBase[c] * scale / fs;
            gain[c] = std::pow (10.f, -3.f * sec / cur.decay);
            const float rr = std::pow (gain[c], 2.f * (1.f / ratio - 1.f));
            const float q = 1.f - rr, p = 1.f - rr * cosRef;
            damp[c] = q < 1.0e-5f ? 0.f : (p - std::sqrt (std::max (0.f, p * p - q * q))) / q;
        }
        const float g = gain[N / 2];
        for (int c = 0; c < N; ++c)
        {
            gain[c] += frozen * (0.99995f - gain[c]);
            damp[c] *= 1.f - frozen;
        }
        if (std::abs (cur.motionRate - rateNow) > 0.001f)
        {
            rateNow = cur.motionRate;
            for (int c = 0; c < N; ++c)
            {
                rotC[c] = std::cos (baseRate[c] * rateNow);
                rotS[c] = std::sin (baseRate[c] * rateNow);
            }
        }
        modDepth = cur.motion * voice[vMotion] * 0.5f * kMaxModSec * fs;
        outGain = 0.8f * std::pow (1.f - g * g, 0.35f);
        hpCoef = 1.f - std::exp (-6.2831853f * cur.lowCutHz / fs);
        toneCoef = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, cur.highCutHz) / fs);
    }

    float tone (float v, int ch)
    {
        hpState[ch] += hpCoef * (v - hpState[ch]);
        toneState[ch] += toneCoef * (v - hpState[ch] - toneState[ch]);
        return toneState[ch];
    }

    float fs = 48000.f;
    ReverbParams target, cur;
    std::array<std::array<Delay, N>, kSteps> diff;
    std::array<Delay, N> line;
    std::array<Delay, 2> pre;
    float diffBase[kSteps][N] {}, diffSign[kSteps][N] {}, lineBase[N] {};
    std::array<float, N> lp {}, gain {}, damp {}, oscC {}, oscS {}, rotC {}, rotS {}, baseRate {};
    std::array<float, 2> hpState {}, toneState {};
    static constexpr int kSpringStages = 60, kMaxStretch = 24;
    ReverbVoice voice = kReverbVoices[0];
    std::array<Delay, 2> springLine;
    std::array<std::array<std::array<float, kMaxStretch>, kSpringStages>, 2> springZ {};
    std::array<std::array<float, 2>, 2> springLp {};
    int stretch = 5, springPos = 0;
    float springFb = 0.f, springTrim = 1.f, springLpCoef = 1.f, diffScale = 1.f;
    float rateNow = -1.f, frozen = 0.f, scale = 1.f, preSamples = 0.f, slew = 0.f, controlSlew = 0.f;
    float modDepth = 0.f, outGain = 1.f, hpCoef = 0.f, toneCoef = 1.f;
    int counter = 0;
};
