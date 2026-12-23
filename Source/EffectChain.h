#pragma once
// Todo lo que rodea a la reverb. C++17 puro, sin JUCE.
//   entrada -> [delay] -> [saturacion] -> [chorus] -> [lo-fi] -> reverb (+ shimmer) -> puerta 80s -> EQ -> compresion
//           -> [saturacion] -> [chorus] -> [lo-fi] -> mezcla -> [delay]
// Los efectos entre corchetes van antes o despues de la reverb, a eleccion.
// Salvo las repeticiones del delay, nada toca el sonido seco.
#include "ReverbEngine.h"

// Dos lecturas por canal; en el derecho el vaiven va invertido, y eso abre el estereo
class Chorus
{
public:
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        for (auto& d : lines) d.allocate ((int) (0.02f * fs) + 8);
        phase = 0.f;
    }
    void reset() { for (auto& d : lines) d.clear(); phase = 0.f; }
    void process (float* x, float hz, float depth, float amount)
    {
        phase += 6.2831853f * hz / fs;
        if (phase > 6.2831853f) phase -= 6.2831853f;
        const float s = std::sin (phase), k = std::cos (phase);
        for (int c = 0; c < 2; ++c)
        {
            const float sign = c == 0 ? 1.f : -1.f;
            lines[c].push (x[c]);
            const float a = lines[c].read ((0.007f + 0.004f * depth * sign * s) * fs);
            const float b = lines[c].read ((0.0113f + 0.004f * depth * sign * k) * fs);
            x[c] += amount * (0.6f * (a + b) - 0.4f * x[c]);
        }
    }

private:
    std::array<ReverbEngine::Delay, 2> lines;
    float fs = 48000.f, phase = 0.f;
};

// Cinta gastada y muestreador antiguo: vaiven de afinacion, menos brillo y pocos bits
class LoFi
{
public:
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        for (auto& d : lines) d.allocate ((int) (0.02f * fs) + 8);
        reset();
    }
    void reset()
    {
        for (auto& d : lines) d.clear();
        lp[0] = lp[1] = wow = flutter = 0.f;
    }
    void process (float* x, float bits, float wobble, float amount)
    {
        wow += 6.2831853f * 0.7f / fs;
        flutter += 6.2831853f * 6.3f / fs;
        if (wow > 6.2831853f) wow -= 6.2831853f;
        if (flutter > 6.2831853f) flutter -= 6.2831853f;
        const float delay = (0.006f + wobble * (0.004f * std::sin (wow) + 0.0002f * std::sin (flutter))) * fs;
        const float levels = std::pow (2.f, bits - 1.f), coef = 1.f - std::exp (-6.2831853f * 6000.f / fs);
        for (int c = 0; c < 2; ++c)
        {
            lines[c].push (x[c]);
            const float v = lines[c].read (delay);
            // Cuantiza la raiz: asi las colas flojas no desaparecen de golpe
            const float q = std::floor (std::sqrt (std::abs (v)) * levels + 0.5f) / levels;
            lp[c] += coef * ((v < 0.f ? -q * q : q * q) - lp[c]);
            x[c] += amount * (lp[c] - x[c]);
        }
    }

private:
    std::array<ReverbEngine::Delay, 2> lines;
    float fs = 48000.f, lp[2] {}, wow = 0.f, flutter = 0.f;
};

// Cambia el tono con dos granos que se funden entre si
class PitchShifter
{
public:
    void prepare (float sampleRate) { window = 0.09f * sampleRate; line.allocate ((int) window + 8); phase = 0.f; }
    void reset() { line.clear(); phase = 0.f; }
    float process (float x, float ratio)
    {
        line.push (x);
        phase += (1.f - ratio) / window;
        phase -= std::floor (phase);
        const float other = phase < 0.5f ? phase + 0.5f : phase - 0.5f;
        const float w = std::sin (3.1415927f * phase);
        return w * w * line.read (1.f + phase * window) + (1.f - w * w) * line.read (1.f + other * window);
    }

private:
    ReverbEngine::Delay line;
    float window = 4320.f, phase = 0.f;
};

struct ChainParams
{
    ReverbParams reverb;
    float mix = 0.3f;
    bool eighties = false;
    float gateMs = 250.f, gateThreshDb = -30.f;
    float delayMs = 375.f, delayFeedback = 0.35f, delayLevel = 0.f, delayTone = 0.5f;
    bool delayAfter = false, satAfter = true;
    float lowDb = 0.f, midDb = 0.f, highDb = 0.f;
    float comp = 0.f, duck = 0.f;                      // 0..1
    float satDrive = 0.3f, satTone = 0.6f, satMix = 0.f; // 0..1
    float shimmer = 0.f, shimmerTone = 0.5f, shimmerRatio = 2.f;
    float chorusHz = 0.6f, chorusDepth = 0.5f, chorusMix = 0.f;
    float lofiBits = 8.f, lofiWobble = 0.4f, lofiMix = 0.f;
    bool chorusAfter = true, lofiAfter = true;
};

class EffectChain
{
public:
    static constexpr float kMaxDelaySec = 2.f;

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        for (auto& d : echo) d.allocate ((int) (kMaxDelaySec * fs) + 8);
        engine.setParams (reverbParams());
        engine.prepare (sampleRate);
        for (auto& c : chorus) c.prepare (fs);
        for (auto& l : lofi) l.prepare (fs);
        for (auto& s : shifter) s.prepare (fs);
        clearState();
    }

    void reset()
    {
        for (auto& d : echo) d.clear();
        engine.setParams (reverbParams());
        engine.reset();
        for (auto& c : chorus) c.reset();
        for (auto& l : lofi) l.reset();
        for (auto& s : shifter) s.reset();
        clearState();
    }

    void setParams (const ChainParams& p) { target = p; engine.setParams (reverbParams()); }

    void process (float& left, float& right)
    {
        if (counter == 0) control();
        counter = (counter + 1) % 16;
        const float inL = left, inR = right;
        const float dryPeak = std::max (std::abs (inL), std::abs (inR));

        // El cambio de orden es un fundido, para que no haga clic
        delayPos += mixSlew * ((target.delayAfter ? 1.f : 0.f) - delayPos);
        chorusPos += mixSlew * ((target.chorusAfter ? 1.f : 0.f) - chorusPos);
        lofiPos += mixSlew * ((target.lofiAfter ? 1.f : 0.f) - lofiPos);
        satPos += mixSlew * ((target.satAfter ? 1.f : 0.f) - satPos);

        delaySamples += delaySlew * (clampDelay (target.delayMs) - delaySamples);
        float e[2] = { echo[0].read (delaySamples), echo[1].read (delaySamples) };
        for (int c = 0; c < 2; ++c)
        {
            echoHp[c] += echoHpCoef * (e[c] - echoHp[c]);
            echoLp[c] += echoLpCoef * (e[c] - echoHp[c] - echoLp[c]);
            e[c] = cur.delayLevel * echoLp[c];
        }

        float wet[2];
        const float preSat = cur.satMix * (1.f - satPos), postSat = cur.satMix * satPos;
        float feed[2] = { saturate (inL + (1.f - delayPos) * e[0], preSat, 0),
                          saturate (inR + (1.f - delayPos) * e[1], preSat, 1) };
        chorus[0].process (feed, cur.chorusHz, cur.chorusDepth, cur.chorusMix * (1.f - chorusPos));
        lofi[0].process (feed, cur.lofiBits, cur.lofiWobble, cur.lofiMix * (1.f - lofiPos));
        engine.process (feed[0] + shimmerOut[0], feed[1] + shimmerOut[1], wet[0], wet[1]);

        // Shimmer: la cola vuelve a entrar transpuesta. tanh impide que se dispare.
        for (int c = 0; c < 2; ++c)
        {
            shimmerLp[c] += shimmerCoef * (shifter[c].process (wet[c], target.shimmerRatio) - shimmerLp[c]);
            shimmerOut[c] = 0.5f * std::tanh (2.f * 0.8f * cur.shimmer * shimmerLp[c]);
        }

        // Puerta 80s: la abre el golpe y se cierra de repente
        gateEnv = std::max (dryPeak, gateEnv * gateRelease);
        if (gateEnv > gateThresh)
            hold = (int) ((target.gateMs + target.reverb.preDelayMs) * 0.001f * fs);
        else if (hold > 0)
            --hold;
        const float gateTarget = (! target.eighties || hold > 0 || target.reverb.freeze) ? 1.f : 0.f;
        gate += (gateTarget > gate ? gateOpen : gateClose) * (gateTarget - gate);

        for (int c = 0; c < 2; ++c)
        {
            wet[c] *= gate;
            for (int b = 0; b < 3; ++b)
                wet[c] = eq[b].run (wet[c], c);
        }

        // Compresion de la reverb, mas la bajada cuando suena la voz
        const float wetPeak = std::max (std::abs (wet[0]), std::abs (wet[1]));
        wetEnv += (wetPeak > wetEnv ? compAttack : compRelease) * (wetPeak - wetEnv);
        dryEnv += (dryPeak > dryEnv ? duckAttack : duckRelease) * (dryPeak - dryEnv);
        float gainDb = 16.f * cur.comp;
        if (cur.comp > 0.0005f)
        {
            const float over = toDb (wetEnv) - (-12.f - 24.f * cur.comp);
            if (over > 0.f) gainDb -= over * (1.f - 1.f / (1.f + 3.f * cur.comp));
        }
        if (cur.duck > 0.0005f)
            gainDb -= 18.f * cur.duck * std::min (1.f, std::max (0.f, (toDb (dryEnv) + 40.f) / 20.f));
        const float g = std::pow (10.f, gainDb * 0.05f);

        for (int c = 0; c < 2; ++c)
        {
            wet[c] = saturate (wet[c] * g, postSat, 2 + c);
        }
        chorus[1].process (wet, cur.chorusHz, cur.chorusDepth, cur.chorusMix * chorusPos);
        lofi[1].process (wet, cur.lofiBits, cur.lofiWobble, cur.lofiMix * lofiPos);

        mixNow += mixSlew * (target.mix - mixNow);
        const float angle = mixNow * 1.5707963f;
        const float dryGain = std::cos (angle), wetGain = std::sin (angle);
        const float in[2] = { inL, inR };
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            out[c] = dryGain * in[c] + wetGain * wet[c];
            // Antes: repite la entrada. Despues: repite el sonido ya con reverb.
            echo[c].push (in[c] + delayPos * (out[c] - in[c]) + cur.delayFeedback * echoLp[c]);
        }
        left = out[0] + e[0];
        right = out[1] + e[1];
    }

private:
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
            const float A = std::pow (10.f, db / 40.f), w = 6.2831853f * hz / fs;
            const float c = -dir * std::cos (w), al = std::sin (w) * 0.70710678f, k = 2.f * std::sqrt (A) * al;
            set (A * ((A + 1.f) - (A - 1.f) * c + k), -dir * 2.f * A * ((A - 1.f) - (A + 1.f) * c), A * ((A + 1.f) - (A - 1.f) * c - k),
                 (A + 1.f) + (A - 1.f) * c + k, dir * 2.f * ((A - 1.f) + (A + 1.f) * c), (A + 1.f) + (A - 1.f) * c - k);
        }
        void peak (float hz, float db, float q, float fs)
        {
            const float A = std::pow (10.f, db / 40.f), w = 6.2831853f * hz / fs, al = std::sin (w) / (2.f * q), c = std::cos (w);
            set (1.f + al * A, -2.f * c, 1.f - al * A, 1.f + al / A, -2.f * c, 1.f - al / A);
        }
    };

    float saturate (float x, float amount, int slot)
    {
        satLp[slot] += satLpCoef * (std::tanh (satGain * x) * satTrim - satLp[slot]);
        return x + amount * (satLp[slot] - x);
    }

    static float toDb (float v) { return 20.f * std::log10 (std::max (v, 1.0e-6f)); }
    float lowpass (float hz) const { return 1.f - std::exp (-6.2831853f * std::min (hz, 0.45f * fs) / fs); }
    float onePole (float sec) const { return 1.f - std::exp (-1.f / (sec * fs)); }
    float clampDelay (float ms) const { return std::min (std::max (ms, 5.f) * 0.001f, kMaxDelaySec) * fs; }

    ReverbParams reverbParams() const
    {
        auto r = target.reverb;
        if (target.eighties) { r.decay = 4.f; r.size *= 0.5f; } // cola plana y ataque denso; la corta la puerta
        return r;
    }

    void clearState()
    {
        cur = target;
        mixNow = target.mix;
        delaySamples = clampDelay (target.delayMs);
        delaySlew = onePole (0.12f);
        mixSlew = onePole (0.02f);
        gateRelease = std::exp (-1.f / (0.01f * fs));
        gateOpen = onePole (0.001f);
        gateClose = onePole (0.012f);
        compAttack = onePole (0.01f);
        compRelease = onePole (0.15f);
        duckAttack = onePole (0.005f);
        duckRelease = onePole (0.12f);
        echoHpCoef = 1.f - std::exp (-6.2831853f * 150.f / fs);
        for (auto& b : eq) b.clear();
        for (int c = 0; c < 2; ++c) echoHp[c] = echoLp[c] = 0.f;
        for (auto& v : satLp) v = 0.f;
        delayPos = target.delayAfter ? 1.f : 0.f;
        satPos = target.satAfter ? 1.f : 0.f;
        chorusPos = target.chorusAfter ? 1.f : 0.f;
        lofiPos = target.lofiAfter ? 1.f : 0.f;
        for (int c = 0; c < 2; ++c) shimmerLp[c] = shimmerOut[c] = 0.f;
        gateEnv = wetEnv = dryEnv = 0.f;
        gate = target.eighties ? 0.f : 1.f;
        hold = counter = 0;
    }

    void control()
    {
        auto go = [] (float& c, float t) { c += 0.02f * (t - c); };
        go (cur.delayFeedback, target.delayFeedback);
        go (cur.delayLevel, target.delayLevel);
        go (cur.lowDb, target.lowDb);
        go (cur.midDb, target.midDb);
        go (cur.highDb, target.highDb);
        go (cur.comp, target.comp);
        go (cur.duck, target.duck);
        go (cur.delayTone, target.delayTone);
        go (cur.satDrive, target.satDrive);
        go (cur.satTone, target.satTone);
        go (cur.satMix, target.satMix);
        go (cur.shimmer, target.shimmer);
        go (cur.shimmerTone, target.shimmerTone);
        go (cur.chorusHz, target.chorusHz);
        go (cur.chorusDepth, target.chorusDepth);
        go (cur.chorusMix, target.chorusMix);
        go (cur.lofiBits, target.lofiBits);
        go (cur.lofiWobble, target.lofiWobble);
        go (cur.lofiMix, target.lofiMix);
        shimmerCoef = lowpass (1500.f * std::pow (8.f, cur.shimmerTone));
        eq[0].shelf (200.f, cur.lowDb, -1.f, fs);
        eq[1].peak (1000.f, cur.midDb, 0.7f, fs);
        eq[2].shelf (5000.f, cur.highDb, 1.f, fs);
        gateThresh = std::pow (10.f, target.gateThreshDb * 0.05f);
        satGain = 1.f + 11.f * cur.satDrive;
        satTrim = std::pow (satGain, -0.8f);
        satLpCoef = lowpass (1000.f * std::pow (18.f, cur.satTone));
        echoLpCoef = lowpass (1000.f * std::pow (12.f, cur.delayTone));
    }

    float fs = 48000.f;
    ChainParams target, cur;
    ReverbEngine engine;
    std::array<ReverbEngine::Delay, 2> echo;
    std::array<Biquad, 3> eq;
    std::array<Chorus, 2> chorus; // [0] antes de la reverb, [1] despues
    std::array<LoFi, 2> lofi;
    std::array<PitchShifter, 2> shifter;
    float shimmerLp[2] {}, shimmerOut[2] {}, shimmerCoef = 0.f, chorusPos = 1.f, lofiPos = 1.f;
    float echoHp[2] {}, echoLp[2] {};
    float mixNow = 0.3f, mixSlew = 0.f, delaySamples = 0.f, delaySlew = 0.f, echoHpCoef = 0.f, echoLpCoef = 0.f;
    float gateEnv = 0.f, gate = 1.f, gateRelease = 0.f, gateOpen = 0.f, gateClose = 0.f, gateThresh = 0.f;
    float wetEnv = 0.f, dryEnv = 0.f, compAttack = 0.f, compRelease = 0.f, duckAttack = 0.f, duckRelease = 0.f;
    float satLp[4] {}, satGain = 1.f, satTrim = 1.f, satLpCoef = 1.f, delayPos = 0.f, satPos = 1.f;
    int hold = 0, counter = 0;
};
