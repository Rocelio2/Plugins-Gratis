#pragma once
// Motor: pulsos, ondas de 32 puntos, ruido de registro, FM de cuatro operadores, muestras y bateria,
// con los trucos de los programadores (arpegios, barridos, eco en otro canal) y la salida de cada consola. Sin JUCE.
#include "Tables.h"
#include <cstdint>
#include <xmmintrin.h>

namespace sr
{
static const int kVoices = 16, kBlock = 32;
struct Rand { uint32_t s = 0x9E3779B9u; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * 4.6566129e-10f; } };
inline float clamp01 (float x) { return std::min (1.f, std::max (0.f, x)); }
inline float fromDb (float d) { return std::pow (10.f, 0.05f * d); }
inline float satRatio (float x) { const float q = std::min (x * x, 40.f); return (27.f + q) / (27.f + 9.f * q); } // tanh(x)/x
inline float softTop (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.f), x); }

// Lee una onda a la frecuencia pedida (inc = ciclos por muestra) con los armonicos que caben
struct Reader
{
    const float* t = nullptr;
    void aim (const Table& table, float inc) { int l = 0; float top = 512.f * std::abs (inc); while (top > 0.45f && l < kLevels - 1) { top *= 0.5f; ++l; } t = table.level (l); }
    float at (double p) const { const double x = (p - std::floor (p)) * kSize; const int i = (int) x; const float f = (float) (x - i); return t[i] + f * (t[i + 1] - t[i]); }
};
// Registro de desplazamiento de las consolas de 8 bits, promediado dentro de cada muestra
struct Shift
{
    uint32_t s = 1; float left = 1;
    float out() const { return s & 1 ? -1.f : 1.f; }
    void clock (int tap, int top) { const uint32_t b = (s ^ (s >> tap)) & 1; s = (s >> 1) | (b << top); if (s == 0) s = 1; }
    float run (float clocks, int tap, int top)
    {
        clocks = std::min (clocks, 64.f);
        if (clocks <= 0) return 0;
        float sum = 0, todo = clocks;
        while (todo >= left) { sum += left * out(); todo -= left; left = 1; clock (tap, top); }
        sum += todo * out(); left -= todo;
        return sum / clocks;
    }
};
struct Halver // de doble frecuencia a la normal, para la FM
{
    static const int kTaps = 47; float fir[kTaps], line[2 * kTaps] {}; int at = 0;
    static double bessel (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0 * k * k); s += t; } return s; }
    Halver()
    {
        double sum = 0;
        for (int i = 0; i < kTaps; ++i) { const double x = i - (kTaps - 1) * 0.5, a = 2.0 * x / (kTaps - 1), w = bessel (7.5 * std::sqrt (std::max (0.0, 1.0 - a * a))) / bessel (7.5); fir[i] = (float) (w * (x == 0 ? 0.45 : std::sin (1.4137167 * x) / (3.14159265 * x))); sum += fir[i]; }
        for (auto& f : fir) f = (float) (f / sum);
    }
    void clear() { std::fill (std::begin (line), std::end (line), 0.f); }
    float run (float a, float b) { push (a); push (b); float y = 0; for (int i = 0; i < kTaps; ++i) y += fir[i] * line[at + i]; return y; }
    void push (float x) { line[at] = line[at + kTaps] = x; at = at + 1 == kTaps ? 0 : at + 1; }
};
struct Svf { float a = 0, b = 0; void clear() { a = b = 0; } float low (float x, float g, float k) { const float n = 1.f / (1.f + g * (g + k)), v3 = x - b, v1 = n * (a + g * v3), v2 = b + g * v1; a = 2 * v1 - a; b = 2 * v2 - b; return v2; } };

struct Voice
{
    enum Stage { off, attack, decay, release };
    int note = -1, stage = off, drum = -1; bool held = false, pedal = false; unsigned born = 0;
    float vel = 0, pitch = 60, goal = 60, env = 0, loud = 0, age = 0, sweep = 0, pan = 0, held16 = 0, off_ = 0;
    double phase = 0, phase2 = 0, phase3 = 0; double op[4] {}; float last = 0, last2 = 0, bite = 0;
    Shift shift; Svf filter; Halver half;
    int newNote = -1; float newVel = 0;     // nota que espera a que esta voz se apague
    void clear() { note = newNote = drum = -1; stage = off; held = pedal = false; env = loud = held16 = 0; last = last2 = 0; filter.clear(); half.clear(); }
};

class Engine
{
public:
    float target[kParams] {};
    Engine() : tables (bank()) { for (int i = 0; i < kParams; ++i) target[i] = defs[i].def; prepare (48000); }

    void prepare (double rate)
    {
        fs = (float) rate;
        for (int i = 0; i < kParams; ++i) now[i] = target[i];
        delay.assign ((size_t) (0.7f * fs) * 2 + 8, 0.f);
        const int sizes[4] = { 1423, 1777, 2137, 2473 }; for (int i = 0; i < 4; ++i) hall[i].assign ((size_t) ((float) sizes[i] * fs / 48000.f) + 1, 0.f);
        panic(); left = 0; bendNow = bendGoal; era = pick (pEra); fade = 1; rest = 1e9f;
    }
    int sounding() const { int n = 0; for (auto& v : voices) n += v.stage != Voice::off; return n; }

    void noteOn (int note, float vel)
    {
        rest = 0;
        const int keys = pick (pKeys); const bool drums = pick (pSrc) == srcDrums;
        if (heldCount < 32) heldNotes[heldCount++] = note;
        if (keys > 0 && ! drums)
        {
            auto& v = voices[0];
            if (v.held && v.newNote >= 0) { v.newNote = note; return; }
            if (keys == 2 && v.held && v.stage != Voice::off) return;           // el arpegio recorre lo que este pisado
            if (v.held && v.stage != Voice::off && v.stage != Voice::release) { v.goal = (float) note; v.note = note; if (target[pGlide] < 0.012f) v.pitch = v.goal; return; }
            give (v, note, vel); return;
        }
        Voice* best = nullptr; float cost = 1e9f;
        for (auto& v : voices) { const float c = v.stage == Voice::off ? -1.f : (v.note == note ? 0.f : 1.f) + (v.stage == Voice::release ? 1.f : 3.f) + v.loud - 1e-6f * (float) (clockNote - v.born); if (c < cost) { cost = c; best = &v; } }
        give (*best, note, vel);
    }
    void noteOff (int note)
    {
        for (int i = 0; i < heldCount; ++i) if (heldNotes[i] == note) { for (int k = i; k + 1 < heldCount; ++k) heldNotes[k] = heldNotes[k + 1]; --heldCount; break; }
        if (pick (pKeys) > 0 && heldCount > 0 && pick (pSrc) != srcDrums) { auto& v = voices[0]; if (pick (pKeys) == 1 && v.held) { v.note = heldNotes[heldCount - 1]; v.goal = (float) v.note; if (target[pGlide] < 0.012f) v.pitch = v.goal; } if (v.held) return; }
        for (auto& v : voices) if (v.held && (v.newNote >= 0 ? v.newNote : v.note) == note) { v.held = false; if (sustain) v.pedal = true; else let (v); }
        if (heldCount == 0) for (auto& v : voices) if (v.held) { v.held = false; if (sustain) v.pedal = true; else let (v); }
    }
    void setSustain (bool on) { sustain = on; if (! on) for (auto& v : voices) if (v.pedal) { v.pedal = false; if (! v.held) let (v); } }
    void bend (float x) { bendGoal = x; }
    void modWheel (float x) { wheel = x; }
    void releaseAll() { heldCount = 0; sustain = false; for (auto& v : voices) if (v.stage != Voice::off) { v.held = v.pedal = false; let (v); } }
    void panic()
    {
        heldCount = 0; sustain = false; for (auto& v : voices) v.clear();
        std::fill (delay.begin(), delay.end(), 0.f); for (auto& h : hall) std::fill (h.begin(), h.end(), 0.f);
        for (auto& c : ch) c = {}; rest = 1e9f; wornDc[0] = wornDc[1] = follow = 0; hallLow[0] = hallLow[1] = hallLow[2] = hallLow[3] = 0;
    }

    void render (float* l, float* r, int count)
    {
        const unsigned mode = _mm_getcsr(); _mm_setcsr (mode | 0x8040);
        while (count > 0)
        {
            if (left == 0) { control(); left = kBlock; }
            const int n = std::min (count, left);
            std::fill (l, l + n, 0.f); std::fill (r, r + n, 0.f);
            bool any = false;
            for (auto& v : voices) if (v.stage != Voice::off) { any = true; play (v, l, r, n); }
            rest = any ? 0.f : rest + (float) n / fs;
            if (rest < tail) { finish (l, r, n); clean = false; }
            else if (! clean) { for (auto& c : ch) c = {}; std::fill (delay.begin(), delay.end(), 0.f); for (auto& h : hall) std::fill (h.begin(), h.end(), 0.f); clean = true; }
            l += n; r += n; count -= n; left -= n;
        }
        _mm_setcsr (mode);
    }

private:
    int pick (int p) const { return (int) (target[p] + 0.5f); }
    float slow (float sec) const { return 1.f - std::exp (-(float) kBlock / (sec * fs)); }
    static bool analog (int e) { return e < 3; }
    void let (Voice& v) { if (v.drum < 0) v.stage = Voice::release; }
    void give (Voice& v, int note, float vel)
    {
        v.held = true; v.pedal = false; v.born = ++clockNote;
        if (v.stage == Voice::off || v.loud < 0.002f) begin (v, note, vel); else { v.newNote = note; v.newVel = vel; }
    }
    void begin (Voice& v, int note, float vel)
    {
        const bool slides = target[pGlide] > 0.012f && lastNote >= 0;
        v.note = note; v.newNote = -1; v.vel = vel; v.goal = (float) note; v.pitch = slides ? lastPitch : v.goal; lastNote = note; lastPitch = v.goal;
        v.stage = Voice::attack; v.env = 0; v.age = 0; v.bite = 1; v.last = v.last2 = 0; v.held16 = 0; v.filter.clear(); v.half.clear();
        v.phase = 0; v.phase2 = 0.37; v.phase3 = 0.71; v.last2 = 0.19f; if (sounding() <= 1) { arpAt = 0; arpStep = 0; } for (auto& o : v.op) o = 0;
        v.shift.s = 0x4a1f; v.shift.left = 1; side = -side; v.pan = side * (0.4f + 0.6f * std::abs (rng.next()));
        v.off_ = worn.next(); v.drum = -1;
        if (pick (pSrc) == srcDrums) v.drum = drumOf (note);
    }

    // --- Bateria: cada tecla es un golpe hecho con los mismos canales
    struct Drum { float tone, fall, time, toneAmp, noiseClock, noiseAmp, noiseTime; bool metal; };
    static int drumOf (int note)
    {
        switch (note % 24) { case 0: return 0; case 1: return 5; case 2: return 1; case 3: return 6; case 4: return 2; case 5: return 7; case 6: return 3; case 7: return 8; case 8: return 3; case 9: return 9; case 10: return 4; case 11: return 9;
                             case 12: return 0; case 13: return 10; case 14: return 1; case 15: return 11; case 16: return 2; case 17: return 7; case 18: return 3; case 19: return 8; case 20: return 12; case 21: return 9; case 22: return 4; default: return 13; }
    }
    static const Drum& drumAt (int d)
    {
        // tono (Hz), caida del tono (octavas), su duracion, su volumen, reloj del ruido, su volumen, su duracion, metalico
        static const Drum all[] = {
            { 52, 2.6f, 0.16f, 1.1f, 9000, 0.25f, 0.02f, false },   // bombo
            { 185, 0.8f, 0.09f, 0.55f, 26000, 0.8f, 0.14f, false }, // caja
            { 240, 1.2f, 0.06f, 0.6f, 17000, 0.9f, 0.1f, false },   // caja seca
            { 0, 0, 0.03f, 0, 180000, 0.5f, 0.035f, false },        // plato cerrado
            { 0, 0, 0.03f, 0, 150000, 0.5f, 0.22f, false },         // plato abierto
            { 900, 0.6f, 0.03f, 0.6f, 60000, 0.25f, 0.02f, true },  // aro
            { 0, 0, 0.03f, 0, 42000, 0.85f, 0.11f, false },         // palmada
            { 82, 1.f, 0.22f, 1.f, 12000, 0.15f, 0.03f, false }, { 122, 1.f, 0.2f, 1.f, 14000, 0.15f, 0.03f, false }, { 170, 1.f, 0.18f, 0.9f, 16000, 0.15f, 0.03f, false },   // timbales
            { 0, 0, 0.03f, 0, 90000, 0.7f, 0.9f, false },           // plato grande
            { 0, 0, 0.03f, 0, 70000, 0.6f, 0.4f, true },            // metal
            { 660, 0.05f, 0.12f, 0.5f, 100000, 0.1f, 0.02f, true }, // cencerro
            { 40, 3.2f, 0.45f, 0.8f, 5000, 0.9f, 0.7f, false } };   // explosion
        return all[d];
    }

    void control()
    {
        const float k = slow (0.012f);
        for (int i = 0; i < kParams; ++i) { const float d = target[i] - now[i]; if (d != 0.f) now[i] = defs[i].kind == 'c' || defs[i].kind == 'i' || std::abs (d) < 1e-4f * (defs[i].hi - defs[i].lo) ? target[i] : now[i] + k * d; }
        if (era != pick (pEra)) { fade -= 0.15f; if (fade <= 0) { era = pick (pEra); for (auto& c : ch) c = {}; } } else fade = std::min (1.f, fade + 0.15f);
        bendNow += slow (0.006f) * (bendGoal - bendNow); if (std::abs (bendGoal - bendNow) < 1e-4f) bendNow = bendGoal;
        const float dt = (float) kBlock / fs;
        arpAt += now[pArpHz] * dt; if (arpAt >= 1.f) { arpAt -= std::floor (arpAt); ++arpStep; }
        vibAt += now[pVibHz] * dt; vibAt -= std::floor (vibAt);
        for (auto& v : voices)
        {
            if (v.stage == Voice::off) continue;
            v.age += dt;
        }
        const float echoes = now[pEchoF] > 0.01f ? std::log (0.0003f) / std::log (now[pEchoF]) : 1.f;
        tail = 0.3f + (now[pEcho] > 0.001f ? now[pEchoT] * (2.f + echoes) : 0.f) + (now[pRoom] > 0.001f ? 3.f : 0.f);
        out = fromDb (now[pLev] + now[pVol]) * 0.5f;
    }

    // Altura de la voz con arpegio, vibrato, barrido y palanca
    float pitchOf (Voice& v)
    {
        if (v.pitch != v.goal) { v.pitch += slow (0.33f * now[pGlide]) * (v.goal - v.pitch); if (std::abs (v.goal - v.pitch) < 0.01f) v.pitch = v.goal; lastPitch = v.pitch; }
        float p = v.pitch;
        static const int chords[7][4] = { { 0, 0, 0, 1 }, { 0, 4, 7, 3 }, { 0, 3, 7, 3 }, { 0, 12, 0, 2 }, { 0, 5, 7, 3 }, { 0, 4, 10, 3 }, { 0, 7, 12, 3 } };
        const auto& c = chords[pick (pArp)]; p += (float) c[arpStep % (unsigned) c[3]];
        if (pick (pKeys) == 2 && heldCount > 0) { int sorted[32]; std::copy (heldNotes, heldNotes + heldCount, sorted); std::sort (sorted, sorted + heldCount); p += (float) sorted[(int) (arpStep % (unsigned) heldCount)] - v.pitch; }
        const float in = clamp01 ((v.age - now[pVibWait]) / 0.15f);
        p += (now[pVib] * in + 0.4f * wheel) * std::sin (6.2831853f * vibAt);
        p += now[pSweep] * std::exp (-4.f * v.age / now[pSweepT]);
        const float w = now[pWear]; p += w * (0.1f * v.off_ + 0.25f * w * std::sin (v.age * (4.f + v.off_) + 9.f * v.off_)); // ninguna consola vieja afina exacto
        return p + now[pBend] * bendNow + 0.01f * now[pTune];
    }
    float dutyOf (const Voice& v) const
    {
        const float d = now[pDuty];
        switch (pick (pDutyMove))
        {
            case 1: return v.age < 0.034f ? 0.125f : d;                                                      // empieza fino, como un golpe de pua
            case 2: { static const float w[4] = { 0.125f, 0.25f, 0.5f, 0.75f }; return w[(int) (v.age * 15.f) & 3]; }
            case 3: return std::min (0.95f, std::max (0.05f, d + 0.3f * std::sin (6.2831853f * 0.7f * v.age)));
            default: return d;
        }
    }

    void play (Voice& v, float* l, float* r, int n)
    {
        if (v.drum >= 0) { playDrum (v, l, r, n); return; }
        const int src = pick (pSrc), layer = pick (pLayer);
        const float pitch = pitchOf (v), hz = 440.f * std::pow (2.f, (pitch - 69.f) / 12.f), inc = std::min (0.45f, hz / fs);
        const float gain = (1.f - now[pVel] * (1.f - v.vel * v.vel)) * 0.62f;
        const float ca = 1.f - std::exp (-1.4663371f / (now[pA] * fs)), cd = 1.f - std::exp (-4.f / (now[pD] * fs)), cr = 1.f - std::exp (-4.f / ((v.newNote >= 0 ? 0.004f : now[pR]) * fs));
        const float top = now[pS];
        static const float shifts[] = { 0, 0, -12, 12, 7, 0 };
        const float inc2 = std::min (0.45f, inc * std::pow (2.f, (shifts[layer] + 0.01f * now[pDetune]) / 12.f));
        const float mixB = layer == 0 ? 0.f : now[pLayerVol] * (layer == 5 ? clamp01 ((v.age - 0.1f) / 0.01f) : 1.f);
        const float cut = now[pCut] * std::pow (2.f, now[pFenv] * v.env); const bool filtered = now[pCut] < 17900.f || now[pRes] > 0.01f;
        const float g = std::tan (3.14159265f * std::min (0.45f, std::min (cut, 18000.f) / fs)), damp = 1.41f - 1.3f * now[pRes];
        const float wide = 0.7f * now[pWide] * v.pan, gl = std::sqrt (0.5f * (1.f - wide)) * 1.4142f, gr = std::sqrt (0.5f * (1.f + wide)) * 1.4142f;

        Reader a, b, a2, b2; const float duty = dutyOf (v);
        const Table *one = &tables.saw, *two = nullptr; float fresh = 0;
        if (src == srcWave) one = &tables.waves[pick (pWave)];
        if (src == srcInst) { const int in = pick (pInst); one = &tables.bright[in]; two = &tables.dark[in]; static const float times[kInsts] = { 0.12f, 0.2f, 0.3f, 0.05f, 0.35f, 0.25f, 0.06f, 0.05f, 0.3f, 0.12f, 0.07f, 0.12f, 0.05f, 0.09f, 0.25f, 5, 5, 0.06f }; fresh = std::exp (-v.age / times[in]) * (0.35f + 0.65f * v.vel); }
        a.aim (*one, inc); a2.aim (*one, inc2); if (two) { b.aim (*two, inc); b2.aim (*two, inc2); }
        const bool crowd = src == srcInst && (pick (pInst) == 2 || pick (pInst) == 8);  // cuerdas y coro: varios a la vez
        const float inc3 = inc * 0.9955f, incWide = inc * 1.0047f;
        const int tap = pick (pNoise) == 1 ? 6 : 1; const float clocks = pick (pNoise) == 1 ? inc * (era == 2 ? 127.f : 93.f) : inc * 24.f;
        const float breath = src == srcInst ? (pick (pInst) == 6 ? 0.02f : pick (pInst) == 7 ? 0.008f : pick (pInst) == 8 ? 0.01f : 0.f) : 0.f;
        const float bite = src == srcInst ? (pick (pInst) == 10 ? 0.5f : pick (pInst) == 4 || pick (pInst) == 14 ? 0.12f : pick (pInst) == 12 || pick (pInst) == 17 ? 0.2f : 0.f) : 0.f, biteFall = std::exp (-1.f / (0.006f * fs));

        // FM
        float w[4], lv[4];
        const int alg = pick (pAlg) - 1; const float fb = now[pFb] * now[pFb] * 0.55f;
        if (src == srcFm) for (int o = 0; o < 4; ++o)
        {
            const float ratio = now[pR1 + o] < 0.5f ? 0.5f : now[pR1 + o], fall = now[pD1 + o];
            const float t = 0.02f * std::pow (400.f, fall), e = fall > 0.99f ? 1.f : std::exp (-v.age / t), level = now[pL1 + o];
            w[o] = std::min (0.45f, inc * ratio * (o == 0 ? 0.9997f : o == 2 ? 1.0003f : 1.f) * 0.5f);
            // El modulador pierde fuerza en las notas agudas: menos aspereza y nada que se doble
            const bool carrier = o == 3 || (alg == 4 && o == 1) || (alg >= 5 && o > 0) || alg == 7; const float key = carrier ? 1.f : std::min (1.f, 0.12f / std::max (0.001f, w[o] * 2.f));
            lv[o] = level * level * e * key * (carrier ? 1.f : (0.5f + 0.5f * v.vel));
        }
        const float carriers = alg == 7 ? 0.5f : alg >= 5 ? 0.6f : alg == 4 ? 0.7f : 1.f;
        float loudest = 0;
        for (int i = 0; i < n; ++i)
        {
            switch (v.stage)
            {
                case Voice::attack: v.env += ca * (1.3f - v.env); if (v.env >= 1.f) { v.env = 1.f; v.stage = Voice::decay; } break;
                case Voice::decay: v.env += cd * (top - v.env); break;
                default: v.env -= cr * v.env; break;
            }
            float e = v.newNote >= 0 ? v.env -= cr * v.env : v.env;
            if (now[pSteps] > 0.5f) { const float q = std::floor (e * 15.f + 0.5f) / 15.f; v.held16 += stepSlope * (q - v.held16); e = v.held16; }
            float x = 0, y = 0;
            if (src == srcFm)
            {
                float hi[2];
                for (int k = 0; k < 2; ++k) hi[k] = fm (v, alg, w, lv, fb) * carriers;
                x = v.half.run (hi[0], hi[1]) * 0.55f;
                if (mixB > 0.f) y = tables.sine.level (0)[(int) (v.phase2 * kSize)] * 0.4f;
            }
            else if (src == srcNoise) x = 0.6f * v.shift.run (clocks, tap, 14);
            else if (src == srcPulse) { x = a.at (v.phase) - a.at (v.phase + duty); if (mixB > 0.f) y = a2.at (v.phase2) - a2.at (v.phase2 + duty); x *= 0.62f; y *= 0.62f; }
            else
            {
                x = a.at (v.phase); if (two) x = b.at (v.phase) + fresh * (x - b.at (v.phase));
                if (crowd) { x = 0.6f * (x + b.at (v.phase3) + b.at ((double) v.last2)); }
                if (mixB > 0.f) y = two ? b2.at (v.phase2) : a2.at (v.phase2);
                if (breath > 0.f) x += breath * rng.next();
                if (bite > 0.f) { x += bite * v.bite * rng.next(); v.bite *= biteFall; }
            }
            v.phase += inc; if (v.phase >= 1) v.phase -= 1; v.phase2 += inc2; if (v.phase2 >= 1) v.phase2 -= 1; v.phase3 += inc3; if (v.phase3 >= 1) v.phase3 -= 1; v.last2 += incWide; if (v.last2 >= 1) v.last2 -= 1;
            float z = (x + mixB * (layer == 5 ? 0.6f : 1.f) * y) * e * gain;
            if (filtered) z = v.filter.low (z, g, damp);
            l[i] += z * gl; r[i] += z * gr;
        }
        v.loud = loudest = v.env;
        if (v.newNote >= 0 && v.env < 0.003f) { const bool held = v.held; begin (v, v.newNote, v.newVel); v.held = held; if (! held) v.stage = Voice::release; }
        else if ((v.stage == Voice::release || (v.stage == Voice::decay && top < 0.0005f)) && v.env < 0.0003f) { if (v.stage == Voice::decay && v.held) v.held = false; v.clear(); }
    }

    // Cuatro operadores en los ocho montajes habituales; el ultimo siempre suena
    float fm (Voice& v, int alg, const float* w, const float* lv, float fb)
    {
        const float* t = tables.sine.level (0);
        auto wave = [&] (int o, float mod) { double p = v.op[o] + mod; p -= std::floor (p); const double x = p * kSize; const int i = (int) x; const float f = (float) (x - i); v.op[o] += w[o]; if (v.op[o] >= 1) v.op[o] -= 1; return (t[i] + f * (t[i + 1] - t[i])) * lv[o]; };
        const float depth = 1.35f;
        const float a = wave (0, fb * v.last); v.last = 0.5f * (v.last + a);
        float b, c, d;
        switch (alg)
        {
            case 0: b = wave (1, depth * a); c = wave (2, depth * b); return wave (3, depth * c);
            case 1: b = wave (1, 0); c = wave (2, depth * (a + b)); return wave (3, depth * c);
            case 2: b = wave (1, 0); c = wave (2, depth * b); return wave (3, depth * (a + c));
            case 3: b = wave (1, depth * a); c = wave (2, 0); return wave (3, depth * (b + c));
            case 4: b = wave (1, depth * a); c = wave (2, 0); d = wave (3, depth * c); return b + d;
            case 5: b = wave (1, depth * a); c = wave (2, depth * a); d = wave (3, depth * a); return b + c + d;
            case 6: b = wave (1, depth * a); c = wave (2, 0); d = wave (3, 0); return b + c + d;
            default: b = wave (1, 0); c = wave (2, 0); d = wave (3, 0); return a + b + c + d;
        }
    }

    void playDrum (Voice& v, float* l, float* r, int n)
    {
        const Drum& d = drumAt (v.drum);
        const float longer = 0.3f + 1.4f * now[pS], tune = std::pow (2.f, (0.01f * now[pTune] + now[pBend] * bendNow) / 12.f);
        const float fallT = std::exp (-(float) 1 / (d.time * 0.3f * longer * fs)), fallN = std::exp (-1.f / (d.noiseTime * 0.45f * longer * fs));
        const float hz = d.tone * tune * std::pow (2.f, d.fall * std::exp (-v.age / (0.18f * d.time))), inc = std::min (0.4f, hz / fs);
        const float gain = (1.f - now[pVel] * (1.f - v.vel * v.vel)) * 0.85f, clocks = d.noiseClock * tune / fs;
        if (v.stage == Voice::attack) { v.stage = Voice::decay; v.env = 1; v.bite = 1; }
        // Las primeras consolas hacian el bombo con el canal en escalera; las demas, con una muestra redonda
        Reader t; t.aim (era == 1 || era == 2 ? tables.waves[0] : tables.sine, inc);
        const float level = era == 1 || era == 2 ? 1.3f : 0.6f;
        for (int i = 0; i < n; ++i)
        {
            if (v.newNote >= 0) { v.env *= 0.97f; v.bite *= 0.97f; }
            v.held16 += 0.02f * 48000.f / fs * (1.f - v.held16);
            float e = v.env, q = v.bite; if (now[pSteps] > 0.5f) q = std::floor (q * 15.f + 0.5f) / 15.f;
            v.last += 0.25f * (q - v.last);
            const float x = (level * t.at (v.phase) * e * d.toneAmp + 0.55f * v.last * d.noiseAmp * v.shift.run (clocks, d.metal ? 6 : 1, 14)) * gain * std::min (1.f, v.held16 * 4.f);
            v.phase += inc; if (v.phase >= 1) v.phase -= 1;
            v.env *= d.toneAmp > 0 ? fallT : 0.99f; v.bite *= fallN;
            l[i] += x; r[i] += x;
        }
        v.loud = std::max (v.env, v.bite);
        if (v.newNote >= 0 && v.loud < 0.003f) { const bool held = v.held; begin (v, v.newNote, v.newVel); v.held = held; }
        else if (v.loud < 0.0003f) v.clear();
    }

    // --- La consola: muestreo, bits, circuito, eco y sala
    struct Channel { float lp1 = 0, lp2 = 0, hp = 0, hold = 0, count = 0, a[2] {}, b[2] {}, echo = 0, sp1 = 0, sp2 = 0, sp3 = 0, dc = 0; };
    void finish (float* l, float* r, int n)
    {
        const Era& e = eras[era];
        const float grain = now[pGrain], color = now[pColor], bits = e.bits;
        const float high = std::min (0.45f * fs, 19000.f * std::pow (e.highCut / 19000.f, color)), k1 = std::tan (3.14159265f * high / fs), kh = 1.f - std::exp (-6.2831853f * e.lowCut * color / fs);
        const float step = e.rate > 0 ? std::min (1.f, e.rate / fs) : 1.f, hold = step < 1.f ? grain : 0.f, levels = std::pow (2.f, bits - 1.f), dirt = bits > 0 && bits < 14 ? grain : 0.f;
        const float ladder = era == 3 ? 0.012f * grain : 0.f;
        const int speaker = pick (pSpeaker);
        const float sh = 1.f - std::exp (-6.2831853f * (speaker == 1 ? 420.f : 140.f) / fs), sl = 1.f - std::exp (-6.2831853f * (speaker == 1 ? 5200.f : 4200.f) / fs), speak = speaker == 1 ? 1.8f : 1.35f;
        const float echo = now[pEcho], again = now[pEchoF], room = now[pRoom], darkEcho = 1.f - std::exp (-6.2831853f * 4200.f / fs);
        const int size = (int) delay.size() / 2; const float kDelay = 0.0004f * 48000.f / fs;
        const float wear = now[pWear];
        delayNow = delayNow <= 0 ? now[pEchoT] * fs : delayNow;
        float* io[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            delayNow += kDelay * (now[pEchoT] * fs - delayNow);
            float dry[2];
            for (int c = 0; c < 2; ++c)
            {
                auto& h = ch[c]; float x = io[c][i];
                if (hold > 0.f) // escalones del convertidor
                {
                    h.count += step; if (h.count >= 1.f) { h.count -= 1.f; h.hold = x; }
                    x += hold * (h.hold - x);
                }
                if (dirt > 0.f) { const float q = std::floor (x * levels + 0.5f) / levels; x += dirt * (q - x); }
                if (ladder > 0.f) x += ladder * x / (std::abs (x) + 0.01f);
                // Dos polos de graves a agudos segun el circuito
                const float v3 = x - h.b[0], nrm = 1.f / (1.f + k1 * (k1 + 1.41f)), v1 = nrm * (h.a[0] + k1 * v3), v2 = h.b[0] + k1 * v1; h.a[0] = 2 * v1 - h.a[0]; h.b[0] = 2 * v2 - h.b[0];
                x = v2; h.hp += kh * (x - h.hp); x -= h.hp;
                dry[c] = x;
            }
            if (wear > 0.001f) wearOut (dry, wear);
            const float mono = 0.5f * (dry[0] + dry[1]);
            if (echo > 0.001f)
            {
                double at = (double) write - delayNow; while (at < 0) at += size; const int i0 = (int) at % size, i1 = (i0 + 1) % size; const float f = (float) (at - std::floor (at));
                float wet[2]; for (int c = 0; c < 2; ++c) { wet[c] = delay[(size_t) (2 * i0 + c)] + f * (delay[(size_t) (2 * i1 + c)] - delay[(size_t) (2 * i0 + c)]); ch[c].echo += darkEcho * (wet[c] - ch[c].echo); }
                delay[(size_t) (2 * write)] = dry[0] + again * ch[1].echo; delay[(size_t) (2 * write + 1)] = dry[1] + again * ch[0].echo;
                dry[0] += echo * ch[0].echo; dry[1] += echo * ch[1].echo;
            }
            else delay[(size_t) (2 * write)] = delay[(size_t) (2 * write + 1)] = 0.f;
            if (++write >= size) write = 0;
            if (room > 0.001f)
            {
                float o[4], sum = 0; for (int q = 0; q < 4; ++q) { hallAt[q] = hallAt[q] >= (int) hall[q].size() ? 0 : hallAt[q]; o[q] = hall[q][(size_t) hallAt[q]]; hallLow[q] += 0.35f * (o[q] - hallLow[q]); sum += hallLow[q]; }
                for (int q = 0; q < 4; ++q) { hall[q][(size_t) hallAt[q]] = mono * 0.5f + 0.86f * (hallLow[q] - 0.5f * sum); if (++hallAt[q] >= (int) hall[q].size()) hallAt[q] = 0; }
                dry[0] += room * 0.6f * (o[0] + o[2]); dry[1] += room * 0.6f * (o[1] + o[3]);
            }
            gain += 0.02f * (fade - gain);
            for (int c = 0; c < 2; ++c)
            {
                auto& h = ch[c]; float x = dry[c];
                if (speaker > 0) { h.sp1 += sh * (x - h.sp1); x -= h.sp1; h.sp3 += sh * (x - h.sp3); x -= h.sp3; h.sp2 += sl * (x - h.sp2); x = h.sp2 * speak; }
                x = softTop (x * out * gain);
                io[c][i] = std::abs (x) < 1e-7f ? 0.f : x;
            }
        }
    }

    // Una consola gastada: salida que satura mas por un lado, soplo, menos bits y, muy gastada, contactos sucios
    void wearOut (float* x, float w)
    {
        const bool drums = pick (pSrc) == srcDrums; const float heat = fromDb (now[pLev]) * (drums ? 0.5f + 3.f * w : 0.8f + 6.f * w) /* a la bateria, menos: perderia el golpe */, bias = 0.3f, rest0 = bias * satRatio (bias), mix = std::min (1.f, 3.f * w), rough = std::max (0.f, w - 0.4f) / 0.6f;
        if (rough > 0.f && --cutLeft < 0) { cutting = ! cutting && worn.next() > 0.2f; cutLeft = (int) (fs * (cutting ? 0.002f + 0.02f * rough * std::abs (worn.next()) : 0.02f + 0.6f * std::abs (worn.next()) / (0.2f + rough))); }
        contact += 0.02f * ((rough > 0.f && cutting ? 1.f - 0.9f * rough : 1.f) - contact);
        follow += 0.002f * (std::abs (x[0]) + std::abs (x[1]) - follow);
        for (int c = 0; c < 2; ++c)
        {
            const float u = x[c] * heat + bias; float y = (u * satRatio (u) - rest0) * 1.12f / heat;
            y = x[c] + mix * (y - x[c]);
            if (rough > 0.f) { const float steps = heat * std::pow (2.f, 9.f - 5.f * rough); y += rough * (std::floor (y * steps + 0.5f) / steps - y); }
            y = (y + 0.05f * w * w * follow * worn.next()) * contact;
            wornDc[c] += 60.f / fs * (y - wornDc[c]); x[c] = y - wornDc[c];
        }
    }

    const Bank& tables;
    float fs = 48000, now[kParams] {}, out = 1, gain = 1, fade = 1, tail = 1, rest = 0, stepSlope = 0.05f;
    Voice voices[kVoices]; Channel ch[2]; Rand rng, worn { 0x51ED270Bu };
    float contact = 1, follow = 0, wornDc[2] {}; int cutLeft = 0; bool cutting = false;
    std::vector<float> delay, hall[4]; int hallAt[4] {}, write = 0; float hallLow[4] {}, delayNow = 0;
    float arpAt = 0, vibAt = 0, bendNow = 0, bendGoal = 0, wheel = 0, lastPitch = 60, side = 1;
    unsigned arpStep = 0, clockNote = 0;
    int left = 0, era = 1, lastNote = -1, heldNotes[32] {}, heldCount = 0;
    bool sustain = false, clean = false;
};
}
