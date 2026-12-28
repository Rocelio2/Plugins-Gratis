// Mueve las perillas de Zeus y del FM hasta parecerse a unas medidas. Uso: busca parte
#include "../Zeus/Source/Synth.h"
#include "../Zeus/Source/Presets.h"
#include "../SynthAtenea/Source/Synth.h"
#include "../SynthAtenea/Source/Presets.h"
#include <chrono>
#include <complex>
#include <cstdio>
#include <fstream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
static const double FS = 44100; static const int NB = 36; static const double W = 0.093;
static const double T[] { 0,.06,.13,.22,.35,.5,.7,1,1.4,1.9,2.5,3.2 }, E[] { 0,.01,.02,.04,.07,.1,.15,.2,.3,.4,.55,.75,1,1.3,1.7,2.2,2.8,3.5 };
struct Med { std::vector<float> f, v; };
static void fft (std::vector<std::complex<float>>& a)
{
    const size_t n = a.size(); static std::vector<std::complex<float>> tw; if (tw.empty()) for (size_t i = 0; i < n / 2; ++i) tw.push_back (std::polar (1.f, (float) (-6.283185307179586 * (double) i / (double) n)));
    for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[i], a[j]); }
    for (size_t l = 2; l <= n; l <<= 1) for (size_t i = 0; i < n; i += l) for (size_t k = 0; k < l / 2; ++k) { const auto t = a[i + k + l / 2] * tw[k * (n / l)]; a[i + k + l / 2] = a[i + k] - t; a[i + k] += t; }
}
// Una sola FFT para los dos canales
static Med medir (const std::vector<float>& l, const std::vector<float>& r, double dur)
{
    const int n = 8192, w = (int) std::lround (W * FS); const size_t nl = std::min (l.size(), (size_t) std::lround (dur * FS)); static std::vector<float> h; static float ws = 0;
    if (h.empty()) for (int i = 0; i < w; ++i) { h.push_back ((float) (0.5 - 0.5 * std::cos (6.283185307179586 * (i + 0.5) / w))); ws += h.back(); }
    Med m; std::vector<std::complex<float>> a ((size_t) n); const double hz = FS / n;
    for (double t : T)
    {
        if (t > 0 && t + W * 0.6 > dur) break; const size_t at = (size_t) std::lround (t * FS); for (int i = 0; i < n; ++i) { const size_t k = at + (size_t) i; a[(size_t) i] = i < w && k < nl ? std::complex<float> (l[k] * h[(size_t) i], r[k] * h[(size_t) i]) : std::complex<float>(); }
        fft (a);
        for (int b = 0; b < NB; ++b) { const double fc = 30 * std::pow (2.0, b / 4.0), hw = std::max (fc * 0.19, 9.0); double s = 0; for (int i = std::max (1, (int) std::ceil ((fc - hw) / hz)); i <= (fc + hw) / hz && i < n / 2; ++i) s += 0.5 * (std::norm (a[(size_t) i]) + std::norm (a[(size_t) (n - i)])) * (1 - std::abs (i * hz - fc) / hw); m.f.push_back ((float) (s / ws / ws * hz)); }
    }
    for (double t : E) { if (t + 0.03 > dur && t > 0) break; const size_t i0 = (size_t) std::lround (t * FS), i1 = std::min (nl, i0 + (size_t) std::lround (0.03 * FS)); double s = 0; for (size_t i = i0; i < i1; ++i) s += l[i] * l[i] + r[i] * r[i]; m.v.push_back ((float) (s / (double) std::max<size_t> (1, i1 - i0))); }
    auto db = [] (std::vector<float>& x) { float t = 0; for (float v : x) t = std::max (t, v); for (auto& v : x) v = (float) std::max (-60.0, 10 * std::log10 (v / (t + 1e-20) + 1e-12)); }; db (m.f); db (m.v); return m;
}
static double distancia (const Med& a, const Med& b)
{
    double s = 0, w = 0, e = 0; for (size_t i = 0; i < a.f.size(); ++i) { const float v = a.f[i], u = i < b.f.size() ? b.f[i] : -60, q = (std::max (v, u) + 60) / 60; s += q * q * std::min (30.f, std::abs (v - u)); w += q * q; }
    for (size_t i = 0; i < a.v.size(); ++i) e += std::min (30.f, std::abs (a.v[i] - (i < b.v.size() ? b.v[i] : -60))) * (a.v[i] > -40 ? 1 : 0.3); return s / w + 0.5 * e / (double) a.v.size();
}
using Par = std::vector<float>; static std::mt19937 az;
static float u01() { return std::uniform_real_distribution<float> (0, 1) (az); } static float gau() { return std::normal_distribution<float> (0, 1) (az); }
struct Mot
{
    virtual ~Mot() = default; virtual int n() = 0; virtual bool mueve (int) = 0; virtual void rango (int, float&, float&, char&) = 0; virtual Par semilla (int) = 0; virtual int semillas() = 0; virtual void suena (const Par&, int, double, std::vector<float>&, std::vector<float>&) = 0; virtual std::string texto (const Par&) = 0; virtual void sanea (Par&) = 0; bool campana = false;
    Par muta (const Par& p, float f)
    {
        Par q = p; bool algo = false;
        for (int i = 0; i < n(); ++i) if (mueve (i) && (u01() < 0.18f || (! algo && i == n() - 1)))
        {
            float lo, hi; char k; rango (i, lo, hi, k); algo = true; auto& v = q[(size_t) i];
            if (k == 'c') { if (u01() < 0.35f) v = std::round (lo + u01() * (hi - lo)); }
            else if (k == 'x') v = std::clamp (v * std::exp (gau() * 1.2f * f), lo, hi);
            else { v = std::clamp (u01() < 0.05f ? lo + u01() * (hi - lo) : v + gau() * 0.3f * f * (hi - lo), lo, hi); if (k == 'i') v = std::round (v); }
        }
        sanea (q); return q;
    }
};
struct Zeu : Mot
{
    // Nada que desafine: el segundo oscilador va en octavas (o quintas en el agudo), salvo con sync
    void sanea (Par& p) override { for (int i = 0; i < n(); ++i) if (mueve (i)) { float lo, hi; char k; rango (i, lo, hi, k); p[(size_t) i] = std::clamp (p[(size_t) i], lo, hi); } auto& r = p[zeus::range2]; if (p[zeus::sync2] < 0.5f) { const float ok[] { -12, 0, 12, 19, 24 }; float b = 0; for (float o : ok) if (std::abs (o - r) < std::abs (b - r)) b = o; r = b; } }
    int n() override { return zeus::kLayer; }
    bool mueve (int i) override { using namespace zeus; for (int k : { (int) lDelay, (int) low2, (int) mLfo, (int) mDest, (int) fSel, (int) fLfo, (int) fKey, (int) level, (int) aLfo, (int) lWave, (int) key1, (int) key2, (int) assign, (int) rel1, (int) rel2 }) if (i == k) return false; return true; }
    void rango (int i, float& lo, float& hi, char& k) override
    {
        const auto& d = zeus::layerDefs[i]; lo = d.lo; hi = d.hi; k = d.kind; if (k == 'n' || k == 'h' || k == 'l' || k == 'f') k = 'f'; if (i == zeus::fine2) { lo = -16; hi = 16; } if (i == zeus::lRate) { lo = 0.1f; hi = 7; } if (i == zeus::range2) k = 'i'; if (i == zeus::hpCut) hi = 0.4f; if (i == zeus::reso) hi = 0.8f; if (i == zeus::mEnv || i == zeus::xMod) hi = 0;
    }
    int semillas() override { return zeus::kPresets; }
    Par semilla (int i) override { Par p ((size_t) n()); zeus::readValues (zeus::layerDefs, zeus::presets[i].upper, p.data()); p[zeus::fKey] = 60; p[zeus::level] = 0.8f; p[zeus::assign] = 2; p[zeus::aLfo] = 0; p[zeus::mLfo] = 0; p[zeus::fLfo] = 0; p[zeus::low2] = 0; for (int k = 0; k < n(); ++k) { float lo, hi; char c; rango (k, lo, hi, c); if (mueve (k)) p[(size_t) k] = std::clamp (p[(size_t) k], lo, hi); } return p; }
    void suena (const Par& p, int nota, double dur, std::vector<float>& l, std::vector<float>& r) override
    {
        auto e = std::make_unique<zeus::Engine>(); for (int c = 0; c < 2; ++c) for (int i = 0; i < n(); ++i) e->target[c][i] = p[(size_t) i]; zeus::readValues (zeus::globalDefs, "var 0 spread 0 vol 0", e->global); e->changed(); e->prepare (FS); e->changed();
        const size_t m = (size_t) (dur * FS); l.resize (m); r.resize (m); e->noteOn (nota, 1.f); for (size_t i = 0; i < m; ++i) e->process (l[i], r[i]);
    }
    std::string texto (const Par& p) override { std::string s; char b[64]; for (int i = 0; i < n(); ++i) { const auto& d = zeus::layerDefs[i]; const float v = p[(size_t) i]; if (std::abs (v - d.def) < 1e-4f) continue; std::snprintf (b, 64, d.kind == 'c' || d.kind == 'i' ? "%s%s %.0f" : v < 0.1f && v > 0 ? "%s%s %.3f" : "%s%s %.2f", s.empty() ? "" : " ", d.id, v); s += b; } return s; }
};
struct Fmm : Mot
{
    void sanea (Par& p) override { using namespace ss; p[dTrans] = 12 * std::round (p[dTrans] / 12); for (int o = 0; o < 6; ++o) { auto& f = p[(size_t) opIndex (o, oFine)]; if (! campana || f < 18) f = 0; } }
    int n() override { return ss::kFm; }
    bool mueve (int i) override { using namespace ss; if (i < kFmCommon) return i == dAlg || i == dFb || i == dTrans; const int o = (i - kFmCommon) % kOp; return o == oLvl || o == oCoarse || o == oFine || o == oDet || (o >= oR1 && o <= oR3) || (o >= oL1 && o <= oL3); }
    void rango (int i, float& lo, float& hi, char& k) override { using namespace ss; const auto& d = defOf (fm, i); lo = d.lo; hi = d.hi; k = 'i'; if (i == dAlg) k = 'c'; if (i == dTrans) { k = 'z'; } if (i >= kFmCommon) { const int o = (i - kFmCommon) % kOp; if (o == oCoarse) { hi = 14; } if (o == oR1) lo = 30; if (o == oR2 || o == oR3) { lo = 5; hi = 85; } } }
    int semillas() override { return ss::kPresetCount[ss::fm]; }
    Par semilla (int i) override { using namespace ss; Par p ((size_t) kMost); presetValues (fm, i, p.data()); p[dPmd] = 0; p[dAmd] = 0; p[dLev] = 0; p[dKeys] = 0; p[dGlideOn] = 0; return p; }
    void suena (const Par& p, int nota, double dur, std::vector<float>& l, std::vector<float>& r) override
    {
        using namespace ss; auto e = std::make_unique<ss::Engine>(); for (int i = 0; i < kFm; ++i) e->target[fm][i] = p[(size_t) i]; e->target[fm][dTrans] = 12 * std::round (p[dTrans] / 12); e->global[gModel] = fm; e->global[gVar] = 0; e->global[gSpread] = 0; e->global[gVol] = 0; e->global[gVel] = 0; e->prepare (FS);
        const size_t m = (size_t) (dur * FS); l.assign (m, 0); r.assign (m, 0); e->noteOn (nota, 0.8f); e->render (l.data(), r.data(), (int) m);
    }
    std::string texto (const Par& p) override { using namespace ss; std::string s; char b[96]; std::snprintf (b, 96, "alg %.0f fb %.0f trans %.0f|", p[dAlg], p[dFb], 12 * std::round (p[dTrans] / 12)); s = b; for (int o = 0; o < 6; ++o) { s += "{{ "; for (int k = 0; k <= oRs; ++k) { std::snprintf (b, 96, "%.0f%s", p[(size_t) opIndex (o, k)], k < oRs ? "," : ""); s += b; } s += o < 5 ? " }}, " : " }}"; } return s; }
};
static void wav (const std::string& f, const std::vector<float>& l, const std::vector<float>& r)
{
    float t = 1e-9f; for (size_t i = 0; i < l.size(); ++i) t = std::max ({ t, std::abs (l[i]), std::abs (r[i]) }); std::ofstream o (f, std::ios::binary); auto w4 = [&] (uint32_t v) { o.write ((char*) &v, 4); }; auto w2 = [&] (uint16_t v) { o.write ((char*) &v, 2); }; const uint32_t n = (uint32_t) l.size() * 4;
    o.write ("RIFF", 4); w4 (36 + n); o.write ("WAVEfmt ", 8); w4 (16); w2 (1); w2 (2); w4 (44100); w4 (176400); w2 (4); w2 (16); o.write ("data", 4); w4 (n); for (size_t i = 0; i < l.size(); ++i) { w2 ((uint16_t) (int16_t) (l[i] / t * 30000)); w2 ((uint16_t) (int16_t) (r[i] / t * 30000)); }
}
int main (int argc, char** argv)
{
    const int parte = argc > 1 ? std::atoi (argv[1]) : 0; const double seg = argc > 2 ? std::atof (argv[2]) : 200; std::ifstream in ("_inst/objetivos.txt"); std::string li; struct Obj { int id, nota; std::string mo; double dur; Med m; }; std::vector<Obj> ob; int fila = 0;
    while (std::getline (in, li)) { std::istringstream s (li); Obj o; size_t nf, nv; s >> o.id >> o.mo >> o.nota >> o.dur >> nf >> nv; o.m.f.resize (nf * NB); o.m.v.resize (nv); for (auto& x : o.m.f) s >> x; for (auto& x : o.m.v) s >> x; if (fila++ % 5 == parte) ob.push_back (o); }
    std::vector<std::string> previos; { std::ifstream p ("_inst/previos.txt"); while (std::getline (p, li)) previos.push_back (li); }
    Zeu z; Fmm f; int motores = 0; for (auto& o : ob) motores += (int) o.mo.size();
    for (auto& o : ob) for (char c : o.mo)
    {
        Mot& m = c == 'z' ? (Mot&) z : (Mot&) f; m.campana = o.id >= 28 && o.id <= 31; az.seed ((unsigned) (o.id * 7 + c + (int) previos.size())); std::vector<float> l, r; int pruebas = 0; const auto t0 = std::chrono::steady_clock::now(); const double tope = seg / motores; auto pasa = [&] { return std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / tope; };
        auto nota = [&] (const Par& p) { ++pruebas; m.suena (p, o.nota, o.dur, l, r); for (float v : l) if (! std::isfinite (v)) return 999.0; float top = 1e-6f; for (float v : l) top = std::max (top, std::abs (v)); return distancia (o.m, medir (l, r, o.dur)) + 0.5 * std::max (0.0, 20 * std::log10 (0.17 / top)); };
        struct Uno { double d; Par p; }; std::vector<Uno> pob;
        for (auto& s : previos) { std::istringstream i (s); int id; char k; i >> id >> k; if (id == o.id && k == c) { Par p ((size_t) std::max (m.n(), (int) ss::kMost)); for (int q = 0; q < m.n(); ++q) i >> p[(size_t) q]; m.sanea (p); pob.push_back ({ nota (p), p }); } }
        for (int i = 0; i < m.semillas(); ++i) { auto p = m.semilla (i); m.sanea (p); pob.push_back ({ nota (p), p }); for (int k = 0; k < 2; ++k) { auto q = m.muta (p, 1); pob.push_back ({ nota (q), q }); } }
        auto orden = [&] (size_t k) { std::sort (pob.begin(), pob.end(), [] (auto& a, auto& b) { return a.d < b.d; }); if (pob.size() > k) pob.resize (k); }; orden (14);
        while (pasa() < 1) { const float x = (float) pasa(), g = 0.6f * std::pow (0.04f, x); const size_t cab = x < 0.6f ? 14 : 4; for (int i = 0; i < 20; ++i) { auto& a = pob[(size_t) (u01() * u01() * (float) std::min (cab, pob.size()))].p; auto q = m.muta (a, g * (0.3f + u01())); if (u01() < 0.25f) { auto& b = pob[(size_t) (u01() * (float) pob.size())].p; for (int k = 0; k < m.n(); ++k) if (m.mueve (k) && u01() < 0.3f) q[(size_t) k] = b[(size_t) k]; } const double d = nota (q); if (d < pob.back().d) pob.push_back ({ d, q }); } orden (cab); }
        auto& b = pob[0]; nota (b.p); wav ("salida/" + std::to_string (o.id) + c + ".wav", l, r); std::printf ("RES %d %c %.2f %d|%s\n", o.id, c, b.d, pruebas, m.texto (b.p).c_str()); std::printf ("PAR %d %c", o.id, c); for (int k = 0; k < m.n(); ++k) std::printf (" %g", b.p[(size_t) k]); std::printf ("\n"); std::fflush (stdout);
    }
}
