#pragma once
// La mano que toca: elige los acordes como en un mastil de verdad y los rasguea, arpegia o apaga al tempo. Sin JUCE.
#include "Engine.h"
#include <array>

namespace ap
{
using Shape = std::array<int, kCourses>;   // traste de cada cuerda; -1, no suena

// Busca la postura mas comoda que tenga todas las notas del acorde, con el bajo pedido abajo del todo
inline Shape findShape (const int* open, unsigned notes, int root, int hand, int lowest = 0)
{
    Shape best; best.fill (-1); float cost = 1e9f;
    auto has = [&] (int n) { return ((notes >> (((n % 12) + 12) % 12)) & 1u) != 0; };
    for (int p = 0; p <= 12; ++p) for (const bool openOk : { true, false })
        for (int bass = lowest; bass < 4; ++bass)
        {
            Shape s; s.fill (-1); unsigned got = 0; int low = 99, pressed = 0;
            auto fits = [&] (int f) { return f == 0 ? openOk && p <= 2 : f >= std::max (1, p) && f <= std::max (1, p) + 3; };
            int f0 = -1; for (int f = 0; f <= 15 && f0 < 0; ++f) if (fits (f) && (open[bass] + f) % 12 == root) f0 = f;
            if (f0 < 0) continue;
            s[(size_t) bass] = f0; got |= 1u << root;
            for (int i = bass + 1; i < kCourses; ++i)
            {
                int pickOne = -1;
                for (int f = 0; f <= 16; ++f) if (fits (f) && has (open[i] + f)) { if (pickOne < 0) pickOne = f; if (((got >> ((open[i] + f) % 12)) & 1u) == 0) { pickOne = f; break; } }
                s[(size_t) i] = pickOne; if (pickOne >= 0) got |= 1u << ((open[i] + pickOne) % 12);
            }
            int sounding = 0, holes = 0, high = 0; bool air = false;
            for (int i = bass; i < kCourses; ++i) { const int f = s[(size_t) i]; if (f < 0) { ++holes; continue; } ++sounding; high = std::max (high, f); if (f > 0) { low = std::min (low, f); ++pressed; } else air = true; }
            int same = 0; if (! air) { for (int i = bass; i < kCourses; ++i) same += s[(size_t) i] == low; if (same > 1) pressed -= same - 1; }   // cejilla
            int missing = 0; for (int n = 0; n < 12; ++n) missing += ((notes >> n) & 1u) != 0 && ((got >> n) & 1u) == 0;
            const float c = 9.f * (float) missing + 2.2f * (float) holes + 1.1f * (float) (6 - sounding) + 0.1f * (float) pressed + (air && high > 3 ? 3.f : 0.f) + 7.f * (float) std::max (0, pressed - 4) + 0.55f * std::abs ((float) (low == 99 ? 0 : low) - (float) std::max (1, hand)) + (same > 1 ? 1.f : 0.f) + 0.1f * (float) high;
            if (c < cost) { cost = c; best = s; }
        }
    return best;
}

class Player
{
public:
    explicit Player (Engine& e) : engine (e) {}
    void prepare (float rate) { fs = rate; reset(); }
    void reset() { held = 0; count = 0; for (auto& e : events) e.at = -1; clock = 0; step = -1; gather = -1; idle = 1e9f; keyTech = keyMode = -1; shape.fill (-1); shown = 0; }

    // Teclas graves: C0 a E0 cambian la forma de tocar; C1 en adelante, notas, rasgueo, arpegio, funk y quintas
    static int techKey (int n) { return n == 12 ? 0 : n == 14 ? 1 : n == 16 ? 2 : n == 17 ? 3 : n == 19 ? 4 : -1; }
    static int modeKey (int n) { return n == 24 ? 0 : n == 26 ? 1 : n == 28 ? 2 : n == 29 ? 3 : n == 31 ? 4 : -1; }
    static int patternFor (int mode) { static const int first[] = { 0, 3, 11, 19, 26 }; return first[mode]; }
    int technique() const { return keyTech >= 0 ? keyTech : choice (pTech); }
    int pattern() const { const int p = choice (pPlay); return keyMode < 0 || patterns[p].mode == keyMode ? p : patternFor (keyMode); }
    void forgetKeys() { keyTech = keyMode = -1; }
    const Shape& currentShape() const { return shape; }
    int stepNow() const { return shown; }

    void noteOn (int n, float velocity)
    {
        if (n < 36) { const int t = techKey (n), m = modeKey (n); if (t >= 0) keyTech = t; if (m >= 0) { keyMode = m; stopAll(); } if (n < 34) return; }
        sync();
        if (patterns[pattern()].mode == mNotes) { engine.noteOn (n, velocity, technique()); return; }
        for (int i = 0; i < count; ++i) if (keys[i] == n) { for (int k = i; k + 1 < count; ++k) keys[k] = keys[k + 1]; --count; break; }
        if (count < 16) keys[count++] = n;
        strength = velocity;
        // En vivo espera un instante a que lleguen todos los dedos. Con la cancion sonando, o el acorde ya completo, entra a su tiempo
        if (gather < 0) gather = song ? (int) (0.002f * fs) : (int) (0.011f * fs);
        if (count >= 3) gather = 0;
    }
    void noteOff (int n)
    {
        if (n < 34) return;
        engine.noteOff (n);
        for (int i = 0; i < count; ++i) if (keys[i] == n) { for (int k = i; k + 1 < count; ++k) keys[k] = keys[k + 1]; --count; break; }
        if (count == 0 && patterns[pattern()].mode != mNotes && gather < 0) { idle = 0; letting = true; }
    }
    void sustain (bool on) { engine.setSustain (on); if (! on && count == 0 && lastMode > mNotes) engine.letGoAll(); }
    void stopAll() { count = 0; gather = -1; letting = false; step = -1; for (auto& e : events) e.at = -1; engine.letGoAll(); }

    // Avanza n muestras. beat: posicion en negras; beatLength: muestras por negra; rolling: el programa esta sonando
    void advance (int n, double beat, float beatLength, bool rolling)
    {
        const auto& p = patterns[pattern()];
        song = rolling; sync();
        for (auto& e : events) if (e.at >= 0) { if (e.at < n) { fire (e); e.at = -1; } else e.at -= n; }
        if (letting) { idle += (float) n; if (idle > 0.03f * fs) { letting = false; step = -1; for (auto& e : events) e.at = -1; if (! engine.sustained()) engine.letGoAll(); } }
        bool fresh = false;
        if (gather >= 0) { gather -= n; if (gather < 0) { gather = -1; letting = false; if (count > 0) { choose (p.mode); fresh = true; } } }
        if (p.mode == mNotes || count == 0 || shapeEmpty()) return;
        if (p.perBeat == 0) { if (fresh) hit (p.steps[0], p, 0, 0); return; }
        const int length = (int) std::strlen (p.steps);
        if (! rolling) { if (step < 0 && fresh) clock = 0; else clock += n / (double) beatLength; beat = clock; }
        const double at = beat * p.perBeat; int k = (int) std::floor (at + 1e-6); const double part = at - k;
        if (step < 0 || (fresh && rolling && lastStep < k - 1)) { if (part > 0.3 && ! fresh) return; step = k; lastStep = k; run (p, k, length, beatLength); if (fresh && p.steps[((k % length) + length) % length] == '.' && p.mode != mArp) hit ('D', p, 0, beatLength); return; }
        if (k != lastStep) { lastStep = k; run (p, k, length, beatLength); }
    }

private:
    struct Event { int at = -1, course = 0; Stroke stroke; bool stop = false; };
    Engine& engine;
    Event events[96];
    int keys[16] {}, count = 0, held = 0, gather = -1, step = -1, lastStep = 0, shown = 0, keyTech = -1, keyMode = -1, lastMode = -1, root = 0;
    float fs = 48000, strength = 0.8f, idle = 0; double clock = 0;
    bool letting = false, song = false;
    Shape shape { -1, -1, -1, -1, -1, -1 };
    Rand rng { 0x1234567u };

    int choice (int p) const { return (int) (engine.target[p] + 0.5f); }
    void sync() { const int m = patterns[pattern()].mode; if (m != lastMode) { if (lastMode >= 0) stopAll(); lastMode = m; } }
    bool shapeEmpty() const { for (int f : shape) if (f >= 0) return false; return true; }
    void later (float at, int course, const Stroke& s) { for (auto& e : events) if (e.at < 0) { e.at = std::max (0, (int) at); e.course = course; e.stroke = s; e.stop = false; return; } }
    void laterStop (float at, int course) { for (auto& e : events) if (e.at < 0) { e.at = std::max (0, (int) at); e.course = course; e.stop = true; return; } }
    void fire (const Event& e) { if (e.stop) engine.letGo (e.course); else engine.strike (e.course, e.stroke); }

    void choose (Mode mode)
    {
        int low = 127; unsigned notes = 0;
        for (int i = 0; i < count; ++i) { low = std::min (low, keys[i]); notes |= 1u << (keys[i] % 12); }
        root = low % 12;
        if ((notes & (notes - 1)) == 0)
        {
            static const int kinds[7][4] = { { 0, 4, 7, 0 }, { 0, 3, 7, 0 }, { 0, 4, 7, 10 }, { 0, 3, 7, 10 }, { 0, 4, 7, 11 }, { 0, 5, 7, 0 }, { 0, 7, 0, 0 } };
            notes = 0; for (int k : kinds[choice (pChord)]) notes |= 1u << ((root + k) % 12);
        }
        int open[kCourses]; for (int i = 0; i < kCourses; ++i) open[i] = engine.openNote (i);
        const Shape before = shape;
        if (mode == mPower)
        {
            shape.fill (-1);
            int best = -1, bf = 99; for (int i = 0; i < 3; ++i) { const int f = ((root - open[i]) % 12 + 12) % 12; if (f <= 9 && f + (i > 0 ? 2 : 0) < bf) { bf = f + (i > 0 ? 2 : 0); best = i; } }
            if (best >= 0) { const int f = ((root - open[best]) % 12 + 12) % 12, bass = open[best] + f; for (int i = 0; i < 3; ++i) { static const int above[] = { 0, 7, 12 }; const int g = bass + above[i] - open[best + i]; if (g >= 0 && g <= 16) shape[(size_t) (best + i)] = g; } }
        }
        else if (mode == mFunk)
        {
            // En funk mandan las cuatro cuerdas finas, a media altura del mastil
            shape = findShape (open, notes, root, std::max (4, choice (pHand)), 2);
        }
        else shape = findShape (open, notes, root, choice (pHand));
        for (int i = 0; i < kCourses; ++i) if (shape[(size_t) i] < 0 && before[(size_t) i] >= 0) engine.letGo (i);
    }
    void run (const Pattern& p, int k, int length, float beatLength)
    {
        shown = ((k % length) + length) % length;
        const float size = beatLength / (float) p.perBeat, swung = (k & 1) != 0 && p.perBeat != 3 ? 0.33f * engine.target[pSwing] * size : 0.f;
        hit (p.steps[shown], p, swung, size);
    }
    int stringOf (char c) const
    {
        int top[kCourses], n = 0; for (int i = kCourses - 1; i >= 0; --i) if (shape[(size_t) i] >= 0) top[n++] = i;
        if (n == 0) return -1;
        if (c == 'b') return top[n - 1];
        if (c == 'a') return top[std::max (0, n - 2)];
        return top[std::min (std::max (0, n - 2), c - '1')];
    }
    void hit (char c, const Pattern& p, float delay, float size)
    {
        if (c == '.' || c == 0) return;
        const float h = engine.target[pHuman]; delay += std::max (0.f, 0.006f * h * (1.f + rng.next()) * fs);
        const float accent = std::strchr ("DURmPQb", c) != nullptr ? 1.f : c == 'x' || c == 'y' ? 0.8f : 0.78f;
        auto stroke = [&] (int course, float v, bool up, bool dead)
        {
            Stroke s; s.note = engine.openNote (course) + std::max (0, shape[(size_t) course]); s.velocity = clamp01 (strength * v * (1.f + 0.1f * h * rng.next())); s.up = up; s.dead = dead;
            s.technique = technique() == slide ? (int) pick : technique(); return s;
        };
        const float ring = p.ring > 0 && size > 0 ? p.ring * (0.35f + 1.1f * engine.target[pGate]) * size : 0.f;
        auto one = [&] (int course, float v, float at) { if (course < 0) return; later (at, course, stroke (course, v, false, false)); };
        if (c == '-') { for (int i = 0; i < kCourses; ++i) laterStop (delay, i); return; }
        if (p.mode == mArp)
        {
            // Lo que suena se queda sonando, como al dejar puesta la mano
            if (c == 'P') { one (stringOf ('b'), 1.f, delay); one (stringOf ('1'), 0.85f, delay + 0.002f * fs); }
            else if (c == 'Q') { one (stringOf ('b'), 1.f, delay); for (int i = 1; i <= 3; ++i) one (stringOf ((char) ('0' + i)), 0.8f, delay + 0.0015f * (float) i * fs); }
            else if (c == 'Z') for (int i = 1; i <= 3; ++i) one (stringOf ((char) ('0' + i)), 0.72f, delay + 0.0015f * (float) i * fs);
            else one (stringOf (c), c == 'b' ? 0.95f : c == 'a' ? 0.82f : 0.74f + 0.06f * rng.next(), delay);
            return;
        }
        if (c == 'b' || c == 'a') { one (stringOf (c), 0.95f, delay); return; }
        const bool up = c == 'U' || c == 'u' || c == 'y', dead = c == 'x' || c == 'y';
        int order[kCourses], n = 0;
        for (int i = 0; i < kCourses; ++i) { const int s = up ? kCourses - 1 - i : i; if (shape[(size_t) s] < 0 || (up && n >= 4)) continue; order[n++] = s; }
        const float open = engine.target[pStrum] * fs * (dead ? 0.5f : up ? 0.7f : 1.f) * (p.mode == mFunk ? 0.45f : p.mode == mPower ? 0.35f : 1.f) * (1.f + 0.25f * h * rng.next());
        for (int i = 0; i < n; ++i)
        {
            if (c == 'm' && i > 1) break;
            const float t = n > 1 ? (float) i / 5.f : 0.f;
            auto s = stroke (order[i], accent * (up ? 0.86f : 1.f) * (0.92f + 0.12f * t), up, dead);
            if (c == 'm') s.technique = mute;
            later (delay + open * std::pow (t, 0.85f), order[i], s);
            if (ring > 0.f && ! dead) laterStop (delay + open * t + ring, order[i]);
        }
    }
};
}
