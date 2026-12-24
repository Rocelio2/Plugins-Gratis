#pragma once
// Division en graves, medios y agudos (cruces Linkwitz-Riley de 4.o orden) y compresor por bandas.
#include "Master.h"

class BandSplitter
{
public:
    void reset() { for (auto& f : filters) f.clear(); }
    void set (float low, float high, float fs)
    {
        high = std::max (high, low * 1.5f);
        if (std::abs (low - lastLow) < 0.001f * low && std::abs (high - lastHigh) < 0.001f * high && fs == lastFs) return;
        lastLow = low; lastHigh = high; lastFs = fs;
        for (int i : { 0, 1 }) filters[(size_t) i].lowPass (low, fs);
        for (int i : { 2, 3 }) filters[(size_t) i].highPass (low, fs);
        for (int i : { 4, 5, 8, 9 }) filters[(size_t) i].lowPass (high, fs);
        for (int i : { 6, 7, 10, 11 }) filters[(size_t) i].highPass (high, fs);
    }
    // La suma de las tres bandas conserva el volumen de cada frecuencia
    void split (float x, int c, float* out)
    {
        auto two = [&] (float v, int i) { return filters[(size_t) i + 1].run (filters[(size_t) i].run (v, c), c); };
        const float low = two (x, 0), rest = two (x, 2);
        out[1] = two (rest, 4);
        out[2] = two (rest, 6);
        out[0] = two (low, 8) + two (low, 10); // iguala la fase de los graves con el segundo cruce
    }

private:
    std::array<Biquad, 12> filters;
    float lastLow = 0.f, lastHigh = 0.f, lastFs = 0.f;
};

class MultiCompressor
{
public:
    struct Settings { float threshold[3], ratio[3], gain[3], low, high, attack, release, amount; int model; };
    void reset() { splitter.reset(); for (auto& c : comps) c.reset(); for (auto& r : reduction) r = 0.f; }
    void process (float* x, const Settings& s, float fs)
    {
        splitter.set (s.low, s.high, fs);
        float bands[2][3];
        for (int c = 0; c < 2; ++c) splitter.split (x[c], c, bands[c]);
        x[0] = x[1] = 0.f;
        for (int b = 0; b < 3; ++b)
        {
            const float level = std::max (std::abs (bands[0][b]), std::abs (bands[1][b]));
            auto& comp = comps[(size_t) b];
            reduction[b] = s.amount * comp.reduce (20.f * std::log10 (std::max (level, 1.0e-6f)) - s.threshold[b], modelSnap (cRatio, s.model, s.ratio[b]), s.attack, s.release, 0.f, s.model, fs);
            const float g = std::pow (10.f, 0.05f * (s.amount * s.gain[b] - reduction[b]));
            for (int c = 0; c < 2; ++c) x[c] += comp.colour (g * bands[c][b], c, 0.f, s.model, fs);
        }
    }
    float reduction[3] {};

private:
    BandSplitter splitter;
    std::array<ModelComp, 3> comps;
};
