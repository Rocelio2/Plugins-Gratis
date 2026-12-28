#pragma once
// Cadena de efectos en cualquier orden, seguida del master. C++17 puro, sin JUCE.
#include "Params.h"
#include "Bands.h"
#include "Listener.h"
#include "Color.h"
#include "LoFi.h"
#include "Pedals.h"
#include "Pitch.h"
#include "Rare.h"
#include "Sampler.h"
#include "Spectrum.h"
#include "Studio.h"
#include "Vintage.h"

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

    // Efectos con dos perillas: Seco (lo que entra) y Efecto
    struct MixPair { int module, dry, wet; };
    static constexpr MixPair kMixPairs[] = { { mReverb, pRDry, pRMix }, { mDelay, pDDry, pDLevel }, { mChorus, pCDry, pCMix }, { mSat, pSDry, pSMix }, { mDist, pXDry, pXMix },
                                             { mDigital, pBDry, pBMix }, { mFilter, pFDry, pFMix }, { mSpeaker, pODry, pOMix }, { mPhaser, pHDry, pHMix }, { mPitch, pIDry, pIMix },
                                             { mComp, pCDryC, pCPar }, { mCrush, pCrDry, pCrMix }, { mCrystal, pGrDry, pGrMix },
                                             { mThroat, pThDry, pThMix }, { mSpectral, pEsDry, pEsMix }, { mFreq, pFrDry, pFrMix }, { mReson, pRoDry, pRoMix }, { mCloud, pNbDry, pNbMix } };
    // Parte del sonido original que cada efecto ya deja pasar con su perilla Efecto en "a".
    // Es tambien el valor de Seco de lo guardado antes de que existiera esa perilla: asi suena igual.
    static float dryInside (int module, float a, int chorusType, int phaserType)
    {
        a *= 0.01f;
        switch (module)
        {
            case mReverb: case mCrystal: return std::max (0.f, std::cos (1.5707963f * a));
            case mDelay:  return 1.f;
            case mChorus:
            {
                if (chorusType == 0) return 1.f - 0.4f * a;
                if (chorusType == 1) return 1.f - 0.25f * a;
                const float d = std::min (1.f, 2.f - 2.f * a), w = std::min (1.f, 2.f * a);
                return d / std::sqrt (std::max (0.05f, d * d + w * w));
            }
            case mPhaser: return phaserType == 1 + ClassicPhaser::kFlanger ? 1.f / std::sqrt (1.f + 0.6f * a * a) : phaserType == 1 + ClassicPhaser::kTape ? 1.f - a : 1.f - 0.5f * a;
            default:      return 1.f - a;
        }
    }
    static void fillDry (Values& v, const MixPair& p)
    { v[(size_t) p.dry] = 100.f * dryInside (p.module, v[(size_t) p.wet], (int) (v[pCMode] + 0.5f), (int) (v[pHType] + 0.5f)); }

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
    }

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        for (auto& d : echo) d.allocate ((int) (kMaxDelaySec * fs) + 8);
        for (auto& d : chorusLine) d.allocate ((int) (0.02f * fs) + 8);
        for (auto& t : tuner) t.prepare (fs);
        for (auto& d : distortion) d.prepare (fs);
        noise.prepare (fs);
        wobble.prepare (fs);
        oldWobble.prepare (fs);
        oldPhaser.prepare (fs);
        digital.prepare (fs);
        magnetic.prepare (fs);
        brake.prepare (fs);
        pitch.prepare (fs);
        sampler.prepare (fs);
        filter.prepare (fs);
        beatStep = 2.0 / (double) fs;
        tamer.prepare (fs);
        limiter.prepare (fs);
        widener.prepare (fs);
        crusher.prepare (fs);
        crystals.prepare (fs);
        throat.prepare (fs); spectral.prepare (fs); freqShift.prepare (fs); resonator.prepare (fs); cloud.prepare (fs); glitch.prepare (fs); board.prepare (fs);
        for (auto& l : lateDry) l.allocate (2 * Slices::sizeFor (fs) + 16);
        for (auto& v : voices) v.prepare (fs);
        for (int k = 0; k < 4; ++k) for (int c = 0; c < 2; ++c) smear[(size_t) c][(size_t) k].allocate ((int) (0.02f * fs) + 8);
        vintage.set (vintageParams());
        vintage.prepare (fs);
        for (auto& s : shifter) s.prepare (fs);
        engine.setParams (reverbParams());
        engine.prepare (sampleRate);
        reset();
    }

    void reset()
    {
        cur = target;
        order = nextOrder;
        orderChanged = false;
        orderFade = 1.f;
        dryEnv = gateEnv = 0.f;
        duckEnv[0] = duckEnv[1] = duckEnv[2] = external = 0.f;
        for (auto& d : ducked) d = 0.f;
        counter = 0;
        sampler.reset();
        board.reset();
        for (auto& l : lateDry) l.clear();
        pingNow = target[pPing];
        for (int m = 0; m < kAllModules; ++m)
        {
            amount[m] = isOn (m) ? 1.f : 0.f;
            running[m] = false;
        }
        for (float& d : dryExtra) d = 0.f;
        for (int m = 0; m < kNumModules; ++m) { shownVersion[m] = -1; versionFade[m] = 1.f; versionLeaving[m] = false; }
        fastSlew = onePole (0.015f);
        songListener.prepare (fs);
        delaySlew = onePole (0.12f);
        gateRelease = std::exp (-1.f / (0.01f * fs));
        dcCoef = lowpass (8.f);
        dynSlow = onePole (1.5f);
        control();
    }

    // Escucha lo que entra a Master, para recomendar un preset
    SongListener& listener() { return songListener; }

    // Sonido antes y despues de cada EQ, para dibujarlo
    const SoundTap& soundOf (int m) const { return taps[m == mReverb ? 0 : m == mDelay ? 1 : m == mEq ? 2 : 3]; }

    //== Notas para el Sampler
    void setSample (const SampleData* d) { sampler.setSample (d); }
    void noteOn (int note, float velocity) { if (isOn (mSampler)) { controlSampler(); sampler.noteOn (note, velocity); } }
    void noteOff (int note) { sampler.noteOff (note); }
    void pedal (bool down) { sampler.setPedal (down); }
    void pitchBend (float semitones) { sampler.setBend (semitones); }
    void allNotesOff() { sampler.allNotesOff(); }
    float samplePosition() const { return isOn (mSampler) ? sampler.position() : -1.f; }

    void setParams (const Values& v) { target = v; engine.setParams (reverbParams()); vintage.set (vintageParams()); }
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
    void setOrder (const Order& wanted) { nextOrder = wanted; orderChanged = nextOrder != order; }
    float bandDb (int b) const { return isOn (mMulti) ? std::max (0.f, multi.reduction[b]) : 0.f; }

    void process (float& left, float& right)
    {
        if (counter == 0) control();
        counter = (counter + 1) % 16;
        const bool boardOn = target[pBoardOn] > 0.5f, boardAfter = target[pBoardAfter] > 0.5f;
        if (counter == 1) board.set (pedalSlots());
        if (boardAfter != boardWasAfter) { board.reset(); boardWasAfter = boardAfter; }
        const bool playing = board.busy (boardOn);
        if (playing && ! boardAfter) { float y[2] = { left, right }; board.process (y, boardOn, beat, (float) (1.0 / beatStep)); left = y[0]; right = y[1]; }
        float dry[2] = { left, right };
        // El Sampler cuenta como sonido original: tambien activa el ducking y la puerta
        if (isOn (mSampler) || amount[mSampler] > 0.f)
        {
            sampler.render (sampled);
            for (int c = 0; c < 2; ++c) dry[c] += amount[mSampler] * ((0.01f * cur[pYIn] - 1.f) * dry[c] + sampled[c]);
        }
        dryPeak = std::max (std::abs (dry[0]), std::abs (dry[1]));
        dryEnv += (dryPeak > dryEnv ? duckAttack : duckRelease) * (dryPeak - dryEnv);
        for (int i = 0; i < 3; ++i) duckEnv[i] += (dryPeak > duckEnv[i] ? duckAttack : duckHold) * (dryPeak - duckEnv[i]);
        gateEnv = std::max (dryPeak, gateEnv * gateRelease);

        // Al cambiar el orden, lo procesado baja, se reordena y vuelve: asi no hace clic
        orderFade += fastSlew * ((orderChanged ? 0.f : 1.f) - orderFade);
        if (orderChanged && orderFade < 0.002f) { order = nextOrder; orderChanged = false; }
        beat += beatStep;

        // La cola de la reverb viaja aparte (tail) para que la puerta pueda cortar solo esa parte.
        // Un efecto que necesita el sonido junto (distorsion, chorus...) las une.
        float w[2] = { left, right };
        tail[0] = tail[1] = 0.f;
        hasTail = false;
        for (int slot = 0; slot < kNumModules; ++slot)
        {
            const int m = order[(size_t) slot];
            const bool on = isOn (m);
            amount[m] += fastSlew * ((on ? 1.f : 0.f) - amount[m]);
            if (! on && amount[m] < 0.0005f) { if (m == mSampler && running[m]) sampler.reset(); if (m == mEq) hear (2, w, tail); amount[m] = 0.f; running[m] = false; continue; }
            if (! running[m]) { resetModule (m); running[m] = true; dryExtra[m] = dryWanted[m]; }
            const bool separate = m == mSampler || m == mEq || m == mComp || m == mGate || m == mDelay || m == mNoise || m == mTrem || m == mPump;
            if (! separate)
            {
                for (int c = 0; c < 2; ++c) { w[c] += tail[c]; tail[c] = 0.f; }
                hasTail = false;
            }
            const float before[2] = { w[0], w[1] }, tailBefore[2] = { tail[0], tail[1] };
            runModule (m, w);
            settle (m, before, tailBefore, w);
            dryExtra[m] += fastSlew * (dryWanted[m] - dryExtra[m]);
            if (std::abs (dryExtra[m]) > 0.00001f)
                for (int c = 0; c < 2; ++c) { w[c] += dryExtra[m] * before[c]; tail[c] += dryExtra[m] * tailBefore[c]; }
            for (int c = 0; c < 2; ++c)
            {
                w[c] = before[c] + amount[m] * (w[c] - before[c]);
                tail[c] = tailBefore[c] + amount[m] * (tail[c] - tailBefore[c]);
            }
        }

        const float mix = 0.01f * cur[pMix] * orderFade;
        float out[2];
        // El original espera a los efectos que necesitan ver el futuro: asi la Mezcla no los desfasa
        const int late = rowLatency();
        for (int c = 0; c < 2; ++c) { lateDry[c].push (dry[c]); if (late > 0) dry[c] = lateDry[c].read ((float) late); }
        for (int c = 0; c < 2; ++c) out[c] = dry[c] + mix * (w[c] + tail[c] - dry[c]);
        if (playing && boardAfter) board.process (out, boardOn, beat, (float) (1.0 / beatStep));
        runMaster (out);
        left = outGain * out[0];
        right = outGain * out[1];
    }

    // Retraso que añaden Garganta, Espectro y la pestaña Master, para que el programa lo compense
    int rowLatency() const { return (isOn (mThroat) ? throat.latency() : 0) + (isOn (mSpectral) ? spectral.latency() : 0); }
    float throatNow() const { return throat.position(); }
    int latency() const { return rowLatency() + (isOn (mMRes) ? ResonanceTamer::kLatency : 0) + (isOn (mMLim) ? limiter.latency (target[pLTrue] > 0.5f) : 0); }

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
            case mSat:    runBands (x, pSBand, 0, [this] (float* y, int b, float share) { runSat (y, b, share); }); break;
            case mAuto:   tuner[0].process (x, { (int) target[pAKey], (int) target[pAScale], 0.01f * cur[pAAmt], natural() ? cur[pANSpeed] : cur[pASpeed], natural() ? cur[pATol] : 0.f, natural() ? 0.f : target[pATrans] }); runThroat (x, 1, 0.f, natural() ? 0.f : cur[pAForm], 0.f, ! natural() && std::abs (cur[pAForm]) > 0.02f); break;
            case mTune:   tuner[1].process (x, { (int) target[pTKey], (int) target[pTScale], 0.01f * cur[pTAmt], cur[pTSpeed], cur[pTTol], 0.f }); break;
            case mDist:
                runBands (x, pXBand, 1, [this] (float* y, int b, float share)
                { distortion[(size_t) b].process (y, (int) target[pXType], 0.01f * cur[pXDrive] * share, 0.01f * cur[pXTone], cur[pXLow], cur[pXOut], 0.01f * cur[pXMix] * std::min (1.f, 4.f * share)); });
                break;
            case mMulti:
            {
                const MultiCompressor::Settings s { { cur[pJLThr], cur[pJMThr], cur[pJHThr] }, { cur[pJLRat], cur[pJMRat], cur[pJHRat] }, { cur[pJLGain], cur[pJMGain], cur[pJHGain] },
                                                    cur[pJCLow], cur[pJCHigh], cur[pJAtk], cur[pJRel], 0.01f * cur[pJAmt], modelAt (pJModel) };
                multi.process (x, s, fs);
                ducked[mMulti] = std::max (multi.reduction[0], std::max (multi.reduction[1], multi.reduction[2]));
                break;
            }
            case mNoise:  noise.process (x, (int) target[pNType], 0.01f * cur[pNLevel], 0.01f * cur[pNTone], 0.01f * cur[pNFollow], dryEnv); break;
            case mWobble:
                if (const int type = version (mWobble, pWType); type > 0) oldWobble.process (x, cur[pWRate], 0.01f * cur[pWDepth], 0.01f * cur[pWFlut], 0.01f * cur[pWWidth], type - 1);
                else wobble.process (x, cur[pWRate], 0.01f * cur[pWDepth], 0.01f * cur[pWFlut], 0.01f * cur[pWWidth]);
                break;
            case mDigital: digital.process (x, cur[pBBits], cur[pBRate], 0.01f * cur[pBSmooth], 0.01f * cur[pBMix], version (mDigital, pBType)); break;
            case mMagnet: magnetic.process (x, 0.01f * cur[pMWear], 0.01f * cur[pMDrop], cur[pMRateD], version (mMagnet, pMType)); break;
            case mTrem:
            {
                static constexpr float beats[] = { 0.f, 4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f };
                const int sync = (int) target[pVSync];
                if (const int type = version (mTrem, pVType); type > 0)
                {
                    oldTremolo.process (x, tail, fs, cur[pVRate], sync > 0 ? beatPhase (beats[sync]) : -1.f, 0.01f * cur[pVDepth], pick (pVShape), 0.01f * cur[pVPan], type - 1);
                    break;
                }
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
            case mSampler: for (int c = 0; c < 2; ++c) { x[c] = 0.01f * cur[pYIn] * x[c] + sampled[c]; tail[c] *= 0.01f * cur[pYIn]; } break;
            case mPitch:
            {
                const int mode = pick (pIMode);
                const float semis = target[pISemi] + 0.01f * cur[pIFine], wetPart = 0.01f * cur[pIMix], before[2] = { x[0], x[1] };
                if (mode == 0 && voiceMix[0] <= 0.f) { pitch.process (x, semis, cur[pIGlide], wetPart); break; }
                float y[2] = { x[0], x[1] };
                if (voiceMix[0] < 1.f) pitch.process (y, semis, cur[pIGlide], 1.f);
                throatPitch += onePole (0.001f * cur[pIGlide]) * (semis - throatPitch);
                const float shifted[2] = { y[0], y[1] };
                y[0] = before[0]; y[1] = before[1];
                const bool robot = mode == 2 || (mode == 0 && lastRobot);
                if (mode != 0) lastRobot = robot;
                const float blend = runThroat (y, 0, throatPitch, cur[pIForm], robot ? 440.f * std::pow (2.f, (target[pIRobot] - 69.f) / 12.f) : 0.f, mode != 0, false);
                for (int c = 0; c < 2; ++c) x[c] = before[c] + wetPart * (shifted[c] + blend * (y[c] - shifted[c]) - before[c]);
                break;
            }
            case mOtt:    ott.process (x, { 0.01f * cur[pUDepth], 0.01f * cur[pUTime], 0.01f * cur[pUUp], 0.01f * cur[pUDown], { cur[pULow], cur[pUMid], cur[pUHigh] }, 0.01f * cur[pUDepth] * cur[pUOut] }, fs); break;
            case mWide:   widener.process (x, 0.01f * cur[pWiWidth], 0.01f * cur[pWiSide], cur[pWiLow], target[pWiMono] > 0.5f); break;
            case mAir:    air.process (x, fs, 0.01f * cur[pAiMid], 0.01f * cur[pAiHigh], cur[pAiTrim]); break;
            case mDeEss:  deEsser.process (x, fs, cur[pSsHz], cur[pSsThr], cur[pSsAmt], target[pSsWide] > 0.5f, target[pSsHear] > 0.5f); ducked[mDeEss] = deEsser.reduction; break;
            case mCrush:  crusher.process (x, 0.01f * cur[pCrCrush], 0.01f * cur[pCrCrunch], 0.01f * cur[pCrDark], target[pCrSlow] > 0.5f, 0.01f * cur[pCrMix]); ducked[mCrush] = crusher.reduction; break;
            case mCrystal:
            {
                static constexpr float beats[] = { 0.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f };
                const int sync = pick (pGrSync);
                const float splice = sync > 0 ? (float) (1000.0 * (double) beats[sync] / (beatStep * (double) fs)) : cur[pGrSplice], angle = 0.015707963f * cur[pGrMix];
                crystals.process (x, target[pGrPitch], std::max (20.f, splice), cur[pGrDelay], 0.01f * cur[pGrFb], target[pGrBack] < 0.5f, 0.01f * cur[pGrTone],
                                  std::cos (angle), std::sin (angle) * duckGain (mCrystal, 2, cur[pGrDuck]));
                break;
            }
            case mThroat:
            {
                Throat::Settings s;
                s.semitones = cur[pThForm]; s.character = 0.01f * cur[pThChar]; s.rate = cur[pThRate]; s.depth = cur[pThDepth]; s.vowelAmount = 0.01f * cur[pThVAmt];
                s.dry = 0.01f * cur[pThDry]; s.wet = 0.01f * cur[pThMix]; s.move = pick (pThMove); s.vowel = pick (pThVowel);
                throat.process (x, s);
                break;
            }
            case mSpectral:
            {
                Spectral::Settings s;
                s.mode = version (mSpectral, pEsMode); s.amount = 0.01f * cur[pEsAmt]; s.tone = 0.01f * cur[pEsTone]; s.rate = cur[pEsRate]; s.note = target[pEsNote];
                s.hold = target[pEsHold] > 0.5f; s.dry = 0.01f * cur[pEsDry]; s.wet = 0.01f * cur[pEsMix];
                spectral.process (x, s);
                break;
            }
            case mFreq:   freqShift.process (x, version (mFreq, pFrMode), cur[pFrHz], 0.01f * cur[pFrFollow], 0.01f * cur[pFrFb], cur[pFrDelay], 0.01f * cur[pFrMix]); break;
            case mReson:  resonator.process (x, version (mReson, pRoType), target[pRoNote], pick (pRoChord), cur[pRoTime], 0.01f * cur[pRoBright], 0.01f * cur[pRoWide], 0.01f * cur[pRoMix]); break;
            case mCloud:
            {
                Cloud::Settings s;
                s.sizeMs = cur[pNbSize]; s.density = 0.01f * cur[pNbDens]; s.scatterMs = cur[pNbScat]; s.semitones = target[pNbSemi]; s.tones = 0.01f * cur[pNbTones]; s.reverse = 0.01f * cur[pNbRev];
                s.feedback = 0.01f * cur[pNbFb]; s.stereo = 0.01f * cur[pNbWide]; s.hold = target[pNbHold] > 0.5f; s.mix = 0.01f * cur[pNbMix];
                cloud.process (x, s);
                break;
            }
            case mGlitch:
            {
                static constexpr float beats[] = { 4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f };
                const float each = beats[pick (pGlDiv)];
                glitch.process (x, pick (pGlMode), beatPhase (each), (float) ((double) each / beatStep), 0.01f * cur[pGlProb], pick (pGlParts), 0.01f * cur[pGlMix]);
                break;
            }
            case mFilter:
            {
                static constexpr float beats[] = { 0.f, 4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f };
                const int sync = (int) target[pFSync];
                filter.process (x, fs, { (int) target[pFType], cur[pFCut], 0.01f * cur[pFRes], 0.01f * cur[pFLfo], cur[pFLRate], sync > 0 ? beatPhase (beats[sync]) : -1.f, (int) target[pFShape],
                                         0.01f * cur[pFStereo], 0.01f * cur[pFEnv], cur[pFRel], (int) target[pFWord], 0.01f * cur[pFVowel], 0.01f * cur[pFMix] });
                break;
            }
            case mSpeaker: speaker.process (x, fs, (int) target[pOType], 0.01f * cur[pODrive], 0.01f * cur[pOMono], 0.01f * cur[pOMix]); break;
            case mPhaser:
            {
                static constexpr int stages[] = { 4, 6, 8, 12 };
                static constexpr float beats[] = { 0.f, 16.f, 8.f, 4.f, 2.f, 1.f, 0.5f };
                const int sync = pick (pHSync);
                if (const int type = version (mPhaser, pHType); type > 0) { oldPhaser.process (x, cur[pHRate], 0.01f * cur[pHDepth], 0.01f * cur[pHFb], 0.01f * cur[pHMix], type - 1, sync > 0 ? beatPhase (beats[sync]) : -1.f); break; }
                phaser.process (x, fs, cur[pHRate], 0.01f * cur[pHDepth], 0.01f * cur[pHFb], 0.01f * cur[pHMix], stages[pick (pHStage)], sync > 0 ? beatPhase (beats[sync]) : -1.f);
                break;
            }
            case mBrake:  brake.process (x, target[pZGo] > 0.5f, cur[pZStop], cur[pZStart]); break;
            case mEq:     runEq (x); break;
            case mComp:   runComp (x); break;
            case mGate:   runGate (x); break;
            default: break;
        }
    }

    // Version elegida de un efecto. Al cambiarla, la que suena se va, y la que entra empieza limpia y se funde en unos milisegundos.
    int version (int m, int param)
    {
        const int want = pick (param);
        if (shownVersion[m] < 0) shownVersion[m] = want;
        else if (want != shownVersion[m] && versionFade[m] < 0.002f) { resetModule (m); shownVersion[m] = want; }
        versionLeaving[m] = want != shownVersion[m];
        return shownVersion[m];
    }
    void settle (int m, const float* before, const float* tailBefore, float* x)
    {
        float& f = versionFade[m];
        if (versionLeaving[m]) f -= fastSlew * f;
        else if (f >= 1.f) return;
        else f = f > 0.9995f ? 1.f : f + fastSlew * (1.f - f);
        for (int c = 0; c < 2; ++c) { x[c] = before[c] + f * (x[c] - before[c]); tail[c] = tailBefore[c] + f * (tail[c] - tailBefore[c]); }
    }

    void resetModule (int m)
    {
        switch (m)
        {
            case mReverb:
                engine.reset();
                vintage.reset();
                vintageMix = isType (7) ? 1.f : 0.f;
                for (auto& s : shifter) s.reset();
                for (int c = 0; c < 2; ++c) shLp[c] = shOut[c] = 0.f;
                resetWet (0);
                break;
            case mDelay:
                for (auto& d : echo) d.clear();
                delaySamples = clampDelay (target[pDTime]);
                for (int c = 0; c < 2; ++c) echoHp[c] = echoLp[c] = echoDark[c] = echoTurn[c] = 0.f;
                for (auto& ch : smear) for (auto& d : ch) d.clear();
                wowPhase = flutterPhase = 0.f;
                resetWet (1);
                break;
            case mChorus: for (auto& d : chorusLine) d.clear(); chorusPhase = 0.f; dimHp[0] = dimHp[1] = 0.f; oldChorus.reset(); break;
            case mSat:    for (int b = 0; b < 4; ++b) resetSat (b); bandFade[0] = isBanded (pSBand); splitter[0].reset(); break;
            case mAuto:   tuner[0].reset(); voices[1].reset(); voiceMix[1] = 0.f; break;
            case mTune:   tuner[1].reset(); break;
            case mDist:   for (auto& d : distortion) d.reset(); bandFade[1] = isBanded (pXBand); splitter[1].reset(); break;
            case mMulti:  multi.reset(); break;
            case mNoise:  noise.reset(); break;
            case mWobble: wobble.reset(); oldWobble.reset(); break;
            case mDigital: digital.reset(); break;
            case mMagnet: magnetic.reset(); break;
            case mTrem:   tremolo.reset(); oldTremolo.reset(); break;
            case mFilter: filter.reset(); break;
            case mPitch:  pitch.reset(); voices[0].reset(); voiceMix[0] = target[pIMode] > 0.5f ? 1.f : 0.f; throatPitch = target[pISemi]; break;
            case mOtt:    ott.reset(); break;
            case mWide:   widener.reset(); break;
            case mAir:    air.reset(); break;
            case mDeEss:  deEsser.reset(); break;
            case mCrush:  crusher.reset(); break;
            case mCrystal: crystals.reset(); break;
            case mThroat: throat.reset(); break;
            case mSpectral: spectral.reset(); break;
            case mFreq:   freqShift.reset(); break;
            case mReson:  resonator.reset(); break;
            case mCloud:  cloud.reset(); break;
            case mGlitch: glitch.reset(); break;
            case mSpeaker: speaker.reset(); break;
            case mPump:   pump.reset(); break;
            case mPhaser: phaser.reset(); oldPhaser.reset(); break;
            case mBrake:  brake.reset(); break;
            case mMRes:   tamer.reset(); break;
            case mMEq:    masterEq.clear(); transformer.reset(); for (auto& d : dynamic) d = {}; break;
            case mMComp:  masterComp.reset(); break;
            case mMLim:   limiter.reset(); break;
            case mEq:     for (auto& bus : eq) bus.clear(); for (auto& t : eqColour) t.reset(); break;
            case mComp:   wetEnv = 0.f; rowComp.reset(); break;
            case mGate:   gate = 0.f; hold = 0; break;
            default: break;
        }
    }

    void runReverb (float* x)
    {
        float wet[2];
        const float in[2] = { x[0] + shOut[0], x[1] + shOut[1] }, goal = isType (7) ? 1.f : 0.f;
        if (goal > 0.5f && vintageMix <= 0.f) vintage.reset();
        if (goal < 0.5f && vintageMix >= 1.f) engine.reset();
        vintageMix += fastSlew * (goal - vintageMix);
        if (std::abs (goal - vintageMix) < 0.0005f) vintageMix = goal;
        wet[0] = wet[1] = 0.f;
        if (vintageMix < 1.f) engine.process (in[0], in[1], wet[0], wet[1]);
        if (vintageMix > 0.f)
        {
            float old[2];
            vintage.process (in[0], in[1], old[0], old[1]);
            for (int c = 0; c < 2; ++c) wet[c] += vintageMix * (old[c] - wet[c]);
        }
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
        const int style = pick (pDStyle);
        float sway = 0.f;
        if (style > 0)
        {
            wowPhase += kEchoStyles[style].wowHz / fs;
            flutterPhase += 5.9f / fs;
            wowPhase -= std::floor (wowPhase);
            flutterPhase -= std::floor (flutterPhase);
            sway = 0.01f * cur[pDColor] * kEchoStyles[style].wow * 0.0012f * fs * (std::sin (6.2831853f * wowPhase) + 0.12f * std::sin (6.2831853f * flutterPhase));
        }
        for (int c = 0; c < 2; ++c)
        {
            const float e = echo[(size_t) c].read (std::max (2.f, delaySamples + sway));
            echoHp[c] += echoHpCoef * (e - echoHp[c]);
            echoLp[c] += echoLpCoef * (e - echoHp[c] - echoLp[c]);
            echoTurn[c] = style > 0 ? agedEcho (echoLp[c], c, style) : echoLp[c];
            if (cur[pDDif] > 0.02f)
            {
                static constexpr float ms[2][4] = { { 3.1f, 7.3f, 11.9f, 17.3f }, { 3.7f, 6.7f, 12.7f, 16.1f } };
                float y = echoTurn[c];
                for (size_t k = 0; k < 4; ++k)
                {
                    auto& d = smear[(size_t) c][k];
                    const float z = d.read (0.001f * ms[c][k] * fs), w = y - 0.6f * z;
                    d.push (w);
                    y = z + 0.6f * w;
                }
                echoTurn[c] += 0.01f * cur[pDDif] * (y - echoTurn[c]);
            }
        }
        const float fb = cur[pDFb] * 0.01f, level = cur[pDLevel] * 0.01f * duckGain (mDelay, 1, cur[pDDuck]);
        const float in[2] = { x[0] + tail[0], x[1] + tail[1] };
        echo[0].push (in[0] + pingNow * 0.5f * (in[1] - in[0]) + fb * (echoTurn[0] + pingNow * (echoTurn[1] - echoTurn[0])));
        echo[1].push ((1.f - pingNow) * in[1] + fb * (echoTurn[1] + pingNow * (echoTurn[0] - echoTurn[1])));
        float wet[2] = { echoTurn[0], echoTurn[1] };
        if (style == 2) // los otros dos cabezales, a un tercio y dos tercios del tiempo
            for (int c = 0; c < 2; ++c) wet[c] += 0.65f * echo[(size_t) c].read (delaySamples / 3.f + 2.f) + 0.55f * echo[(size_t) c].read (delaySamples * 2.f / 3.f + 2.f);
        shapeWet (1, wet, cur[pDComp]);
        for (int c = 0; c < 2; ++c) x[c] += level * wet[c];
    }

    // Caracter de cada eco. Actua en cada vuelta: cuantas mas repeticiones, mas se nota
    struct EchoStyle { float drive, bias, topHz, wow, wowHz; int bits; };
    static constexpr EchoStyle kEchoStyles[] = {
        { 0.f, 0.f,   20000.f, 0.f,   1.f,  0 },  // Limpio
        { 1.6f, 0.15f, 9000.f, 0.35f, 0.7f, 0 },  // Cinta de estudio
        { 2.6f, 0.25f, 5200.f, 1.0f,  0.9f, 0 },  // Eco espacial
        { 2.2f, 0.10f, 2800.f, 0.25f, 0.5f, 0 },  // Analogico
        { 2.0f, 0.30f, 2600.f, 2.2f,  2.3f, 0 },  // Lata de aceite
        { 1.2f, 0.00f, 6500.f, 0.0f,  1.0f, 11 }, // Digital viejo
        { 3.2f, 0.20f, 3800.f, 1.4f,  0.4f, 8 },  // Primitivo: pocos bits y mucho vaiven
    };
    float agedEcho (float y, int c, int style)
    {
        const auto& s = kEchoStyles[style];
        const float amount = 0.01f * cur[pDColor];
        y += amount * (analogCurve (y, 0.2f + s.drive * (0.4f + amount), s.bias) - y);
        echoDark[c] += echoDarkCoef * (y - echoDark[c]);
        y = echoDark[c];
        if (s.bits > 0) { const float unit = std::pow (2.f, (float) (s.bits - 1) + 4.f * (1.f - amount)); y = std::trunc (y * unit) / unit; }
        return y;
    }

    // Mueve la garganta y el tono de una sola voz. Devuelve cuanto esta mezclado.
    float runThroat (float* x, int i, float semis, float formant, float robotHz, bool wanted, bool blend = true)
    {
        float& m = voiceMix[i];
        if (! wanted && m <= 0.f) return 0.f;
        if (m <= 0.f) voices[i].reset();
        m += fastSlew * ((wanted ? 1.f : 0.f) - m);
        if (wanted && m > 0.9995f) m = 1.f;
        if (! wanted && m < 0.0005f) m = 0.f;
        float y[2] = { x[0], x[1] };
        voices[i].process (y, semis, formant, robotHz);
        for (int c = 0; c < 2; ++c) x[c] = blend ? x[c] + m * (y[c] - x[c]) : y[c];
        return m;
    }

    // Dos lecturas por canal; en el derecho el vaiven va invertido, y eso abre el estereo
    void runChorus (float* x)
    {
        const int type = version (mChorus, pCMode);
        if (type > 1) { oldChorus.process (x, chorusLine, fs, type - 2, cur[pCRate] / 0.6f, 0.02f * cur[pCDepth], 0.01f * cur[pCMix], 0.01f * cur[pCWidth]); return; }
        chorusPhase += 6.2831853f * cur[pCRate] / fs;
        if (chorusPhase > 6.2831853f) chorusPhase -= 6.2831853f;
        const float s = std::sin (chorusPhase), k = std::cos (chorusPhase);
        const float depth = 0.00004f * cur[pCDepth], a = 0.01f * cur[pCMix];
        if (type == 1)
        {
            // Dimension: dos copias que se mueven al reves y se cruzan con signo contrario. Abre sin que se oiga girar.
            const float tri = 4.f * std::abs (chorusPhase / 6.2831853f - 0.5f) - 1.f;
            float copy[2];
            for (int c = 0; c < 2; ++c)
            {
                auto& line = chorusLine[(size_t) c];
                line.push (x[c]);
                const float v = line.read ((0.0085f + 0.6f * depth * (c == 0 ? tri : -tri)) * fs);
                dimHp[c] += dimCoef * (v - dimHp[c]);
                copy[c] = v - dimHp[c];
            }
            const float cross = 0.0065f * cur[pCWidth];
            for (int c = 0; c < 2; ++c) x[c] = (1.f - 0.25f * a) * x[c] + a * (copy[c] - cross * copy[1 - c]);
            return;
        }
        const float sign[2] = { 1.f, 1.f - 0.02f * cur[pCWidth] };
        for (int c = 0; c < 2; ++c)
        {
            auto& line = chorusLine[(size_t) c];
            line.push (x[c]);
            x[c] += a * (0.6f * (line.read ((0.007f + depth * sign[c] * s) * fs) + line.read ((0.0113f + depth * sign[c] * k) * fs)) - 0.4f * x[c]);
        }
    }

    void resetSat (int b) { for (int c = 0; c < 2; ++c) satLp[b][c] = satDc[b][c] = 0.f; satEnv[b] = 0.f; }
    void runSat (float* x, int b, float share)
    {
        const int type = (int) (target[pSType] + 0.5f);
        const float a = 0.01f * cur[pSMix] * std::min (1.f, 4.f * share);
        // Dinamica: a la derecha aprieta antes de saturar, a la izquierda abre los golpes
        const float level = std::max (std::abs (x[0]), std::abs (x[1]));
        satEnv[b] += (level > satEnv[b] ? compFast : compSlow) * (level - satEnv[b]);
        const float dyn = std::abs (cur[pSDyn]) < 0.05f ? 1.f : std::min (8.f, std::max (0.125f, std::pow (std::max (satEnv[b], 1.0e-4f) / 0.25f, -0.007f * cur[pSDyn])));
        const float punish = 1.f + 9.f * punishNow; // 20 dB mas
        for (int c = 0; c < 2; ++c)
        {
            const float d = satGain[b] * dyn * punish * x[c];
            float y = saturate (d, type);
            satDc[b][c] += dcCoef * (y - satDc[b][c]);
            satLp[b][c] += satLpCoef * ((y - satDc[b][c]) * satTrim[b] * satOut - satLp[b][c]);
            x[c] += a * (satLp[b][c] - x[c]);
        }
    }

    static float saturate (float d, int type)
    {
        switch (type)
        {
            case 0:  return std::tanh (d);
            case 1:  return 1.1f * (std::tanh (d + 0.3f) - 0.29131261f);
            case 2:  return std::min (1.f, std::max (-1.f, d));
            case 3:  return d / std::sqrt (1.f + d * d) + 0.06f * d * d / (1.f + d * d);           // Consola britanica: limpia y luego firme
            case 4:  return (std::atan (1.3f * d + 0.5f) - 0.46364761f) / 1.04f;                    // Previo de los 50: redondo y con mucho segundo armonico
            case 5:  return d > 0.f ? 1.f - std::exp (-d) : -1.4f * (1.f - std::exp (d / 1.4f));    // Triodo: una mitad se aplasta antes
            case 6:  { const float v = 1.2f * d; return v / std::pow (1.f + std::abs (v * v * v), 0.33333333f); } // Pentodo: aguanta y de pronto corta
            default: { const float v = std::tanh (1.5f * d + 0.2f) - 0.19737532f; return std::tanh (2.2f * v); }  // Ampli: dos etapas seguidas
        }
    }

    // Aplica un efecto a todo junto o a cada banda por su lado; al cambiar de modo se funde sin clic
    template <typename Effect>
    void runBands (float* x, int modeParam, int which, Effect&& effect)
    {
        float& fade = bandFade[which];
        const float goal = isBanded (modeParam);
        if (goal > 0.5f && fade < 0.0001f)
        {
            splitter[which].reset();
            for (int b = 1; b < 4; ++b) { if (which == 0) resetSat (b); else distortion[(size_t) b].reset(); }
        }
        fade += fastSlew * (goal - fade);
        if (goal < 0.5f && fade < 0.0005f) fade = 0.f;
        if (goal > 0.5f && fade > 0.9995f) fade = 1.f;
        float whole[2] = { x[0], x[1] }, sum[2] = { 0.f, 0.f };
        if (fade > 0.f)
        {
            float bands[2][3];
            for (int c = 0; c < 2; ++c) splitter[which].split (x[c], c, bands[c]);
            for (int b = 0; b < 3; ++b)
            {
                float y[2] = { bands[0][b], bands[1][b] };
                effect (y, b + 1, bandShare[which][b + 1]);
                sum[0] += y[0];
                sum[1] += y[1];
            }
        }
        if (fade < 1.f) effect (whole, 0, 1.f);
        for (int c = 0; c < 2; ++c) x[c] = whole[c] + fade * (sum[c] - whole[c]);
        if (fade >= 1.f) { x[0] = sum[0]; x[1] = sum[1]; }
    }

    // EQ y compresor propios de la reverb (0) y del delay (1): solo tocan su efecto
    void resetWet (int i) { wetEq[i].clear(); wetCompEnv[i] = 0.f; wetComp[i].reset(); wetColour[i].reset(); }
    bool natural() const { return target[pAMode] < 0.5f; } // Afinador sin efecto
    void shapeWet (int i, float* wet, float percent)
    {
        const float raw = 0.5f * (wet[0] + wet[1]);
        for (int c = 0; c < 2; ++c) wet[c] = wetEq[i].run (wet[c], c);
        wetColour[i].process (wet, fs, kEqColour[eqModelAt (i == 0 ? pREqModel : pDEqModel)]);
        taps[i].push (raw, 0.5f * (wet[0] + wet[1]));
        const float level = std::max (std::abs (wet[0]), std::abs (wet[1])), comp = 0.01f * percent;
        wetCompEnv[i] += (level > wetCompEnv[i] ? wetCompAttack : wetCompRelease) * (level - wetCompEnv[i]);
        if (comp < 0.0005f) return;
        if (const int model = modelAt (i == 0 ? pRCompModel : pDCompModel); model > 0)
        {
            const float gm = std::pow (10.f, 0.05f * (16.f * comp - wetComp[i].reduce (toDb (level) + 12.f + 24.f * comp, 1.f + 3.f * comp, 10.f, 150.f, 0.f, model, fs)));
            for (int c = 0; c < 2; ++c) wet[c] = wetComp[i].colour (gm * wet[c], c, 0.f, model, fs);
            return;
        }
        const float g = std::pow (10.f, 0.05f * (16.f * comp - squash (wetCompEnv[i], comp, 3.f)));
        wet[0] *= g;
        wet[1] *= g;
    }
    static float squash (float env, float comp, float strength)
    {
        const float over = toDb (env) + 12.f + 24.f * comp;
        return over > 0.f ? over * (1.f - 1.f / (1.f + strength * comp)) : 0.f;
    }

    void hear (int i, const float* x, const float* t) { const float v = 0.5f * (x[0] + x[1] + t[0] + t[1]); taps[i].push (v, v); }
    void runEq (float* x)
    {
        const float raw = 0.5f * (x[0] + x[1] + tail[0] + tail[1]);
        for (int c = 0; c < 2; ++c)
        {
            if (hasTail) tail[c] = eq[1].run (tail[c], c);
            x[c] = eq[0].run (x[c], c);
        }
        const int model = eqModelAt (pEqModel);
        const float amount = std::max (kEqColour[model], modelShows (ePreamp, model) ? 0.012f * cur[pEqDrive] : 0.f);
        eqColour[0].process (x, fs, amount);
        if (hasTail) eqColour[1].process (tail, fs, amount);
        taps[2].push (raw, 0.5f * (x[0] + x[1] + tail[0] + tail[1]));
    }

    void runMaster (float* x)
    {
        songListener.push (x[0], x[1]);
        for (int m = mMRes; m <= mMLim; ++m)
        {
            const bool on = isOn (m);
            amount[m] += fastSlew * ((on ? 1.f : 0.f) - amount[m]);
            if (! on && amount[m] < 0.0005f)
            {
                if (m == mMEq) taps[3].push (0.5f * (x[0] + x[1]), 0.5f * (x[0] + x[1])); // apagada tambien se ve el sonido
                amount[m] = 0.f; running[m] = false; continue;
            }
            if (! running[m]) { resetModule (m); running[m] = true; }
            const float before[2] = { x[0], x[1] };
            if (m == mMRes)
                tamer.process (x, 0.01f * cur[pRDepth], 0.01f * cur[pRSharp], 0.01f * cur[pRSens], cur[pRSpeed], cur[pRLow], cur[pRHigh],
                               0.01f * cur[pRMixM], target[pRDelta] > 0.5f);
            else if (m == mMEq)
            {
                for (int c = 0; c < 2; ++c) x[c] = masterEq.run (x[c], c);
                transformer.process (x, fs, std::max (0.01f * cur[pQAna], kEqColour[eqModelAt (pQModel)]));
                followBands (0.5f * (before[0] + before[1]));
                taps[3].push (0.5f * (before[0] + before[1]), 0.5f * (x[0] + x[1]));
            }
            else if (m == mMComp)
                masterComp.process (x, fs, cur[pKThr], cur[pKRatio], cur[pKAtk], cur[pKRel], cur[pKMake], 0.01f * cur[pKMix], 0.01f * cur[pKAna], modelAt (pKModel), cur[pKSide], target[pKAll] > 0.5f);
            else
                limiter.process (x, cur[pLGain], cur[pLCeil], cur[pLRel], pick (pLStyle), target[pLTrue] > 0.5f);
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
        const float level = fromOutside ? external : rowComp.sense (l, r, cur[pCSide], fs);
        wetEnv += (level > wetEnv ? compAttack : compRelease) * (level - wetEnv);
        const int model = modelAt (pCompModel);
        const float strength = fromOutside ? 7.f : 3.f;
        // Relacion en 1: crece sola con Compresion. Con otro valor manda la perilla, por los pasos del modelo.
        const bool chosen = cur[pCRatio] > 1.05f && modelShows (cRatio, model);
        rowComp.allIn = target[pCAll] > 0.5f;
        const float down = model == 0 && ! chosen ? squash (wetEnv, comp, strength)
                                      : rowComp.reduce (toDb (level) + 12.f + 24.f * comp, chosen ? modelSnap (cRatio, model, cur[pCRatio]) : 1.f + strength * comp, cur[pCAtk], cur[pCRel], 0.f, model, fs);
        ducked[mComp] = down;
        // Con otra pista solo baja: subir el volumen no tendria sentido
        const float g = std::pow (10.f, 0.05f * ((fromOutside ? 0.f : 16.f * comp) + cur[pCMake] - down)), part = 0.01f * cur[pCPar];
        for (int c = 0; c < 2; ++c)
        {
            const float a = model > 0 ? rowComp.colour (g * x[c], c, 0.f, model, fs) : g * x[c], b = model > 0 ? rowComp.colour (g * tail[c], 2 + c, 0.f, model, fs) : g * tail[c];
            x[c] += part * (a - x[c]);
            tail[c] += part * (b - tail[c]);
        }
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

    void controlSampler()
    {
        auto& s = sampler.settings;
        s.attack = cur[pYAtk]; s.decay = cur[pYDec]; s.sustain = 0.01f * cur[pYSus]; s.release = cur[pYRel];
        s.velocity = 0.01f * cur[pYVel]; s.glide = cur[pYGlide]; s.gain = std::pow (10.f, 0.05f * cur[pYLevel]); s.pan = 0.01f * cur[pYPan];
        s.start = 0.01f * target[pYStart]; s.end = 0.01f * target[pYEnd]; s.loopStart = 0.01f * target[pYLStart]; s.loopFade = 0.01f * target[pYLFade];
        s.semitones = target[pYSemi] + 0.01f * cur[pYFine]; s.cut = cur[pYCut]; s.res = 0.01f * cur[pYRes]; s.filterEnv = 0.01f * cur[pYFEnv];
        s.vibRate = cur[pYVRate]; s.vibDepth = cur[pYVDepth]; s.reverse = target[pYRev] > 0.5f;
        s.voices = pick (pYVoices); s.mode = pick (pYMode); s.chop = pick (pYChop); s.root = pick (pYRoot); s.filter = pick (pYFType);
    }
    void control()
    {
        if (isOn (mSampler)) controlSampler();
        for (int p = 0; p < kNumParams; ++p)
            cur[(size_t) p] = kParams[p].kind == kFloat ? cur[(size_t) p] + 0.02f * (target[(size_t) p] - cur[(size_t) p]) : target[(size_t) p];
        outGain = std::pow (10.f, 0.05f * cur[pOut]);
        // Lo que falta o sobra del sonido original para llegar a lo que pide la perilla Seco
        for (const auto& p : kMixPairs)
            dryWanted[p.module] = 0.01f * cur[(size_t) p.dry] - dryInside (p.module, cur[(size_t) p.wet], pick (pCMode), pick (pHType));
        dryWanted[mThroat] = dryWanted[mSpectral] = 0.f; // mezclan por dentro, con el original retrasado lo mismo
        shiftUp = std::pow (2.f, target[pShift] / 12.f);
        shiftDown = 1.f / shiftUp;
        // Con colas largas o intervalos cortos la energia tarda en salir del bucle: se baja para que siempre se apague
        shGain = kShimmerGain * std::min (1.f, std::sqrt (6.f / cur[pDecay])) * (target[pShift] > 11.5f ? 1.f : std::abs (target[pShift]) < 0.5f ? 0.3f : 0.7f) * (target[pShMode] > 0.5f ? 0.8f : 1.f) * (isType (5) ? 0.35f : 1.f);
        shCoef = lowpass (1500.f * std::pow (8.f, 0.01f * cur[pShTone]));
        echoLpCoef = lowpass (1000.f * std::pow (12.f, 0.01f * cur[pDTone]));
        echoHpCoef = lowpass (cur[pDCut]);
        echoDarkCoef = lowpass (20000.f * std::pow (kEchoStyles[pick (pDStyle)].topHz / 20000.f, 0.01f * cur[pDColor]));
        dimCoef = lowpass (160.f);
        compFast = onePole (0.004f);
        compSlow = onePole (0.12f);
        punishNow += 0.03f * (target[pSPunish] - punishNow);
        satOut = std::pow (1.f + 9.f * punishNow, -0.6f);
        for (int b = 0; b < 4; ++b)
        {
            bandShare[0][b] = b == 0 ? 1.f : 0.01f * cur[(size_t) (pSBLow + b - 1)];
            bandShare[1][b] = b == 0 ? 1.f : 0.01f * cur[(size_t) (pXBLow + b - 1)];
            satGain[b] = 1.f + 0.11f * cur[pSDrive] * bandShare[0][b];
            satTrim[b] = std::pow (satGain[b], -0.8f);
        }
        splitter[0].set (cur[pSCLow], cur[pSCHigh], fs);
        splitter[1].set (cur[pXCLow], cur[pXCHigh], fs);
        satLpCoef = lowpass (1000.f * std::pow (18.f, 0.01f * cur[pSTone]));
        if (isOn (mEq))
        {
            const auto s = eqStateOf (mEq, [this] (int p) { return cur[(size_t) p]; });
            for (auto& bus : eq) bus.build (s, fs);
        }
        if (isOn (mMEq))
        {
            auto s = eqStateOf (mMEq, [this] (int p) { return cur[(size_t) p]; });
            // Banda dinamica: solo actua cuando esa zona suena mas de lo normal
            for (size_t i = 0; i < 2 && s.model == eqClean; ++i)
            {
                dynamic[i].filter.bandPass (s.midF[i], s.midQ[i], fs);
                const float amt = 0.01f * cur[(size_t) (i == 0 ? pQDyn1 : pQDyn2)];
                if (amt < 0.001f) continue;
                const float act = std::min (1.f, std::max (0.f, (toDb (dynamic[i].fast) - toDb (dynamic[i].slow) - 1.f) / 7.f));
                dynamic[i].now += 0.1f * (act - dynamic[i].now);
                s.mid[i] *= 1.f - amt + amt * dynamic[i].now;
            }
            masterEq.build (s, fs);
        }
        compAttack = onePole (0.001f * cur[pCAtk]);
        compRelease = onePole (0.001f * cur[pCRel]);
        duckAttack = onePole (0.005f);
        duckRelease = onePole (0.12f);
        wetCompAttack = onePole (0.01f);
        wetCompRelease = onePole (0.15f);
        if (isOn (mReverb)) wetEq[0].build (eqStateOf (mReverb, [this] (int p) { return cur[(size_t) p]; }), fs);
        if (isOn (mDelay)) wetEq[1].build (eqStateOf (mDelay, [this] (int p) { return cur[(size_t) p]; }), fs);
        duckHold = onePole (0.03f);
        // En el tiempo de la perilla ya ha vuelto el 90 %
        autoDuckRelease[0] = onePole (0.000434f * cur[pRDuckRel]);
        autoDuckRelease[1] = onePole (0.000434f * cur[pDDuckRel]);
        autoDuckRelease[2] = onePole (0.11f);
        gateThresh = std::pow (10.f, 0.05f * target[pSens]);
        gateOpen = onePole (0.001f);
        gateClose = onePole (0.001f * cur[pGRel]);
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

    VintageReverb::Settings vintageParams() const
    {
        VintageReverb::Settings s;
        s.common = reverbParams();
        s.mode = std::min (kVintageModes - 1, std::max (0, pick (pRVMode)));
        s.era = std::min (2, std::max (0, pick (pRVEra)));
        s.bass = target[pRVBass];
        s.bassHz = target[pRVBassF];
        s.earlyDiff = 0.01f * target[pRVDifE];
        s.lateDiff = 0.01f * target[pRVDifL];
        return s;
    }
    void followBands (float mono)
    {
        for (auto& d : dynamic)
        {
            const float v = std::abs (d.filter.run (mono, 0));
            d.fast += (v > d.fast ? compFast : compSlow) * (v - d.fast);
            d.slow += dynSlow * (d.fast - d.slow);
        }
    }

    PedalBoard::Slots pedalSlots() const
    {
        PedalBoard::Slots s;
        for (int i = 0; i < kPedalSlots; ++i)
        {
            const int first = pPd1T + 6 * i;
            auto& one = s[(size_t) i];
            one.type = std::min (kPedalTypes - 1, std::max (0, pick (first)));
            one.on = target[(size_t) (first + 1)] > 0.5f;
            for (int k = 0; k < kPedalKnobs; ++k) one.knob[(size_t) k] = 0.01f * target[(size_t) (first + 2 + k)];
        }
        return s;
    }
    int pick (int p) const { return (int) (target[(size_t) p] + 0.5f); }
    float beatPhase (float beats) const { const double p = beat / (double) beats; return (float) (p - std::floor (p)); }
    int eqModelAt (int p) const { return std::min (kEqModels - 1, std::max (0, pick (p))); }
    int modelAt (int p) const { return std::min (kCompKinds - 1, std::max (0, (int) (target[(size_t) p] + 0.5f))); }
    float isBanded (int p) const { return target[(size_t) p] > 0.5f ? 1.f : 0.f; }
    bool isType (int t) const { return (int) (target[pRType] + 0.5f) == t; }
    bool isOn (int m) const { return target[(size_t) (pOnReverb + m)] > 0.5f; }
    static float toDb (float v) { return 20.f * std::log10 (std::max (v, 1.0e-6f)); }
    float lowpass (float hz) const { return 1.f - std::exp (-6.2831853f * std::min (hz, 0.45f * fs) / fs); }
    float onePole (float sec) const { return 1.f - std::exp (-1.f / (sec * fs)); }
    float clampDelay (float ms) const { return std::min (std::max (ms, 5.f) * 0.001f, kMaxDelaySec) * fs; }

    static constexpr float kShimmerGain = 1.3f;

    float fs = 48000.f;
    Values target, cur;
    Order order {}, nextOrder {};
    bool orderChanged = false;
    double beat = 0.0, beatStep = 0.0;
    float amount[kAllModules] {}, tail[2] {};
    bool running[kAllModules] {}, hasTail = false;
    int counter = 0, hold = 0;
    float duckHold = 0.f, duckEnv[3] {}, autoDuckRelease[3] {}, ducked[kNumModules] {}, external = 0.f;

    ReverbEngine engine;
    VintageReverb vintage;
    UpDown ott;
    Widener widener;
    AirBoost air;
    DeEsser deEsser;
    Crusher crusher;
    Crystals crystals;
    Throat throat;
    Spectral spectral;
    FrequencyShifter freqShift;
    Resonator resonator;
    Cloud cloud;
    Glitch glitch;
    PedalBoard board;
    std::array<DelayLine, 2> lateDry;
    bool boardWasAfter = false;
    std::array<VoiceShifter, 2> voices;     // [0] Pitch, [1] Afinador
    std::array<std::array<DelayLine, 4>, 2> smear;
    struct DynamicBand { Biquad filter; float fast = 0.f, slow = 0.f, now = 0.f; };
    std::array<DynamicBand, 2> dynamic;
    float vintageMix = 0.f, voiceMix[2] {}, throatPitch = 0.f, dimHp[2] {}, dimCoef = 0.f, dynSlow = 0.f;
    float echoDark[2] {}, echoTurn[2] {}, echoDarkCoef = 1.f, wowPhase = 0.f, flutterPhase = 0.f;
    float satEnv[4] {}, compFast = 0.f, compSlow = 0.f, punishNow = 0.f, satOut = 1.f;
    bool lastRobot = false;
    std::array<PitchShifter, 4> shifter;
    std::array<DelayLine, 2> echo, chorusLine;
    std::array<EqSet, 2> eq; // [0] sonido directo, [1] cola de la reverb
    EqSet wetEq[2];
    ModelComp wetComp[2], rowComp;
    TransformerColour wetColour[2], eqColour[2];
    MultiCompressor multi;
    BandSplitter splitter[2];               // [0] Satura, [1] Distorsion
    float bandFade[2] {}, bandShare[2][4] {}; // posicion 0: todo junto; 1 a 3: graves, medios y agudos
    float wetCompEnv[2] {}, wetCompAttack = 0.f, wetCompRelease = 0.f;
    std::array<Tuner, 2> tuner;
    std::array<Distortion, 4> distortion;
    NoiseMaker noise;
    Wobble wobble;
    Digital digital;
    Magnetic magnetic;
    Tremolo tremolo;
    MovingFilter filter;
    Speaker speaker;
    Pump pump;
    Phaser phaser;
    ClassicChorus oldChorus;
    ClassicPhaser oldPhaser;
    ClassicTremolo oldTremolo;
    ClassicWobble oldWobble;
    int shownVersion[kNumModules] {};
    float versionFade[kNumModules] {};
    bool versionLeaving[kNumModules] {};
    TapeStop brake;
    PitchEffect pitch;
    Sampler sampler;
    float sampled[2] {};
    float dryWanted[kNumModules] {}, dryExtra[kNumModules] {};
    SongListener songListener;
    SoundTap taps[4];
    ResonanceTamer tamer;
    EqSet masterEq;
    TransformerColour transformer;
    MasterCompressor masterComp;
    Limiter limiter;
    float shLp[2] {}, shOut[2] {}, echoHp[2] {}, echoLp[2] {}, satLp[4][2] {}, satDc[4][2] {};
    float orderFade = 1.f, fastSlew = 0.f, delaySlew = 0.f, delaySamples = 0.f, pingNow = 0.f, outGain = 1.f;
    float shiftUp = 2.f, shiftDown = 0.5f, shGain = 1.f, shCoef = 0.f, echoLpCoef = 0.f, echoHpCoef = 0.f, chorusPhase = 0.f;
    float satGain[4] {}, satTrim[4] {}, satLpCoef = 1.f, dcCoef = 0.f;
    float dryPeak = 0.f, dryEnv = 0.f, wetEnv = 0.f, compAttack = 0.f, compRelease = 0.f, duckAttack = 0.f, duckRelease = 0.f;
    float gateEnv = 0.f, gate = 0.f, gateRelease = 0.f, gateOpen = 0.f, gateClose = 0.f, gateThresh = 0.f;
};
