#pragma once
// Bajo por modelado fisico. Cada cuerda es la suma de sus modos de vibracion, cada uno con su tono y su duracion.
// Al tocar se le da la forma que deja el dedo o el golpe del pulgar, y si se mueve mucho choca con los trastes.
// Ningun modo pasa de 9.5 kHz, asi que no hay nada que pueda doblarse (aliasing). Sin JUCE.
#include "Defs.h"
#include <cstdint>
#include <xmmintrin.h>

namespace sb
{
static const int kChunk = 32, kVertical = 128, kSide = 32, kModes = kVertical + kSide, kContacts = 6, kMaxStrings = 5;

struct Rand { uint32_t s = 0x9E3779B9u; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * 4.6566129e-10f; } };
inline float clamp01 (float x) { return std::min (1.f, std::max (0.f, x)); }
inline float fromDb (float d) { return std::pow (10.f, 0.05f * d); }
inline float softTop (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.f), x); }

struct Filter // dos polos, forma directa transpuesta
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float run (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void clear() { z1 = z2 = 0; }
    void put (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0); }
    static double angle (float hz, float fs) { return 6.283185307 * std::min (hz, 0.45f * fs) / fs; }
    void low (float hz, float q, float fs) { const double w = angle (hz, fs), c = std::cos (w), a = std::sin (w) / (2 * q); put ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void high (float hz, float q, float fs) { const double w = angle (hz, fs), c = std::cos (w), a = std::sin (w) / (2 * q); put ((1 + c) / 2, -1 - c, (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void band (float hz, float q, float fs) { const double w = angle (hz, fs), c = std::cos (w), a = std::sin (w) / (2 * q); put (a, 0, -a, 1 + a, -2 * c, 1 - a); }
    void peak (float hz, float q, float db, float fs) { const double w = angle (hz, fs), c = std::cos (w), a = std::sin (w) / (2 * q), A = std::pow (10., db / 40.); put (1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
    void shelf (float hz, float db, bool top, float fs)
    {
        const double w = angle (hz, fs), k = std::cos (w) * (top ? -1 : 1), A = std::pow (10., db / 40.), s = 2 * std::sqrt (A) * std::sin (w) * 0.70710678, m = top ? -1 : 1;
        put (A * ((A + 1) - (A - 1) * k + s), m * 2 * A * ((A - 1) - (A + 1) * k), A * ((A + 1) - (A - 1) * k - s), (A + 1) + (A - 1) * k + s, m * -2 * ((A - 1) + (A + 1) * k), (A + 1) + (A - 1) * k - s);
    }
};

struct alignas (16) Lane { float v[kModes]; float& operator[] (int i) { return v[i]; } float operator[] (int i) const { return v[i]; } };

struct String
{
    enum State { idle, ringing, releasing };
    Lane q, p, co, si, outV, outU, num;
    alignas (16) float hit[kContacts][kVertical];
    float cross[kContacts][kContacts], gap[kContacts], soft = 1;
    int contacts = 0, used = 0, crash = 0;      // crash: muestras que quedan vigilando choques
    State state = idle;
    bool held = false, pedal = false, dirty = true, harmonic = false;
    int open = 28, note = -1, before = -1, technique = fingers;
    float velocity = 0, pitch = 40, goal = 40, shown = -1;
    float damp = 0, dampGoal = 0;               // 0 suena libre, 1 apagada del todo
    float ghost = 0, palm = 0, stretch = 0, age = 0, loud = 0;
    // Golpe del pulgar en marcha
    int pulse = 0, pulseLength = 1; float pulseForce = 0; Lane pulseShape;
    // Nota que espera a que el dedo termine de parar la cuerda
    int wait = 0; int nextNote = -1; float nextVelocity = 0;
    bool nextPop = false, nextGhost = false, nextHarmonic = false; int nextTechnique = 0;
    float noise = 0, noiseFall = 0.99f, trim = 1;

    void clear()
    {
        for (int i = 0; i < kModes; ++i) { q[i] = p[i] = 0; co[i] = si[i] = 0; outV[i] = outU[i] = 0; }
        state = idle; held = pedal = false; note = before = -1; crash = pulse = wait = 0; noise = loud = 0; shown = -1; damp = dampGoal = 0; dirty = true; used = 0;
    }
};

class Engine
{
public:
    float target[kParams] {};
    String strings[kMaxStrings];

    Engine() { for (int i = 0; i < kParams; ++i) target[i] = defs[i].def; prepare (48000); }

    void prepare (double rate)
    {
        fs = (float) rate;
        for (int i = 0; i < kParams; ++i) now[i] = target[i];
        for (auto& s : strings) s.clear();
        for (auto* f : { &coil, &eqLow, &eqMid, &eqHigh, &cabHigh, &cabLow, &cabPeak, &noiseBand, &wood[0], &wood[1], &wood[2], &fixedLow, &fixedHigh }) f->clear();
        env = wahEnv = 0; wahA = wahB = 0; dc = 0; was = area = 0; first = true; top = 0; gain = 1; bass = pick (pBass); fade = 1; left = 0; bendNow = bendGoal; keyTech = -1; popKey = ghostKey = harmonicKey = false;
        electronics (true);
    }
    int current() const { return bass; }
    int technique() const { return keyTech >= 0 ? keyTech : pick (pTech); }
    void forgetKey() { keyTech = -1; }          // el boton de la ventana manda sobre la ultima tecla de cambio
    int sounding() const { int n = 0; for (auto& s : strings) n += s.state != String::idle; return n; }

    // Teclas graves que cambian la forma de tocar: C0 dedos, D0 mute, E0 slap; mientras se pisan: F0 tiron, G0 fantasma, A0 armonico
    static int keySwitch (int note) { return note == 12 ? 0 : note == 14 ? 1 : note == 16 ? 2 : note == 17 ? 3 : note == 19 ? 4 : note == 21 ? 5 : note < 23 ? 6 : -1; }

    void noteOn (int note, float velocity)
    {
        const int k = keySwitch (note);
        if (k >= 0) { if (k < 3) keyTech = k; else if (k == 3) popKey = true; else if (k == 4) ghostKey = true; else if (k == 5) harmonicKey = true; return; }
        if (bass != pick (pBass)) change();
        const bool isGhost = ghostKey || velocity * 127.f < target[pGhost];
        if (target[pLegato] > 0.5f && ! isGhost)
            for (auto& s : strings)
                if (s.held && s.wait == 0 && s.note >= 0 && note >= s.open && std::abs (note - s.note) <= 4 && note != s.note && s.ghost < 0.5f && newest == &s) { slur (s, note, velocity); return; }
        const int first = target[pStrings] > 0.5f || low() ? 0 : 1;
        int best = first; float cost = 1e9f;
        for (int i = first; i < kMaxStrings; ++i)
        {
            const int fret = note - tuning (i);
            if (fret < 0 && i > first) continue;
            float c = fret == 0 ? 2.2f : std::abs ((float) fret - (target[pHand] + 1.5f));
            if (i == 0 && note >= 28) c += 3.f;    // la quinta cuerda, solo si hace falta
            if (fret > 20) c += 20.f + (float) fret;
            if (strings[i].held && strings[i].note != note) c += 6.f;
            if (strings[i].note == note && strings[i].state == String::ringing) c -= 3.f;
            if (c < cost) { cost = c; best = i; }
        }
        auto& s = strings[best];
        s.open = tuning (best);
        const int t = technique();
        const bool popped = t == slap && (popKey || (target[pPop] < 0.5f ? best >= 3 : target[pPop] < 1.5f && velocity > 0.82f));
        s.nextNote = note; s.nextVelocity = velocity; s.nextTechnique = t; s.nextPop = popped; s.nextGhost = isGhost; s.nextHarmonic = harmonicKey && ! isGhost;
        s.held = true; s.pedal = false; s.before = -1; newest = &s;
        if (s.state == String::idle) start (s);
        else { s.wait = std::max (1, (int) (0.0045f * fs)); s.damp = s.dampGoal = 1.f; s.dirty = true; }  // el dedo para la cuerda antes de volver a tocar
    }
    void noteOff (int note)
    {
        const int k = keySwitch (note);
        if (k >= 0) { if (k == 3) popKey = false; else if (k == 4) ghostKey = false; else if (k == 5) harmonicKey = false; return; }
        for (auto& s : strings)
        {
            if (s.before == note) s.before = -1;
            if (! s.held || (s.wait > 0 ? s.nextNote : s.note) != note) continue;
            if (s.before >= 0 && s.wait == 0) { const int back = s.before; slur (s, back, 0.5f * s.velocity); s.before = -1; continue; }
            s.held = false;
            if (sustain) s.pedal = true; else release (s);
        }
    }
    void setSustain (bool on) { sustain = on; if (! on) for (auto& s : strings) if (s.pedal) { s.pedal = false; if (! s.held) release (s); } }
    void bend (float v) { bendGoal = v; }
    void modWheel (float v) { wheel = v; }
    void releaseAll() { sustain = false; for (auto& s : strings) if (s.held || s.pedal) { s.held = s.pedal = false; release (s); } }
    void panic() { sustain = false; popKey = ghostKey = harmonicKey = false; for (auto& s : strings) s.clear(); }

    void render (float* l, float* r, int count)
    {
        const unsigned mode = _mm_getcsr();
        _mm_setcsr (mode | 0x8040);
        while (count > 0)
        {
            if (left == 0) { control(); left = kChunk; }
            const int n = std::min (count, left);
            float mix[kChunk] {};
            for (auto& s : strings) if (s.state != String::idle) play (s, mix, n);
            finish (mix, n);
            for (int i = 0; i < n; ++i) l[i] = r[i] = mix[i];
            l += n; r += n; count -= n; left -= n;
        }
        _mm_setcsr (mode);
    }
    // Para dibujar: traste pisado (0 al aire, -1 nada) y cuanto vibra
    int fretOf (int i) const { auto& s = strings[i]; return s.state == String::ringing && s.note >= 0 ? s.note - s.open : -1; }
    float shake (int i) const { return strings[i].loud; }

private:
    int pick (int p) const { return (int) (target[p] + 0.5f); }
    bool low() const { return pick (pBass) == 5; }
    static int tuning (int i) { static const int open[] = { 23, 28, 33, 38, 43 }; return open[i]; }
    float smooth (float sec) const { return 1.f - std::exp (-(float) kChunk / (sec * fs)); }

    // --- Tocar
    void start (String& s)
    {
        const Body& b = bodies[bass];
        const bool slid = s.note >= 0 && s.state == String::ringing && target[pGlide] > 0.012f;
        s.note = s.nextNote; s.velocity = s.nextVelocity; s.technique = s.nextTechnique; s.harmonic = s.nextHarmonic;
        s.ghost = s.nextGhost ? 1.f : 0.f; s.palm = s.technique == mute ? 1.f : 0.f;
        if (s.state == String::idle) for (int i = 0; i < kModes; ++i) s.q[i] = s.p[i] = 0;
        s.goal = (float) s.note;
        if (! slid) s.pitch = s.goal;
        s.state = String::ringing; s.wait = 0; s.age = 0; s.damp = s.dampGoal = 0; s.dirty = true; s.pulse = 0;
        shape (s);
        const float h = now[pHuman], vary = 1.f + 0.12f * h * rng.next();
        finger = ! finger;   // indice y medio no suenan igual
        const float touch = clamp01 (s.velocity * vary * (finger ? 1.f : 1.f - 0.07f * h)), hard = (0.35f + 1.3f * now[pForce]) * (0.12f + 0.88f * touch * touch);
        const float length = lengthOf (s), heavy = std::pow (0.84f, (float) (s.open - 28) / 5.f); // las agudas se mueven menos
        if (s.technique == slap && ! s.nextPop)
        {
            // El pulgar golpea al final del mastil y la cuerda va a dar contra los ultimos trastes
            const float at = (0.29f + 0.05f * (now[pWhere] - 0.5f) + 0.008f * h * rng.next()) * b.scale;
            s.pulseLength = s.pulse = std::max (4, (int) ((0.0026f - 0.0013f * now[pNail] - 0.0004f * touch) * fs));
            spread (s, at / length, 0.8f, s.pulseShape);
            s.pulseForce = -6.5f * hard * heavy * (s.ghost > 0 ? 0.7f : 1.f) / (float) s.pulseLength;
        }
        else
        {
            const bool pop = s.technique == slap;
            // De pegado al puente a encima del mastil
            const float spot = pop ? 0.25f : s.technique == mute ? 0.10f + 0.12f * now[pWhere] : 0.07f + 0.23f * now[pWhere];
            const float at = std::min (0.48f * length, (spot + 0.012f * h * rng.next()) * b.scale);
            const float skin = pop ? 1.1f - 0.5f * now[pNail] : (s.technique == mute ? 3.8f : 2.9f) - 2.f * now[pNail] - 0.7f * touch;   // ancho de la yema en cm
            pluck (s, at / length, (pop ? 6.5f : 2.6f) * hard * heavy, std::max (0.35f, skin) / length);
        }
        s.stretch = 10.f * hard * hard;     // centesimas que sube la nota al tensarse
        s.crash = (int) (0.35f * fs);
        s.trim = s.technique == slap ? (s.nextPop ? 1.15f : 0.35f) : s.technique == mute ? 1.4f : 1.f;   // que ninguna forma tape a las otras
        s.noise = now[pNoise] * (s.ghost > 0 ? 0.05f : 0.03f) * (0.3f + 0.7f * touch) * (s.technique == slap ? 0.8f : 1.f);
        s.noiseFall = std::exp (-1.f / ((s.ghost > 0 ? 0.012f : 0.006f) * fs));
    }
    void slur (String& s, int note, float velocity)
    {
        // Ligado: el dedo cae sobre el traste (o tira al soltarlo) y la cuerda sigue sonando
        s.before = s.note; s.note = note; s.goal = (float) note;
        if (target[pGlide] <= 0.012f) s.pitch = s.goal;
        s.velocity = velocity; s.age = 0; s.dirty = true; s.held = true; s.damp = s.dampGoal = 0;
        shape (s);
        s.pulseLength = s.pulse = std::max (4, (int) (0.002f * fs));
        spread (s, 0.94f, 1.2f, s.pulseShape);
        s.pulseForce = 9.f * (0.3f + velocity) * (0.4f + now[pForce]) / (float) s.pulseLength;
        s.crash = (int) (0.12f * fs);
        weights (s); tune (s); s.shown = 1;
        newest = &s;
    }
    void release (String& s) { if (s.wait > 0) { s.wait = 0; } s.state = String::releasing; s.dampGoal = 1.f; s.dirty = true; }

    float lengthOf (const String& s) const { return bodies[bass].scale * std::pow (2.f, -std::max (0.f, (float) (s.note - s.open)) / 12.f); }

    // Fuerza repartida en unos centimetros alrededor de un punto (0 puente, 1 traste)
    void spread (const String& s, float x, float cm, Lane& out) const
    {
        const float w = cm / lengthOf (s);
        for (int i = 0; i < kModes; ++i) { const float n = s.num[i], z = n * w; out[i] = i < kVertical ? std::sin (3.14159265f * n * x) * std::exp (-z * z) / n : 0.f; }
    }
    void pluck (String& s, float x, float mm, float width)
    {
        const float k = 2.f * mm / (9.8696044f * x * (1.f - x));
        for (int i = 0; i < kModes; ++i)
        {
            const float n = s.num[i], z = n * width;
            float a = k * std::sin (3.14159265f * n * x) / (n * n) * std::exp (-z * z);
            if (s.harmonic) a *= ((int) n & 1) != 0 ? 0.015f : 1.5f;
            s.q[i] += i < kVertical ? 0.8f * a : 0.5f * a;
        }
    }

    // Lo que depende de la nota: forma de los modos, donde estan los trastes y que recogen las pastillas
    void shape (String& s)
    {
        const Body& b = bodies[bass];
        const int fret = std::max (0, s.note - s.open);
        const float length = lengthOf (s);
        for (int i = 0; i < kModes; ++i) s.num[i] = (float) (i < kVertical ? i + 1 : i - kVertical + 1);
        s.contacts = 0;
        const int steps[kContacts] = { 1, 2, 4, 7, 11, 40 };
        for (int c = 0; c < kContacts; ++c)
        {
            const int f = std::min (20, fret + steps[c]);
            if (f <= fret || (c > 0 && f == lastFret)) continue;
            lastFret = f;
            const float at = b.scale * std::pow (2.f, -(float) f / 12.f), away = (length - at) / b.scale;
            auto* h = s.hit[s.contacts];
            for (int i = 0; i < kVertical; ++i) { const float n = s.num[i], z = n / 75.f; h[i] = std::sin (3.14159265f * n * at / length) * std::exp (-z * z); }
            s.gap[s.contacts++] = away;
        }
        s.soft = b.fretless ? 0.35f : 1.f;
        s.shown = -1;
    }
    void weights (String& s)
    {
        const Body& b = bodies[bass];
        const float length = lengthOf (s), mix = now[pBlend];
        const bool thin = s.open >= 38;
        // La cuerda grave se mueve despacio y la bobina escucha velocidad: se iguala el volumen entre cuerdas
        const float level = 0.62f * std::pow (41.2f / hz (s.pitch), 0.75f);
        auto coilAt = [&] (const Pickup& c, float n)
        {
            const float at = (thin ? c.highStrings : c.lowStrings) / length, w = n * c.width / length;
            const float a = 3.14159265f * n * at, wide = w < 1e-3f ? 1.f : std::sin (1.5707963f * w) / (1.5707963f * w);
            return std::sin (a) * wide * (c.coilGap > 0 ? std::cos (1.5707963f * n * c.coilGap / length) : 1.f);
        };
        const float g1 = std::cos (1.5707963f * mix), g2 = std::sin (1.5707963f * mix);
        const bool single = b.near.lowStrings == b.far.lowStrings;
        for (int i = 0; i < kModes; ++i)
        {
            const float n = s.num[i], heard = single ? coilAt (b.near, n) : g1 * coilAt (b.near, n) + g2 * coilAt (b.far, n);
            const float w = level * heard * (i < kVertical ? 1.f : 0.45f);
            s.outU[i] = w; s.outV[i] = -w;  // el tono (n) entra en tune()
        }
    }
    float hz (float pitch) const { return 440.f * std::pow (2.f, (pitch - 69.f) / 12.f + now[pTune] / 1200.f); }

    // Tono y duracion de cada modo
    void tune (String& s)
    {
        const Body& b = bodies[bass];
        const int fret = std::max (0, s.note - s.open);
        float played = s.pitch;
        if (! b.fretless && std::abs (s.goal - s.pitch) > 0.05f) played = std::floor (s.pitch + 0.5f); // con trastes se desliza por escalones
        const float shift = bendNow * now[pBend] + wheel * 0.35f * std::sin (6.2831853f * vibrato) + 0.01f * s.stretch * std::exp (-s.age / 0.12f);
        const float base = hz (played + shift), ratio = std::pow (2.f, (float) fret / 6.f);
        const float stiff = b.stiff * 1.3e-4f * std::pow (0.72f, (float) (s.open - 28) / 5.f) * ratio;
        // Perdidas: por el aire, por la friccion dentro de la cuerda y por lo que la toca
        const float worn = b.loss * std::pow (6.f, 1.f - 1.7f * now[pBright]), life = std::pow (5.f, 1.f - 2.f * now[pSustain]) / b.sustain;
        const float foam = now[pFoam], palm = s.palm * (0.35f + 1.3f * now[pMute]), ghost = s.ghost, length = lengthOf (s);
        const float stop = s.state == String::releasing ? 6.9f / std::max (0.02f, now[pRelease]) : 750.f;
        const float limit = std::min (9500.f, 0.42f * fs), step = 6.2831853f / fs;
        int last = 0;
        for (int i = 0; i < kModes; ++i)
        {
            const float n = s.num[i], f = n * base * std::sqrt ((1.f + stiff * n * n) / (1.f + stiff)) * (i < kVertical ? 1.f : 1.0007f), k = 0.001f * f;
            if (f > limit) { s.co[i] = s.si[i] = s.q[i] = s.p[i] = 0; continue; }
            if (i < kVertical) last = i;
            float loss = life * (0.55f + 0.004f * (float) fret) + worn * (1.5f * k + 0.75f * k * k);
            if (i >= kVertical) loss = 0.6f * loss;
            if (foam > 0.001f) { const float t = std::sin (3.14159265f * n * 2.2f / length); loss += foam * (3.f + 90.f * t * t); }
            if (palm > 0.f) { const float t = std::sin (3.14159265f * n * std::min (0.2f, 3.f / length)); loss += palm * (9.f + 75.f * t * t + 14.f * k); }
            if (ghost > 0.f) loss += 48.f + 40.f * k;
            loss += s.damp * s.damp * (stop + 0.15f * stop * k);
            const float radius = std::exp (-loss / fs), a = step * f;
            s.co[i] = radius * std::cos (a); s.si[i] = radius * std::sin (a);
            s.outV[i] = -s.outU[i] * f / base;
        }
        s.used = (last + 4) & ~3;
        for (int a = 0; a < s.contacts; ++a) for (int c = 0; c <= a; ++c)
        {
            float sum = 0; for (int i = 0; i < s.used; ++i) sum += s.hit[a][i] * s.hit[c][i] * s.si[i] / s.num[i];
            s.cross[a][c] = s.cross[c][a] = sum;
        }
    }

    void control()
    {
        const float k = smooth (0.015f);
        bool changed = false;
        for (int i = 0; i < kParams; ++i)
        {
            const float d = target[i] - now[i];
            if (d == 0.f) continue;
            now[i] = std::abs (d) < 1e-4f * (defs[i].hi - defs[i].lo) || defs[i].kind == 'c' ? target[i] : now[i] + k * d;
            changed = true;
        }
        if (bass != pick (pBass)) { fade -= 0.2f; if (fade <= 0.f) change(); } else fade = std::min (1.f, fade + 0.2f);
        if (changed) electronics (false);
        const float b0 = bendNow; bendNow += smooth (0.008f) * (bendGoal - bendNow); if (std::abs (bendGoal - bendNow) < 1e-4f) bendNow = bendGoal;
        vibrato += 5.3f * (float) kChunk / fs; vibrato -= std::floor (vibrato);
        const bool moving = changed || wheel > 0.001f || b0 != bendNow || wheel != lastWheel;
        lastWheel = wheel;
        for (auto& s : strings)
        {
            if (s.state == String::idle) continue;
            s.age += (float) kChunk / fs;
            bool again = s.dirty || moving || s.age < 0.5f;
            if (s.pitch != s.goal)
            {
                s.pitch += smooth (0.35f * std::max (0.004f, now[pGlide])) * (s.goal - s.pitch);
                if (std::abs (s.goal - s.pitch) < 0.01f) s.pitch = s.goal;
                again = true;
            }
            if (s.damp != s.dampGoal) { s.damp += smooth (0.006f) * (s.dampGoal - s.damp); if (std::abs (s.dampGoal - s.damp) < 0.002f) s.damp = s.dampGoal; again = true; }
            if (s.shown < 0 || changed) { weights (s); s.shown = 1; again = true; }
            if (again) tune (s);
            s.dirty = false;
            if (s.state == String::releasing && s.loud < 2e-5f && s.damp > 0.9f) { const int open = s.open; s.clear(); s.open = open; }
        }
    }

    void play (String& s, float* mix, int n)
    {
        if (s.co[0] == 0.f) { weights (s); tune (s); }
        const float height = bodies[bass].height * 2.f * (1.9f - 1.5f * now[pBuzz]);
        float top = 0;
        for (int j = 0; j < n; ++j)
        {
            if (s.wait > 0 && --s.wait == 0) { start (s); weights (s); tune (s); s.shown = 1; s.dirty = false; }
            if (s.pulse > 0)
            {
                const float t = ((float) s.pulse - 0.5f) / (float) s.pulseLength, f = s.pulseForce * 2.f * std::sin (3.14159265f * t) * std::sin (3.14159265f * t);
                for (int i = 0; i < s.used; ++i) s.p[i] += f * s.pulseShape[i];
                --s.pulse;
            }
            __m128 v = _mm_setzero_ps(), u = _mm_setzero_ps();
            auto turn = [&] (int from, int to)
            {
                for (int i = from; i < to; i += 4)
                {
                    const __m128 q = _mm_load_ps (s.q.v + i), p = _mm_load_ps (s.p.v + i), co = _mm_load_ps (s.co.v + i), si = _mm_load_ps (s.si.v + i);
                    const __m128 a = _mm_add_ps (_mm_mul_ps (q, co), _mm_mul_ps (p, si)), b = _mm_sub_ps (_mm_mul_ps (p, co), _mm_mul_ps (q, si));
                    _mm_store_ps (s.q.v + i, a); _mm_store_ps (s.p.v + i, b);
                    v = _mm_add_ps (v, _mm_mul_ps (b, _mm_load_ps (s.outV.v + i)));
                    u = _mm_add_ps (u, _mm_mul_ps (a, _mm_load_ps (s.outU.v + i)));
                }
            };
            turn (0, s.used); turn (kVertical, kModes);
            float vel = sum (v), pos = sum (u);
            if (s.crash > 0 && s.contacts > 0) { --s.crash; if (collide (s, height, vel, pos)) s.crash = std::max (s.crash, (int) (0.12f * fs)); }
            // Cerca de la cuerda el iman tira mas: de ahi el segundo armonico
            float y = vel * (1.f + 0.10f * std::max (-3.f, std::min (3.f, pos)));
            if (s.noise > 1e-6f) { y += noiseBand.run (s.noise * rng.next()); s.noise *= s.noiseFall; }
            top = std::max (top, std::abs (y));
            mix[j] += y * s.trim;
        }
        s.loud = std::max (top, s.loud * 0.93f);
    }
    static float sum (__m128 x) { alignas (16) float a[4]; _mm_store_ps (a, x); return a[0] + a[1] + a[2] + a[3]; }

    // La cuerda no puede atravesar un traste: se le da justo el empujon que la deja apoyada. Siempre quita energia, nunca la crea.
    bool collide (String& s, float height, float& vel, float& pos)
    {
        float at[kContacts], push[kContacts] {};
        bool any = false;
        for (int c = 0; c < s.contacts; ++c)
        {
            __m128 a = _mm_setzero_ps();
            for (int i = 0; i < s.used; i += 4) a = _mm_add_ps (a, _mm_mul_ps (_mm_load_ps (s.hit[c] + i), _mm_load_ps (s.q.v + i)));
            at[c] = sum (a) + height * s.gap[c];
            any |= at[c] < 0.f;
        }
        if (! any) return false;
        for (int pass = 0; pass < 3; ++pass)
            for (int c = 0; c < s.contacts; ++c)
                if (at[c] < 0.f && s.cross[c][c] > 1e-6f)
                {
                    const float f = -s.soft * at[c] / s.cross[c][c];
                    push[c] += f;
                    for (int d = 0; d < s.contacts; ++d) at[d] += f * s.cross[d][c];
                }
        for (int i = 0; i < s.used; ++i)
        {
            float f = 0; for (int c = 0; c < s.contacts; ++c) f += push[c] * s.hit[c][i];
            f /= s.num[i];
            const float a = s.si[i] * f, b = s.co[i] * f;
            s.q[i] += a; s.p[i] += b; vel += b * s.outV[i]; pos += a * s.outU[i];
        }
        return true;
    }

    // --- Del jack a la salida
    void change() { bass = pick (pBass); for (auto& s : strings) s.clear(); newest = nullptr; fade = 0.2f; for (int i = 0; i < kParams; ++i) now[i] = target[i]; electronics (true); }
    void electronics (bool fresh)
    {
        const Body& b = bodies[bass];
        const float t = now[pTone];
        coil.low (std::max (250.f, b.resonance * std::pow (0.075f, 1.f - t)), 0.6f + (b.q - 0.6f) * t, fs);
        if (fresh)
        {
            fixedLow.shelf (90, b.lowShelf, false, fs); fixedHigh.shelf (3500, b.highShelf, true, fs);
            for (int i = 0; i < 3; ++i) { wood[i].clear(); if (b.wood[i][0] > 0) wood[i].band (b.wood[i][0], b.wood[i][1], fs); }
            noiseBand.band (1900, 0.7f, fs);
            cabHigh.high (48, 0.8f, fs); cabLow.low (4200, 0.75f, fs); cabPeak.peak (1500, 0.8f, 3.5f, fs);
        }
        eqLow.shelf (110, now[pLow], false, fs); eqMid.peak (now[pMidF], 0.9f, now[pMid], fs); eqHigh.shelf (2800, now[pHigh], true, fs);
        out = 0.5f * fromDb (now[pLev] + now[pVol]);
    }
    static double logCosh (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2. * a)) - 0.69314718056; }
    void finish (float* x, int n)
    {
        const Body& b = bodies[bass];
        const float c = now[pComp], wah = now[pWah], drive = now[pDrive], amp = now[pAmp];
        const float up = 1.f - std::exp (-1.f / (0.004f * fs)), down = 1.f - std::exp (-1.f / (0.11f * fs)), wUp = 1.f - std::exp (-1.f / (0.006f * fs)), wDown = 1.f - std::exp (-1.f / (0.14f * fs));
        const float make = fromDb (9.f * c), push = 1.f + 14.f * drive * drive + 1.2f * amp, dirty = clamp01 (4.f * drive + amp), kDc = 6.2831853f * 12.f / fs, dress = std::pow (push, -0.72f), rest = std::tanh (0.04f * push) * dress, topFall = std::exp (-1.f / (0.05f * fs));
        const float mixWah = clamp01 (5.f * wah), kRes = 1.5f - 1.35f * now[pWahRes];
        for (int i = 0; i < n; ++i)
        {
            float y = x[i];
            if (b.wood[0][0] > 0) { const float d = y; for (int w = 0; w < 3; ++w) if (b.wood[w][0] > 0) y += 2.5f * b.wood[w][2] * wood[w].run (d); }
            y = fixedHigh.run (fixedLow.run (coil.run (y)));
            // Uau: el filtro se abre con la fuerza de cada nota
            const float loud = std::abs (y);
            wahEnv += (loud > wahEnv ? wUp : wDown) * (loud - wahEnv);
            if (mixWah > 0.f)
            {
                if ((tick++ & 7) == 0)
                {
                    const float open = clamp01 (wahEnv * (1.f + 14.f * now[pWahSens] * now[pWahSens]));
                    wahHz = std::min (0.4f * fs, 110.f * std::pow (2.f, 5.2f * wah * open + 0.6f));
                    wahT = std::tan (3.14159265f * wahHz / fs); wahN = 1.f / (1.f + wahT * (wahT + kRes));
                }
                const float v3 = y - wahB, v1 = wahN * (wahA + wahT * v3), v2 = wahB + wahT * v1;
                wahA = 2.f * v1 - wahA; wahB = 2.f * v2 - wahB;
                y += mixWah * (v2 + 0.9f * v1 - y);
            }
            y = eqHigh.run (eqMid.run (eqLow.run (y)));
            const float a = std::abs (y);
            env += (a > env ? up : down) * (a - env);
            if (c > 0.001f)
            {
                const float over = env / (0.30f - 0.24f * c);
                const float want = over > 1.f ? std::pow (over, -0.75f) : 1.f;
                y *= want * make;
            }
            if (dirty > 0.f)
            {
                // Saturacion promediada entre muestras (sin aliasing) y altavoz
                const double v = push * (y + 0.04f), ar = logCosh (v), d = first ? 0. : v - was;
                if (first) { was = v; area = ar; first = false; }
                float s = (float) (std::abs (d) > 1e-4 ? (ar - area) / d : std::tanh (0.5 * (v + was)));
                was = v; area = ar;
                s = s * dress - rest;
                const float cab = cabPeak.run (cabLow.run (cabHigh.run (s)));
                y += dirty * (s + amp * (cab - s) - y);
            }
            dc += kDc * (y - dc);
            gain += 0.03f * (std::max (0.f, fade) - gain);
            // Limitador: los golpes mas altos bajan sin romperse
            float z = (y - dc) * out * gain;
            top = std::max (std::abs (z), top * topFall);
            if (top > 0.7f) z *= (0.7f + 0.25f * (1.f - std::exp (-2.f * (top - 0.7f)))) / top;
            x[i] = softTop (z);
            if (std::abs (x[i]) < 1e-6f) x[i] = 0.f;
        }
    }

    float fs = 48000, now[kParams] {}, out = 1, gain = 1, fade = 1, dc = 0;
    float env = 0, wahEnv = 0, wahA = 0, wahB = 0, wahHz = 200, wahT = 0, wahN = 1, vibrato = 0, wheel = 0, lastWheel = 0, bendNow = 0, bendGoal = 0;
    double was = 0, area = 0;
    float top = 0; bool first = true;
    Filter coil, fixedLow, fixedHigh, eqLow, eqMid, eqHigh, cabHigh, cabLow, cabPeak, noiseBand, wood[3];
    Rand rng;
    String* newest = nullptr;
    int bass = 0, left = 0, keyTech = -1, lastFret = -1;
    unsigned tick = 0;
    bool sustain = false, finger = false, popKey = false, ghostKey = false, harmonicKey = false;
};
}
