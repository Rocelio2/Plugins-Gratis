#pragma once
// Correccion de afinacion para una sola voz o instrumento a la vez.
// Detecta el periodo (YIN) y cambia el tono saltando periodos enteros, para que el empalme no se note.
#include "ReverbEngine.h"

inline constexpr int kScaleMasks[] = {
    0xFFF,                                                   // Cromatica
    1 | 1 << 2 | 1 << 4 | 1 << 5 | 1 << 7 | 1 << 9 | 1 << 11, // Mayor
    1 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10, // Menor
    1 | 1 << 2 | 1 << 4 | 1 << 7 | 1 << 9,                    // Pentatonica mayor
    1 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 10,                   // Pentatonica menor
    1 | 1 << 3 | 1 << 5 | 1 << 6 | 1 << 7 | 1 << 10,          // Blues
};

struct TunerSettings { int key = 0, scale = 0; float amount = 1.f, speedMs = 0.f, toleranceCents = 0.f, transpose = 0.f; };

class Tuner
{
public:
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        for (auto& l : line) l.allocate ((int) (0.09f * fs) + 8);
        dec = std::max (1, (int) (fs / 12000.f + 0.5f));
        full.assign ((size_t) (0.06f * fs) + 64, 0.f);
        low.assign (512, 0.f);
        reset();
    }

    void reset()
    {
        for (auto& l : line) l.clear();
        std::fill (full.begin(), full.end(), 0.f);
        std::fill (low.begin(), low.end(), 0.f);
        fullPos = lowPos = decCount = hop = 0;
        aa1 = aa2 = 0.f;
        period = 0.005f * fs;
        voiced = false;
        history.fill (-1.f);
        note = -1;
        wanted = corr = 0.f;
        delay = 2.f; oldDelay = 2.f;
        fade = 0.f; fadeStep = 0.f;
    }

    void process (float* x, const TunerSettings& s)
    {
        const float mono = 0.5f * (x[0] + x[1]);
        full[(size_t) fullPos] = mono;
        fullPos = (fullPos + 1) % (int) full.size();
        const float k = 1.f - std::exp (-6.2831853f * 1800.f / fs);
        aa1 += k * (mono - aa1);
        aa2 += k * (aa1 - aa2);
        if (++decCount >= dec)
        {
            decCount = 0;
            low[(size_t) lowPos] = aa2;
            lowPos = (lowPos + 1) % (int) low.size();
        }
        if (++hop >= (int) (0.005f * fs)) { hop = 0; detect(); choose (s); }

        const float ms = voiced ? std::max (0.5f, s.speedMs) : 60.f;
        corr += (1.f - std::exp (-1000.f / (ms * fs))) * ((voiced ? wanted : 0.f) - corr);
        const float ratio = std::pow (2.f, (corr * s.amount + s.transpose) / 12.f);

        const float fadeLen = std::min (0.006f * fs, 0.6f * period);
        const float lowest = 2.f + fadeLen * std::max (0.f, ratio - 1.f);
        delay += 1.f - ratio;
        oldDelay += 1.f - ratio;
        if (fade <= 0.f)
        {
            float jump = 0.f;
            if (delay < lowest) jump = period;
            else if (delay > lowest + period * 1.02f + 1.f) jump = -period;
            if (jump != 0.f)
            {
                oldDelay = delay;
                delay = std::max (lowest, delay + jump);
                fade = 1.f;
                fadeStep = 1.f / fadeLen;
            }
        }
        for (int c = 0; c < 2; ++c)
        {
            line[(size_t) c].push (x[c]);
            float y = line[(size_t) c].read (std::max (1.f, delay));
            if (fade > 0.f) y += fade * (line[(size_t) c].read (std::max (1.f, oldDelay)) - y);
            x[c] = y;
        }
        fade -= fadeStep;
        if (fade < 0.f) fade = 0.f;
    }

    bool isVoiced() const { return voiced; }
    float periodSamples() const { return period; }

private:
    void detect()
    {
        constexpr int W = 300, minLag = 11, maxLag = 175;
        std::array<float, W + maxLag> b;
        const int n = (int) low.size();
        float energy = 0.f;
        for (int i = 0; i < W + maxLag; ++i)
        {
            b[(size_t) i] = low[(size_t) ((lowPos - 1 - i + n) % n)];
            energy += b[(size_t) i] * b[(size_t) i];
        }
        voiced = false;
        if (energy / (float) (W + maxLag) < 3.0e-6f) return;

        std::array<float, maxLag + 1> cmnd;
        cmnd[0] = 1.f;
        float sum = 0.f;
        for (int t = 1; t <= maxLag; ++t)
        {
            float d = 0.f;
            for (int i = 0; i < W; ++i)
            {
                const float e = b[(size_t) i] - b[(size_t) (i + t)];
                d += e * e;
            }
            sum += d;
            cmnd[(size_t) t] = sum > 0.f ? d * (float) t / sum : 1.f;
        }
        int best = -1;
        for (int t = minLag; t < maxLag; ++t)
            if (cmnd[(size_t) t] < 0.15f)
            {
                while (t + 1 < maxLag && cmnd[(size_t) (t + 1)] < cmnd[(size_t) t]) ++t;
                best = t;
                break;
            }
        if (best < 0) return;

        // Afina el periodo con la señal completa
        const int m = (int) full.size(), window = (int) (0.025f * fs);
        auto diff = [&] (int lag)
        {
            float d = 0.f;
            int i0 = (fullPos - 1 + m) % m, i1 = (fullPos - 1 - lag + 2 * m) % m;
            for (int i = 0; i < window; ++i)
            {
                const float e = full[(size_t) i0] - full[(size_t) i1];
                d += e * e;
                if (--i0 < 0) i0 = m - 1;
                if (--i1 < 0) i1 = m - 1;
            }
            return d;
        };
        int lag = best * dec;
        float lagValue = diff (lag);
        for (int l = (best - 1) * dec; l <= (best + 1) * dec; ++l)
        {
            const float v = diff (l);
            if (v < lagValue) { lagValue = v; lag = l; }
        }
        const float a = diff (lag - 1), c = diff (lag + 1), denom = a - 2.f * lagValue + c;
        const float p = (float) lag + (denom > 1.0e-12f ? 0.5f * (a - c) / denom : 0.f);
        history = { history[1], history[2], p };
        // La mediana de 3 descarta saltos sueltos de octava
        const float lo = std::min (history[1], history[2]), hi = std::max (history[1], history[2]);
        period = history[0] < 0.f ? p : std::max (lo, std::min (hi, history[0]));
        if (period < 0.f) period = p;
        voiced = true;
    }

    void choose (const TunerSettings& s)
    {
        if (! voiced) { note = -1; history.fill (-1.f); return; }
        const float midi = 69.f + 12.f * std::log2 (fs / period / 440.f);
        const int mask = kScaleMasks[std::min (5, std::max (0, s.scale))];
        auto allowed = [&] (int n) { return ((mask >> (((n - s.key) % 12 + 12) % 12)) & 1) != 0; };
        const int centre = (int) std::floor (midi + 0.5f);
        int nearest = centre;
        float bestDistance = 99.f;
        for (int n = centre - 4; n <= centre + 4; ++n)
            if (allowed (n) && std::abs ((float) n - midi) < bestDistance)
            {
                bestDistance = std::abs ((float) n - midi);
                nearest = n;
            }
        // Un pequeño margen evita que tiemble entre dos notas
        if (note < 0 || ! allowed (note) || std::abs ((float) note - midi) > bestDistance + 0.15f) note = nearest;
        const float error = (float) note - midi, tolerance = 0.01f * s.toleranceCents;
        wanted = std::abs (error) <= tolerance ? 0.f : error - (error > 0.f ? tolerance : -tolerance);
    }

    float fs = 48000.f;
    std::array<ReverbEngine::Delay, 2> line;
    std::vector<float> full, low;
    std::array<float, 3> history {};
    int fullPos = 0, lowPos = 0, dec = 4, decCount = 0, hop = 0, note = -1;
    float aa1 = 0.f, aa2 = 0.f, period = 240.f, wanted = 0.f, corr = 0.f;
    float delay = 2.f, oldDelay = 2.f, fade = 0.f, fadeStep = 0.f;
    bool voiced = false;
};
