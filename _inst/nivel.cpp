// Volumen y afinacion de los presets nuevos frente a los de antes
#include "../Zeus/Source/Synth.h"
#include "../Zeus/Source/Presets.h"
#include "../SynthAtenea/Source/Synth.h"
#include "../SynthAtenea/Source/Presets.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
using T = std::vector<float>; static const float FS = 48000;
static float fuerte (const T& x) { T y = x; float lp = 0, hp = 0; const float k = 1.f - std::exp (-6.2831853f * 90.f / FS), h = 1.f - std::exp (-6.2831853f * 1500.f / FS); for (auto& v : y) { lp += k * (v - lp); const float u = v - lp; hp += h * (u - hp); v = u + 0.5f * (u - hp); } float b = 0; for (size_t i = 0; i + 9600 <= y.size(); i += 4800) { double s = 0; for (size_t q = 0; q < 9600; ++q) s += y[i + q] * y[i + q]; b = std::max (b, (float) std::sqrt (s / 9600)); } return 20 * std::log10 (b + 1e-9f); }
int main (int, char**)
{
    std::vector<float> vb, vo;
    for (int i = 0; i < zeus::kPresets; ++i)
    {
        const auto& p = zeus::presets[i]; const std::string f = p.family, n = p.name; const bool bajo = f == "Bajos" || n.rfind ("Bajo", 0) == 0, nuevo = f == "Pop" || f == "Trap" || f == "House" || f == "Progressive house" || f == "Synthwave"; if (! nuevo && (p.global != nullptr || f == "Efectos")) continue;
        auto e = std::make_unique<zeus::Engine>(); for (int c = 0; c < 2; ++c) if (! zeus::readValues (zeus::layerDefs, p.upper, e->target[c])) std::printf ("MAL %s\n", p.name); zeus::readValues (zeus::globalDefs, "", e->global); e->changed(); e->prepare (FS); e->changed();
        T l, r; float top = 0; auto go = [&] (float s) { for (int k = 0; k < (int) (s * FS); ++k) { float a, b; e->process (a, b); l.push_back ((a + b) / 2); top = std::max ({ top, std::abs (a), std::abs (b) }); } }; const std::vector<int> ns = bajo ? std::vector<int> { 40 } : std::vector<int> { 55, 60, 64, 67 }; for (int k : ns) e->noteOn (k, 1); go (3); const float d = fuerte (l); if (! nuevo) (bajo ? vb : vo).push_back (d);
        const size_t fin = l.size(); for (int k : ns) e->noteOff (k); go (1); T cola (l.begin() + (long) fin + 24000, l.end());
        if (nuevo) std::printf ("Z|%s|%d|%.1f|%.2f|%.2f|%.0f\n", p.name, bajo, d, top, e->target[0][zeus::level], fuerte (cola) - d);
    }
    std::sort (vb.begin(), vb.end()); std::sort (vo.begin(), vo.end()); std::printf ("META|%.1f|%.1f\n", vb[vb.size() / 2], vo[vo.size() / 2]);
}
