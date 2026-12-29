#pragma once
// Motor de los cuatro sintes: reparto de voces y sonido de cada modelo. Sin JUCE.
#include "Fm.h"
#include <vector>

namespace ss
{
struct Voice
{
    Osc o[3], doble[2];                     // doble: la copia floja que da cuerpo
    Ladder ladder;
    Ota ota;
    Envelope e1, e2;
    Noise n;
    FmOp op[6];
    float back[2] {};                       // realimentacion del FM
    float bend = 0;                         // envolvente de tono del FM, en octavas
    int bendStage = 4;
    bool active = false, gate = false, fresh = true, used = false;
    int note = 60, velocity = 100;
    uint32_t born = 0;
    float pitch = 60, vel = 1, unison = 0, time = 0;
    float offTune[3] {}, offCut = 0, offTime = 0, drift = 0, driftTo = 0, pan = 0;
    float inc[3] {}, g = 0, pw[2] { 0.5f, 0.5f }, amp = 0, last = 0, hiss = 0, continua = 0;
};

class Engine
{
public:
    static const int kVoices = 16, kChunk = 16;
    float target[kModels][kMost] {}, now[kModels][kMost] {}, global[kGlobal] {};
    Voice voice[kVoices];
    bool analogico = true; // ondas y mezcla imperfectas, como las de un aparato. Las pruebas lo apagan para medir el motor limpio

    Engine()
    {
        for (int m = 0; m < kModels; ++m) for (int i = 0; i < kCount[m]; ++i) target[m][i] = now[m][i] = defOf (m, i).def;
        for (int i = 0; i < kGlobal; ++i) global[i] = globalDefs[i].def;
        held.reserve (256);
        for (int i = 0; i < kVoices; ++i)
        {
            auto& v = voice[i];
            v.n.s = 0x1234567u * (uint32_t) (i + 1) + 977u;
            for (int k = 0; k < 8; ++k) v.n.next();
            for (auto& t : v.offTune) t = v.n.next();
            v.offCut = v.n.next(); v.offTime = v.n.next();
            v.pan = (i & 1 ? 1.f : -1.f) * (1.f - 0.25f * (float) ((i / 2) % 4));
        }
        sines();
    }
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate; over = sampleRate < 80000.0 ? 2 : 1; fsv = fs * (float) over;
        model = wanted(); config = -1;
        halver.clear(); chorus.prepare (fs);
        snap(); panic(); changed();
        gain = goalGain(); fade = 1;
    }
    int current() const { return model; }
    // Llamar despues de cambiar target o global
    void changed()
    {
        const float* p = target[model];
        const int c = model | (int) (model == poly ? p[jKeys] + 2 * p[jVoices] : model == five ? p[pKeys] + 2 * p[pVoices] : model == fm ? p[dKeys] : p[mPrio]) << 2;
        if (c != config) { releaseAll(); config = c; }
    }

    void noteOn (int note, float vel)
    {
        if (wanted() != model) change();
        if (keys[note].on) drop (note);
        keys[note] = { true, true };
        if (oneNote())
        {
            held.push_back (note);
            const bool first = held.size() == 1;
            playHeld (vel, first || (model == mini && target[mini][mRetrig] > 0.5f));
            return;
        }
        const int n = count();
        int pick = -1;
        for (int pass = 0; pass < 2 && pick < 0; ++pass)
            for (int i = 1; i <= n && pick < 0; ++i) { const int c = (last + i) % n; if (pass == 0 ? ! voice[c].active : ! voice[c].gate) pick = c; }
        if (pick < 0) { pick = 0; for (int i = 1; i < n; ++i) if (voice[i].born < voice[pick].born) pick = i; }
        last = pick;
        voice[pick].unison = 0;
        start (voice[pick], note, vel, true);
    }
    void noteOff (int note) { if (keys[note].on) { keys[note].down = false; if (! pedal) drop (note); } }
    void sustain (bool on) { pedal = on; if (! on) for (int i = 0; i < 128; ++i) if (keys[i].on && ! keys[i].down) drop (i); }
    void bend (float x) { bender = x; }
    void modWheel (float x) { wheel = x; }
    void releaseAll()
    {
        for (auto& k : keys) k = {};
        held.clear();
        for (auto& v : voice) if (v.gate) letGo (v);
    }
    void panic()
    {
        releaseAll();
        for (auto& v : voice)
        {
            v.active = v.used = false; v.fresh = true; v.e1 = v.e2 = {}; v.ladder = {}; v.ota = {}; v.last = v.hiss = v.amp = 0; v.back[0] = v.back[1] = 0;
            for (auto& o : v.o) o = {};
            for (auto& o : v.doble) o = {};
            for (auto& o : v.op) o = {};
        }
        hp = dc[0] = dc[1] = grave[0] = grave[1] = 0;
    }

    void render (float* l, float* r, int n) { while (n > 0) { const int m = std::min (n, kChunk); chunk (l, r, m); l += m; r += m; n -= m; } }

    int sounding() const { int c = 0; for (auto& v : voice) c += v.active; return c; }
    int gated() const { int c = 0; for (auto& v : voice) c += v.gate; return c; }
    int count() const
    {
        const float* p = target[model];
        return model == mini ? 1 : model == poly ? (p[jVoices] > 0.5f ? 12 : 6) : model == five ? (p[pVoices] > 0.5f ? 10 : 5) : p[dKeys] > 0.5f ? 1 : 16;
    }

private:
    struct Key { bool on = false, down = false; };
    float fs = 48000, fsv = 96000, gain = 0.7f, fade = 1, bender = 0, wheel = 0;
    int over = 2, model = 0, config = -1, last = -1, silence = 0;
    uint32_t births = 0;
    bool pedal = false;
    Key keys[128];
    std::vector<int> held;
    Halver halver;
    PolyChorus chorus;
    Noise rnd;
    float lfoPhase = 0, lfoRandom = 0, lfo = 0, lfoTime = 0, hp = 0, hpHz = 100, hpMix = 0, dc[2] {}, grave[2] {};
    static constexpr float kCopia = 0.32f; // -10 dB
    float opLog[6] {}, opHz[6] {};

    int wanted() const { return std::min (kModels - 1, std::max (0, (int) (global[gModel] + 0.5f))); }
    bool oneNote() const { const float* p = target[model]; return model == mini || (model == poly && p[jKeys] > 0.5f) || (model == five && p[pKeys] > 0.5f) || (model == fm && p[dKeys] > 0.5f); }
    float goalGain() const { return std::pow (10.f, 0.05f * global[gVol]); }
    void snap() { for (int m = 0; m < kModels; ++m) for (int i = 0; i < kCount[m]; ++i) now[m][i] = target[m][i]; }
    void change() { panic(); model = wanted(); fade = 1; snap(); chorus.clear(); halver.clear(); lfoPhase = 0; changed(); }

    //== Notas
    bool glides() const { const float* p = target[model]; return (model == mini ? p[mGlideOn] : model == poly ? p[jGlideOn] : model == five ? p[pGlideOn] : p[dGlideOn]) > 0.5f; }
    float glideTime() const { const float* p = target[model]; return model == mini ? p[mGlide] : model == poly ? p[jGlide] : model == five ? p[pGlide] : p[dGlide]; }
    void start (Voice& v, int note, float vel, bool strike)
    {
        if (gated() == 0) lfoTime = 0;
        const bool rested = ! v.active;
        if (rested)
        {
            v.fresh = true;
            for (auto& o : v.o) { o = {}; o.start (0.5f + 0.499f * v.n.next()); }
            for (auto& o : v.doble) { o = {}; o.start (0.5f + 0.499f * v.n.next()); }
            for (auto* o : { &v.o[0], &v.o[1], &v.o[2], &v.doble[0], &v.doble[1] }) { v.n.next(); o->azar.s = v.n.s; }
            v.ladder = {}; v.ota = {}; v.last = v.hiss = v.continua = 0; v.back[0] = v.back[1] = 0;
            for (auto& o : v.op) { const uint32_t keep = o.phase; o = {}; o.phase = target[fm][dSync] > 0.5f ? 0u : keep; }
        }
        if (! (glides() && v.used)) v.pitch = (float) note;
        v.note = note; v.active = v.used = true; v.born = ++births;
        if (strike || ! v.gate)
        {
            v.vel = vel; v.velocity = std::min (127, std::max (1, (int) (vel * 127.f + 0.5f))); v.time = 0;
            v.e1.stage = v.e2.stage = Envelope::attack;
            for (auto& o : v.op) o.stage = 0;
            v.bendStage = 0; v.bend = fmBend ((int) target[fm][dPL4]);
        }
        v.gate = true;
    }
    static void letGo (Voice& v) { v.gate = false; v.e1.stage = v.e2.stage = Envelope::release; for (auto& o : v.op) o.stage = 3; v.bendStage = 3; }
    void playHeld (float vel, bool strike)
    {
        int note = held.back();
        if (model == mini && target[mini][mPrio] > 0.5f) for (int h : held) note = std::min (note, h);
        const int n = count();
        for (int i = 0; i < n; ++i)
        {
            auto& v = voice[i];
            v.unison = n > 1 ? ((float) i / (float) (n - 1) * 2.f - 1.f) * 0.09f : 0.f;
            if (strike || ! v.gate || v.note != note) start (v, note, vel, strike);
        }
    }
    void drop (int note)
    {
        keys[note] = {};
        if (oneNote())
        {
            const auto it = std::find (held.begin(), held.end(), note);
            if (it != held.end()) held.erase (it);
            if (held.empty()) { for (auto& v : voice) if (v.gate) letGo (v); }
            else playHeld (voice[0].vel, false);
            return;
        }
        Voice* oldest = nullptr;
        for (auto& v : voice) if (v.gate && v.note == note && (! oldest || v.born < oldest->born)) oldest = &v;
        if (oldest) letGo (*oldest);
    }

    //== Sonido
    void chunk (float* l, float* r, int n)
    {
        const float fade0 = fade, len = (float) n / fs;
        if (wanted() != model) { fade -= len / 0.004f; if (fade <= 0.f) { change(); fade = 0; } }
        else fade = std::min (1.f, fade + len / 0.004f);

        const float slew = 1.f - std::exp (-len / 0.006f);
        float *q = now[model], *t = target[model];
        for (int i = 0; i < kCount[model]; ++i) { const char k = defOf (model, i).kind; q[i] = k == 'c' || k == 'i' || k == 'w' ? t[i] : q[i] + (t[i] - q[i]) * slew; }
        runLfo (len);
        if (model == fm) prepareFm();

        float bl[2 * kChunk] {}, br[2 * kChunk] {};
        bool any = false;
        for (auto& v : voice) if (v.active)
        {
            any = true;
            move (v, len);
            switch (model) { case mini: playMini (v, bl, br, n); break; case poly: playPoly (v, bl, br, n); break; case five: playFive (v, bl, br, n); break; default: playFm (v, bl, br, n); }
            v.fresh = false;
        }
        silence = any ? 0 : std::min (silence + n, 1 << 24);
        const float gain0 = gain * fade0;
        gain += (goalGain() - gain) * slew;
        if (silence > (int) (0.05f * fs) && std::abs (dc[0]) + std::abs (dc[1]) < 1e-5f) { grave[0] = grave[1] = 0; std::fill (l, l + n, 0.f); std::fill (r, r + n, 0.f); return; }

        if (over == 1) { std::copy (bl, bl + n, l); std::copy (br, br + n, r); }
        else for (int i = 0; i < n; ++i) { halver.push (bl[2 * i], br[2 * i]); halver.push (bl[2 * i + 1], br[2 * i + 1]); halver.pull (l[i], r[i]); }
        if (model == poly) polyBus (l, r, n, slew);
        // Devuelve los graves que se come la saturacion, y un poco mas
        if (analogico && model != fm) { const float kg = 6.2831853f * 140.f / fs; for (int i = 0; i < n; ++i) { grave[0] += kg * (l[i] - grave[0]); grave[1] += kg * (r[i] - grave[1]); l[i] += 0.95f * grave[0]; r[i] += 0.95f * grave[1]; } }
        const float kd = 25.f / fs, step = (gain * fade - gain0) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            dc[0] += kd * (l[i] - dc[0]); dc[1] += kd * (r[i] - dc[1]);
            const float g = gain0 + step * (float) (i + 1);
            l[i] = softTop ((l[i] - dc[0]) * g); r[i] = softTop ((r[i] - dc[1]) * g);
        }
    }
    void polyBus (float* l, float* r, int n, float slew)
    {
        static const float hzA[] = { 100.f, 154.f, 339.f, 720.f }, hzB[] = { 65.f, 100.f, 225.f, 720.f };
        static const float mixA[] = { 0.f, -1.f, -1.f, -1.f }, mixB[] = { 1.f, 0.f, -1.f, -1.f };
        const int p = (int) now[poly][jHpf]; const bool later = now[poly][jModel] > 0.5f;
        hpHz += slew * ((later ? hzB : hzA)[p] - hpHz); hpMix += slew * ((later ? mixB : mixA)[p] - hpMix);
        const float k = 1.f - std::exp (-6.2831853f * hpHz / fs);
        for (int i = 0; i < n; ++i)
        {
            // El filtro es el mismo para todas las voces; con las voces en el centro basta el medio
            const float mid = 0.5f * (l[i] + r[i]);
            hp += k * (mid - hp);
            l[i] += hpMix * hp; r[i] += hpMix * hp;
        }
        chorus.process (l, r, n, (int) now[poly][jChorus]);
    }
    void runLfo (float len)
    {
        if (model == mini) return;
        const float* q = now[model];
        const float hz = model == poly ? q[jRate] : model == five ? q[pRate] : fmLfoHz (q[dRate]);
        lfoPhase += hz * len; lfoTime += len;
        if (lfoPhase >= 1.f) { lfoPhase -= std::floor (lfoPhase); lfoRandom = rnd.next(); }
        const float p = lfoPhase, tri = 1.f - 4.f * std::abs (p - 0.5f);
        if (model == poly) { const float d = q[jDelay]; lfo = tri * (d < 0.005f ? 1.f : clamp01 ((lfoTime - 0.7f * d) / (0.3f * d))); }
        else if (model == five) lfo = q[pWave] < 0.5f ? 1.f - 2.f * p : q[pWave] < 1.5f ? tri : p < 0.5f ? 1.f : -1.f;
        else switch ((int) q[dWave]) { case 0: lfo = tri; break; case 1: lfo = 1.f - 2.f * p; break; case 2: lfo = 2.f * p - 1.f; break; case 3: lfo = p < 0.5f ? 1.f : -1.f; break; case 4: lfo = sines().at (turns (p)); break; default: lfo = lfoRandom; }
    }
    // Portamento, deriva y tiempos: lo que cambia despacio
    void move (Voice& v, float len)
    {
        if (glides()) v.pitch += ((float) v.note - v.pitch) * (1.f - std::exp (-4.f * len / glideTime())); else v.pitch = (float) v.note;
        v.time += len;
        if (v.n.next() > 1.f - 4.f * len) v.driftTo = v.n.next();
        v.drift += (v.driftTo - v.drift) * std::min (1.f, 2.f * len);
        if (model == fm) return;
        const float* t = target[model]; const float k = 1.f + 0.1f * global[gVar] * v.offTime;
        if (model == mini) { const bool d = t[mRelease] > 0.5f; v.e1.setTimes (t[mA1] * k, t[mD1] * k, d ? t[mD1] * k : 0.008f, fs); v.e2.setTimes (t[mA2] * k, t[mD2] * k, d ? t[mD2] * k : 0.008f, fs); }
        else if (model == poly) { const float a = polyAttack (t[jA]) * k, d = polyDecay (t[jD]) * k, r = std::max (0.004f, polyDecay (t[jR])) * k; v.e1.setTimes (a, d, r, fs); v.e2.setTimes (0.001f, 1.f, 0.004f, fs); }
        else { v.e1.setTimes (t[pA1] * k, t[pD1] * k, std::max (0.004f, t[pR1]) * k, fs); v.e2.setTimes (t[pA2] * k, t[pD2] * k, std::max (0.004f, t[pR2]) * k, fs); }
    }
    bool finished (Voice& v, float level) { if (v.gate || level > 5e-5f) return false; v.active = false; v.e1 = v.e2 = {}; return true; }
    float basePitch (const Voice& v) const { return v.pitch + 0.01f * global[gTune] + bender * global[gBend] + v.unison; }
    float hzToInc (float semis) const { return 440.f / fsv * pow2 ((semis - 69.f) / 12.f); }
    float cutToG (float octaves) const { return tanFast (3.14159265f * std::min (std::min (21000.f, 0.42f * fsv), std::max (10.f, 10.f * pow2 (octaves))) / fsv); }
    // El caracter de los tres analogicos (el FM era digital: solo lleva una saturacion suave a la salida)
    void envejecer (Voice& v) const { for (int i = 0; i < 3; ++i) { v.o[i].curva = analogico ? 0.25f + 0.1f * v.offTune[2 - i] : 0.f; v.o[i].tiembla = analogico ? 0.001f : 0.f; } for (int i = 0; i < 2; ++i) { v.doble[i].curva = v.o[1 - i].curva; v.doble[i].tiembla = v.o[0].tiembla; } }
    float abrir (float octavas, float resonancia) const { return analogico ? octavas + 0.8f * (1.f - resonancia) * clamp01 ((octavas - 3.f) / 3.f) : octavas; } // mas abierto, salvo donde el sonido es oscuro o silba a proposito
    float calor (Voice& v, float x, float d, float nivel) const { x = satura (x, d) * nivel; v.continua += (x - v.continua) * 6.2831853f * 12.f / fsv; return x - v.continua; }
    float copia (const Voice& v) const { return analogico && ! oneNote() ? (v.note < 48 ? 0.5f : 1.f) * kCopia : 0.f; } // en los graves la mitad; en Unison o Solo, ninguna
    float touch (const Voice& v) const { return 1.f - global[gVel] * (1.f - v.vel); }
    // Rampas de un tramo: valor inicial y paso por submuestra
    struct Ramp { float v, d; Ramp (float a, float b, int n) : v (a), d ((b - a) / (float) n) {} float next() { return v += d; } };
    void sides (const Voice& v, float& gl, float& gr) const { const float p = count() == 1 ? 0.f : v.pan * global[gSpread] * 0.7f; gl = 1.f - std::max (0.f, p); gr = 1.f + std::min (0.f, p); }
    static float octaveOf (float option) { static const float o[] = { -60.f, -24.f, -12.f, 0.f, 12.f, 24.f }; return o[(int) option]; }

    void playMini (Voice& v, float* l, float* r, int n)
    {
        const float* q = now[mini];
        float e2[kChunk];
        for (int i = 0; i < n; ++i) { v.e1.tick (q[mS1]); e2[i] = v.e2.tick (q[mS2]); }
        if (finished (v, v.e2.v)) return;
        const float var = global[gVar] * (analogico ? 0.12f : 0.05f), base = basePitch (v); envejecer (v);
        const bool follow3 = q[mK3] > 0.5f;
        const float want[3] = { hzToInc (base + octaveOf (q[mR1]) + var * (v.offTune[0] + v.drift)), hzToInc (base + octaveOf (q[mR2]) + q[mF2] + var * (v.offTune[1] - v.drift)),
                                hzToInc ((follow3 ? base + var * v.offTune[2] : 60.f) + octaveOf (q[mR3]) + (follow3 ? 1.f : 3.f) * q[mF3]) };   // sin teclas, la perilla abarca mas, como en el original
        static const float follow[] = { 0.f, 0.3333f, 0.6667f, 1.f };
        const float g1 = cutToG (abrir (11.f * q[mCut] + 5.f * q[mCon] * v.e1.v + follow[(int) q[mKey]] * (v.pitch - 60.f) / 12.f + 0.12f * global[gVar] * v.offCut, q[mRes]));
        if (v.fresh) { for (int i = 0; i < 3; ++i) v.inc[i] = want[i]; v.g = g1; }
        const int m = n * over;
        Ramp i1 (v.inc[0], want[0], m), i2 (v.inc[1], want[1], m), i3 (v.inc[2], want[2], m), g (v.g, g1, m);
        Osc::Waves w[3]; float pw[3];
        for (int i = 0; i < 3; ++i)
        {
            const int s = (int) q[i == 0 ? mW1 : i == 1 ? mW2 : mW3];
            pw[i] = s == 4 ? 0.3f : s == 5 ? 0.14f : 0.5f; if (analogico) pw[i] += 0.01f * v.offTune[i];
            if (s == 0) w[i].tri = 1.f; else if (s == 1) { if (i == 2) w[i].saw = -1.f; else { w[i].tri = 0.6f; w[i].saw = 0.4f; } } else if (s == 2) w[i].saw = 1.f; else w[i].pulse = 0.9f;
        }
        const float hand = clamp01 (q[mWheel] + wheel), depth = hand * hand;
        const float toPitch = q[mOscMod] > 0.5f ? depth * 0.4f : 0.f, toCut = q[mFiltMod] > 0.5f ? depth * 3.f : 0.f;
        const bool mod = toPitch + toCut > 1e-6f, use2 = q[mV2] > 1e-4f, use3 = mod || q[mV3] > 1e-4f, noisy = q[mNoise] > 1e-4f || (mod && q[mMix] > 1e-4f);
        const float k = 4.25f * q[mRes], feed = 0.9f * q[mFeed], level = 0.62f * (1.f + 0.22f * k) * touch (v) * std::pow (10.f, 0.05f * q[mLev]), top = tanFast (3.14159265f * 0.42f);
        for (int i = 0, j = 0; i < n; ++i) for (int s = 0; s < over; ++s, ++j)
        {
            const float hiss = noisy ? (q[mPink] > 0.5f ? 1.4f * v.n.pink() : 0.8f * v.n.next()) : 0.f;
            const float c = use3 ? v.o[2].tick (w[2], i3.next(), pw[2]) : 0.f;
            float up = 1.f, gg = g.next();
            if (mod) { const float x = c + q[mMix] * (hiss - c); if (toPitch > 0.f) up = pow2 (toPitch * x); if (toCut > 0.f) gg = std::min (top, gg * pow2 (toCut * x)); }
            const float a = v.o[0].tick (w[0], i1.next() * up, pw[0]), b = use2 ? v.o[1].tick (w[1], i2.next() * up, pw[1]) : 0.f;
            float x = 0.42f * (q[mV1] * a + q[mV2] * b + q[mV3] * c + q[mNoise] * hiss);
            if (feed > 1e-4f) x += feed * v.last;
            if (analogico) x = satura (x, 1.6f) * 0.625f;
            const float y = v.ladder.tick (x, gg, k);
            const float amp = y * e2[i];
            v.last = amp * 2.f * satRatio (2.f * amp);
            const float out = level * (analogico ? calor (v, y, 3.5f, 0.36f) * e2[i] : amp);
            l[j] += out; r[j] += out;
        }
        for (int i = 0; i < 3; ++i) v.inc[i] = want[i];
        v.g = g1;
    }

    void playPoly (Voice& v, float* l, float* r, int n)
    {
        const float* q = now[poly];
        float amp[kChunk];
        const bool gateOnly = q[jVca] > 0.5f;
        for (int i = 0; i < n; ++i) { const float a = v.e1.tick (q[jS]), b = v.e2.tick (1.f); amp[i] = gateOnly ? b : a; }
        if (finished (v, gateOnly ? v.e2.v : v.e1.v)) return;
        const float hand = clamp01 (q[jWheel] + wheel), deep = q[jLfo] * q[jLfo] * 4.f + hand * hand;
        const float raw = 1.f - 4.f * std::abs (lfoPhase - 0.5f);
        // Un solo oscilador por voz, contado por un reloj: no se desafina
        envejecer (v); const float var = analogico ? 0.06f * global[gVar] : 0.f;
        const float want = hzToInc (basePitch (v) + var * (v.offTune[0] + v.drift) + 12.f * (q[jRange] - 1.f) + q[jLfo] * q[jLfo] * 4.f * lfo + (deep - q[jLfo] * q[jLfo] * 4.f) * raw * 0.6f);
        const int src = (int) q[jPwmSrc];
        const float pw = 0.5f - 0.45f * q[jPwm] * (src == 1 ? 1.f : src == 0 ? 0.5f + 0.5f * lfo : v.e1.v);
        const float g1 = cutToG (abrir (11.f * q[jCut] + (q[jPol] > 0.5f ? -10.f : 10.f) * q[jEnv] * v.e1.v + 3.5f * q[jLfoF] * q[jLfoF] * lfo + q[jKey] * (v.pitch - 60.f) / 12.f + 0.1f * global[gVar] * v.offCut, q[jRes]));
        if (v.fresh) { v.inc[0] = want; v.pw[0] = pw; v.g = g1; }
        const int m = n * over;
        Ramp inc (v.inc[0], want, m), wide (v.pw[0], pw, m), g (v.g, g1, m);
        Osc::Waves w; w.saw = q[jSaw] > 0.5f ? 0.9f : 0.f; w.pulse = q[jPulse] > 0.5f ? 0.75f : 0.f; w.sub = 0.85f * q[jSub];
        Osc::Waves w2 = w; w2.sub = 0; const float cop = copia (v), aparte = pow2 ((0.045f + var * (v.offTune[1] - v.drift)) / 12.f); // el sub, solo en el principal: los graves no bailan
        const float k = 4.1f * q[jRes], tone = 1.f - std::exp (-31415.9f / fsv), noise = 1.3f * q[jNoise];
        const float level = 0.55f * touch (v) * (count() > 1 && oneNote() ? 0.4f : 1.f) * std::pow (10.f, 0.05f * q[jLev]);
        float gl, gr; sides (v, gl, gr); gl *= level; gr *= level;
        for (int i = 0, j = 0; i < n; ++i) for (int s = 0; s < over; ++s, ++j)
        {
            const float paso = inc.next(), ancho = wide.next(); float x = v.o[0].tick (w, paso, ancho); if (cop > 0.f) x += cop * v.doble[0].tick (w2, paso * aparte, ancho);
            if (noise > 1e-4f) { v.hiss += tone * (v.n.next() - v.hiss); x += noise * v.hiss; }
            const float y = (analogico ? calor (v, v.ota.tick (satura (0.32f * x, 2.5f) * 0.4f, g.next(), k, 1.f, 0.35f), 4.75f, 0.27f) : v.ota.tick (0.32f * x, g.next(), k, 1.f, 0.35f)) * amp[i];
            l[j] += gl * y; r[j] += gr * y;
        }
        v.inc[0] = want; v.pw[0] = pw; v.g = g1;
    }

    void playFive (Voice& v, float* l, float* r, int n)
    {
        const float* q = now[five];
        float e2[kChunk];
        for (int i = 0; i < n; ++i) { v.e1.tick (q[pS1]); e2[i] = v.e2.tick (q[pS2]); }
        if (finished (v, v.e2.v)) return;
        envejecer (v); const float var = (analogico ? 0.12f : 0.05f) * global[gVar], base = basePitch (v), hand = clamp01 (q[pWheel] + wheel), wm = hand * hand * (lfo + q[pMix] * (v.n.pink() - lfo));
        const float env = q[pxEnv] * q[pxEnv] * v.e1.v, osc = q[pxOsc] * q[pxOsc];
        const bool toA = q[pxFreq] > 0.5f, toPw = q[pxPw] > 0.5f, toCut = q[pxCut] > 0.5f, low = q[pLowB] > 0.5f, keyed = q[pKeyB] > 0.5f;
        const float incA = hzToInc (base + q[pTuneA] + (q[pwA] > 0.5f ? 7.f * wm : 0.f) + (toA ? 48.f * env : 0.f) + var * (v.offTune[0] + v.drift));
        const float semisB = (keyed ? base : 60.f) + q[pTuneB] + 0.01f * q[pFineB] + (q[pwB] > 0.5f ? 7.f * wm : 0.f) + var * (v.offTune[1] - v.drift);
        const float incB = hzToInc (semisB - (low ? 72.f : 0.f));
        const float swing = q[pwPw] > 0.5f ? 0.45f * wm : 0.f;
        auto width = [] (float x) { return std::min (0.97f, std::max (0.03f, x)); };
        const float pwA = width (0.04f + 0.92f * q[pPwA] + swing + (toPw ? 0.45f * env : 0.f)), pwB = width (0.04f + 0.92f * q[pPwB] + swing);
        const float g1 = cutToG (abrir (11.f * q[pCut] + 10.f * q[pEnv] * v.e1.v + (q[pwCut] > 0.5f ? 4.f * wm : 0.f) + (toCut ? 6.f * env : 0.f) + 0.5f * q[pKey] * (v.pitch - 60.f) / 12.f + 0.15f * global[gVar] * v.offCut, q[pRes]));
        if (v.fresh) { v.inc[0] = incA; v.inc[1] = incB; v.pw[0] = pwA; v.pw[1] = pwB; v.g = g1; }
        const int m = n * over;
        Ramp ia (v.inc[0], incA, m), ib (v.inc[1], incB, m), wa (v.pw[0], pwA, m), wb (v.pw[1], pwB, m), g (v.g, g1, m);
        Osc::Waves a, b;
        a.saw = q[pSawA] > 0.5f ? 0.9f : 0.f; a.pulse = q[pPulA] > 0.5f ? 0.75f : 0.f;
        b.saw = q[pSawB] > 0.5f ? 0.9f : 0.f; b.tri = q[pTriB] > 0.5f ? 1.f : 0.f; b.pulse = q[pPulB] > 0.5f ? 0.75f : 0.f;
        const bool cross = osc > 1e-6f && (toA || toPw || toCut), sync = q[pSync] > 0.5f, useB = cross || sync || q[pVb] > 1e-4f, old = q[pRev] < 0.5f;
        const float cop = cross || sync ? 0.f : copia (v), copB = low || ! keyed ? 0.f : cop, bajaA = pow2 ((-0.035f + 0.4f * var * (v.offTune[2] - v.drift)) / 12.f), subeB = pow2 ((0.035f + 0.4f * var * (v.offTune[2] + v.drift)) / 12.f);
        const float fmA = toA ? 3.f * osc : 0.f, fmPw = toPw ? 0.45f * osc : 0.f, fmCut = toCut ? 4.f * osc : 0.f, top = tanFast (3.14159265f * 0.42f);
        const float k = (old ? 4.f : 4.1f) * q[pRes], drive = old ? 1.7f : 0.9f, keep = old ? 0.3f : 0.15f, noise = 0.7f * q[pNoise];
        const float level = 0.55f * touch (v) * (oneNote() ? 0.4f : 1.f) * std::pow (10.f, 0.05f * q[pLev]);
        float gl, gr; sides (v, gl, gr); gl *= level; gr *= level;
        for (int i = 0, j = 0; i < n; ++i) for (int s = 0; s < over; ++s, ++j)
        {
            const float pasoB = ib.next(), anchoB = wb.next(); float y = useB ? v.o[1].tick (b, pasoB, anchoB) : 0.f; if (useB && copB > 0.f) y += copB * v.doble[1].tick (b, pasoB * subeB, anchoB);
            float inc = ia.next(), pw = wa.next(), gg = g.next();
            if (cross) { if (fmA > 0.f) inc *= pow2 (fmA * y); if (fmPw > 0.f) pw = width (pw + fmPw * y); if (fmCut > 0.f) gg = std::min (top, gg * pow2 (fmCut * y)); }
            float x = v.o[0].tick (a, inc, pw, sync ? v.o[1].wrapAgo : -1.f); if (cop > 0.f) x += cop * v.doble[0].tick (a, inc * bajaA, pw);
            float in = q[pVa] * x + q[pVb] * y;
            if (noise > 1e-4f) in += noise * v.n.next();
            const float out = (analogico ? calor (v, v.ota.tick (satura (0.32f * in, 2.5f) * 0.4f, gg, k, drive, keep), 4.75f, 0.27f) : v.ota.tick (0.32f * in, gg, k, drive, keep)) * e2[i];
            l[j] += gl * out; r[j] += gr * out;
        }
        v.inc[0] = incA; v.inc[1] = incB; v.pw[0] = pwA; v.pw[1] = pwB; v.g = g1;
    }

    //== FM
    static float fmBend (int level)
    {
        static const signed char t[100] = { -128, -116, -104, -95, -85, -76, -68, -61, -56, -52, -49, -46, -43, -41, -39, -37, -35, -33, -32, -31, -30, -29, -28, -27, -26, -25, -24, -23, -22, -21, -20, -19, -18, -17,
            -16, -15, -14, -13, -12, -11, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
            38, 40, 43, 46, 49, 53, 58, 65, 73, 82, 92, 103, 115, 127 };
        return (float) t[level] / 32.f;
    }
    static float fmBendRate (int rate)
    {
        static const unsigned char t[100] = { 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 16, 16, 17, 18, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 30, 31, 33, 34, 36, 37, 38, 39,
            41, 42, 44, 46, 47, 49, 51, 53, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 79, 82, 85, 88, 91, 94, 98, 102, 106, 110, 115, 120, 125, 130, 135, 141, 147, 153, 159, 165, 171, 178, 185, 193, 202, 211, 232, 243, 254, 255 };
        return (float) t[rate] / 21.3f;
    }
    void prepareFm()
    {
        for (int i = 0; i < 6; ++i)
        {
            const float* o = now[fm] + opIndex (i, 0);
            const int crs = (int) o[oCoarse];
            if (o[oMode] > 0.5f) opHz[i] = std::pow (10.f, (float) (crs & 3) + 0.01f * o[oFine]) * pow2 (0.0008f * std::max (0.f, o[oDet]));
            else { opHz[i] = 0; opLog[i] = std::log2 ((crs == 0 ? 0.5f : (float) crs) * (1.f + 0.01f * o[oFine])) + 0.0007514f * o[oDet]; }
        }
    }
    void playFm (Voice& v, float* l, float* r, int n)
    {
        const float* q = now[fm];
        const float len = (float) n / fs;
        // Envolvente de tono
        if (v.bendStage < 3 || (v.bendStage == 3 && ! v.gate))
        {
            const float goal = fmBend ((int) q[dPL1 + v.bendStage]), d = fmBendRate ((int) q[dPR1 + v.bendStage]) * len;
            if (std::abs (goal - v.bend) <= d) { v.bend = goal; ++v.bendStage; } else v.bend += goal > v.bend ? d : -d;
        }
        float ease = 1.f;
        if (const int delay = (int) q[dDelay]; delay > 0)
        {
            const int a = 99 - delay, s = (16 + (a & 15)) << (1 + (a >> 4));
            ease = clamp01 ((v.time - 85.25f / (float) s) * (float) std::max (128, s & 0xff80) / 85.25f);
        }
        static const float sens[] = { 0, 10, 20, 33, 55, 92, 153, 255 }, dip[] = { 0.f, 0.26f, 0.43f, 1.f };
        const float hand = clamp01 (q[dWheel] + wheel);
        const float octave = (basePitch (v) + q[dTrans] - 69.f + 0.01f * global[gVar] * v.offTune[0]) / 12.f + v.bend + lfo * (ease * q[dPmd] * 2.578f / 256.f * sens[(int) q[dPms]] / 256.f + 0.04f * hand * hand);
        const int alg = std::min (31, std::max (0, (int) q[dAlg] - 1)), feedback = (int) q[dFb], m = n * over;
        const float low = 440.f * pow2 (octave) / fsv * 4294967296.f;

        float a0[6], a1[6]; uint32_t inc[6];
        bool alive = false;
        for (int i = 0; i < 6; ++i)
        {
            const float* o = q + opIndex (i, 0);
            auto& op = v.op[i];
            a0[i] = op.amp;
            op.run (o, v.note + (int) q[dTrans], v.velocity, v.gate, len, dip[(int) o[oAms]] * q[dAmd] / 99.f * ease * (0.5f - 0.5f * lfo) * 1536.f);
            a1[i] = op.amp;
            if (isCarrier (alg, i)) alive |= op.amp > 0.f || a0[i] > 0.f || op.stage < 3;
            inc[i] = (uint32_t) std::min (2.0e9f, opHz[i] > 0.f ? opHz[i] / fsv * 4294967296.f : low * pow2 (opLog[i]));
        }
        if (! v.gate && ! alive) { v.active = false; return; }

        float bus[3][2 * kChunk] {}; // a cero los tres: 0 * basura puede no ser un numero
        const auto& sine = sines();
        const float loop = feedback > 0 ? 0.5f * pow2 ((float) (feedback - 8)) : 0.f;
        const auto* flags = kAlgorithms[alg];
        // En los algoritmos 4 y 6 la realimentacion pasa por varios operadores: hay que ir muestra a muestra
        const bool wideLoop = (alg == 3 || alg == 5) && feedback > 0;
        const int step = wideLoop ? 1 : m;
        for (int at = 0; at < m; at += step)
        {
            bool has[3] = { true, false, false };
            const float before = loop * (v.back[0] + v.back[1]);
            for (int k = 0; k < 6; ++k)
            {
                const int i = 5 - k, f = flags[k], in = (f >> 4) & 3, out = f & 3;
                auto& op = v.op[i];
                const bool add = (f & 4) != 0 && has[out], quiet = a0[i] <= 0.f && a1[i] <= 0.f;
                if (quiet) { op.phase += inc[i] * (uint32_t) step; if ((f & 4) == 0) has[out] = false; if ((f & 128) != 0) v.back[0] = v.back[1] = 0; continue; }
                const float da = (a1[i] - a0[i]) / (float) m;
                float a = a0[i] + da * (float) at;
                float* y = bus[out] + at;
                uint32_t p = op.phase; const uint32_t dp = inc[i];
                const float keep = add ? 1.f : 0.f;   // el carril de entrada puede ser el mismo que el de salida
                float s = 0.f;
                if ((f & 0xc0) == 0xc0 && feedback > 0)
                {
                    float y0 = v.back[0], y1 = v.back[1];
                    for (int j = 0; j < step; ++j, p += dp) { a += da; s = a * sine.at (p + turns (loop * (y0 + y1))); y0 = y1; y1 = s; y[j] = keep * y[j] + s; }
                    v.back[0] = y0; v.back[1] = y1;
                }
                else if (wideLoop && (f & 64) != 0) { a += da; s = a * sine.at (p + turns (before)); y[0] = keep * y[0] + s; p += dp; }
                else if (in > 0 && has[in]) { const float* x = bus[in] + at; for (int j = 0; j < step; ++j, p += dp) { a += da; s = a * sine.at (p + turns (x[j])); y[j] = keep * y[j] + s; } }
                else for (int j = 0; j < step; ++j, p += dp) { a += da; s = a * sine.at (p); y[j] = keep * y[j] + s; }
                if (wideLoop && (f & 128) != 0) { v.back[0] = v.back[1]; v.back[1] = s; }
                op.phase = p; has[out] = true;
            }
        }
        const float level = 0.13f / std::sqrt ((float) carriers (alg)) * std::pow (10.f, 0.05f * q[dLev]);
        float gl, gr; sides (v, gl, gr); gl *= level; gr *= level;
        if (analogico) { const float baja = 1.f / std::sqrt ((float) carriers (alg)); for (int j = 0; j < m; ++j) bus[0][j] = calor (v, bus[0][j] * baja, 0.35f, 3.f / baja); }
        for (int j = 0; j < m; ++j) { l[j] += gl * bus[0][j]; r[j] += gr * bus[0][j]; }
    }
};
}
