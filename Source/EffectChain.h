#pragma once
// Cadena de efectos en cualquier orden, seguida del master. C++17 puro, sin JUCE.
#include "Params.h"
#include "Color.h"
#include "LoFi.h"
#include "Tuner.h"

using DelayLine = ReverbEngine::Delay;

// Cambia el tono con dos granos que se funden a potencia constante
class PitchShifter
{
public:
    void prepare (float sampleRate) { fs = sampleRate; line.allocate ((int) (0.3f * fs) + 8); phase = 0.f; }
    void reset() { line.clear(); phase = 0.f; }
    float process (float x, float ratio, bool reverse)
    {
        const float window = (reverse ? 0.3f : 0.12f) * fs;
        line.push (x);
        phase += (reverse ? 1.f + ratio : 1.f - ratio) / window;
        phase -= std::floor (phase);
        const float other = phase < 0.5f ? phase + 0.5f : phase - 0.5f;
        return std::sin (3.1415927f * phase) * line.read (1.f + phase * window)
             + std::sin (3.1415927f * other) * line.read (1.f + other * window);
    }

private:
    DelayLine line;
    float fs = 48000.f, phase = 0.f;
};

class EffectChain
{
public:
    static constexpr float kMaxDelaySec = 2.f;
    using Values = std::array<float, kNumParams>;

    static Values defaults()
    {
        Values v {};
        for (int p = 0; p < kNumParams; ++p) v[(size_t) p] = kParams[p].def;
        return v;
    }

    EffectChain()
    {
        target = cur = defaults();
        packOrder (kDefaultOrder, order);
        nextOrder = order;
        sequence = decodeOrder (order);
    }

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        for (auto& d : echo) d.allocate ((int) (kMaxDelaySec * fs) + 8);
        for (auto& d : chorusLine) d.allocate ((int) (0.02f * fs) + 8);
        for (auto& t : tuner) t.prepare (fs);
        distortion.prepare (fs);
        noise.prepare (fs);
        wobble.prepare (fs);
        digital.prepare (fs);
        magnetic.prepare (fs);
        brake.prepare (fs);
        beatStep = 2.0 / (double) fs;
        tamer.prepare (fs);
        limiter.prepare (fs);
        for (auto& s : shifter) s.prepare (fs);
        engine.setParams (reverbParams());
        engine.prepare (sampleRate);
        reset();
    }

    void reset()
    {
        cur = target;
        order = nextOrder;
        sequence = decodeOrder (order);
        orderFade = 1.f;
        dryEnv = gateEnv = 0.f;
        duckEnv[0] = duckEnv[1] = external = 0.f;
        for (auto& d : ducked) d = 0.f;
        counter = 0;
        pingNow = target[pPing];
        for (int m = 0; m < kAllModules; ++m)
        {
            amount[m] = isOn (m) ? 1.f : 0.f;
            running[m] = false;
        }
        fastSlew = onePole (0.015f);
        delaySlew = onePole (0.12f);
        gateRelease = std::exp (-1.f / (0.01f * fs));
        dcCoef = lowpass (8.f);
        control();
    }

    void setParams (const Values& v) { target = v; engine.setParams (reverbParams()); }
    // Posicion en pulsos, para lo que va al tempo. Sin posicion (transporte parado) sigue sola.
    void setTransport (double bpm, bool hasPosition, double position)
    {
        beatStep = bpm / 60.0 / (double) fs;
        if (hasPosition) beat = position;
    }
    // Pista externa que dispara el compresor; se llama antes de cada muestra
    void setSidechain (float l, float r) { external = std::max (std::abs (l), std::abs (r)); }
    // Cuantos dB baja ahora un efecto, para su medidor
    float duckDb (int m) const { return isOn (m) ? std::max (0.f, ducked[m]) : 0.f; }
    void setOrder (Order packed) { nextOrder = packed; }

    void process (float& left, float& right)
    {
        if (counter == 0) control();
        counter = (counter + 1) % 16;
        const float dry[2] = { left, right };
        dryPeak = std::max (std::abs (left), std::abs (right));
        dryEnv += (dryPeak > dryEnv ? duckAttack : duckRelease) * (dryPeak - dryEnv);
        for (int i = 0; i < 2; ++i) duckEnv[i] += (dryPeak > duckEnv[i] ? duckAttack : duckHold) * (dryPeak - duckEnv[i]);
        gateEnv = std::max (dryPeak, gateEnv * gateRelease);

        // Al cambiar el orden, lo procesado baja, se reordena y vuelve: asi no hace clic
        orderFade += fastSlew * ((order == nextOrder ? 1.f : 0.f) - orderFade);
        if (order != nextOrder && orderFade < 0.002f) { order = nextOrder; sequence = decodeOrder (order); }
        beat += beatStep;

        // La cola de la reverb viaja aparte (tail) para que la puerta pueda cortar solo esa parte.
        // Un efecto que necesita el sonido junto (distorsion, chorus...) las une.
        float w[2] = { left, right };
        tail[0] = tail[1] = 0.f;
        hasTail = false;
        for (int slot = 0; slot < kNumModules; ++slot)
        {
            const int m = sequence[(size_t) slot];
            const bool on = isOn (m);
            amount[m] += fastSlew * ((on ? 1.f : 0.f) - amount[m]);
            if (! on && amount[m] < 0.0005f) { amount[m] = 0.f; running[m] = false; continue; }
            if (! running[m]) { resetModule (m); running[m] = true; }
            const bool separate = m == mEq || m == mComp || m == mGate || m == mDelay || m == mNoise || m == mTrem || m == mPump;
            if (! separate)
            {
                for (int c = 0; c < 2; ++c) { w[c] += tail[c]; tail[c] = 0.f; }
                hasTail = false;
            }
            const float before[2] = { w[0], w[1] }, tailBefore[2] = { tail[0], tail[1] };
            runModule (m, w);
            for (int c = 0; c < 2; ++c)
            {
                w[c] = before[c] + amount[m] * (w[c] - before[c]);
                tail[c] = tailBefore[c] + amount[m] * (tail[c] - tailBefore[c]);
            }
        }

        const float mix = 0.01f * cur[pMix] * orderFade;
        float out[2];
        for (int c = 0; c < 2; ++c) out[c] = dry[c] + mix * (w[c] + tail[c] - dry[c]);
        runMaster (out);
        left = outGain * out[0];
        right = outGain * out[1];
    }

    // Retraso que añade la pestaña Master, para que el programa lo compense
    int latency() const { return (isOn (mMRes) ? ResonanceTamer::kLatency : 0) + (isOn (mMLim) ? limiter.latency() : 0); }

    float cutAt (float hz) const { return tamer.reductionAt (std::min (ResonanceTamer::N / 2, (int) (hz * (float) ResonanceTamer::N / fs + 0.5f))); }
    float compReduction() const { return isOn (mMComp) ? masterComp.reduction : 0.f; }
    float limiterReduction() const { return isOn (mMLim) ? limiter.reduction : 0.f; }

private:
    void runModule (int m, float* x)
    {
        switch (m)
        {
            case mReverb: runReverb (x); break;
            case mDelay:  runDelay (x); break;
            case mChorus: runChorus (x); break;
            case mSat:    runSat (x); break;
            case mAuto:   tuner[0].process (x, { (int) target[pAKey], (int) target[pAScale], 0.01f * cur[pAAmt], cur[pASpeed], 0.f, target[pATrans] }); break;
            case mTune:   tuner[1].process (x, { (int) target[pTKey], (int) target[pTScale], 0.01f * cur[pTAmt], cur[pTSpeed], cur[pTTol], 0.f }); break;
            case mDist:   distortion.process (x, (int) target[pXType], 0.01f * cur[pXDrive], 0.01f * cur[pXTone], cur[pXLow], cur[pXOut], 0.01f * cur[pXMix]); break;
            case mNoise:  noise.process (x, (int) target[pNType], 0.01f * cur[pNLevel], 0.01f * cur[pNTone], 0.01f * cur[pNFollow], dryEnv); break;
            case mWobble: wobble.process (x, cur[pWRate], 0.01f * cur[pWDepth], 0.01f * cur[pWFlut], 0.01f * cur[pWWidth]); break;
            case mDigital: digital.process (x, cur[pBBits], cur[pBRate], 0.01f * cur[pBSmooth], 0.01f * cur[pBMix]); break;
            case mMagnet: magnetic.process (x, 0.01f * cur[pMWear], 0.01f * cur[pMDrop], cur[pMRateD]); break;
            case mTrem:
            {
                static constexpr float beats[] = { 0.f, 4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f };
                const int sync = (int) target[pVSync];
                float g[2];
                tremolo.gains (g, fs, cur[pVRate], sync > 0 ? beatPhase (beats[sync]) : -1.f, 0.01f * cur[pVDepth], (int) target[pVShape], 0.01f * cur[pVPan]);
                for (int c = 0; c < 2; ++c) { x[c] *= g[c]; tail[c] *= g[c]; }
                break;
            }
            case mPump:
            {
                static constexpr float beats[] = { 4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f };
                const float g = pump.gain (fs, beatPhase (beats[(int) target[pPDiv]]), 0.01f * cur[pPDepth], (int) target[pPShape], 0.01f * cur[pPCurve]);
                ducked[mPump] = -toDb (g);
                for (int c = 0; c < 2; ++c) { x[c] *= g; tail[c] *= g; }
                break;
            }
            case mFilter: filter.process (x, fs, (int) target[pFType], cur[pFCut], 0.01f * cur[pFRes], 0.01f * cur[pFLfo], cur[pFLRate]); break;
            case mSpeaker: speaker.process (x, fs, (int) target[pOType], 0.01f * cur[pODrive], 0.01f * cur[pOMono], 0.01f * cur[pOMix]); break;
            case mPhaser: phaser.process (x, fs, cur[pHRate], 0.01f * cur[pHDepth], 0.01f * cur[pHFb], 0.01f * cur[pHMix]); break;
            case mBrake:  brake.process (x, target[pZGo] > 0.5f, cur[pZStop], cur[pZStart]); break;
            case mEq:     runEq (x); break;
            case mComp:   runComp (x); break;
            case mGate:   runGate (x); break;
            default: break;
        }
    }

    void resetModule (int m)
    {
        switch (m)
        {
            case mReverb:
                engine.reset();
                for (auto& s : shifter) s.reset();
                for (int c = 0; c < 2; ++c) shLp[c] = shOut[c] = 0.f;
                resetWet (0);
                break;
            case mDelay:
                for (auto& d : echo) d.clear();
                delaySamples = clampDelay (target[pDTime]);
                for (int c = 0; c < 2; ++c) echoHp[c] = echoLp[c] = 0.f;
                resetWet (1);
                break;
            case mChorus: for (auto& d : chorusLine) d.clear(); chorusPhase = 0.f; break;
            case mSat:    for (int c = 0; c < 2; ++c) satLp[c] = satDc[c] = 0.f; break;
            case mAuto:   tuner[0].reset(); break;
            case mTune:   tuner[1].reset(); break;
            case mDist:   distortion.reset(); break;
            case mNoise:  noise.reset(); break;
            case mWobble: wobble.reset(); break;
            case mDigital: digital.reset(); break;
            case mMagnet: magnetic.reset(); break;
            case mTrem:   tremolo.reset(); break;
            case mFilter: filter.reset(); break;
            case mSpeaker: speaker.reset(); break;
            case mPump:   pump.reset(); break;
            case mPhaser: phaser.reset(); break;
            case mBrake:  brake.reset(); break;
            case mMRes:   tamer.reset(); break;
            case mMEq:    for (auto& b : masterEq) b.clear(); transformer.reset(); break;
            case mMComp:  masterComp.reset(); break;
            case mMLim:   limiter.reset(); break;
            case mEq:     for (auto& bus : eq) for (auto& b : bus) b.clear(); break;
            case mComp:   wetEnv = 0.f; break;
            case mGate:   gate = 0.f; hold = 0; break;
            default: break;
        }
    }

    void runReverb (float* x)
    {
        float wet[2];
        engine.process (x[0] + shOut[0], x[1] + shOut[1], wet[0], wet[1]);
        // Shimmer: la cola vuelve a entrar transpuesta y sube en cada vuelta. tanh impide que se dispare.
        const int mode = (int) (target[pShMode] + 0.5f);
        // El tipo Shimmer ya trae brillo de octavas; la perilla lo aumenta
        const float shimmer = isType (6) ? 35.f + 0.65f * cur[pShimmer] : cur[pShimmer];
        if (shimmer > 0.01f)
        {
            for (int c = 0; c < 2; ++c)
            {
                float s = shifter[(size_t) c].process (wet[c], shiftUp, mode == 2);
                if (mode == 1)
                    s = 0.70710678f * (s + shifter[(size_t) (2 + c)].process (wet[c], shiftDown, false));
                shLp[c] += shCoef * (s - shLp[c]);
            }
            const float g = 2.f * shGain * shimmer * 0.01f;
            for (int c = 0; c < 2; ++c)
                shOut[c] = 0.5f * std::tanh (g * shLp[c]);
        }
        else
            shOut[0] = shOut[1] = 0.f;
        shapeWet (0, wet, cur[pRComp]);
        const float angle = cur[pRMix] * 0.015707963f, direct = std::cos (angle), level = std::sin (angle) * duckGain (mReverb, 0, cur[pRDuck]);
        for (int c = 0; c < 2; ++c) { x[c] *= direct; tail[c] = level * wet[c]; }
        hasTail = true;
    }

    void runDelay (float* x)
    {
        delaySamples += delaySlew * (clampDelay (target[pDTime]) - delaySamples);
        pingNow += fastSlew * (target[pPing] - pingNow);
        for (int c = 0; c < 2; ++c)
        {
            const float e = echo[(size_t) c].read (delaySamples);
            echoHp[c] += echoHpCoef * (e - echoHp[c]);
            echoLp[c] += echoLpCoef * (e - echoHp[c] - echoLp[c]);
        }
        const float fb = cur[pDFb] * 0.01f, level = cur[pDLevel] * 0.01f * duckGain (mDelay, 1, cur[pDDuck]);
        const float in[2] = { x[0] + tail[0], x[1] + tail[1] };
        echo[0].push (in[0] + pingNow * 0.5f * (in[1] - in[0]) + fb * (echoLp[0] + pingNow * (echoLp[1] - echoLp[0])));
        echo[1].push ((1.f - pingNow) * in[1] + fb * (echoLp[1] + pingNow * (echoLp[0] - echoLp[1])));
        float wet[2] = { echoLp[0], echoLp[1] };
        shapeWet (1, wet, cur[pDComp]);
        for (int c = 0; c < 2; ++c) x[c] += level * wet[c];
    }

    // Dos lecturas por canal; en el derecho el vaiven va invertido, y eso abre el estereo
    void runChorus (float* x)
    {
        chorusPhase += 6.2831853f * cur[pCRate] / fs;
        if (chorusPhase > 6.2831853f) chorusPhase -= 6.2831853f;
        const float s = std::sin (chorusPhase), k = std::cos (chorusPhase);
        const float depth = 0.00004f * cur[pCDepth], a = 0.01f * cur[pCMix];
        const float sign[2] = { 1.f, 1.f - 0.02f * cur[pCWidth] };
        for (int c = 0; c < 2; ++c)
        {
            auto& line = chorusLine[(size_t) c];
            line.push (x[c]);
            x[c] += a * (0.6f * (line.read ((0.007f + depth * sign[c] * s) * fs) + line.read ((0.0113f + depth * sign[c] * k) * fs)) - 0.4f * x[c]);
        }
    }

    void runSat (float* x)
    {
        const int type = (int) (target[pSType] + 0.5f);
        const float a = 0.01f * cur[pSMix];
        for (int c = 0; c < 2; ++c)
        {
            const float d = satGain * x[c];
            float y = type == 0 ? std::tanh (d)
                    : type == 1 ? 1.1f * (std::tanh (d + 0.3f) - 0.29131261f)
                                : std::min (1.f, std::max (-1.f, d));
            satDc[c] += dcCoef * (y - satDc[c]);
            satLp[c] += satLpCoef * ((y - satDc[c]) * satTrim - satLp[c]);
            x[c] += a * (satLp[c] - x[c]);
        }
    }

    // EQ y compresor propios de la reverb (0) y del delay (1): solo tocan su efecto
    void resetWet (int i) { for (auto& b : wetEq[i]) b.clear(); wetCompEnv[i] = 0.f; }
    void shapeWet (int i, float* wet, float percent)
    {
        for (int c = 0; c < 2; ++c) for (auto& b : wetEq[i]) wet[c] = b.run (wet[c], c);
        const float level = std::max (std::abs (wet[0]), std::abs (wet[1])), comp = 0.01f * percent;
        wetCompEnv[i] += (level > wetCompEnv[i] ? wetCompAttack : wetCompRelease) * (level - wetCompEnv[i]);
        if (comp < 0.0005f) return;
        const float g = std::pow (10.f, 0.05f * (16.f * comp - squash (wetCompEnv[i], comp, 3.f)));
        wet[0] *= g;
        wet[1] *= g;
    }
    static float squash (float env, float comp, float strength)
    {
        const float over = toDb (env) + 12.f + 24.f * comp;
        return over > 0.f ? over * (1.f - 1.f / (1.f + strength * comp)) : 0.f;
    }

    void runEq (float* x)
    {
        for (int c = 0; c < 2; ++c)
        {
            if (hasTail) for (auto& b : eq[1]) tail[c] = b.run (tail[c], c);
            for (auto& b : eq[0]) x[c] = b.run (x[c], c);
        }
    }

    void runMaster (float* x)
    {
        for (int m = mMRes; m <= mMLim; ++m)
        {
            const bool on = isOn (m);
            amount[m] += fastSlew * ((on ? 1.f : 0.f) - amount[m]);
            if (! on && amount[m] < 0.0005f) { amount[m] = 0.f; running[m] = false; continue; }
            if (! running[m]) { resetModule (m); running[m] = true; }
            const float before[2] = { x[0], x[1] };
            if (m == mMRes)
                tamer.process (x, 0.01f * cur[pRDepth], 0.01f * cur[pRSharp], 0.01f * cur[pRSens], cur[pRSpeed], cur[pRLow], cur[pRHigh],
                               0.01f * cur[pRMixM], target[pRDelta] > 0.5f);
            else if (m == mMEq)
            {
                for (int c = 0; c < 2; ++c) for (auto& b : masterEq) x[c] = b.run (x[c], c);
                transformer.process (x, fs, 0.01f * cur[pQAna]);
            }
            else if (m == mMComp)
                masterComp.process (x, fs, cur[pKThr], cur[pKRatio], cur[pKAtk], cur[pKRel], cur[pKMake], 0.01f * cur[pKMix], 0.01f * cur[pKAna]);
            else
                limiter.process (x, cur[pLGain], cur[pLCeil], cur[pLRel]);
            if (amount[m] < 0.9999f)
                for (int c = 0; c < 2; ++c) x[c] = before[c] + amount[m] * (x[c] - before[c]);
        }
    }

    // Baja el efecto mientras entra sonido al plugin, hasta 24 dB
    float duckGain (int m, int i, float percent)
    {
        const float want = 0.24f * percent * std::min (1.f, std::max (0.f, (toDb (duckEnv[i]) + 48.f) / 24.f));
        ducked[m] += (want > ducked[m] ? duckAttack : autoDuckRelease[i]) * (want - ducked[m]);
        return ducked[m] < 0.001f ? 1.f : std::pow (10.f, -0.05f * ducked[m]);
    }

    void runComp (float* x)
    {
        const bool fromOutside = target[pCompSrc] > 0.5f;
        const float l = tail[0] + x[0], r = tail[1] + x[1], comp = 0.01f * cur[pComp];
        const float level = fromOutside ? external : std::max (std::abs (l), std::abs (r));
        wetEnv += (level > wetEnv ? compAttack : compRelease) * (level - wetEnv);
        const float down = squash (wetEnv, comp, fromOutside ? 7.f : 3.f);
        ducked[mComp] = down;
        // Con otra pista solo baja: subir el volumen no tendria sentido
        const float g = std::pow (10.f, 0.05f * ((fromOutside ? 0.f : 16.f * comp) - down));
        for (int c = 0; c < 2; ++c) { tail[c] *= g; x[c] *= g; }
    }

    void runGate (float* x)
    {
        if (gateEnv > gateThresh)
            hold = (int) ((target[pGate] + (isOn (mReverb) ? target[pPre] : 0.f)) * 0.001f * fs);
        else if (hold > 0)
            --hold;
        const float open = (hold > 0 || (isOn (mReverb) && target[pFreeze] > 0.5f)) ? 1.f : 0.f;
        gate += (open > gate ? gateOpen : gateClose) * (open - gate);
        float* y = hasTail ? tail : x;
        y[0] *= gate;
        y[1] *= gate;
    }

    void control()
    {
        for (int p = 0; p < kNumParams; ++p)
            cur[(size_t) p] = kParams[p].kind == kFloat ? cur[(size_t) p] + 0.02f * (target[(size_t) p] - cur[(size_t) p]) : target[(size_t) p];
        outGain = std::pow (10.f, 0.05f * cur[pOut]);
        shiftUp = std::pow (2.f, target[pShift] / 12.f);
        shiftDown = 1.f / shiftUp;
        // Con colas largas o intervalos cortos la energia tarda en salir del bucle: se baja para que siempre se apague
        shGain = kShimmerGain * std::min (1.f, std::sqrt (6.f / cur[pDecay])) * (target[pShift] > 11.5f ? 1.f : std::abs (target[pShift]) < 0.5f ? 0.3f : 0.7f) * (target[pShMode] > 0.5f ? 0.8f : 1.f) * (isType (5) ? 0.35f : 1.f);
        shCoef = lowpass (1500.f * std::pow (8.f, 0.01f * cur[pShTone]));
        echoLpCoef = lowpass (1000.f * std::pow (12.f, 0.01f * cur[pDTone]));
        echoHpCoef = lowpass (cur[pDCut]);
        satGain = 1.f + 0.11f * cur[pSDrive];
        satTrim = std::pow (satGain, -0.8f);
        satLpCoef = lowpass (1000.f * std::pow (18.f, 0.01f * cur[pSTone]));
        if (isOn (mEq))
        {
            for (auto& bus : eq)
            {
                bus[0].shelf (cur[pLowF], cur[pLow], -1.f, fs);
                bus[1].peak (cur[pMidF], cur[pMid], cur[pMidQ], fs);
                bus[2].shelf (cur[pHighF], cur[pHigh], 1.f, fs);
            }
        }
        if (isOn (mMEq)) setMasterEq (masterEq, cur, fs);
        compAttack = onePole (0.001f * cur[pCAtk]);
        compRelease = onePole (0.001f * cur[pCRel]);
        duckAttack = onePole (0.005f);
        duckRelease = onePole (0.12f);
        wetCompAttack = onePole (0.01f);
        wetCompRelease = onePole (0.15f);
        if (isOn (mReverb)) setWetEq (0, pRLowG);
        if (isOn (mDelay)) setWetEq (1, pDLowG);
        duckHold = onePole (0.03f);
        // En el tiempo de la perilla ya ha vuelto el 90 %
        autoDuckRelease[0] = onePole (0.000434f * cur[pRDuckRel]);
        autoDuckRelease[1] = onePole (0.000434f * cur[pDDuckRel]);
        gateThresh = std::pow (10.f, 0.05f * target[pSens]);
        gateOpen = onePole (0.001f);
        gateClose = onePole (0.001f * cur[pGRel]);
    }

    void setWetEq (int i, int first)
    {
        wetEq[i][0].shelf (cur[(size_t) first + 1], cur[(size_t) first], -1.f, fs);
        wetEq[i][1].peak (cur[(size_t) first + 3], cur[(size_t) first + 2], 0.7f, fs);
        wetEq[i][2].shelf (cur[(size_t) first + 5], cur[(size_t) first + 4], 1.f, fs);
    }

    ReverbParams reverbParams() const
    {
        ReverbParams r;
        r.type = std::min (kReverbTypes - 1, std::max (0, (int) (target[pRType] + 0.5f)));
        r.decay = target[pDecay];
        r.size = 0.01f * target[pSize];
        r.preDelayMs = target[pPre];
        r.warmth = 0.01f * target[pWarmth];
        r.motion = 0.01f * target[pMotion];
        r.motionRate = target[pMRate];
        r.lowCutHz = target[pLowCut];
        r.highCutHz = target[pHighCut];
        r.width = 0.01f * target[pWidth];
        r.attack = 0.01f * target[pAttack];
        r.freeze = target[pFreeze] > 0.5f;
        return r;
    }

    float beatPhase (float beats) const { const double p = beat / (double) beats; return (float) (p - std::floor (p)); }
    bool isType (int t) const { return (int) (target[pRType] + 0.5f) == t; }
    bool isOn (int m) const { return target[(size_t) (pOnReverb + m)] > 0.5f; }
public:
    // Tambien la usa la interfaz para dibujar la curva
    static void setMasterEq (std::array<Biquad, 5>& b, const Values& v, float fs)
    {
        b[0].highPass (v[pQCut], fs);
        b[1].shelf (v[pQLowF], v[pQLow], -1.f, fs);
        b[2].peak (v[pQM1F], v[pQM1], v[pQM1Q], fs);
        b[3].peak (v[pQM2F], v[pQM2], v[pQM2Q], fs);
        b[4].shelf (v[pQHighF], v[pQHigh], 1.f, fs);
    }

private:
    static float toDb (float v) { return 20.f * std::log10 (std::max (v, 1.0e-6f)); }
    float lowpass (float hz) const { return 1.f - std::exp (-6.2831853f * std::min (hz, 0.45f * fs) / fs); }
    float onePole (float sec) const { return 1.f - std::exp (-1.f / (sec * fs)); }
    float clampDelay (float ms) const { return std::min (std::max (ms, 5.f) * 0.001f, kMaxDelaySec) * fs; }

    static constexpr float kShimmerGain = 1.3f;

    float fs = 48000.f;
    Values target, cur;
    Order order = 0, nextOrder = 0;
    OrderList sequence {};
    double beat = 0.0, beatStep = 0.0;
    float amount[kAllModules] {}, tail[2] {};
    bool running[kAllModules] {}, hasTail = false;
    int counter = 0, hold = 0;
    float duckHold = 0.f, duckEnv[2] {}, autoDuckRelease[2] {}, ducked[kNumModules] {}, external = 0.f;

    ReverbEngine engine;
    std::array<PitchShifter, 4> shifter;
    std::array<DelayLine, 2> echo, chorusLine;
    std::array<std::array<Biquad, 3>, 2> eq; // [0] sonido directo, [1] cola de la reverb
    std::array<Biquad, 3> wetEq[2];
    float wetCompEnv[2] {}, wetCompAttack = 0.f, wetCompRelease = 0.f;
    std::array<Tuner, 2> tuner;
    Distortion distortion;
    NoiseMaker noise;
    Wobble wobble;
    Digital digital;
    Magnetic magnetic;
    Tremolo tremolo;
    LofiFilter filter;
    Speaker speaker;
    Pump pump;
    Phaser phaser;
    TapeStop brake;
    ResonanceTamer tamer;
    std::array<Biquad, 5> masterEq;
    TransformerColour transformer;
    MasterCompressor masterComp;
    Limiter limiter;
    float shLp[2] {}, shOut[2] {}, echoHp[2] {}, echoLp[2] {}, satLp[2] {}, satDc[2] {};
    float orderFade = 1.f, fastSlew = 0.f, delaySlew = 0.f, delaySamples = 0.f, pingNow = 0.f, outGain = 1.f;
    float shiftUp = 2.f, shiftDown = 0.5f, shGain = 1.f, shCoef = 0.f, echoLpCoef = 0.f, echoHpCoef = 0.f, chorusPhase = 0.f;
    float satGain = 1.f, satTrim = 1.f, satLpCoef = 1.f, dcCoef = 0.f;
    float dryPeak = 0.f, dryEnv = 0.f, wetEnv = 0.f, compAttack = 0.f, compRelease = 0.f, duckAttack = 0.f, duckRelease = 0.f;
    float gateEnv = 0.f, gate = 0.f, gateRelease = 0.f, gateOpen = 0.f, gateClose = 0.f, gateThresh = 0.f;
};
