// Toca la misma frase con distintos caracteres y los guarda en crudo: float estereo a 48 kHz
#include "../Source/Synth.h"
#include "../Source/Presets.h"
#include <cstdio>
#include <memory>
#include <string>
using namespace zeus;
static const std::initializer_list<const char*> ELEGIDOS { "Cuerdas graves", "Atardecer", "Solo gordo", "Bajo progressive firme", "Bajo synthwave de carretera", "Bajo unison" };

static double bandaK (std::vector<float>& x, double hz, bool alto) { double a = 0, b = 0, s = 0; const double k = 1 - std::exp (-6.2831853 * hz / 48000); for (float v : x) { a += (v - a) * k; b += (a - b) * k; double y = b; if (alto) { y = v - a; static double c = 0; c += (y - c) * k; y -= c; } s += y * y; } return 10 * std::log10 (s / (double) x.size() + 1e-12); }
static double volumen (const std::vector<float>& x) { auto bi = [] (std::vector<double> v, double b0, double b1, double b2, double a1, double a2) { double p = 0, q = 0; for (auto& y : v) { const double o = b0 * y + p; p = b1 * y - a1 * o + q; q = b2 * y - a2 * o; y = o; } return v; }; auto y = bi (bi (std::vector<double> (x.begin(), x.end()), 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585), 1, -2, 1, -1.99004745483398, 0.99007225036621); double s = 0; for (double v : y) s += v * v; return 10 * std::log10 (s / (double) y.size() + 1e-12); }

int main()
{
    struct Ev { float t; int n; bool on; };
    std::vector<Ev> frase; auto pon = [&] (float a, float b, std::initializer_list<int> l) { for (int n : l) { frase.push_back ({ a, n, true }); frase.push_back ({ b, n, false }); } };
    pon (0.f, 0.9f, { 36 }); pon (1.f, 1.45f, { 60 }); pon (1.5f, 1.95f, { 63 }); pon (2.f, 2.9f, { 67 }); pon (3.f, 4.8f, { 36, 60, 63, 67 }); pon (5.f, 6.8f, { 32, 60, 63, 68 });
    auto motor = [] (const char* cap, const char* inf, const char* glo, bool ana) { auto e = std::make_unique<Engine>(); e->analogico = ana; readValues (layerDefs, cap, e->target[0]); readValues (layerDefs, inf && *inf ? inf : cap, e->target[1]); readValues (globalDefs, glo ? glo : "", e->global); e->changed(); e->prepare (48000); e->changed(); return e; };
    for (int v = 0; v < 2; ++v) for (int c = -1; c < kPresets; ++c)
    {
        const char* n = c < 0 ? "Sierra" : presets[c].name; bool va = c <= 0; for (const char* q : ELEGIDOS) va = va || std::strcmp (q, n) == 0; if (! va) continue;
        auto e = c < 0 ? motor ("", nullptr, nullptr, v > 0) : motor (presets[c].upper, presets[c].lower, presets[c].global, v > 0); const std::string f = "audio/" + std::string (v ? "B" : "0") + "_" + std::to_string (c + 1) + ".f32"; auto* s = std::fopen (f.c_str(), "wb"); if (s == nullptr) return 1;
        for (int i = 0; i < 48000 * 8; ++i) { for (auto& x : frase) if ((int) (x.t * 48000) == i) { if (x.on) e->noteOn (x.n, 1.f); else e->noteOff (x.n); } float z[2]; e->process (z[0], z[1]); std::fwrite (z, 4, 2, s); }
        std::fclose (s);
    }
    auto* t = std::fopen ("audio/tabla.txt", "wb"); if (t == nullptr) return 1; // preset, y antes y despues: volumen, graves, agudos, pico
    for (int c = 0; c < kPresets; ++c) { std::fprintf (t, "%d|%s|%s", c + 1, presets[c].family, presets[c].name); for (int v = 0; v < 2; ++v) { auto e = motor (presets[c].upper, presets[c].lower, presets[c].global, v > 0); const bool bajo = std::strstr (presets[c].name, "ajo") != nullptr; for (int n : bajo ? std::vector<int> { 36 } : std::vector<int> { 48, 60, 64, 67 }) e->noteOn (n, 1.f); std::vector<float> x; float pico = 0; for (int i = 0; i < 72000; ++i) { float l, r; e->process (l, r); x.push_back ((l + r) * 0.5f); pico = std::max (pico, std::max (std::abs (l), std::abs (r))); } std::fprintf (t, "|%.1f|%.1f|%.1f|%.2f", volumen (x), bandaK (x, 150, false), bandaK (x, 3000, true), pico); } std::fprintf (t, "\n"); }
    std::fclose (t);
}
