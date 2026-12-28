#pragma once
// Guitarra por modelado fisico. Cada cuerda es la suma de sus modos de vibracion, cada uno con su tono y su duracion.
// Al tocar se le da la forma que deja la pua o el dedo. La electrica se oye por sus pastillas; la acustica, por su caja.
// Ningun modo pasa de 13 kHz: nada se dobla (aliasing). Sin JUCE.
#include "Defs.h"
#include <cstdint>
#include <xmmintrin.h>

namespace ap
{
static const int kChunk = 32, kVertical = 144, kSide = 48, kModes = kVertical + kSide, kContacts = 5, kCourses = 6, kMaxStrings = 12, kWood = 40;

struct Rand { uint32_t s = 0x9E3779B9u; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * 4.6566129e-10f; } };
inline float clamp01 (float x) { return std::min (1.f, std::max (0.f, x)); }
inline float fromDb (float d) { return std::pow (10.f, 0.05f * d); }

struct Biquad // dos polos, forma directa transpuesta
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

// Un golpe sobre una cuerda
struct Stroke { int note = 60; float velocity = 0.8f; int technique = pick; bool up = false, dead = false; };

struct Wire
{
    enum State { idle, ringing, releasing };
    Lane q, p, co, si, outV, outU, num;
    alignas (16) float hit[kContacts][kVertical];
    float cross[kContacts][kContacts], gap[kContacts];
    int contacts = 0, used = 0, sideUsed = 0, crash = 0;     // crash: muestras que quedan vigilando choques con los trastes
    State state = idle;
    bool held = false, pedal = false, dirty = true, twin = false;
    int open = 40, course = 0, note = -1, before = -1;
    Stroke now, next;
    float pitch = 40, goal = 40, detune = 0, shown = -1;
    float damp = 0, dampGoal = 0;               // 0 suena libre, 1 apagada del todo
    float stretch = 0, age = 0, loud = 0, rest = 0;
    int pulse = 0, pulseLength = 1; float pulseForce = 0; Lane pulseShape;   // dedo que cae al ligar
    int wait = 0, stopAt = 0;                   // muestras hasta el golpe que viene, y cuando empieza a pararse la cuerda
    float noise = 0, noiseFall = 0.99f, squeak = 0;

    void clear()
    {
        for (int i = 0; i < kModes; ++i) { q[i] = p[i] = 0; co[i] = si[i] = 0; outV[i] = outU[i] = 0; }
        state = idle; held = pedal = false; note = before = -1; crash = pulse = wait = 0; noise = loud = squeak = rest = 0; shown = -1; damp = dampGoal = 0; dirty = true; used = sideUsed = 0;
    }
};

class Engine
{
public:
    float target[kParams] {};
    Wire wires[kMaxStrings];

    Engine() { for (int i = 0; i < kParams; ++i) target[i] = defs[i].def; prepare (48000); }

    void prepare (double rate)
    {
        fs = (float) rate;
        for (int i = 0; i < kParams; ++i) now[i] = target[i];
        for (int i = 0; i < kMaxStrings; ++i) { wires[i].clear(); wires[i].course = i % kCourses; wires[i].twin = i >= kCourses; }
        clearSound();
        guitar = choice (pGuitar); fade = gain = 1; left = 0; bendNow = bendGoal; newest = nullptr;
        electronics (true);
    }
    int current() const { return guitar; }
    bool acoustic() const { return bodies[guitar].pickups == 0; }
    int sounding() const { int n = 0; for (int i = 0; i < kCourses; ++i) n += wires[i].state != Wire::idle || wires[i].wait > 0; return n; }
    int openNote (int course) const { return tunings[choice (pTuning)][course]; }

    // Toca una cuerda en una nota, dentro de tantas muestras. En las de doce suena tambien su pareja.
    void strike (int course, const Stroke& s, int late = 0)
    {
        if (guitar != choice (pGuitar)) change();
        auto put = [&] (Wire& w, const Stroke& k, int delay)
        {
            w.next = k; w.held = true; w.pedal = false; w.before = -1;
            const int stop = w.state == Wire::idle ? 0 : (int) ((k.technique == pick ? 0.0022f : 0.004f) * fs);   // la pua o el dedo paran la cuerda antes de tocarla
            w.wait = std::max (1, delay + stop); w.stopAt = stop;
        };
        put (wires[course], s, late); newest = &wires[course];
        if (bodies[guitar].twelve)
        {
            Stroke k = s; if (course < 4) k.note += 12; k.velocity *= course < 4 ? 0.8f : 0.92f;
            put (wires[course + kCourses], k, late + (int) ((0.0025f + 0.002f * rng.next()) * fs));
        }
    }
    void letGo (int course) { for (auto& w : wires) if (w.course == course) release (w); }
    void letGoAll() { sustain = false; for (auto& w : wires) release (w); }

    // --- Nota por nota: busca la cuerda que usaria la mano
    void noteOn (int note, float velocity, int technique)
    {
        if (guitar != choice (pGuitar)) change();
        while (note < openNote (0)) note += 12;
        const bool slides = technique == slide;
        if (target[pLegato] > 0.5f || slides)
            if (auto* w = newest) if (w->held && w->wait == 0 && w->note >= 0 && note >= w->open && note != w->note && w->age > 0.05f && (slides || std::abs (note - w->note) <= 5)) { for (auto& t : wires) if (t.course == w->course && t.held) slur (t, t.twin && t.course < 4 ? note + 12 : note, velocity); return; }
        int best = 0; float cost = 1e9f;
        const float hand = target[pHand] + 1.5f;
        for (int i = 0; i < kCourses; ++i)
        {
            const int fret = note - openNote (i); const auto& w = wires[i];
            if (fret < 0) continue;
            float c = fret == 0 ? (target[pHand] < 3.5f ? 0.5f : 3.f) : std::abs ((float) fret - hand) + (fret > 15 ? 2.f * (float) (fret - 15) : 0.f);
            if (busyWith (w) >= 0 && busyWith (w) != note) c += w.held ? 60.f : w.state == Wire::ringing ? 1.5f : 0.f;
            if (busyWith (w) == note) c -= 40.f;
            if (c < cost) { cost = c; best = i; }
        }
        Stroke s; s.note = note; s.velocity = velocity; s.technique = technique; s.up = technique == pick && (alternate = ! alternate);
        strike (best, s);
    }
    void noteOff (int note)
    {
        while (note < openNote (0)) note += 12;
        for (int i = 0; i < kCourses; ++i)
        {
            auto& w = wires[i];
            if (w.before == note) w.before = -1;
            if (! w.held || busyWith (w) != note) continue;
            if (w.before >= 0 && w.wait == 0) { const int back = w.before, first = i; for (auto& t : wires) if (t.course == first && t.held) { slur (t, t.twin && first < 4 ? back + 12 : back, 0.5f * t.now.velocity); t.before = -1; } continue; }
            for (auto& t : wires) if (t.course == i) { if (sustain) { t.pedal = t.held; t.held = false; } else release (t); }
        }
    }
    void setSustain (bool on) { sustain = on; if (! on) for (auto& w : wires) if (w.pedal) { w.pedal = false; if (! w.held) release (w); } }
    bool sustained() const { return sustain; }
    void bend (float v) { bendGoal = v; }
    void modWheel (float v) { wheel = v; }
    void panic() { sustain = false; for (auto& w : wires) w.clear(); }

    // Suma cuerdas y caja. La electrica sale igual por los dos lados.
    void render (float* l, float* r, int count)
    {
        const unsigned mode = _mm_getcsr();
        _mm_setcsr (mode | 0x8040);
        while (count > 0)
        {
            if (left == 0) { control(); left = kChunk; }
            const int n = std::min (count, left);
            float mix[kChunk] {};
            for (auto& w : wires) if (w.state != Wire::idle || w.wait > 0) play (w, mix, n);
            if (acoustic()) box (mix, l, r, n); else jack (mix, l, r, n);
            l += n; r += n; count -= n; left -= n;
        }
        _mm_setcsr (mode);
    }
    // Para dibujar: traste pisado (0 al aire, -1 nada) y cuanto vibra
    int fretOf (int i) const { auto& w = wires[i]; return w.state == Wire::ringing && w.note >= 0 && ! w.now.dead ? w.note - w.open : -1; }
    float shake (int i) const { return wires[i].loud; }

private:
    int choice (int p) const { return (int) (target[p] + 0.5f); }
    static int busyWith (const Wire& w) { return w.wait > 0 ? w.next.note : w.state == Wire::ringing ? w.note : -1; }
    float smooth (float sec) const { return 1.f - std::exp (-(float) kChunk / (sec * fs)); }
    float hz (float pitch) const { return 440.f * std::pow (2.f, (pitch - 69.f) / 12.f + now[pTune] / 1200.f); }
    float lengthOf (const Wire& w) const { return bodies[guitar].scale * std::pow (2.f, -std::max (0.f, (float) (w.note - w.open)) / 12.f); }
    int openOf (const Wire& w) const { return openNote (w.course) + (w.twin && w.course < 4 ? 12 : 0); }

    void start (Wire& w)
    {
        const Body& b = bodies[guitar];
        const int last = w.note; const bool was = w.state == Wire::ringing || w.age < 1.5f;
        w.now = w.next; w.open = openOf (w);
        // El armonico se toca sobre la mitad de la cuerda: para que suene la nota pedida, se pisa una octava abajo
        const bool bell = w.now.technique == harmonic && ! w.now.dead && w.now.note - 12 >= w.open;
        w.note = bell ? w.now.note - 12 : std::max (w.open, w.now.note);
        if (w.state == Wire::idle) for (int i = 0; i < kModes; ++i) w.q[i] = w.p[i] = 0;
        w.goal = (float) w.note;
        const bool slid = last >= 0 && was && (target[pGlide] > 0.012f) && ! w.now.dead;
        if (! slid) w.pitch = w.goal;
        w.state = Wire::ringing; w.age = 0; w.damp = w.dampGoal = 0; w.dirty = true; w.pulse = 0;
        shape (w);
        const float h = now[pHuman], touch = clamp01 (w.now.velocity * (1.f + 0.13f * h * rng.next())), hard = (0.35f + 1.3f * now[pForce]) * (0.14f + 0.86f * touch * touch);
        w.detune = (w.twin ? 3.5f : 0.f) + 1.6f * h * rng.next();
        const float length = lengthOf (w), nail = now[pPick];
        const bool soft = w.now.technique == fingers;
        // De pegado al puente a encima del mastil; hacia arriba la pua entra un poco mas al puente
        const float spot = w.now.technique == mute ? 0.06f + 0.12f * now[pWhere] : 0.05f + 0.25f * now[pWhere] - (w.now.up ? 0.006f : 0.f);
        const float at = std::min (0.47f * length, std::max (1.2f, (spot + 0.008f * h * rng.next()) * b.scale));
        const float width = soft ? 1.5f - 0.95f * nail - 0.2f * touch : 0.62f - 0.42f * nail - 0.1f * touch;    // centimetros que toca el dedo o la pua
        const float mm = (acoustic() ? 1.25f : 0.95f) * hard * std::pow (0.95f, (float) w.course) * (w.now.dead ? 0.7f : 1.f);
        pluck (w, at / length, mm, std::max (0.1f, width) / length, w.now.up ? 0.72f : soft ? 0.6f : 0.85f, bell);
        w.stretch = 9.f * hard * hard * (w.course < 3 ? 1.f : 0.6f);         // centesimas que sube la nota al tensarse
        w.crash = w.now.technique == slide ? 0 : (int) (0.3f * fs);
        w.noise = (soft ? 0.012f : 0.022f) * (0.25f + 0.75f * touch) * (0.35f + 0.9f * nail) * (w.now.dead ? 2.2f : 1.f) * (0.4f + 1.6f * now[pNoise]);
        w.noiseFall = std::exp (-1.f / ((w.now.dead ? 0.014f : soft ? 0.004f : 0.0028f) * fs));
        // Al cambiar de sitio, los dedos chirrian en las cuerdas entorchadas
        if (w.course < 3 && last >= 0 && last != w.note && w.note > w.open && was && ! w.now.dead) w.squeak = 0.010f * now[pNoise] * now[pNoise] * std::min (1.f, std::abs ((float) (last - w.note)) / 4.f);
        weights (w); tune (w); w.shown = 1; w.dirty = false;
        float force = 0; for (int i = 0; i < kModes; ++i) force += w.q[i] * w.outU[i];
        w.rest = force;
    }
    void slur (Wire& w, int note, float velocity)
    {
        // Ligado: el dedo cae sobre el traste (o tira al soltarlo) y la cuerda sigue sonando
        if (note < w.open) return;
        w.before = w.note; w.note = note; w.goal = (float) note; w.now.note = note;
        const bool slid = w.now.technique == slide || target[pGlide] > 0.012f;
        if (! slid) w.pitch = w.goal;
        w.now.velocity = velocity; w.age = 0; w.dirty = true; w.held = true; w.damp = w.dampGoal = 0;
        shape (w);
        if (! slid)
        {
            w.pulseLength = w.pulse = std::max (4, (int) (0.0014f * fs));
            spread (w, 0.93f, 0.9f, w.pulseShape);
            w.pulseForce = (acoustic() ? 3.2f : 2.6f) * (0.35f + velocity) * (0.4f + now[pForce]) / (float) w.pulseLength;
        }
        w.crash = (int) (0.08f * fs);
        weights (w); tune (w); w.shown = 1; newest = &wires[w.course];
    }
    void release (Wire& w) { w.held = w.pedal = false; w.wait = 0; if (w.state == Wire::ringing) { w.state = Wire::releasing; w.dampGoal = 1.f; w.dirty = true; } }

    void spread (const Wire& w, float x, float cm, Lane& out) const
    {
        const float s = cm / lengthOf (w);
        for (int i = 0; i < kModes; ++i) { const float n = w.num[i], z = n * s; out[i] = i < kVertical ? std::sin (3.14159265f * n * x) * std::exp (-z * z) / n : 0.f; }
    }
    void pluck (Wire& w, float x, float mm, float width, float upright, bool bell)
    {
        const float k = 2.f * mm / (9.8696044f * x * (1.f - x)), side = std::sqrt (std::max (0.f, 1.f - upright * upright));
        for (int i = 0; i < kModes; ++i)
        {
            const float n = w.num[i], z = 1.6f * n * width;
            float a = k * std::sin (3.14159265f * n * x) / (n * n) / (1.f + z * z);     // cae como la punta redonda de una pua: poco a poco
            if (bell) a *= ((int) n & 1) != 0 ? 0.012f : 1.7f;
            w.q[i] += a * (i < kVertical ? upright : side);
        }
    }

    // Lo que depende de la nota: forma de los modos y donde estan los trastes
    void shape (Wire& w)
    {
        const Body& b = bodies[guitar];
        const int fret = std::max (0, w.note - w.open);
        const float length = lengthOf (w);
        for (int i = 0; i < kModes; ++i) w.num[i] = (float) (i < kVertical ? i + 1 : i - kVertical + 1);
        w.contacts = 0;
        const int steps[kContacts] = { 1, 2, 5, 9, 40 }; int last = -1;
        for (int c = 0; c < kContacts; ++c)
        {
            const int f = std::min (22, fret + steps[c]);
            if (f <= fret || f == last) continue;
            last = f;
            const float at = b.scale * std::pow (2.f, -(float) f / 12.f), away = (length - at) / b.scale;
            auto* h = w.hit[w.contacts];
            for (int i = 0; i < kVertical; ++i) { const float n = w.num[i], z = n / 90.f; h[i] = std::sin (3.14159265f * n * at / length) * std::exp (-z * z); }
            w.gap[w.contacts++] = away;
        }
        w.shown = -1;
    }
    // Que parte de cada modo recoge la pastilla o llega al puente
    void weights (Wire& w)
    {
        const Body& b = bodies[guitar];
        const float length = lengthOf (w);
        if (acoustic())
        {
            // La cuerda empuja el puente con la pendiente que tiene ahi. Las agudas son finas y empujan menos
            const float level = 0.95f * std::pow (0.955f, (float) w.course) * b.scale / length * (w.twin ? 0.75f : 1.f);
            for (int i = 0; i < kModes; ++i) { w.outU[i] = level * w.num[i] * (i < kVertical ? 1.f : 0.32f); w.outV[i] = 0; }
            return;
        }
        const float level = 0.6f * std::pow (82.4f / hz (w.pitch), -0.06f) * (w.twin ? 0.8f : 1.f);
        const float part = (float) w.course / 5.f;
        auto coilAt = [&] (const Pickup& c, float n)
        {
            const float at = (c.low + part * (c.high - c.low)) / length, wide = 1.5707963f * n * c.width / length;
            return std::sin (3.14159265f * n * at) * (wide < 1e-3f ? 1.f : std::sin (wide) / wide) * (c.gap > 0 ? std::cos (1.5707963f * n * c.gap / length) : 1.f);
        };
        float g[3] {}; mixOf (g);
        for (int i = 0; i < kModes; ++i)
        {
            const float n = w.num[i]; float heard = 0;
            for (int k = 0; k < b.pickups; ++k) if (g[k] > 0.f) heard += g[k] * coilAt (b.coil[k], n);
            w.outU[i] = level * heard * (i < kVertical ? 1.f : 0.4f);
        }
    }
    void mixOf (float* g) const
    {
        const int n = bodies[guitar].pickups; const float at = now[pBlend] * (float) (n - 1);
        for (int k = 0; k < n; ++k) { const float d = std::abs (at - (float) k); g[k] = d < 1.f ? std::cos (1.5707963f * d) : 0.f; }
        if (n == 1) g[0] = 1.f;
    }

    // Tono y duracion de cada modo
    void tune (Wire& w)
    {
        const Body& b = bodies[guitar];
        const int fret = std::max (0, w.note - w.open);
        const bool bar = w.now.technique == slide;
        float played = w.pitch;
        if (! bar && std::abs (w.goal - w.pitch) > 0.05f) played = std::floor (w.pitch + 0.5f);       // con trastes se desliza por escalones
        const float shake = wheel * 0.45f + (bar ? 0.16f * clamp01 (3.f * (w.age - 0.18f)) : 0.f);    // la mano que lleva el tubo vibra sola
        const float shift = bendNow * now[pBend] + shake * std::sin (6.2831853f * vibrato) + 0.01f * (w.detune + w.stretch * std::exp (-w.age / 0.09f));
        const float base = hz (played + shift), stiff = 1e-5f * b.stiff[w.course] * (w.twin && w.course < 4 ? 0.45f : 1.f) * std::pow (2.f, (float) fret / 6.f);
        const float worn = std::pow (5.f, 0.55f * 1.9f - 1.9f * now[pBright]), life = std::pow (4.f, 1.f - 2.f * now[pSustain]);
        // Medido en guitarras de verdad: las finas pierden antes el fundamental, y las entorchadas, los agudos
        const bool wound = w.course < 3 && ! (w.twin && w.course > 0); const float a0 = b.loss[0] * std::pow (1.19f, (float) w.course), a1 = b.loss[wound ? 3 : 1], a2 = b.loss[wound ? 4 : 2];
        const float palm = w.now.technique == mute ? 0.35f + 1.3f * now[pMute] : 0.f, length = lengthOf (w);
        const float stop = w.state == Wire::releasing ? 6.9f / std::max (0.02f, now[pRelease]) : 900.f;
        const float limit = std::min (13000.f, 0.43f * fs), step = 6.2831853f / fs, onFinger = fret > 0 && ! bar ? 0.25f : 0.f;
        int last = 0, lastSide = 0;
        for (int i = 0; i < kModes; ++i)
        {
            const bool up = i < kVertical;
            const float n = w.num[i], f = n * base * std::sqrt ((1.f + stiff * n * n) / (1.f + stiff)) * (up ? 1.f : 1.0006f), k = 0.001f * f;
            if (f > limit) { w.co[i] = w.si[i] = w.q[i] = w.p[i] = 0; continue; }
            if (up) last = i; else lastSide = i - kVertical;
            float loss = life * (0.75f * a0 + onFinger + 0.012f * (float) fret) + worn * (0.72f * a1 * k + 1.15f * a2 * k * k / (1.f + 0.25f * k));
            if (! up) loss *= 0.6f;
            else if (b.pickups == 0) for (int m = 0; m < 3; ++m) { const float d = (f - b.wood[m][0]) * b.wood[m][1] / b.wood[m][0]; loss += 1.3f * b.wood[m][2] / (1.f + 4.f * d * d); }   // la caja roba energia donde resuena
            if (bar) loss += 0.5f + 0.8f * k;
            if (palm > 0.f) { const float t = std::sin (3.14159265f * n * std::min (0.2f, 2.2f / length)); loss += palm * (9.f + 130.f * t * t + 9.f * k); }
            if (w.now.dead) loss += 95.f + 45.f * k;
            loss += w.damp * w.damp * (stop + 0.15f * stop * k);
            const float radius = std::exp (-loss / fs), a = step * f;
            w.co[i] = radius * std::cos (a); w.si[i] = radius * std::sin (a);
            if (b.pickups > 0) w.outV[i] = -w.outU[i] * f / base;
        }
        w.used = (last + 4) & ~3; w.sideUsed = (lastSide + 4) & ~3;
        for (int a = 0; a < w.contacts; ++a) for (int c = 0; c <= a; ++c)
        {
            float sum = 0; for (int i = 0; i < w.used; ++i) sum += w.hit[a][i] * w.hit[c][i] * w.si[i] / w.num[i];
            w.cross[a][c] = w.cross[c][a] = sum;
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
        if (guitar != choice (pGuitar)) { fade -= 0.2f; if (fade <= 0.f) change(); } else fade = std::min (1.f, fade + 0.2f);
        if (changed) electronics (false);
        const float b0 = bendNow; bendNow += smooth (0.008f) * (bendGoal - bendNow); if (std::abs (bendGoal - bendNow) < 1e-4f) bendNow = bendGoal;
        vibrato += 5.4f * (float) kChunk / fs; vibrato -= std::floor (vibrato);
        const bool moving = changed || wheel > 0.001f || b0 != bendNow || wheel != lastWheel;
        lastWheel = wheel;
        for (auto& w : wires)
        {
            if (w.state == Wire::idle) continue;
            w.age += (float) kChunk / fs;
            bool again = w.dirty || moving || w.age < 0.4f || w.now.technique == slide;
            if (w.pitch != w.goal)
            {
                w.pitch += smooth (0.35f * std::max (w.now.technique == slide ? 0.06f : 0.004f, now[pGlide])) * (w.goal - w.pitch);
                if (std::abs (w.goal - w.pitch) < 0.01f) w.pitch = w.goal;
                again = true;
            }
            if (w.damp != w.dampGoal) { w.damp += smooth (0.004f) * (w.dampGoal - w.damp); if (std::abs (w.dampGoal - w.damp) < 0.002f) w.damp = w.dampGoal; again = true; }
            if (w.shown < 0 || changed) { weights (w); w.shown = 1; again = true; }
            if (again) tune (w);
            w.dirty = false;
            if (w.state == Wire::releasing && w.loud < 2e-5f && w.damp > 0.9f && w.wait == 0) w.clear();
        }
    }

    void play (Wire& w, float* mix, int n)
    {
        const bool force = acoustic();
        const float height = bodies[guitar].height * 2.f * (2.1f - 1.6f * now[pBuzz]), settle = std::exp (-1.f / (0.02f * fs));
        float top = 0;
        for (int j = 0; j < n; ++j)
        {
            if (w.wait > 0)
            {
                --w.wait;
                if (w.wait == w.stopAt && w.stopAt > 0 && w.state != Wire::idle) { w.damp = w.dampGoal = 1.f; w.state = Wire::ringing; w.age = 9; tune (w); }
                if (w.wait == 0) start (w);
            }
            if (w.state == Wire::idle) continue;
            if (w.pulse > 0)
            {
                const float t = ((float) w.pulse - 0.5f) / (float) w.pulseLength, f = w.pulseForce * 2.f * std::sin (3.14159265f * t) * std::sin (3.14159265f * t);
                for (int i = 0; i < w.used; ++i) w.p[i] += f * w.pulseShape[i];
                --w.pulse;
            }
            __m128 v = _mm_setzero_ps(), u = _mm_setzero_ps();
            auto turn = [&] (int from, int to)
            {
                for (int i = from; i < to; i += 4)
                {
                    const __m128 q = _mm_load_ps (w.q.v + i), p = _mm_load_ps (w.p.v + i), co = _mm_load_ps (w.co.v + i), si = _mm_load_ps (w.si.v + i);
                    const __m128 a = _mm_add_ps (_mm_mul_ps (q, co), _mm_mul_ps (p, si)), b = _mm_sub_ps (_mm_mul_ps (p, co), _mm_mul_ps (q, si));
                    _mm_store_ps (w.q.v + i, a); _mm_store_ps (w.p.v + i, b);
                    v = _mm_add_ps (v, _mm_mul_ps (b, _mm_load_ps (w.outV.v + i)));
                    u = _mm_add_ps (u, _mm_mul_ps (a, _mm_load_ps (w.outU.v + i)));
                }
            };
            turn (0, w.used); turn (kVertical, kVertical + w.sideUsed);
            float vel = sum (v), pos = sum (u);
            if (w.crash > 0 && w.contacts > 0) { --w.crash; if (collide (w, height, vel, pos)) w.crash = std::max (w.crash, (int) (0.08f * fs)); }
            float y;
            if (force) { y = pos - w.rest; w.rest *= settle; }      // antes de soltarla, la cuerda ya empujaba: solo suena el cambio
            else y = vel * (1.f + 0.16f * std::max (-3.f, std::min (3.f, pos)));    // cerca de la cuerda el iman tira mas: de ahi el segundo armonico
            if (w.noise > 1e-6f) { y += (force ? 1.f : 0.45f) * noiseBand.run (w.noise * rng.next()); w.noise *= w.noiseFall; }
            if (w.squeak > 1e-6f) { y += (force ? 1.f : 0.5f) * squeakBand.run (w.squeak * rng.next()); w.squeak *= squeakFall; }
            top = std::max (top, std::abs (y));
            mix[j] += y;
        }
        w.loud = std::max (top, w.loud * 0.93f);
    }
    static float sum (__m128 x) { alignas (16) float a[4]; _mm_store_ps (a, x); return a[0] + a[1] + a[2] + a[3]; }

    // La cuerda no puede atravesar un traste: se le da justo el empujon que la deja apoyada. Siempre quita energia, nunca la crea.
    bool collide (Wire& w, float height, float& vel, float& pos)
    {
        float at[kContacts], push[kContacts] {};
        bool any = false;
        for (int c = 0; c < w.contacts; ++c)
        {
            __m128 a = _mm_setzero_ps();
            for (int i = 0; i < w.used; i += 4) a = _mm_add_ps (a, _mm_mul_ps (_mm_load_ps (w.hit[c] + i), _mm_load_ps (w.q.v + i)));
            at[c] = sum (a) + height * w.gap[c];
            any |= at[c] < 0.f;
        }
        if (! any) return false;
        for (int pass = 0; pass < 3; ++pass)
            for (int c = 0; c < w.contacts; ++c)
                if (at[c] < 0.f && w.cross[c][c] > 1e-6f)
                {
                    const float f = -at[c] / w.cross[c][c];
                    push[c] += f;
                    for (int d = 0; d < w.contacts; ++d) at[d] += f * w.cross[d][c];
                }
        for (int i = 0; i < w.used; ++i)
        {
            float f = 0; for (int c = 0; c < w.contacts; ++c) f += push[c] * w.hit[c][i];
            f /= w.num[i];
            const float a = w.si[i] * f, b = w.co[i] * f;
            w.q[i] += a; w.p[i] += b; vel += b * w.outV[i]; pos += a * w.outU[i];
        }
        return true;
    }

    // --- De la guitarra al cable o al microfono
    void clearSound() { for (auto* f : { &coil, &coilSoft, &noiseBand, &squeakBand, &boxHigh, &airHigh, &airTop }) f->clear(); for (auto& f : wood) f.clear(); }
    void change() { guitar = choice (pGuitar); for (auto& w : wires) w.clear(); clearSound(); newest = nullptr; fade = 0.2f; for (int i = 0; i < kParams; ++i) now[i] = target[i]; electronics (true); }
    void electronics (bool fresh)
    {
        const Body& b = bodies[guitar];
        const float t = now[pTone];
        if (b.pickups > 0) coil.low (std::max (350.f, b.resonance * std::pow (0.11f, 1.f - t)), 0.65f + (b.q - 0.65f) * t, fs);
        else airTop.low (std::max (900.f, 12500.f * std::pow (0.09f, 1.f - t)), 0.6f, fs);
        if (! fresh) return;
        noiseBand.band (3600, 0.6f, fs); squeakBand.band (2700, 1.8f, fs); squeakFall = std::exp (-1.f / (0.035f * fs));
        boxHigh.high (62, 0.7f, fs); airHigh.high (1100, 0.6f, fs);
        woods = 0;
        Rand z; z.s = 77u + 7919u * (unsigned) guitar;
        auto mode = [&] (float f, float q, float amount, float side) { if (f <= 0 || f > 0.4f * fs || woods >= kWood) return; wood[woods].band (f, q, fs); const float a = 0.7853982f * (1.f + side); woodL[woods] = amount * std::cos (a) * 1.414f; woodR[woods] = amount * std::sin (a) * 1.414f; ++woods; };
        for (int i = 0; i < 8; ++i) mode (b.wood[i][0], b.wood[i][1], b.wood[i][2], i < 2 ? 0.f : 0.45f * z.next());
        // Por encima de 1 kHz la tapa tiene tantas resonancias que se oye un tejido, no notas. A izquierda y derecha llega distinto.
        if (b.pickups == 0) for (int i = 0; i < 32; ++i)
        {
            const float f = 1050.f * std::pow (7.6f, ((float) i + 0.8f * z.next()) / 31.f);
            mode (f, 13.f + 5.f * z.next(), (z.next() > 0 ? 1.f : -1.f) * b.dense * (0.5f + 0.18f * z.next()) * std::pow (1050.f / f, 0.1f), 0.9f * z.next());
        }
    }
    void jack (const float* x, float* l, float* r, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float y = x[i];
            if (woods > 0) { const float d = y; for (int w = 0; w < woods; ++w) y += 2.2f * woodL[w] * (0.3f + 1.2f * now[pBody]) * wood[w].run (d); }
            gain += 0.03f * (std::max (0.f, fade) - gain);
            l[i] = r[i] = gain * coil.run (y);
        }
    }
    void box (const float* x, float* l, float* r, int n)
    {
        const Body& b = bodies[guitar];
        const float much = 0.25f + 1.25f * now[pBody], direct = b.air * (1.25f - 0.6f * now[pBody]);
        for (int i = 0; i < n; ++i)
        {
            const float d = boxHigh.run (x[i]);
            float a = 0, c = 0;
            for (int w = 0; w < woods; ++w) { const float y = wood[w].run (d); a += woodL[w] * y; c += woodR[w] * y; }
            const float air = direct * airTop.run (airHigh.run (d) + 0.22f * d);
            gain += 0.03f * (std::max (0.f, fade) - gain);
            l[i] = gain * (much * a + air); r[i] = gain * (much * c + air);
        }
    }

    float fs = 48000, now[kParams] {}, gain = 1, fade = 1, vibrato = 0, wheel = 0, lastWheel = 0, bendNow = 0, bendGoal = 0, squeakFall = 0.99f;
    Biquad coil, coilSoft, noiseBand, squeakBand, boxHigh, airHigh, airTop, wood[kWood];
    float woodL[kWood] {}, woodR[kWood] {};
    int woods = 0;
    Rand rng;
    Wire* newest = nullptr;
    int guitar = 0, left = 0;
    bool sustain = false, alternate = true;
};
}
