#pragma once
// La guitarra completa: la mano, las cuerdas y detras los pedales y el ampli, que son los mismos de Polytheist. Sin JUCE.
#include "Player.h"
#include "../../Polytheist/Source/Pedals.h"

namespace ap
{
class Sound
{
public:
    Engine strings;
    Player hand { strings };
    float* target = strings.target;

    void prepare (double rate)
    {
        fs = (float) rate; strings.prepare (rate); hand.prepare (fs); board.prepare (fs); clear();
        for (int i = 0; i < kParams; ++i) now[i] = target[i];
        tone (1.f);
    }
    void noteOn (int n, float v) { hand.noteOn (n, v); }
    void noteOff (int n) { hand.noteOff (n); }
    void panic() { hand.reset(); strings.panic(); board.reset(); clear(); }

    // bpm y posicion del programa; si no esta sonando, la mano lleva su propio compas
    void render (float* l, float* r, int count, double beat, double bpm, bool rolling)
    {
        const float beatLength = (float) (60. / std::max (20., bpm) * fs);
        int at = 0;
        while (at < count)
        {
            const int n = std::min (kChunk, count - at);
            const double here = rolling ? beat + at / (double) beatLength : own;
            hand.advance (n, here, beatLength, rolling);
            float a[kChunk], b[kChunk];
            strings.render (a, b, n);
            pedals(); tone (1.f - std::exp (-(float) n / (0.02f * fs)));
            const bool on = board.busy (true);
            for (int i = 0; i < n; ++i)
            {
                float x[2] = { a[i], b[i] };
                if (on) board.process (x, true, here + i / (double) beatLength, beatLength);
                for (int c = 0; c < 2; ++c)
                {
                    float y = high[c].run (mid[c].run (low[c].run (x[c])));
                    dc[c] += 0.0012f * (y - dc[c]);
                    x[c] = (y - dc[c]) * out;
                }
                // Limitador: los golpes mas altos bajan sin romperse
                top = std::max (std::max (std::abs (x[0]), std::abs (x[1])), top * fall);
                const float hold = top > 0.7f ? (0.7f + 0.25f * (1.f - std::exp (-2.f * (top - 0.7f)))) / top : 1.f;
                l[at + i] = clean (x[0] * hold); r[at + i] = clean (x[1] * hold);
            }
            own += n / (double) beatLength; at += n;
        }
    }

private:
    PedalBoard board;
    Biquad low[2], mid[2], high[2];
    float fs = 48000, now[kParams] {}, out = 1, dc[2] {}, top = 0, fall = 0.999f; double own = 0;

    static float clean (float x) { return std::abs (x) < 1e-6f ? 0.f : std::max (-1.f, std::min (1.f, x)); }
    void clear() { for (int c = 0; c < 2; ++c) { low[c].clear(); mid[c].clear(); high[c].clear(); dc[c] = 0; } top = 0; own = 0; fall = std::exp (-1.f / (0.05f * fs)); }
    int choice (int p) const { return (int) (target[p] + 0.5f); }
    void tone (float k)
    {
        bool moved = k >= 1.f;
        for (int p : { pLow, pMid, pMidF, pHigh, pLev, pVol }) if (now[p] != target[p]) { now[p] += k * (target[p] - now[p]); if (std::abs (now[p] - target[p]) < 1e-4f * (defs[p].hi - defs[p].lo)) now[p] = target[p]; moved = true; }
        if (! moved) return;
        for (int c = 0; c < 2; ++c) { low[c].shelf (120, now[pLow], false, fs); mid[c].peak (now[pMidF], 0.9f, now[pMid], fs); high[c].shelf (3200, now[pHigh], true, fs); }
        out = fromDb (now[pLev] + now[pVol]);
    }
    void pedals()
    {
        PedalBoard::Slots s; auto put = [&] (int i, bool on, int type, float a, float b, float c, float d) { s[(size_t) i].type = on ? type : 0; s[(size_t) i].on = on; s[(size_t) i].knob = { 0.01f * a, 0.01f * b, 0.01f * c, 0.01f * d }; };
        const float comp = target[pComp], wah = target[pWah], drive = target[pDrive], amp = target[pAmp], mod = target[pMod], echo = target[pEcho], room = target[pRoom];
        put (0, comp > 0.01f, pdComp, 20 + 65 * comp, 45, 50, 50);
        put (1, wah > 0.01f, pdAutoWah, 25 + 60 * wah, 55 + 20 * wah, 40 + 30 * wah, 35);
        static const int drives[] = { 0, pdDriveSoft, pdDriveClear, pdDist, pdFuzzWall, pdMetal }, amps[] = { 0, pdAmpClean, pdAmpCrunch, pdAmpHeavy }, mods[] = { 0, pdChorus, pdPhaser, pdFlanger, pdVibe, pdTrem }, echoes[] = { pdTape, pdAnalog, pdDigital, pdReverse };
        const int d = choice (pDriveT), m = choice (pModT), e = choice (pEchoT);
        put (2, d > 0, drives[d], 100 * drive, d == 5 ? 40.f : 52.f, d == 5 ? 45.f : 48.f, 50);
        put (3, choice (pAmpT) > 0, amps[choice (pAmpT)], 100 * amp, 50, 52, 56);
        put (4, m > 0 && mod > 0.01f, mods[m], m == 5 ? 55.f : m == 2 ? 28.f : 32.f, 25 + 65 * mod, m == 1 ? 65.f : m == 5 ? 20.f : 40.f, m == 1 ? 25 + 40 * mod : m == 3 ? 75.f : m == 2 ? 100.f : 50.f);
        put (5, echo > 0.01f, echoes[e], e == 2 ? 50.f : e == 3 ? 55.f : 54.f, 25 + 30 * echo, 50, 60 * echo);
        put (6, room > 0.01f, choice (pRoomT) == 1 ? pdSpring : pdRoom, 30 + 45 * room, choice (pRoomT) == 1 ? 60.f : 35 + 40 * room, 55, 70 * room);
        board.set (s);
    }
};
}
