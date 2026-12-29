// Toca la misma frase con el motor limpio y con el analogico y la guarda en crudo: float estereo a 48 kHz
#include "../Source/Synth.h"
#include "../Source/Presets.h"
#include <cstdio>
#include <memory>
#include <string>
using namespace ss;

static double bandaK (std::vector<float>& x, double hz, bool alto) { double a = 0, b = 0, s = 0; const double k = 1 - std::exp (-6.2831853 * hz / 48000); for (float v : x) { a += (v - a) * k; b += (a - b) * k; double y = b; if (alto) { y = v - a; static double c = 0; c += (y - c) * k; y -= c; } s += y * y; } return 10 * std::log10 (s / (double) x.size() + 1e-12); }
static double volumen (const std::vector<float>& x) { auto bi = [] (std::vector<double> v, double b0, double b1, double b2, double a1, double a2) { double p = 0, q = 0; for (auto& y : v) { const double o = b0 * y + p; p = b1 * y - a1 * o + q; q = b2 * y - a2 * o; y = o; } return v; }; auto y = bi (bi (std::vector<double> (x.begin(), x.end()), 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585), 1, -2, 1, -1.99004745483398, 0.99007225036621); double s = 0; for (double v : y) s += v * v; return 10 * std::log10 (s / (double) y.size() + 1e-12); }

int main()
{
    struct Ev { float t; int n; bool on; };
    std::vector<Ev> frase; auto pon = [&] (float a, float b, std::initializer_list<int> l) { for (int n : l) { frase.push_back ({ a, n, true }); frase.push_back ({ b, n, false }); } };
    pon (0.f, 0.9f, { 36 }); pon (1.f, 1.45f, { 60 }); pon (1.5f, 1.95f, { 63 }); pon (2.f, 2.9f, { 67 }); pon (3.f, 4.8f, { 36, 60, 63, 67 }); pon (5.f, 6.8f, { 32, 60, 63, 68 });
    std::vector<Ev> bajo; for (int i = 0; i < 14; ++i) { const int n[] { 36, 36, 48, 36, 39, 41, 43, 36, 36, 48, 34, 36, 31, 32 }; bajo.push_back ({ 0.5f * (float) i, n[i], true }); bajo.push_back ({ 0.5f * (float) i + 0.42f, n[i], false }); }
    auto motor = [] (int m, int p, bool ana) { auto e = std::make_unique<Engine>(); e->analogico = ana; if (p >= 0) presetValues (m, p, e->target[m]); e->global[gModel] = (float) m; e->prepare (48000); return e; };
    for (int v = 0; v < 2; ++v) for (int m = 0; m < kModels; ++m) for (int p = 0; p < 6; ++p)
    {
        const int cual = p * kPresetCount[m] / 6; const std::string f = "audio/" + std::string (v ? "B" : "0") + "_" + std::to_string (m) + "_" + std::to_string (cual) + ".f32"; auto e = motor (m, cual, v > 0); auto* s = std::fopen (f.c_str(), "wb"); if (s == nullptr) return 1;
        const bool grave = std::strstr (presetName (m, cual), "ajo") != nullptr || std::strcmp (presetFamily (m, cual), "Bajos") == 0;
        for (int i = 0; i < 48000 * 15 / 2; i += 16) { for (auto& x : grave ? bajo : frase) if ((int) (x.t * 48000) / 16 == i / 16) { if (x.on) e->noteOn (x.n, 0.9f); else e->noteOff (x.n); } float l[16], r[16], z[32]; e->render (l, r, 16); for (int k = 0; k < 16; ++k) { z[2 * k] = l[k]; z[2 * k + 1] = r[k]; } std::fwrite (z, 4, 32, s); }
        std::fclose (s);
    }
    auto* t = std::fopen ("audio/tabla.txt", "wb"); if (t == nullptr) return 1; int num = 0; // preset, y antes y despues: volumen, graves, agudos, pico
    for (int m = 0; m < kModels; ++m) for (int c = 0; c < kPresetCount[m]; ++c)
    {
        std::fprintf (t, "%d|%d/%d %s|%s", num++, m, c, presetFamily (m, c), presetName (m, c)); const bool grave = std::strstr (presetName (m, c), "ajo") != nullptr || std::strcmp (presetFamily (m, c), "Bajos") == 0;
        for (int v = 0; v < 2; ++v) { auto e = motor (m, c, v > 0); for (int n : grave ? std::vector<int> { 36 } : std::vector<int> { 48, 60, 64, 67 }) e->noteOn (n, 0.9f); std::vector<float> l (72000), r (72000), x; e->render (l.data(), r.data(), 72000); float pico = 0; for (int i = 0; i < 72000; ++i) { x.push_back ((l[i] + r[i]) * 0.5f); pico = std::max (pico, std::max (std::abs (l[i]), std::abs (r[i]))); } std::fprintf (t, "|%.1f|%.1f|%.1f|%.2f", volumen (x), bandaK (x, 150, false), bandaK (x, 3000, true), pico); }
        std::fprintf (t, "\n");
    }
    std::fclose (t);
}
