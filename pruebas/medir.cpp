// Mide el motor real del plugin. Termina con error si algo no cumple.
#include "../Source/MorePresets.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <functional>
#include <string>

static const float FS = 48000.f;
static int failures = 0;
static void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  >>> FALLA: %s\n", what); } }
using Signal = std::function<float (float)>;
using Track = std::vector<float>;
struct Stereo { Track l, r; };
static Random rng { 7 };

struct Setup
{
    EffectChain::Values v = EffectChain::defaults();
    Order order {};
    Setup (const char* active, const char* values, const char* chain = nullptr)
    { check (readPreset ({ "", "", active, chain, values }, v, order), values); }
};
static Stereo run (const Setup& s, const Signal& f, float seconds, float fs = FS, const std::function<void (EffectChain&, int)>& change = {})
{
    auto chain = std::make_unique<EffectChain>();
    chain->setParams (s.v);
    chain->setOrder (s.order);
    chain->prepare (fs);
    Stereo o;
    for (int i = 0; i < (int) (seconds * fs); ++i)
    {
        if (change) change (*chain, i);
        float l = f ((float) i / fs), r = l;
        chain->process (l, r);
        o.l.push_back (l); o.r.push_back (r);
    }
    return o;
}
static float rms (const Track& x, float a, float b)
{
    double s = 0; int n = 0;
    for (int i = (int) (a * FS); i < (int) (b * FS) && i < (int) x.size(); ++i) { s += (double) x[(size_t) i] * x[(size_t) i]; ++n; }
    return (float) (10. * std::log10 (s / std::max (1, n) + 1e-18));
}
static float peak (const Track& x) { float p = 0; for (float v : x) { if (! std::isfinite (v)) return 1e9f; p = std::max (p, std::abs (v)); } return p; }
static float tone (const Track& x, float hz, float a, float b)
{
    double c = 0, s = 0; int n = 0;
    for (int i = (int) (a * FS); i < (int) (b * FS); ++i, ++n) { const double p = 6.283185307179586 * hz * i / FS; c += x[(size_t) i] * std::cos (p); s += x[(size_t) i] * std::sin (p); }
    return (float) (20. * std::log10 (2. * std::sqrt (c * c + s * s) / n + 1e-9));
}
static float pitch (const Track& x, float a, float b)
{
    double first = -1, last = 0; int n = 0; double lp = 0, prev = 0;
    for (int i = (int) (a * FS); i < (int) (b * FS); ++i)
    {
        lp += 0.06 * (x[(size_t) i] - lp);
        if (prev < 0 && lp >= 0) { const double t = i - lp / (lp - prev); if (first < 0) first = t; else ++n; last = t; }
        prev = lp;
    }
    return n > 0 ? (float) (n * FS / (last - first)) : 0.f;
}
static void fft (std::vector<double>& re, std::vector<double>& im)
{
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); } }
    for (size_t l = 2; l <= n; l *= 2) for (size_t k = 0; k < l / 2; ++k)
    {
        const double a = -6.283185307179586 * (double) k / (double) l, c = std::cos (a), s = std::sin (a);
        for (size_t i = k; i < n; i += l) { const size_t j = i + l / 2; const double x = re[j] * c - im[j] * s, y = re[j] * s + im[j] * c; re[j] = re[i] - x; im[j] = im[i] - y; re[i] += x; im[i] += y; }
    }
}
// Resonancias fijas en la cola: 2.0 = lisa como ruido
static double peaky (const Track& x, float at, float T)
{
    const int n = 65536; std::vector<double> re (n), im (n), P (n / 2);
    for (int i = 0; i < n; ++i) { const size_t j = (size_t) (at * FS) + (size_t) i; re[(size_t) i] = (j < x.size() ? x[j] : 0.) * std::pow (10., 3. * i / FS / T) * (0.5 - 0.5 * std::cos (6.283185307 * i / n)); }
    fft (re, im);
    for (size_t k = 0; k < P.size(); ++k) P[k] = re[k] * re[k] + im[k] * im[k];
    double a = 0, b = 0; int c = 0;
    for (int k = 410; k < 8192; k += 1) { double m = 0; for (int j = k - 140; j <= k + 140; ++j) m += P[(size_t) j]; const double v = P[(size_t) k] / (m / 281.); a += v; b += v * v; ++c; }
    return (b / c) / ((a / c) * (a / c));
}
static float sine (float hz, float t) { return std::sin (6.2831853f * std::fmod (hz * t, 1.f)); }
static float voice (float hz, float t) { return 0.25f * (sine (hz, t) + 0.5f * sine (2 * hz, t) + 0.3f * sine (3 * hz, t) + 0.15f * sine (4 * hz, t)); }
static float drum (float t) { const float s = std::fmod (t, 1.5f); return s < 0.2f ? 0.45f * rng.bi() * std::exp (-28 * s) + 0.4f * std::sin (1193.8f * s) * std::exp (-22 * s) : 0.f; }

int main()
{
    const Signal impulse = [] (float t) { return t == 0.f ? 1.f : 0.f; };
    const Signal noise = [] (float) { return 0.3f * rng.bi(); };

    { auto o = run ({ "", "" }, noise, 0.5f); rng.state = 7; rng.state = 7; Track in; rng.state = 7;
      auto o2 = run ({ "", "" }, noise, 0.5f); rng.state = 7; float d = 0; for (float v : o2.l) d = std::max (d, std::abs (v - 0.3f * rng.bi()));
      std::printf ("TODO APAGADO diferencia con la entrada %.1e\n", d); check (d < 1e-6f, "apagado debe ser transparente"); }

    for (const char* s : { "size=5", "size=40", "size=100" })
    { const auto o = run ({ "R", (std::string ("rmix=100 decay=2.5 ") + s).c_str() }, impulse, 3.5f);
      const double p = 0.5 * (peaky (o.l, 0.9f, 2.5f) + peaky (o.r, 0.9f, 2.5f)); std::printf ("REVERB %s resonancias %.2f\n", s, p); check (p < 2.7, "suena metalica"); }

    { const char* names[] = { "Sala", "Plate", "Habitacion", "Camara", "Catedral", "Muelle", "Shimmer" };
      for (int t = 0; t < kReverbTypes; ++t)
      { const std::string s = "rmix=100 decay=2.5 pre=0 rtype=" + std::to_string (t); const Setup set ("R", s.c_str());
        const auto o = run (set, impulse, 3.5f), n = run (set, noise, 2.f);
        const double p = 0.5 * (peaky (o.l, 0.9f, 2.5f) + peaky (o.r, 0.9f, 2.5f)); int busy = 0; for (int i = 960; i < 3840; ++i) busy += std::abs (o.l[(size_t) i]) > 1e-4f ? 1 : 0;
        std::printf ("TIPO %-10s resonancias %.2f, nivel %.1f dB, 20-80 ms %.1f dB, densidad %d%%, baja %.0f dB por segundo\n", names[t], p, rms (n.l, 1, 2), rms (o.l, 0.02f, 0.08f), busy * 100 / 2880, rms (o.l, 0.5f, 0.8f) - rms (o.l, 1.5f, 1.8f));
        check (t == 5 || t == 6 || p < 2.8, "este tipo suena metalico"); check (rms (o.l, 0.5f, 0.8f) - rms (o.l, 1.5f, 1.8f) > 12, "no se apaga"); } }
    for (const char* id : { "R", "D" })
    { const bool rev = id[0] == 'R'; float v[2][2]; int k = 0;
      for (const char* d : { "0", "100" })
      { const auto x = run ({ id, (rev ? std::string ("rmix=100 decay=4 rduck=") + d : std::string ("dtime=300 dfb=70 dlevel=100 dduck=") + d).c_str() }, [] (float t) { return t < 2 ? voice (220, t) : 0.f; }, 3.5f);
        const auto dry = run ({ "", "" }, [] (float t) { return t < 2 ? voice (220, t) : 0.f; }, 3.5f); Track wet = x.l; if (! rev) for (size_t i = 0; i < wet.size(); ++i) wet[i] -= dry.l[i];
        v[k][0] = rms (wet, 1, 2); v[k][1] = rms (wet, 2.8f, 3.2f); ++k; }
      std::printf ("DUCKING %s al 100%%: baja %.1f dB mientras suena, %.1f dB en el silencio\n", rev ? "reverb" : "delay", v[0][0] - v[1][0], v[0][1] - v[1][1]); check (v[0][0] - v[1][0] > 12 && v[0][1] - v[1][1] < 1.5f, "ducking"); }
    { // Un bombo externo baja el bajo
      const auto x = run ({ "K", "compsrc=1 comp=45 catk=4 crel=120" }, [] (float t) { return 0.4f * sine (80, t); }, 3, FS, [] (EffectChain& c, int i) { const float t = std::fmod ((float) i / FS, 0.5f); const float k = i > 48000 && t < 0.12f ? 0.8f * sine (60, t) : 0.f; c.setSidechain (k, k); });
      std::printf ("SIDECHAIN EXTERNO: sin bombo %.1f, con bombo %.1f, antes del siguiente %.1f dB\n", rms (x.l, 0.5f, 1), rms (x.l, 1.53f, 1.6f), rms (x.l, 1.9f, 1.99f)); check (std::abs (rms (x.l, 0.5f, 1) + 10.97f) < 0.3f && rms (x.l, 1.53f, 1.6f) < rms (x.l, 0.5f, 1) - 4, "sidechain externo"); }
    { const char* names[] = { "Clasica", "Largo", "Corta", "Onda", "Entrecortada", "Doble" };
      for (int s = 0; s < 6; ++s) { const auto p = run ({ "P", ("pdepth=100 pshape=" + std::to_string (s)).c_str() }, [] (float) { return 0.5f; }, 2); std::printf ("FORMA %-12s", names[s]); float lo = 1, hi = 0; for (int k = 0; k < 8; ++k) { const float g = p.l[(size_t) (48000 + 600 + k * 3000)] * 2; lo = std::min (lo, g); hi = std::max (hi, g); std::printf (" %.2f", g); } std::printf ("\n"); check (lo < 0.2f && hi > 0.9f, "forma de sidechain"); } }

    for (const char* s : { "shimmer=0", "shimmer=65", "shimmer=100", "shimmer=65 shift=7", "shimmer=65 shift=-12", "shimmer=65 shmode=1", "shimmer=65 shmode=2" })
    { const auto o = run ({ "R", (std::string ("rmix=100 decay=6 motion=0 ") + s).c_str() }, [] (float t) { return t < 3 ? 0.2f * sine (440, t) : 0.f; }, 4.f);
      auto band = [&] (float f) { double e = 0; for (int d = -14; d <= 14; ++d) e += std::pow (10., 0.1 * tone (o.l, f * (1 + 0.002f * (float) d), 2, 3)); return 10 * std::log10 (e); };
      std::printf ("SHIMMER %-22s 220:%.0f 440:%.0f 659:%.0f 880:%.0f 1760:%.0f 3520:%.0f\n", s, band (220), band (440), band (659.3f), band (880), band (1760), band (3520)); }
    for (const char* s : { "shift=12", "shift=-12", "shift=0", "shift=7 shmode=1", "shift=12 shmode=2", "shift=1", "rtype=1", "rtype=4", "rtype=5 shift=0", "rtype=6" })
    { const auto o = run ({ "R", (std::string ("rmix=100 decay=30 size=100 shimmer=100 shtone=100 warmth=0 lowcut=20 highcut=20000 ") + s).c_str() }, [] (float t) { return t < 4 ? 0.4f * rng.bi() : 0.f; }, 30.f);
      const float a = rms (o.l, 5, 7), b = rms (o.l, 27, 29); std::printf ("SHIMMER AL MAXIMO %-18s 6s %.0f  28s %.0f dB pico %.2f\n", s, a, b, peak (o.l)); check (b < a - 6 && peak (o.l) < 4, "el shimmer no se apaga"); }

    for (float cents : { -45.f, -30.f, 20.f, 45.f }) for (float base : { 110.f, 220.f, 440.f })
    { const float hz = base * std::pow (2.f, cents / 1200.f); auto c = [&] (const Track& x) { return 1200.f * std::log2 (pitch (x, 0.5f, 1.9f) / base); };
      const auto a = run ({ "A", "" }, [=] (float t) { return voice (hz, t); }, 2), b = run ({ "T", "tuamt=100 tutol=5" }, [=] (float t) { return voice (hz, t); }, 2);
      if (base == 220.f || std::abs (c (a.l)) > 4) std::printf ("AFINACION %.0f Hz entra %+.0f -> autotune %+.1f, afinador %+.1f cents\n", base, cents, c (a.l), c (b.l));
      check (std::abs (c (a.l)) < 6, "autotune no afina"); check (std::abs (c (b.l)) < 12, "afinador no afina"); }
    { // Pureza: lo que queda fuera de los armonicos de la nota corregida
      const auto o = run ({ "T", "tuamt=100 tutol=0" }, [] (float t) { return voice (226.f, t); }, 2); const float f = pitch (o.l, 0.5f, 1.9f); double h = 0; for (int k = 1; k <= 4; ++k) h += std::pow (10., 0.1 * tone (o.l, f * (float) k, 0.5f, 1.5f)) / 2;
      std::printf ("AFINADOR limpieza: total %.1f dB, solo armonicos %.1f dB\n", rms (o.l, 0.5f, 1.5f), 10 * std::log10 (h)); }
    { const auto o = run ({ "A", "attrans=12" }, [] (float t) { return voice (220, t); }, 2); std::printf ("AUTOTUNE +12: %.1f Hz (440)\n", pitch (o.l, 0.5f, 1.9f)); check (std::abs (pitch (o.l, 0.5f, 1.9f) - 440) < 5, "transponer"); }

    const char* modes[] = { "Overdrive", "Fuzz", "Metal", "Tubo", "Pliegue", "Octava" };
    for (int m = 0; m < 6; ++m)
    { const auto o = run ({ "X", ("xtone=100 xlow=20 xdrive=70 xtype=" + std::to_string (m)).c_str() }, [] (float t) { return 0.3f * sine (5000, t); }, 1);
      float alias = -200; for (float f : { 2000.f, 3000.f, 7000.f, 8000.f, 12000.f, 13000.f }) alias = std::max (alias, tone (o.l, f, 0.3f, 0.9f));
      const auto g = run ({ "X", ("xdrive=70 xtype=" + std::to_string (m)).c_str() }, [] (float t) { return voice (110, t); }, 1);
      std::printf ("DISTORSION %-9s nivel %.1f dB (entra %.1f), aliasing %.0f dB\n", modes[m], rms (g.l, 0.3f, 0.9f), rms (run ({ "", "" }, [] (float t) { return voice (110, t); }, 1).l, 0.3f, 0.9f), alias - rms (o.l, 0.3f, 0.9f)); }

    { const auto n = run ({ "N", "nfollow=0" }, [] (float) { return 0.f; }, 1), f = run ({ "N", "nfollow=100" }, [] (float) { return 0.f; }, 1); std::printf ("RUIDO solo %.0f dB, siguiendo silencio %.0f dB\n", rms (n.l, 0.2f, 1), rms (f.l, 0.2f, 1)); check (rms (f.l, 0.2f, 1) < -120, "seguir"); }

    { const auto o = run ({ "RG", "rmix=100 decay=4 size=12 pre=0 gate=280" }, drum, 1.4f); std::printf ("PUERTA 80s dB cada 100ms:"); for (int k = 0; k < 8; ++k) std::printf (" %.0f", rms (o.l, 0.1f * (float) k, 0.1f * (float) k + 0.1f)); std::printf ("\n"); check (rms (o.l, 0.2f, 0.3f) > rms (o.l, 0.6f, 0.7f) + 40, "la puerta no corta"); }
    { // EQ y compresor propios: tocan su efecto y nada mas
      const Signal in = [] (float t) { return 0.2f * sine (100, t); }; auto at = [&] (const char* on, const char* v) { return tone (run ({ on, v }, in, 3).l, 100, 2, 2.9f); };
      const float direct = at ("R", "rmix=0 rlow=-12 rcomp=100"), row = at ("E", "low=-12"), echo = at ("D", "dlevel=0 dlow=-12 dcomp=100");
      const float rev = at ("R", "rmix=100 motion=0 lowcut=20 rlow=-12") - at ("R", "rmix=100 motion=0 lowcut=20");
      const float del = at ("D", "dtime=500 dfb=0 dlevel=100 dcut=20 dlow=-12") - at ("D", "dtime=500 dfb=0 dlevel=100 dcut=20");
      std::printf ("EQ PROPIA graves -12: directo %.2f / %.2f dB (entra -13.98), reverb cambia %.1f, directo+delay cambia %.1f, EQ de la fila deja %.1f\n", direct, echo, rev, del, row);
      check (std::abs (direct + 13.98f) < 0.1f && std::abs (echo + 13.98f) < 0.1f && rev < -9 && del < -2 && row < -24, "eq propia");
      const Signal hits = [] (float t) { return (std::fmod (t, 1.f) < 0.5f ? 0.4f : 0.04f) * rng.bi(); };
      auto spread = [&] (const char* v) { const auto o = run ({ "R", v }, hits, 4); return rms (o.l, 2.2f, 2.5f) - rms (o.l, 2.8f, 3); };
      const float loose = spread ("rmix=100 decay=0.6 size=5 pre=0"), tight = spread ("rmix=100 decay=0.6 size=5 pre=0 rcomp=80");
      std::printf ("COMPRESOR PROPIO de la reverb: diferencia fuerte-flojo %.1f -> %.1f dB\n", loose, tight); check (tight < loose - 4, "compresor propio"); }

    { Setup a { "XR", "xdrive=40 rmix=50" }, b { "XR", "", "RTANXSWBMCDGEK" }; const auto o = run (a, [] (float t) { return 0.3f * sine (200, t); }, 2, FS, [&] (EffectChain& c, int i) { if (i == 48000) c.setOrder (b.order); });
      float n = 0, w = 0; for (size_t i = 24000; i < o.l.size(); ++i) { float& d = i > 47900 && i < 60000 ? w : n; d = std::max (d, std::abs (o.l[i] - 2 * o.l[i - 1] + o.l[i - 2])); } std::printf ("CAMBIAR ORDEN en vivo: escalon %.4f (normal %.4f)\n", w, n); check (w < 4 * n + 0.01f, "clic al reordenar"); }

    { const Signal hot = [] (float t) { return 0.9f * sine (70, t) + 0.6f * rng.bi(); }; const auto o = run ({ "l", "lgain=12 lceil=-1" }, hot, 2); std::printf ("LIMITADOR techo -1.0 dB: pico %.3f dB, nivel %.1f dB\n", 20 * std::log10 (peak (o.l)), rms (o.l, 0.5f, 2)); check (peak (o.l) <= 0.8914f, "pasa del techo"); }
    { const auto o = run ({ "k", "kthr=-20 kratio=4 katk=5" }, [] (float t) { return sine (1000, t); }, 2); std::printf ("COMPRESOR 0 dB, umbral -20, 4:1 -> %.1f dB (ideal -15, algo mas por medir picos)\n", tone (o.l, 1000, 1, 2)); }
    { const Signal in = [] (float t) { return 0.05f * rng.bi() + 0.12f * sine (3000, t); }; auto a = run ({ "", "" }, in, 3), b = run ({ "s", "rsdepth=80" }, in, 3), z = run ({ "s", "rsdepth=0" }, noise, 1), y = run ({ "s", "rsdepth=80" }, [] (float) { return 0.1f * rng.bi(); }, 3);
      std::printf ("SUPRESOR pitido 3 kHz: %.1f -> %.1f dB; a 1 kHz (ruido) %.1f; ruido solo cambia %.1f dB; sin accion %.1f dB\n", tone (a.l, 3000, 1, 2.9f), tone (b.l, 3000, 1, 2.9f), rms (b.l, 1, 2.9f), rms (y.l, 1, 2.9f) - 20 * std::log10 (0.1f / std::sqrt (3.f)), rms (z.l, 0.3f, 0.9f) - 20 * std::log10 (0.3f / std::sqrt (3.f)));
      check (tone (b.l, 3000, 1, 2.9f) < tone (a.l, 3000, 1, 2.9f) - 6, "el supresor no baja el pitido"); check (std::abs (rms (z.l, 0.3f, 0.9f) - 20 * std::log10 (0.3f / std::sqrt (3.f))) < 0.2f, "supresor no transparente"); }

    { Order o {}; check (packOrder ("DCRGKSXTANWBME", o) && o[0] == mDelay && o[13] == mEq, "orden de la version 2.0"); }
    { const Signal one = [] (float) { return 0.5f; };
      const auto t = run ({ "V", "vrate=4 vdepth=100" }, one, 2); float lo = 1, hi = 0; for (size_t i = 48000; i < t.l.size(); ++i) { lo = std::min (lo, t.l[i]); hi = std::max (hi, t.l[i]); } std::printf ("TREMOLO al 100%%: volumen entre %.2f y %.2f\n", lo / 0.5f, hi / 0.5f); check (lo < 0.02f && hi > 0.48f, "tremolo");
      const auto p = run ({ "P", "pdiv=2 pdepth=100 pcurve=100" }, one, 2); std::printf ("BOMBEO a 120: al golpe %.2f, a mitad %.2f, al final %.2f\n", p.l[48000 + 700] / 0.5f, p.l[48000 + 12000] / 0.5f, p.l[48000 + 23800] / 0.5f); check (p.l[48700] < 0.1f && p.l[71800] > 0.4f, "bombeo"); }
    { auto gain = [] (const char* on, const char* s, float hz) { const auto x = run (Setup (on, s), [hz] (float t) { return 0.02f * sine (hz, t); }, 1); return tone (x.l, hz, 0.4f, 0.9f) + 33.98f; };
      std::printf ("FILTRO 1 kHz: 100 Hz %.1f, 1 kHz %.1f, 8 kHz %.1f dB\n", gain ("F", "fcut=1000 fres=0", 100), gain ("F", "fcut=1000 fres=0", 1000), gain ("F", "fcut=1000 fres=0", 8000));
      std::printf ("FILTRO fuerte 1 kHz: 100 Hz %.1f, 1 kHz %.1f, 4 kHz %.1f; quita graves fuerte 250 Hz %.1f; hueco %.1f dB; peine 500 Hz %.1f, 750 Hz %.1f dB\n", gain ("F", "ftype=4 fcut=1000 fres=0", 100), gain ("F", "ftype=4 fcut=1000 fres=0", 1000), gain ("F", "ftype=4 fcut=1000 fres=0", 4000), gain ("F", "ftype=5 fcut=1000 fres=0", 250), gain ("F", "ftype=3 fcut=1000", 1000), gain ("F", "ftype=6 fcut=500 fres=50", 500), gain ("F", "ftype=6 fcut=500 fres=50", 750));
      check (gain ("F", "ftype=4 fcut=1000 fres=0", 4000) < -40 && gain ("F", "ftype=5 fcut=1000 fres=0", 250) < -40 && gain ("F", "ftype=3 fcut=1000", 1000) < -25 && gain ("F", "ftype=6 fcut=500 fres=50", 500) > gain ("F", "ftype=6 fcut=500 fres=50", 750) + 8, "modos del filtro");
      { const char* names = "AEIOU"; const float first[] = { 750, 480, 290, 490, 330 }, second[] = { 1300, 2000, 2300, 880, 700 };
        for (int v = 0; v < 5; ++v) { const std::string s = "ftype=7 fres=40 fvowel=" + std::to_string (25 * v); const float a = gain ("F", s.c_str(), first[v]), b = gain ("F", s.c_str(), second[v]), hole = gain ("F", s.c_str(), 150); std::printf ("FILTRO vocal %c: %.0f Hz %+.1f, %.0f Hz %+.1f, 150 Hz %+.1f dB\n", names[v], first[v], a, second[v], b, hole); check (a > hole + 6 && b > -8, "vocales"); } }
      { auto rich = [] (float t) { return voice (110, t); }; const auto dry = run ({ "", "" }, rich, 2), wow = run ({ "F", "ftype=7 fword=1 flfo=100 flrate=1 fshape=2 fres=50" }, rich, 2);
        const auto open = run ({ "F", "ftype=7 fword=1 flfo=100 flrate=1 fshape=2 fres=50" }, [] (float t) { return 0.1f * sine (1300, t); }, 2); const float u1 = tone (open.l, 1300, 1.05f, 1.15f), a = tone (open.l, 1300, 1.45f, 1.55f), u2 = tone (open.l, 1300, 1.85f, 1.95f);
        std::printf ("FILTRO wow: nivel con voz %+.1f dB; 1300 Hz en la u %.1f, en la a %.1f, en la u %.1f dB\n", rms (wow.l, 0, 2) - rms (dry.l, 0, 2), u1, a, u2); check (a > u1 + 6 && a > u2 + 6 && peak (wow.l) < 1.3f, "palabra wow"); }
      { auto open = [] (float amp) { return tone (run ({ "F", "ftype=4 fcut=300 fenv=100 frel=50" }, [amp] (float t) { return amp * sine (3000, t); }, 1).l, 3000, 0.4f, 0.9f) - 20 * std::log10 (amp); }; std::printf ("FILTRO sigue el volumen: flojo %.1f, fuerte %.1f dB a 3 kHz\n", open (0.005f), open (0.8f)); check (open (0.8f) > open (0.005f) + 25, "seguir volumen"); }
      { const auto step = run ({ "F", "ftype=4 fcut=1000 flfo=100 fsync=3 fshape=4" }, [] (float t) { return 0.3f * sine (3000, t); }, 2); const float a = tone (step.l, 3000, 1.05f, 1.2f), b = tone (step.l, 3000, 1.3f, 1.45f); std::printf ("FILTRO al tempo (120): primera mitad del pulso %.1f, segunda %.1f dB\n", a, b); check (std::abs (a - b) > 30, "movimiento al tempo"); }
      const char* names[] = { "Radio", "Telefono", "Tocadiscos", "Megafono", "Altavocito" };
      for (int t = 0; t < 5; ++t) { const std::string s = "odrive=0 otype=" + std::to_string (t); std::printf ("ALTAVOZ %-10s 60 Hz %.0f, 1.5 kHz %.0f, 12 kHz %.0f dB\n", names[t], gain ("O", s.c_str(), 60), gain ("O", s.c_str(), 1500), gain ("O", s.c_str(), 12000)); }
      std::printf ("PHASER quieto:"); for (float hz : { 150.f, 400.f, 900.f, 2000.f, 5000.f }) std::printf (" %.0fHz %.1f", hz, gain ("H", "hdepth=0 hfb=0", hz)); std::printf ("\n"); }
    { Setup s { "Z", "zstop=0.5 zstart=0.3" }; auto on = s.v, off = s.v; on[pZGo] = 1.f;
      const auto x = run (s, [] (float t) { return 0.4f * sine (440, t); }, 4, FS, [&] (EffectChain& c, int i) { if (i == 48000) c.setParams (on); if (i == 96000) c.setParams (off); });
      std::printf ("FRENO: antes %.1f, frenado %.0f, de vuelta %.1f dB a %.1f Hz\n", rms (x.l, 0.5f, 1), rms (x.l, 1.6f, 1.95f), rms (x.l, 3, 4), pitch (x.l, 3, 4)); check (rms (x.l, 1.6f, 1.95f) < -100 && std::abs (rms (x.l, 3, 4) - rms (x.l, 0.5f, 1)) < 0.1f, "freno de cinta"); }
    { // Sonido de las EQ visuales: nivel y frecuencia antes y despues
      auto chain = std::make_unique<EffectChain>(); const Setup s ("E", "mid=-12 midf=1000 midq=1"); chain->setParams (s.v); chain->setOrder (s.order); chain->prepare (FS);
      for (int i = 0; i < 24000; ++i) { float l = 0.5f * sine (1000, (float) i / FS) + 0.05f * sine (60, (float) i / FS), r = l; chain->process (l, r); }
      SpectrumView view (240); for (int i = 0; i < 5; ++i) view.update (chain->soundOf (mEq), FS);
      auto at = [&] (const std::vector<float>& v, float hz) { float m = -200; const int c = (int) (239 * std::log (hz / 20) / std::log (1000.f) + 0.5f); for (int k = c - 1; k <= c + 1; ++k) m = std::max (m, v[(size_t) k]); return m; };
      std::printf ("EQ VISUAL 1 kHz: antes %.1f, despues %.1f; 60 Hz: %.1f; 5 kHz: %.1f dB\n", at (view.before, 1000), at (view.after, 1000), at (view.after, 60), at (view.after, 5000));
      check (std::abs (at (view.before, 1000) + 6) < 1.6f && std::abs (at (view.after, 1000) + 18) < 1.6f && std::abs (at (view.after, 60) + 26) < 2 && at (view.after, 5000) < -80, "espectro");
      const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 300; ++i) { float l = 0.f, r = 0.f; chain->process (l, r); view.update (chain->soundOf (mEq), FS); } std::printf ("EQ VISUAL cuesta %.2f ms por dibujo\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 0.3);
      for (int i = 0; i < 120; ++i) view.update (chain->soundOf (mEq), FS); check (*std::max_element (view.after.begin(), view.after.end()) < -89, "al parar, el dibujo baja a cero"); }
    { // Sampler
      SampleData sine2, parts; sine2.rate = parts.rate = 44100;
      for (int i = 0; i < 88200; ++i) { const float t = (float) i / 44100; for (int c = 0; c < 2; ++c) { sine2.ch[c].push_back (0.5f * sine (440, t)); parts.ch[c].push_back (0.5f * sine (300.f * (float) (1 + i / 22050), t)); } }
      struct Note { float on, off; int key; };
      auto play = [&] (const char* values, const SampleData& d, std::vector<Note> notes, float seconds, const char* active = "Y")
      { return run (Setup (active, values), [] (float) { return 0.f; }, seconds, FS, [&d, notes] (EffectChain& c, int i) { if (i == 0) c.setSample (&d); for (auto& n : notes) { if (i == (int) (n.on * FS)) c.noteOn (n.key, 1.f); if (i == (int) (n.off * FS)) c.noteOff (n.key); } }); };
      auto edge = [] (const Track& x) { float m = 0; for (size_t i = 1; i < x.size(); ++i) m = std::max (m, std::abs (x[i] - x[i - 1])); return m; };
      for (int key : { 48, 60, 67, 72 }) { const auto o = play ("", sine2, { { 0, 0.9f, key } }, 1); const float cents = 1200 * std::log2 (pitch (o.l, 0.1f, 0.8f) / (440 * std::pow (2.f, (float) (key - 60) / 12))); std::printf ("SAMPLER tecla %d: error %+.2f cents, nivel %.1f dB\n", key, cents, rms (o.l, 0.1f, 0.8f)); check (std::abs (cents) < 2 && std::abs (rms (o.l, 0.1f, 0.8f) + 9.03f) < 0.5f, "afinacion del sampler"); }
      { const auto o = play ("yatk=200 ydec=200 ysus=50 yrel=300 ymod=2 ylfa=0", sine2, { { 0, 1, 60 } }, 1.6f); const float a = rms (o.l, 0.09f, 0.11f), top = rms (o.l, 0.19f, 0.21f), s = rms (o.l, 0.7f, 0.95f), r = rms (o.l, 1.14f, 1.16f), end = rms (o.l, 1.45f, 1.6f);
        std::printf ("SAMPLER ADSR: mitad del ataque %.1f, arriba %.1f, sosten %.1f, mitad de soltar %.1f, al final %.1f dB; salto mayor %.3f\n", a, top, s, r, end, edge (o.l)); check (std::abs (a + 15) < 1 && std::abs (top + 9.4f) < 1 && std::abs (s + 15) < 0.5f && std::abs (r + 45) < 3 && end < -75, "adsr"); }
      { const auto hold = play ("yend=25", sine2, { { 0, 3, 60 } }, 2), once = play ("yend=25 ymod=1", sine2, { { 0, 0.1f, 60 } }, 2), loop = play ("yend=25 ymod=2 yrel=50", sine2, { { 0, 3, 60 } }, 4), ping = play ("yend=25 ymod=3", sine2, { { 0, 3, 60 } }, 3);
        std::printf ("SAMPLER modos: acaba solo %.0f, una vez sigue al soltar %.1f, bucle %.1f y tras soltar %.0f, ida y vuelta %.1f dB; salto mayor %.3f / %.3f (la onda sola 0.029)\n", rms (hold.l, 0.6f, 1), rms (once.l, 0.2f, 0.45f), rms (loop.l, 1, 2.9f), rms (loop.l, 3.3f, 4), rms (ping.l, 1, 2.9f), edge (loop.l), edge (hold.l));
        check (rms (hold.l, 0.6f, 1) < -90 && rms (once.l, 0.2f, 0.45f) > -10 && rms (once.l, 0.6f, 1) < -90 && rms (loop.l, 1, 2.9f) > -13 && rms (loop.l, 3.3f, 4) < -80 && rms (ping.l, 1, 2.9f) > -11 && edge (loop.l) < 0.05f && edge (hold.l) < 0.05f, "modos del sampler"); }
      { const auto cut = play ("ycho=1", parts, { { 0, 1, 62 } }, 0.6f), back = play ("yrev=1", parts, { { 0, 2, 60 } }, 1); const float c = pitch (cut.l, 0.05f, 0.45f), b = pitch (back.l, 0.05f, 0.45f); std::printf ("SAMPLER cortes: tecla 3 toca %.0f Hz (900); al reves empieza en %.0f Hz (1200)\n", c, b); check (std::abs (c - 900) < 5 && std::abs (b - 1200) < 5, "cortes y reversa"); }
      { const auto chord = play ("ylev=-6", sine2, { { 0, 1, 60 }, { 0, 1, 64 }, { 0, 1, 67 } }, 1), slide = play ("yvoi=2 ygli=200", sine2, { { 0, 1.5f, 60 }, { 0.5f, 1.5f, 72 } }, 1.5f), filtered = play ("yfty=1 ycut=110", sine2, { { 0, 1, 60 } }, 1);
        const float glide = pitch (slide.l, 0.52f, 0.56f), arrived = pitch (slide.l, 0.9f, 1.4f); std::printf ("SAMPLER acorde %.1f %.1f %.1f dB; ligado pasa por %.0f y llega a %.0f Hz; filtro a 110 Hz %.1f dB\n", tone (chord.l, 440, 0.1f, 0.9f), tone (chord.l, 554.37f, 0.1f, 0.9f), tone (chord.l, 659.26f, 0.1f, 0.9f), glide, arrived, rms (filtered.l, 0.2f, 0.9f));
        check (tone (chord.l, 554.37f, 0.1f, 0.9f) > -13.5f && tone (chord.l, 659.26f, 0.1f, 0.9f) > -13.5f && glide > 460 && glide < 860 && std::abs (arrived - 880) < 3 && rms (filtered.l, 0.2f, 0.9f) < -28, "voces y filtro del sampler"); }
      { float duck = 0; run (Setup ("YR", "rduck=80"), [] (float) { return 0.f; }, 1, FS, [&] (EffectChain& c, int i) { if (i == 0) { c.setSample (&sine2); c.noteOn (60, 1); } duck = c.duckDb (mReverb); }); std::printf ("SAMPLER activa el ducking de la reverb: -%.1f dB\n", duck); check (duck > 3, "ducking con sampler"); }
      { std::vector<Note> many; for (int k = 0; k < 16; ++k) many.push_back ({ 0, 4, 48 + k }); const auto t0 = std::chrono::steady_clock::now(); const auto o = play ("ymod=2 yfty=1 ylev=-24", sine2, many, 5); const auto t1 = std::chrono::steady_clock::now(); std::printf ("SAMPLER 16 notas con filtro: %.1f%% de un nucleo, pico %.2f\n", 20 * std::chrono::duration<double> (t1 - t0).count(), peak (o.l)); check (peak (o.l) < 1, "polifonia"); } }
    { // Pitch: afinacion, volumen y acordes
      for (int st : { -24, -12, -5, -1, 7, 12 })
      { const auto o = run (Setup ("I", ("isemi=" + std::to_string (st)).c_str()), [] (float t) { return voice (220, t); }, 3); const float goal = 220 * std::pow (2.f, (float) st / 12), cents = 1200 * std::log2 (pitch (o.l, 0.5f, 2.9f) / goal);
        std::printf ("PITCH %+d st: error %+.1f cents, nivel %.1f dB (entra -13.7)\n", st, cents, rms (o.l, 0.5f, 2.9f)); check (std::abs (cents) < 8 && std::abs (rms (o.l, 0.5f, 2.9f) + 13.7f) < 2, "pitch"); }
      const Signal chord = [] (float t) { return 0.15f * (sine (220, t) + sine (277.18f, t) + sine (329.63f, t)); }; const auto o = run ({ "I", "isemi=-12" }, chord, 3); std::printf ("PITCH acorde una octava abajo (cada nota entra a -16.5 dB):");
      for (float hz : { 110.f, 138.59f, 164.81f }) { double e = 0; for (int d = -8; d <= 8; ++d) e += std::pow (10., 0.1 * tone (o.l, hz + 0.45f * (float) d, 0.7f, 2.9f)); std::printf (" %.0f Hz %.1f", hz, 10 * std::log10 (e)); check (10 * std::log10 (e) > -22, "acorde"); } std::printf (", nivel total %.1f (entra -14.7)\n", rms (o.l, 0.7f, 2.9f));
      const auto z = run ({ "I", "isemi=0" }, [] (float t) { return voice (220, t); }, 1), d = run ({ "", "" }, [] (float t) { return voice (220, t); }, 1); float w = 0; for (size_t i = 0; i < z.l.size(); ++i) w = std::max (w, std::abs (z.l[i] - d.l[i])); check (w < 1e-5f, "pitch en 0 debe ser transparente"); }
    { // Modelos de compresor: cuanto bajan, cuanto tardan en volver y su color
      const char* names[] = { "Limpio", "FET", "Optico", "Consola", "Valvulas" }; float back[5];
      for (int m = 0; m < 5; ++m)
      { const Setup s ("k", ("kthr=-24 kratio=4 katk=10 krel=100 kmod=" + std::to_string (m)).c_str());
        const auto o = run (s, [] (float t) { return (t < 2 ? 0.5f : 0.01f) * sine (1000, t); }, 4); double h = 0; for (int k = 2; k <= 6; ++k) h += std::pow (10., 0.1 * tone (o.l, 1000.f * (float) k, 1, 2));
        const float down = -6.02f - tone (o.l, 1000, 1, 2); back[m] = -40.f - tone (o.l, 1000, 2.15f, 2.25f); const float later = -40.f - tone (o.l, 1000, 3.8f, 4.f);
        std::printf ("MODELO COMP %-8s baja %.1f dB; a 0.2 s de soltar quedan %.1f, a 2 s %.1f; armonicos %.2f%%\n", names[m], down, back[m], later, 100 * std::sqrt (h / std::pow (10., 0.1 * tone (o.l, 1000, 1, 2)))); check (down > 4 && down < 20 && later < down * 0.6f, names[m]); }
      check (back[2] > back[0] + 2, "el optico debe soltar en dos tiempos"); }
    { const char* names[] = { "Limpio", "Pasiva", "Inglesa", "Americana", "Consola" };
      for (int m = 0; m < 5; ++m)
      { const Setup s ("E", ("low=6 lowf=100 mid=6 midf=1500 high=6 highf=8000 eqmod=" + std::to_string (m)).c_str()); std::printf ("MODELO EQ %-9s", names[m]);
        for (float hz : { 50.f, 100.f, 240.f, 400.f, 1500.f, 3500.f, 8000.f, 16000.f }) { const auto o = run (s, [hz] (float t) { return 0.02f * sine (hz, t); }, 1); std::printf (" %.0f:%+.1f", hz, tone (o.l, hz, 0.4f, 0.9f) + 33.98f); } std::printf ("\n"); } }
    { // Bandas
      auto level = [] (const Setup& s, float hz, float amp) { return tone (run (s, [=] (float t) { return amp * sine (hz, t); }, 1.5f).l, hz, 0.7f, 1.4f) - 20 * std::log10 (amp); };
      const Setup flat ("J", "jamt=0"), low ("J", "jlthr=-30 jlrat=6 jmrat=1 jhrat=1"); std::printf ("MULTIBANDA sin comprimir:"); for (float hz : { 60.f, 200.f, 700.f, 3000.f, 9000.f }) { const float d = level (flat, hz, 0.3f); std::printf (" %.0fHz %+.2f", hz, d); check (std::abs (d) < 0.2f, "las bandas deben sumar plano"); }
      const float a = level (low, 60, 0.5f), b = level (low, 900, 0.5f), c = level (low, 9000, 0.5f); std::printf ("; solo graves: 60 Hz %.1f, 900 Hz %.1f, 9 kHz %.1f dB\n", a, b, c); check (a < -8 && b > -0.5f && c > -0.5f, "multibanda");
      for (const char* id : { "S", "X" })
      { const std::string p = id[0] == 'S' ? "s" : "x"; auto dirt = [&] (const std::string& v, float hz) { const auto o = run (Setup (id, v.c_str()), [hz] (float t) { return 0.4f * sine (hz, t); }, 1.5f); double h = 0; for (int k = 2; k <= 5; ++k) h += std::pow (10., 0.1 * tone (o.l, hz * (float) k, 0.7f, 1.4f)); return 100 * std::sqrt (h / std::pow (10., 0.1 * tone (o.l, hz, 0.7f, 1.4f))); };
        const std::string v = p + "drive=60 " + p + "mix=100 " + p + "band=1 " + p + "bl=0 " + p + "bm=100 " + p + "bh=0"; const double g = dirt (v, 60), m = dirt (v, 800);
        std::printf ("%s POR BANDAS solo medios: armonicos en 60 Hz %.2f%%, en 800 Hz %.1f%%\n", p == "s" ? "SATURA" : "DISTORSION", g, m); check (g < 1 && m > 5, "efecto por bandas"); } }
    { // Perilla Analogico
      auto harmonics = [] (const Track& x, float hz) { double e = 0; for (int k = 2; k <= 6; ++k) e += std::pow (10., 0.1 * tone (x, hz * (float) k, 1, 2)); return 100. * std::sqrt (e / std::pow (10., 0.1 * tone (x, hz, 1, 2))); };
      auto amount = [] (const char* on, const char* base, int a, const char* id) { return Setup (on, (std::string (base) + " " + id + "=" + std::to_string (a)).c_str()); };
      double eqBass = 0, eqMid = 0, comp = 0;
      for (int a : { 0, 50, 100 })
      { auto s = [] (float hz) { return [hz] (float t) { return 0.5f * sine (hz, t); }; };
        const auto b = run (amount ("q", "qlow=0", a, "qana"), s (60), 2), m = run (amount ("q", "qlow=0", a, "qana"), s (1000), 2), k = run (amount ("k", "kthr=-20 kratio=4 kmake=8", a, "kana"), s (1000), 2);
        eqBass = harmonics (b.l, 60); eqMid = harmonics (m.l, 1000); comp = harmonics (k.l, 1000);
        std::printf ("ANALOGICO %3d%%: EQ 60 Hz %.3f%% / 1 kHz %.3f%% armonicos, nivel %.2f dB; compresor %.3f%%\n", a, eqBass, eqMid, tone (b.l, 60, 1, 2), comp);
        if (a == 0) check (eqBass < 0.02 && eqMid < 0.02 && comp < 0.1, "en 0 debe ser limpio"); }
      check (eqBass > 0.5 && eqBass > eqMid && comp > 0.3 && eqBass < 15 && comp < 15, "cantidad de color");
      const auto q = run (Setup ("q", "qana=100"), [] (float t) { return 0.001f * sine (100, t); }, 2); std::printf ("ANALOGICO sonido flojo: cambia %.2f dB\n", tone (q.l, 100, 1, 2) + 60); check (std::abs (tone (q.l, 100, 1, 2) + 60) < 0.3f, "no debe cambiar lo flojo");
      // Medio segundo despues de un golpe corto y de uno largo
      for (int a : { 0, 100 }) { float left[2]; int i = 0; for (float len : { 0.03f, 2.f })
        { const auto o = run (amount ("k", "kthr=-20 kratio=4 krel=100", a, "kana"), [=] (float t) { return t < len ? 0.9f * sine (1000, t) : 0.01f * sine (1000, t); }, len + 1); left[i++] = -40.f - tone (o.l, 1000, len + 0.4f, len + 0.6f); }
        std::printf ("SOLTAR analogico %3d%%: queda comprimiendo %.1f dB tras golpe corto, %.1f dB tras largo\n", a, left[0], left[1]); if (a == 100) check (left[1] > left[0] + 1, "suelta segun la musica"); } }

    for (float fs : { 44100.f, 96000.f, 192000.f })
    { auto chain = std::make_unique<EffectChain>(); chain->prepare (fs); auto v = EffectChain::defaults(); bool ok = true; float pk = 0; std::array<int, kNumModules> ids; for (int i = 0; i < kNumModules; ++i) ids[(size_t) i] = i;
      for (int i = 0; i < (int) (fs * 8); ++i)
      { if (i % 4800 == 0)
        { for (int p = 0; p < kNumParams; ++p) { const auto& k = kParams[p]; v[(size_t) p] = k.min + rng.uni() * (k.max - k.min); if (k.kind != kFloat) v[(size_t) p] = std::floor (v[(size_t) p] + 0.5f); }
          for (int j = kNumModules - 1; j > 0; --j) std::swap (ids[(size_t) j], ids[(size_t) (rng.uni() * (float) (j + 1)) % (size_t) (j + 1)]);
          chain->setParams (v); chain->setOrder (ids); }
        float l = 0.5f * rng.bi(), r = 0.5f * rng.bi(); chain->process (l, r); if (! std::isfinite (l + r)) ok = false; pk = std::max (pk, std::abs (l)); }
      std::printf ("AL AZAR a %.0f Hz: finito %s, pico %.1f\n", fs, ok ? "si" : "NO", pk); check (ok, "numeros no validos"); }

    int n = 0;
    for (auto& p : getPresets())
    { ++n; EffectChain::Values v; Order o; if (! readPreset (p, v, o)) { check (false, p.name); continue; }
      const bool drums = std::strncmp (p.category, "Bater", 5) == 0; const Signal in = [=] (float t) { return drums ? drum (t) : voice (220, t) * (std::fmod (t, 1.6f) < 1.1f ? 1.f : 0.f); };
      const auto x = run ({ p.active, p.values, p.order }, in, 5), d = run ({ "", "" }, in, 5); const float diff = rms (x.l, 1, 5) - rms (d.l, 1, 5);
      if (std::abs (diff) > 5 || peak (x.l) > 1) std::printf ("PRESET %s: %+.1f dB, pico %.2f\n", p.name, diff, peak (x.l)); check (peak (x.l) < 1.6f && std::abs (diff) < 9, p.name); }
    std::printf ("PRESETS revisados %d\n", n);
    int count[kNumModules] {};
    for (auto& p : getModulePresets())
    { const int m = moduleFromLetter (p.module); check (m >= 0 && m < kNumModules, p.name); ++count[m]; Setup s { "", p.values }; s.v[(size_t) (pOnReverb + m)] = 1.f;
      const auto base = EffectChain::defaults(); for (int i = 0; i < pOnReverb; ++i) if (s.v[(size_t) i] != base[(size_t) i]) check (kParams[i].module == m, p.name);
      const Signal in = [] (float t) { return voice (220, t) * (std::fmod (t, 1.f) < 0.7f ? 1.f : 0.f); }; const auto x = run (s, in, 2), d = run ({ "", "" }, in, 2); const float diff = rms (x.l, 0.5f, 2) - rms (d.l, 0.5f, 2);
      if (std::abs (diff) > 6 || peak (x.l) > 1) std::printf ("PRESET DE EFECTO %c %s: %+.1f dB, pico %.2f\n", p.module, p.name, diff, peak (x.l)); check (peak (x.l) < 1.6f, p.name); }
    for (int m = 0; m < kNumModules; ++m) check (count[m] >= 3, kModules[m].name);
    for (auto& p : getMasterPresets())
    { const Signal in = [] (float t) { return 0.6f * drum (t) + 0.5f * voice (110, t) + 0.04f * rng.bi(); }; const auto x = run (Setup (p.active, p.values), in, 3), d = run ({ "", "" }, in, 3); const float diff = rms (x.l, 1, 3) - rms (d.l, 1, 3);
      std::printf ("PRESET DE MASTER %s: %+.1f dB, pico %.2f\n", p.name, diff, peak (x.l)); check (peak (x.l) < 1.3f && diff < 8 && diff > -12, p.name); }

    { Setup all { "RDCSEKGATXNWBMVFOPHZJIYsqkl", "" }; const auto t0 = std::chrono::steady_clock::now(); run (all, noise, 5); const auto t1 = std::chrono::steady_clock::now(); run ({ "R", "shimmer=50" }, noise, 5); const auto t2 = std::chrono::steady_clock::now();
      std::printf ("CONSUMO de un nucleo: todo encendido %.0f%%, solo reverb con shimmer %.0f%%\n", 20 * std::chrono::duration<double> (t1 - t0).count(), 20 * std::chrono::duration<double> (t2 - t1).count()); }
    std::printf ("%s (%d fallos)\n", failures == 0 ? "TODO BIEN" : "HAY FALLOS", failures);
    return failures == 0 ? 0 : 1;
}
