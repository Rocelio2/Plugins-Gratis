// Toca la misma frase sin desgaste, con el de fabrica y muy gastada y la guarda en crudo: float estereo a 48 kHz
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include <cstdio>
#include <memory>
#include <string>
using namespace sr;

static double bandaK (std::vector<float>& x, double hz, bool alto) { double a = 0, b = 0, s = 0; const double k = 1 - std::exp (-6.2831853 * hz / 48000); for (float v : x) { a += (v - a) * k; b += (a - b) * k; double y = b; if (alto) { y = v - a; static double c = 0; c += (y - c) * k; y -= c; } s += y * y; } return 10 * std::log10 (s / (double) x.size() + 1e-12); }
static double volumen (const std::vector<float>& x) { auto bi = [] (std::vector<double> v, double b0, double b1, double b2, double a1, double a2) { double p = 0, q = 0; for (auto& y : v) { const double o = b0 * y + p; p = b1 * y - a1 * o + q; q = b2 * y - a2 * o; y = o; } return v; }; auto y = bi (bi (std::vector<double> (x.begin(), x.end()), 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585), 1, -2, 1, -1.99004745483398, 0.99007225036621); double s = 0; for (double v : y) s += v * v; return 10 * std::log10 (s / (double) y.size() + 1e-12); }

int main()
{
    struct Ev { float t; int n; bool on; };
    std::vector<Ev> frase; auto pon = [&] (float a, float b, std::initializer_list<int> l) { for (int n : l) { frase.push_back ({ a, n, true }); frase.push_back ({ b, n, false }); } };
    pon (0.f, 0.9f, { 36 }); pon (1.f, 1.45f, { 60 }); pon (1.5f, 1.95f, { 63 }); pon (2.f, 2.9f, { 67 }); pon (3.f, 4.8f, { 36, 60, 63, 67 }); pon (5.f, 6.8f, { 32, 60, 63, 68 });
    std::vector<Ev> bajo; for (int i = 0; i < 14; ++i) { const int n[] { 36, 36, 48, 36, 39, 41, 43, 36, 36, 48, 34, 36, 31, 32 }; bajo.push_back ({ 0.5f * (float) i, n[i], true }); bajo.push_back ({ 0.5f * (float) i + 0.42f, n[i], false }); }
    auto motor = [] (int p, float w) { auto e = std::make_unique<Engine>(); presetValues (p, e->target); e->target[pWear] = w; e->prepare (48000); return e; };
    const float wear[] { 0, 0.3f, 0.85f }; const char* const letra[] { "0", "B", "R" };
    for (int v = 0; v < 3; ++v) for (int p = 0; p < 8; ++p)
    {
        const int cual = p * kPresets / 8; auto e = motor (cual, wear[v]); auto* s = std::fopen (("audio/" + std::string (letra[v]) + "_" + std::to_string (cual) + ".f32").c_str(), "wb"); if (s == nullptr) return 1;
        const bool grave = std::strcmp (presets[cual].family, "Bajos") == 0;
        for (int i = 0; i < 48000 * 15 / 2; i += 16) { for (auto& x : grave ? bajo : frase) if ((int) (x.t * 48000) / 16 == i / 16) { if (x.on) e->noteOn (x.n, 0.9f); else e->noteOff (x.n); } float l[16], r[16], z[32]; e->render (l, r, 16); for (int k = 0; k < 16; ++k) { z[2 * k] = l[k]; z[2 * k + 1] = r[k]; } std::fwrite (z, 4, 32, s); }
        std::fclose (s);
    }
    auto* t = std::fopen ("audio/tabla.txt", "wb"); if (t == nullptr) return 1; // preset, y antes y despues: volumen, graves, agudos, pico
    for (int c = 0; c < kPresets; ++c)
    {
        std::fprintf (t, "%d|%s|%s", c, presets[c].family, presets[c].name); const bool grave = std::strcmp (presets[c].family, "Bajos") == 0;
        for (int v = 0; v < 2; ++v) { auto e = motor (c, wear[v]); for (int n : grave ? std::vector<int> { 36 } : std::vector<int> { 48, 60, 64, 67 }) e->noteOn (n, 0.9f); std::vector<float> l (72000), r (72000), x; e->render (l.data(), r.data(), 72000); float pico = 0; for (int i = 0; i < 72000; ++i) { x.push_back ((l[i] + r[i]) * 0.5f); pico = std::max (pico, std::max (std::abs (l[i]), std::abs (r[i]))); } std::fprintf (t, "|%.1f|%.1f|%.1f|%.2f", volumen (x), bandaK (x, 150, false), bandaK (x, 3000, true), pico); }
        std::fprintf (t, "\n");
    }
    std::fclose (t);
}
