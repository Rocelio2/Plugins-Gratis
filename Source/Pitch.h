#pragma once
// Cambia el tono sin cambiar la velocidad. Sirve con acordes: al saltar en el tiempo busca el punto
// donde la onda mas se parece a si misma y funde los dos trozos, igual en los dos canales.
#include "ReverbEngine.h"

class PitchEffect
{
public:
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        for (auto& l : line) l.allocate ((int) (0.16f * fs) + 8);
        window = 0.05f * fs;
        fadeLength = 0.01f * fs;
        step = std::max (1, (int) (fs / 12000.f));
        reset();
    }
    void reset() { for (auto& l : line) l.clear(); delay = 4.f; oldDelay = 4.f; fade = 1.f; active = 0.f; semitones = 0.f; fresh = true; }

    void process (float* x, float wantedSemitones, float glideMs, float mix)
    {
        for (int c = 0; c < 2; ++c) line[(size_t) c].push (x[c]);
        if (fresh) { semitones = wantedSemitones; fresh = false; }
        semitones += (1.f - std::exp (-1000.f / (std::max (1.f, glideMs) * fs))) * (wantedSemitones - semitones);
        const bool shifting = std::abs (semitones) > 0.005f;
        active += (1.f - std::exp (-1.f / (0.008f * fs))) * ((shifting ? 1.f : 0.f) - active);
        if (! shifting && active < 0.0005f) { active = 0.f; return; }

        const float ratio = std::pow (2.f, semitones / 12.f), drift = 1.f - ratio;
        const float nearest = 4.f + fadeLength * std::max (0.f, ratio - 1.f);
        delay += drift;
        if (fade < 1.f) { oldDelay = std::max (2.f, oldDelay + drift); fade = std::min (1.f, fade + 1.f / fadeLength); }
        else if (drift > 0.f && delay > nearest + window) jump (-1.f, nearest);
        else if (drift < 0.f && delay < nearest) jump (1.f, nearest);
        delay = std::min (std::max (delay, 2.f), 0.12f * fs);

        const float a = 0.5f - 0.5f * std::cos (3.1415927f * fade);
        for (int c = 0; c < 2; ++c)
        {
            const auto& l = line[(size_t) c];
            float y = l.read (delay);
            if (fade < 1.f) y = a * y + (1.f - a) * l.read (oldDelay);
            x[c] += active * mix * (y - x[c]);
        }
    }

private:
    float mid (int d) const { const auto& l = line[0]; const auto& r = line[1]; return l.buf[(size_t) ((l.w - d) & l.mask)] + r.buf[(size_t) ((r.w - d) & r.mask)]; }
    float likeness (int from, int to) const
    {
        float cross = 0.f, energy = 1.0e-9f;
        for (int i = 0, n = (int) (0.02f * fs); i < n; i += step) { const float p = mid (from + i), q = mid (to + i); cross += p * q; energy += q * q; }
        return cross / std::sqrt (energy);
    }
    void jump (float direction, float nearest)
    {
        const int from = (int) delay;
        int best = (int) (0.75f * window);
        float score = -1.0e9f;
        auto consider = [&] (int distance)
        {
            const int to = from + (int) direction * distance;
            if (to < (int) nearest) return;
            if (const float s = likeness (from, to); s > score) { score = s; best = distance; }
        };
        for (int d = (int) (0.45f * window); d <= (int) window; d += step) consider (d);
        const int centre = best;
        for (int d = centre - step + 1; d < centre + step; ++d) consider (d);
        oldDelay = delay;
        delay = std::max (nearest, delay + direction * (float) best);
        fade = 0.f;
    }

    std::array<ReverbEngine::Delay, 2> line;
    float fs = 48000.f, window = 2400.f, fadeLength = 480.f, delay = 4.f, oldDelay = 4.f, fade = 1.f, active = 0.f, semitones = 0.f;
    int step = 4;
    bool fresh = true;
};
