#pragma once
// Motor del sintetizador: 2 VCO por voz, HPF, VCF de 4 polos con OTA, VCA, 2 envolventes, LFO por capa,
// dos capas, cuatro modos de asignacion y arpegiador. Sin JUCE.
#include "Defs.h"
#include <algorithm>
#include <vector>
#include <cstdint>
#include <cstring>
#include <emmintrin.h>

namespace zeus
{
struct Noise
{
    uint32_t s = 0x9E3779B9u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * 4.6566129e-10f; }
};
// 2^x y tan(x) con la precision de un float y varias veces mas rapidos: se calculan en cada muestra de cada voz
inline float pot2 (float x)
{
    x = std::min (120.f, std::max (-120.f, x)); const int i = (int) (x + 1024.f) - 1024; const float f = x - (float) i;
    const float m = 1.f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * (0.00133336f + f * (0.00015403f + f * 0.00001525f))))));
    const uint32_t b = (uint32_t) (i + 127) << 23; float e; std::memcpy (&e, &b, 4); return m * e;
}
inline float tangente (float x) // de 0 a 1.4
{
    const float q = x * x, s = x * (1.f + q * (-0.16666667f + q * (0.0083333333f + q * (-0.00019841270f + q * 0.0000027557f)))), c = 1.f + q * (-0.5f + q * (0.041666667f + q * (-0.0013888889f + q * (0.0000248016f - q * 0.00000027557f)))); return s / c;
}
inline float satRatio (float x) { const float q = std::min (x * x, 40.f); return (27.f + q) / (27.f + 9.f * q); } // tanh(x)/x
inline float softTop (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.f), x); }

// Oscilador con bordes suavizados (polyBLEP / polyBLAMP), tambien al sincronizar. Sale con una muestra de retraso.
struct Vco
{
    enum Wave { triangle, saw, pulse, sine, noise };
    double phase = 0;
    bool high = true;
    float held = 0, addNow = 0, addHeld = 0, wrapAgo = -1;
    float curva = 0, tiembla = 0, jit = 0; // rampa algo doblada, como la carga de un condensador, y ciclos que no duran todos lo mismo

    float naive (int w, float pw) const
    {
        const float p = (float) phase;
        switch (w)
        {
            case triangle: return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
            case saw:      return 1.f - 2.f * p + curva * (4.f * p * (1.f - p) - 0.6666667f);
            case pulse:    return (high ? 1.f : -1.f) - (2.f * pw - 1.f);
            case sine:     return std::sin (6.2831853f * p);
            default:       return 0.f;
        }
    }
    void step (float h, float d) { addHeld += h * d * d * 0.5f; addNow -= h * (1.f - d) * (1.f - d) * 0.5f; }
    void bend (float s, float d) { const float e = 1.f - d; addHeld += s * d * d * d / 6.f; addNow += s * e * e * e / 6.f; }

    void advance (int w, float inc, float pw, float len, float after)
    {
        const double p0 = phase;
        double p1 = p0 + (double) inc * len;
        auto ago = [&] (double at) { return after + std::min (len, std::max (0.f, (float) ((p1 - at) / inc))); };
        if (w == pulse && high && p1 >= pw) { high = false; step (-2.f, std::min (1.f, ago (pw))); }
        if (w == triangle && p0 < 0.5 && p1 >= 0.5) bend (-8.f * inc, std::min (1.f, ago (0.5)));
        if (p1 >= 1.0)
        {
            const float d = std::min (1.f, ago (1.0));
            wrapAgo = d;
            if (w == saw) { step (2.f, d); bend (8.f * curva * inc, d); }
            if (w == triangle) bend (8.f * inc, d);
            if (w == pulse) { step (2.f, d); high = true; }
            p1 -= 1.0;
            if (w == pulse && p1 >= pw) { high = false; step (-2.f, std::min (1.f, ago (pw))); }
        }
        phase = p1;
    }
    float tick (int w, float inc, float pw, float syncAgo, Noise& n)
    {
        inc = std::min (0.45f, std::max (1e-7f, inc * (1.f + jit)));
        addNow = addHeld = 0; wrapAgo = -1;
        if (syncAgo >= 0.f)
        {
            advance (w, inc, pw, 1.f - syncAgo, syncAgo);
            const float before = naive (w, pw);
            phase = 0; high = true;
            step (naive (w, pw) - before, syncAgo);
            advance (w, inc, pw, syncAgo, 0.f);
        }
        else advance (w, inc, pw, 1.f, 0.f);
        if (tiembla > 0.f && wrapAgo >= 0.f) jit = tiembla * n.next();
        const float out = held + addHeld;
        held = (w == noise ? 2.f * n.next() : naive (w, pw)) + addNow;
        return out;
    }
};

// Curvas de carga de condensador, como el circuito original
struct Envelope
{
    enum Stage { off, attack, decay, release };
    float v = 0;
    Stage stage = off;
    float ca = 1, cd = 1, cr = 1;
    void setTimes (float a, float d, float r, float fs)
    {
        ca = 1.f - std::exp (-1.4663371f / (a * fs));   // llega a 1 justo en el tiempo marcado, apuntando a 1.3
        cd = 1.f - std::exp (-4.f / (d * fs));
        cr = 1.f - std::exp (-4.f / (r * fs));
    }
    float tick (float sustain)
    {
        switch (stage)
        {
            case attack:  v += (1.3f - v) * ca; if (v >= 1.f) { v = 1.f; stage = decay; } break;
            case decay:   v += (sustain - v) * cd; break;
            case release: v -= v * cr; break;
            default: break;
        }
        return v;
    }
};

// Cuatro integradores OTA en cascada; la salida sale del segundo (12 dB) o del cuarto (24 dB)
struct Filter
{
    float s[4] {}, y[4] {}, hp = 0;
    float highpass (float x, float g) { const float v = (x - hp) * g / (1.f + g), lp = v + hp; hp = lp + v; return x - lp; }
    float tick (float in, float g, float k, bool twelve)
    {
        const float r = satRatio (y[3] * 1.2f);
        alignas (16) float G[4], S[4]; // las cuatro etapas a la vez
        {
            const __m128 Y = _mm_loadu_ps (y), P = _mm_move_ss (_mm_shuffle_ps (Y, Y, _MM_SHUFFLE (2, 1, 0, 0)), _mm_set_ss (in - k * r * y[3])), D = _mm_sub_ps (P, Y), q = _mm_min_ps (_mm_mul_ps (D, D), _mm_set1_ps (40.f)), v27 = _mm_set1_ps (27.f), uno = _mm_set1_ps (1.f);
            const __m128 gi = _mm_mul_ps (_mm_set1_ps (g), _mm_div_ps (_mm_add_ps (v27, q), _mm_add_ps (v27, _mm_mul_ps (_mm_set1_ps (9.f), q)))), d = _mm_div_ps (uno, _mm_add_ps (uno, gi)); _mm_store_ps (G, _mm_mul_ps (gi, d)); _mm_store_ps (S, _mm_mul_ps (_mm_loadu_ps (s), d));
        }
        const float g34 = G[3] * G[2], g234 = g34 * G[1];
        const float rest = S[3] + G[3] * S[2] + g34 * S[1] + g234 * S[0];
        float u = (in * (1.f + 0.5f * k) - k * r * rest) / (1.f + k * r * g234 * G[0]);
        for (int i = 0; i < 4; ++i)
        {
            const float v = G[i] * u + S[i];
            s[i] = 2.f * v - s[i];
            y[i] = v; u = v;
        }
        return twelve ? y[1] : y[3];
    }
};

// Saturacion algo distinta por arriba y por abajo: da armonicos pares e impares
inline float satura (float x, float d) { const float u = x * d + 0.22f; return u * satRatio (u) - 0.21689513f; }

struct Voice
{
    Vco o1, o2, g1, g2; // g1 y g2: la copia floja de cada oscilador, un poco desafinada
    Envelope e1, e2;
    Filter f;
    Noise n;
    bool active = false, gate = false, cut = false, used = false;
    int note = 60, part = 0, count = 0;
    uint32_t born = 0;
    float pitch = 60, vel = 1, last2 = 0, unison = 0;
    float offTune1 = 0, offTune2 = 0, offCut = 0, offTime = 0, drift = 0, driftTo = 0, pan = 0, continua = 0;
};

class Engine
{
public:
    float target[2][kLayer], now[2][kLayer], global[kGlobal];
    bool analogico = true; // ondas y mezcla imperfectas, como las de un aparato. Las pruebas lo apagan para medir el motor limpio

    Engine()
    {
        for (int p = 0; p < 2; ++p) for (int i = 0; i < kLayer; ++i) target[p][i] = now[p][i] = layerDefs[i].def;
        for (int i = 0; i < kGlobal; ++i) global[i] = globalDefs[i].def;
        for (int i = 0; i < kVoices; ++i)
        {
            auto& v = voice[i];
            v.n.s = 0x1234567u * (uint32_t) (i + 1) + 977u;
            for (int k = 0; k < 8; ++k) v.n.next();
            v.offTune1 = v.n.next(); v.offTune2 = v.n.next(); v.offCut = v.n.next(); v.offTime = v.n.next();
            v.pan = (i & 1 ? 1.f : -1.f) * (1.f - 0.25f * (float) ((i / 2) % 4));
        }
        // Paso bajo para volver de 2x a la frecuencia del proyecto
        double sum = 0;
        for (int i = 0; i < kTaps; ++i)
        {
            const double x = i - (kTaps - 1) * 0.5, a = 2.0 * x / (kTaps - 1), w = bessel (8.0 * std::sqrt (std::max (0.0, 1.0 - a * a))) / bessel (8.0);
            fir[i] = (float) (w * (x == 0 ? 0.46 : std::sin (3.14159265358979 * 0.46 * x) / (3.14159265358979 * x)));
            sum += fir[i];
        }
        for (int i = 0; i < kTaps; ++i) fir[i] = (float) (fir[i] / sum);
    }

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate; over = sampleRate < 80000.0 ? 2 : 1; fsv = fs * (float) over;
        smooth = 1.f - std::exp (-1.f / (0.004f * fs)); glideWas = hpWas = -1;
        for (auto& l : line) std::fill (std::begin (l), std::end (l), 0.f);
        snap(); panic();
    }
    void snap() { for (int p = 0; p < 2; ++p) for (int i = 0; i < kLayer; ++i) now[p][i] = target[p][i]; }
    // Llamar despues de cambiar target/global: si cambia el reparto de voces, suelta las notas
    void changed()
    {
        const int c = opt (keyMode) | opt (voices) << 2 | opt (arpOn) << 3 | (int) target[0][assign] << 4 | (int) target[1][assign] << 6;
        if (c != config || (opt (keyMode) == 2 && global[splitAt] != lastSplit)) { releaseAll(); config = c; lastSplit = global[splitAt]; }
        for (int p = 0; p < 2; ++p) for (int i = 0; i < kLayer; ++i) if (layerDefs[i].kind == 'c') now[p][i] = target[p][i];
        const bool h = opt (hold) != 0;
        if (h != holdOn) { holdOn = h; pedalMoved(); }
    }

    void noteOn (int note, float vel)
    {
        auto& k = keys[note];
        if (k.dest) drop (note);
        const int mode = opt (keyMode), parts = mode == 0 ? 1 : mode == 1 ? 3 : note >= (int) global[splitAt] ? 1 : 2;
        const bool arp = opt (arpOn) && (mode != 2 || parts == 2);
        k.down = true; k.vel = vel; k.dest = arp ? 4 : parts;
        if (arp) { if (arpKeys++ == 0) { arpStep = -1; if (! locked || arpPhase < 0.12f) arpNow = true; } }
        else playParts (parts, note, vel);
    }
    void noteOff (int note)
    {
        if (! keys[note].dest) return;
        keys[note].down = false;
        if (! (pedal || holdOn)) drop (note);
    }
    void sustain (bool on) { pedal = on; pedalMoved(); }
    void bend (float x) { bender = x; }
    void modWheel (float x) { wheel = x; }
    void releaseAll()
    {
        for (int i = 0; i < 128; ++i) keys[i] = {};
        arpKeys = 0; arpNote = -1; arpNow = false;
        for (int p = 0; p < 2; ++p) held[p].clear();
        for (auto& v : voice) if (v.gate) letGo (v);
    }
    void panic() { releaseAll(); for (auto& v : voice) { v.active = false; v.e1.v = v.e2.v = 0; v.e1.stage = v.e2.stage = Envelope::off; v.f = {}; v.used = false; } }
    // Reloj del proyecto para el arpegiador: position en pasos, o negativo si va libre
    void arpClock (float stepsPerSecond, double position)
    {
        arpHz = stepsPerSecond; locked = position >= 0;
        if (! locked) return;
        const float want = (float) (position - std::floor (position)), d = want - arpPhase;
        if (std::abs (d - std::round (d)) > 0.03f) { if (d < -0.5f) arpNow = arpKeys > 0; arpPhase = want; }
    }

    void process (float& left, float& right)
    {
        runArp();
        for (int p = 0; p < 2; ++p)
        {
            for (int i = 0; i < kLayer; ++i) now[p][i] += (target[p][i] - now[p][i]) * smooth;
            runLfo (p);
        }
        const bool slow = (clock++ & 31) == 0;
        float l[2] {}, r[2] {};
        for (auto& v : voice) if (v.active) render (v, slow, l, r);
        if (over == 1) { left = l[0]; right = r[0]; }
        else
        {
            for (int k = 0; k < 2; ++k)
            {
                line[0][at] = line[0][at + kTaps] = l[k]; line[1][at] = line[1][at + kTaps] = r[k];
                at = at + 1 == kTaps ? 0 : at + 1;
            }
            __m128 a = _mm_setzero_ps(), b = a; const float *x = line[0] + at, *y = line[1] + at; // fir y line llevan un cero de mas para ir de cuatro en cuatro
            for (int i = 0; i < kTaps + 1; i += 4) { const __m128 c = _mm_loadu_ps (fir + i); a = _mm_add_ps (a, _mm_mul_ps (c, _mm_loadu_ps (x + i))); b = _mm_add_ps (b, _mm_mul_ps (c, _mm_loadu_ps (y + i))); }
            alignas (16) float p[4], q[4]; _mm_store_ps (p, a); _mm_store_ps (q, b); left = p[0] + p[1] + p[2] + p[3]; right = q[0] + q[1] + q[2] + q[3];
        }
        if (global[volume] != volumeWas) { volumeWas = global[volume]; volumeTo = std::pow (10.f, volumeWas * 0.05f); } gain += (volumeTo - gain) * smooth;
        if (analogico) { left = salida (left, 0); right = salida (right, 1); }
        left = softTop (left * gain); right = softTop (right * gain);
    }
    int sounding() const { int c = 0; for (auto& v : voice) c += v.active; return c; }
    int gated (int part) const { int c = 0; for (auto& v : voice) c += v.gate && v.part == part; return c; }
    static const int kVoices = 16;
    Voice voice[kVoices];

private:
    float grave[2] {}; static constexpr float kCopia = 0.32f; // -10 dB
    // Devuelve los graves que se come la saturacion, y un poco mas
    float salida (float x, int c) { grave[c] += (x - grave[c]) * 6.2831853f * 140.f / fs; return x + 0.95f * grave[c]; }
    static const int kTaps = 63;
    struct Key { bool down = false; int dest = 0; float vel = 1; };
    struct Lfo { float phase = 0, random = 0, raw = 0, out = 0, time = 0; };
    float fs = 48000, fsv = 96000, smooth = 0.01f, gain = 0.7f, bender = 0, wheel = 0, lastSplit = 60;
    int over = 2, at = 0, config = 0, last[2] { -1, -1 };
    uint32_t clock = 0, births = 0;
    bool pedal = false, holdOn = false;
    float fir[kTaps + 1] {}, line[2][2 * kTaps + 1] {}, volumeWas = -1000, volumeTo = 1, glideWas = -1, glideStep = 1, hpWas = -1, hpTo = 0;
    Key keys[128];
    std::vector<int> held[2] { reserved(), reserved() };
    Lfo lfo[2];
    Noise rnd;
    int arpKeys = 0, arpStep = -1, arpNote = -1, arpParts = 1;
    float arpPhase = 0, arpHz = 8;
    bool arpNow = false, locked = false;

    static std::vector<int> reserved() { std::vector<int> v; v.reserve (256); return v; }
    static double bessel (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0 * k * k); s += t; } return s; }
    int opt (GlobalParam g) const { return (int) (global[g] + 0.5f); }

    void pedalMoved() { if (! (pedal || holdOn)) for (int i = 0; i < 128; ++i) if (keys[i].dest && ! keys[i].down) drop (i); }
    void drop (int note)
    {
        const int d = keys[note].dest;
        keys[note] = {};
        if (d == 4) { if (--arpKeys <= 0) { arpKeys = 0; stopArpNote(); arpNow = false; } }
        else for (int p = 0; p < 2; ++p) if (d & (1 << p)) partOff (p, note);
    }
    void playParts (int parts, int note, float vel) { for (int p = 0; p < 2; ++p) if (parts & (1 << p)) partOn (p, note, vel); }

    // --- Reparto de voces ---
    int room() const { const int n = opt (voices) ? 16 : 8; return opt (keyMode) == 0 ? n : n / 2; }
    int base (int p) const { return opt (keyMode) == 0 ? 0 : p * room(); }

    void start (Voice& v, int p, int note, float vel, bool strike)
    {
        const int g = opt (glideMode);
        const bool slide = v.used && (g == 1 || (g == 2 && p == 0));
        if (! v.active)
        {
            v.o1.phase = 0.5 + 0.499 * v.n.next(); v.o2.phase = 0.5 + 0.499 * v.n.next();
            v.g1.phase = 0.5 + 0.499 * v.n.next(); v.g2.phase = 0.5 + 0.499 * v.n.next(); v.g1.high = v.g1.phase < 0.5; v.g2.high = v.g2.phase < 0.5;
            v.o1.high = v.o1.phase < 0.5; v.o2.high = v.o2.phase < 0.5;
            v.count = 0; v.continua = 0;
        }
        v.active = true; v.cut = false; v.part = p; v.note = note; v.born = ++births; v.used = true;
        if (! slide) v.pitch = (float) note;
        if (strike || ! v.gate) { v.vel = vel; v.e1.stage = v.e2.stage = Envelope::attack; v.count = 0; }
        v.gate = true;
    }
    static void letGo (Voice& v) { v.gate = false; v.e1.stage = v.e2.stage = Envelope::release; }

    void partOn (int p, int note, float vel)
    {
        const int b = base (p), n = room(), mode = (int) (target[p][assign] + 0.5f);
        if (gated (p) == 0) lfo[p].time = 0;
        if (mode == 0) { held[p].push_back (note); voice[b].unison = 0; start (voice[b], p, note, vel, true); return; }
        if (mode == 1) { held[p].push_back (note); share (p, vel); return; }
        int pick = -1;
        if (mode == 2)
        {
            for (int pass = 0; pass < 2 && pick < 0; ++pass)
                for (int i = 1; i <= n && pick < 0; ++i)
                {
                    const int c = (last[p] + i) % n;
                    auto& v = voice[b + c];
                    if (pass == 0 ? ! v.active : ! v.gate) pick = c;
                }
        }
        else
        {
            for (int i = 0; i < n; ++i) { auto& v = voice[b + i]; if (! v.gate) { if (pick < 0) pick = i; v.cut = v.active; } }
        }
        if (pick < 0) { pick = 0; for (int i = 1; i < n; ++i) if (voice[b + i].born < voice[b + pick].born) pick = i; }
        last[p] = pick;
        voice[b + pick].unison = 0;
        start (voice[b + pick], p, note, vel, true);
    }
    void partOff (int p, int note)
    {
        const int b = base (p), n = room(), mode = (int) (target[p][assign] + 0.5f);
        if (mode >= 2)
        {
            Voice* oldest = nullptr;
            for (int i = 0; i < n; ++i) { auto& v = voice[b + i]; if (v.gate && v.note == note && (! oldest || v.born < oldest->born)) oldest = &v; }
            if (oldest) letGo (*oldest);
            return;
        }
        auto& h = held[p];
        auto it = std::find (h.rbegin(), h.rend(), note);
        if (it != h.rend()) h.erase (std::next (it).base());
        if (h.empty()) { for (int i = 0; i < n; ++i) if (voice[b + i].gate) letGo (voice[b + i]); }
        else if (mode == 0) { if (voice[b].note != h.back()) start (voice[b], p, h.back(), voice[b].vel, false); }
        else share (p, voice[b].vel);
    }
    // Unison: todas las voces repartidas entre las teclas pulsadas
    void share (int p, float vel)
    {
        const int b = base (p), n = room(), k = (int) held[p].size();
        for (int i = 0; i < n; ++i)
        {
            auto& v = voice[b + i];
            const int note = held[p][(size_t) (k - 1 - i % std::min (k, n))];
            v.unison = ((float) i / (float) (n - 1) * 2.f - 1.f) * 0.06f;
            if (! v.gate || v.note != note) start (v, p, note, vel, true);
        }
    }

    // --- Arpegiador ---
    void stopArpNote() { if (arpNote >= 0) for (int p = 0; p < 2; ++p) if (arpParts & (1 << p)) partOff (p, arpNote); arpNote = -1; }
    void runArp()
    {
        if (! opt (arpOn)) return;
        arpPhase += arpHz / fs;
        if (arpPhase >= 1.f) { arpPhase -= 1.f; if (arpKeys > 0) arpNow = true; }
        else if (arpPhase > 0.6f && arpNote >= 0 && ! arpNow) stopArpNote();
        if (! arpNow || arpKeys == 0) return;
        arpNow = false;
        if (! locked) arpPhase = 0;
        stopArpNote();
        int list[128], c = 0;
        for (int i = 0; i < 128; ++i) if (keys[i].dest == 4) list[c++] = i;
        const int total = c * (opt (arpRange) + 1), mode = opt (arpMode);
        int s;
        if (mode == 3) s = std::min (total - 1, (int) ((rnd.next() * 0.5f + 0.5f) * (float) total));
        else
        {
            const int cycle = mode == 2 ? std::max (1, 2 * total - 2) : total;
            arpStep = (arpStep + 1) % cycle;
            s = mode == 1 ? total - 1 - arpStep : arpStep < total ? arpStep : cycle - arpStep;
        }
        const int key = list[s % c];
        int note = key + 12 * (s / c);
        while (note > 127) note -= 12;
        const int m = opt (keyMode);
        arpParts = m == 0 ? 1 : m == 1 ? 3 : 2;
        arpNote = note;
        playParts (arpParts, note, keys[key].vel);
    }

    void runLfo (int p)
    {
        auto& f = lfo[p];
        const float* q = now[p];
        f.phase += q[lRate] / fs;
        if (f.phase >= 1.f) { f.phase -= 1.f; f.random = rnd.next(); }
        const int w = (int) q[lWave];
        f.raw = w == 0 ? 1.f - 4.f * std::abs (f.phase - 0.5f) : w == 1 ? 1.f - 2.f * f.phase : w == 2 ? (f.phase < 0.5f ? 1.f : -1.f) : f.random;
        f.time += 1.f / fs;
        const float half = q[lDelay] * 0.5f;
        f.out = f.raw * (half < 0.005f ? 1.f : std::min (1.f, std::max (0.f, (f.time - half) / half)));
    }

    void render (Voice& v, bool slow, float* l, float* r)
    {
        const float* q = now[v.part];
        const float var = global[variation], varT = analogico ? 3.1f * var : var;
        if (slow || v.count == 0)
        {
            const float follow1 = q[key1] > 0.5f ? std::exp2 ((60.f - (float) v.note) / 24.f) : 1.f, follow2 = q[key2] > 0.5f ? std::exp2 ((60.f - (float) v.note) / 24.f) : 1.f;
            const float t = 1.f + 0.1f * var * v.offTime;
            v.e1.setTimes (target[v.part][att1] * follow1 * t, target[v.part][dec1] * follow1 * t, target[v.part][rel1] * follow1 * t, fs);
            v.e2.setTimes (target[v.part][att2] * follow2 * t, target[v.part][dec2] * follow2 * t, target[v.part][rel2] * follow2 * t, fs);
            if (v.cut) v.e2.cr = 1.f - std::exp (-4.f / (0.006f * fs));
            if (v.n.next() > 0.99f) v.driftTo = v.n.next();
            v.drift += (v.driftTo - v.drift) * 0.004f;
        }
        v.count = 1;
        const float env1 = v.e1.tick (q[sus1]) * (q[pol1] > 0.5f ? -1.f : 1.f), env2 = v.e2.tick (q[sus2]);
        if (! v.gate && v.e2.v < 5e-5f) { v.active = false; v.e2.v = v.e1.v = 0; v.e1.stage = v.e2.stage = Envelope::off; return; }

        const auto& f = lfo[v.part];
        const int g = opt (glideMode);
        if (g == 1 || (g == 2 && v.part == 0)) { if (global[glide] != glideWas) { glideWas = global[glide]; glideStep = 1.f - std::exp (-4.f / (glideWas * fs)); } v.pitch += ((float) v.note - v.pitch) * glideStep; }
        else v.pitch = (float) v.note;
        const float p = v.pitch + global[tune] * 0.01f + v.unison;
        const float mod = q[mLfo] * q[mLfo] * 12.f * f.out + q[mEnv] * q[mEnv] * 48.f * env1 + wheel * global[wheelVco] * global[wheelVco] * 4.f * f.raw;
        const int dest = (int) q[mDest], w1 = (int) q[wave1], w2 = (int) q[wave2];
        const float s1 = p + 12.f * (q[range1] - 1.f) + (dest != 2 ? mod : 0.f) + global[bend1] * bender * global[bendVco] + varT * (0.05f * v.offTune1 + 0.05f * v.drift);
        const float s2 = p + q[range2] + q[fine2] * 0.01f + (dest != 0 ? mod : 0.f) + global[bend2] * bender * global[bendVco] + varT * (0.05f * v.offTune2 - 0.05f * v.drift);
        const float inc1 = 440.f * pot2 ((s1 - 69.f) / 12.f) / fsv;
        const float inc2 = (q[low2] > 0.5f ? 0.1f * pot2 ((q[range2] + 12.f) / 36.f * 8.f) * pot2 ((dest != 0 ? mod : 0.f) / 12.f) : 440.f * pot2 ((s2 - 69.f) / 12.f)) / fsv;

        const int pm = (int) q[pMode];
        const float move = pm == 1 ? 1.f : pm == 0 ? 0.5f + 0.5f * f.out : std::abs (env1);
        const float pw = 0.5f - 0.45f * q[pWidth] * std::min (1.f, std::max (0.f, move));

        float oct = 11.f * q[cutoff] + 10.f * q[fEnv] * (q[fSel] > 0.5f ? env2 : env1) + 5.f * q[fLfo] * q[fLfo] * f.out
                        + q[fKey] * 0.01f * (v.pitch - 60.f) / 12.f + 4.f * bender * global[bendVcf] + 3.f * wheel * global[wheelVcf] * f.raw + 0.15f * var * v.offCut;
        if (analogico) oct += 0.8f * (1.f - q[reso]) * std::min (1.f, std::max (0.f, (oct - 3.f) / 3.f)); // mas abierto, salvo donde el sonido es oscuro o silba a proposito
        const float hz = std::min (std::min (24000.f, 0.42f * fsv), std::max (8.f, 10.f * pot2 (oct)));
        const float cg = tangente (3.14159265f * hz / fsv); if (q[hpCut] != hpWas) { hpWas = q[hpCut]; hpTo = std::tan (3.14159265f * hpHz (hpWas) / fsv); } const float hg = hpTo;
        const float k = 3.85f * q[reso];   // justo por debajo de oscilar solo, como el original
        const bool twelve = q[slope] > 0.5f;

        const float m1 = std::min (1.f, 2.f - 2.f * q[oscMix]), m2 = std::min (1.f, 2.f * q[oscMix]);
        const float tremolo = 1.f - q[aLfo] / 3.f * (0.5f - 0.5f * f.out);
        const float touch = 1.f - global[velocity] * (1.f - v.vel);
        const float side = opt (keyMode) == 0 ? 1.f : v.part == 0 ? std::min (1.f, 2.f * global[balance]) : std::min (1.f, 2.f - 2.f * global[balance]);
        const float amp = env2 * q[level] * tremolo * touch * side * (q[assign] == 1.f ? 0.45f : 1.f) * 0.55f;
        const float pan = v.pan * global[spread] * 0.7f, gl = amp * (1.f - std::max (0.f, pan)), gr = amp * (1.f + std::min (0.f, pan));
        const float xm = q[xMod] * q[xMod] * 3.f;
        const bool synced = q[sync2] > 0.5f;
        static const int type1[] = { Vco::triangle, Vco::saw, Vco::pulse, Vco::pulse }, type2[] = { Vco::sine, Vco::saw, Vco::pulse, Vco::noise };

        v.o1.curva = analogico ? 0.25f + 0.1f * v.offTune2 : 0.f; v.o2.curva = analogico ? 0.25f + 0.1f * v.offTune1 : 0.f; v.o1.tiembla = v.o2.tiembla = analogico ? 0.001f : 0.f;
        // Una copia muy floja da cuerpo. No la llevan el ruido, el VCO-2 lento ni los sonidos que ya usan Unison; en los graves es la mitad, para que no bailen
        const float copia = (v.note < 48 ? 0.5f : 1.f) * kCopia, juntos = 1.f / (1.f + 0.5f * copia * copia); const bool doble = analogico && q[assign] != 1.f, dos1 = doble && m1 > 0.001f, dos2 = doble && m2 > 0.001f && w2 != 3 && q[low2] < 0.5f;
        const float inG1 = inc1 * pot2 ((-0.035f + varT * 0.03f * (v.offTune2 - v.drift)) / 12.f), inG2 = inc2 * pot2 ((0.035f + varT * 0.03f * (v.offTune1 + v.drift)) / 12.f);
        v.g1.curva = v.o2.curva; v.g2.curva = v.o1.curva; v.g1.tiembla = v.g2.tiembla = v.o1.tiembla;
        const float quita = 6.2831853f * 12.f / fsv; // la saturacion deja continua: se quita antes del volumen de la nota, o daria un golpe al empezar
        const float ancho = analogico ? 0.01f : 0.f; // ningun pulso queda exacto
        for (int i = 0; i < over; ++i)
        {
            const float cruz = xm > 1e-5f ? pot2 (xm * v.last2) : 1.f;
            float a = v.o1.tick (type1[w1], inc1 * cruz, (w1 == 3 ? 0.5f : pw) + ancho * v.offTune1, -1.f, v.n);
            float b = v.o2.tick (type2[w2], inc2, pw + ancho * v.offTune2, synced ? v.o1.wrapAgo : -1.f, v.n);
            v.last2 = b;
            if (dos1) a = (a + copia * v.g1.tick (type1[w1], inG1 * cruz, (w1 == 3 ? 0.5f : pw) + ancho * v.offTune2, -1.f, v.n)) * juntos;
            if (dos2) b = (b + copia * v.g2.tick (type2[w2], inG2, pw + ancho * v.offTune1, synced ? v.o1.wrapAgo : -1.f, v.n)) * juntos;
            float x = (a * m1 + b * m2) * 0.3f; if (analogico) x = satura (x, 2.5f) * 0.4f; x = v.f.highpass (x, hg);
            x = v.f.tick (x, cg, k, twelve);
            if (analogico) { x = satura (x, 4.75f) * 0.27f; v.continua += (x - v.continua) * quita; x -= v.continua; } else x *= satRatio (0.6f * x);
            l[i] += x * gl; r[i] += x * gr;
        }
    }
};
}
