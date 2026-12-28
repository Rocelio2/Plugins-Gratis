// Mide la guitarra de verdad: afinacion, parecido con guitarras reales, posturas, ritmos y presets. Termina con error si algo no cumple.
#include "../Source/Sound.h"
#include "../Source/Presets.h"
#include "analisis.h"
#include <chrono>
#include <memory>
using namespace ap;
static const float FS = 48000.f;
static int failures = 0;
static void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  >>> FALLA: %s\n", what); } }
#define PURE " human 0 noise 0 ampt 0 room 0 tone 1 vol -6 "
struct Rig
{
    std::unique_ptr<Sound> e { new Sound }; Track l, r; float fs; double bpm = 120, beat = 0; bool rolling = false;
    Rig (const std::string& text, float rate = FS) : fs (rate) { check (readValues (text.c_str(), e->target), text.c_str()); e->prepare (fs); }
    Rig (int preset, float rate = FS) : fs (rate) { check (presetValues (preset, e->target), presets[preset].name); e->target[pVol] = -14; e->prepare (fs); }
    Rig& go (float s) { const int n = (int) (s * fs); const size_t at = l.size(); l.resize (at + (size_t) n); r.resize (l.size()); e->render (l.data() + at, r.data() + at, n, beat, bpm, rolling); if (rolling) beat += n * bpm / 60. / fs; return *this; }
    Rig& on (int n, float v = 0.8f) { e->noteOn (n, v); return *this; }
    Rig& off (int n) { e->noteOff (n); return *this; }
};
static float rms (const Track& x, float a, float b) { double s = 0; size_t i0 = (size_t) (a * FS), i1 = std::min (x.size(), (size_t) (b * FS)); for (size_t i = i0; i < i1; ++i) s += x[i] * x[i]; return (float) std::sqrt (s / (double) std::max<size_t> (1, i1 - i0)); }
static float peak (const Track& x) { float p = 0; for (float v : x) { if (! std::isfinite (v)) return 1e9f; p = std::max (p, std::abs (v)); } return p; }
static double noteHz (double n) { return 440 * std::pow (2.0, (n - 69) / 12); }
static double cents (double a, double b) { return 1200 * std::log2 (a / b); }
static double centre (const Track& x, float a, float b) { double s = 0, t = 0; for (double f = 60; f < 9000; f *= 1.022) { const double m = level (x, FS, f, a, b); s += m * f * f; t += m * f; } return s / t; }
static float loudness (const Track& x)
{
    Track y = x; float lp = 0, hp = 0; const float k = 1 - std::exp (-6.2831853f * 90 / FS), h = 1 - std::exp (-6.2831853f * 1500 / FS);
    for (auto& v : y) { lp += k * (v - lp); const float u = v - lp; hp += h * (u - hp); v = u + 0.5f * (u - hp); }
    float best = 0; for (float t = 0; t + 0.2f <= (float) y.size() / FS; t += 0.05f) best = std::max (best, rms (y, t, t + 0.2f)); return best;
}

static void strings()
{
    for (int g = 0; g < kGuitars; ++g)
    {
        double worst = 0; std::string levels; float lo = 99, hi = -99, top = 0;
        for (int n : { 40, 45, 50, 55, 59, 64, 71, 79 })
        {
            Rig x ("guitar " + std::to_string (g) + PURE "force 0.3"); x.on (n, 0.6f).go (1.6f);
            const bool twelve = bodies[g].twelve == 1; const double c = cents (seek (x.l, FS, noteHz (n), 0.02, 0.5, 1.5), noteHz (n)); if (! twelve && std::abs (c) > std::abs (worst)) worst = c;
            const float v = (float) dbOf (loudness (x.l)); lo = std::min (lo, v); hi = std::max (hi, v); top = std::max (top, peak (x.l)); levels += " " + std::to_string ((int) std::lround (v));
        }
        std::printf ("GUITARRA %2d: desafina %.1f centesimas; volumen por nota%s; pico %.2f\n", g, worst, levels.c_str(), top); check (std::abs (worst) < 4, "afinacion"); check (hi - lo < 9, "cuerdas disparejas"); check (top < 0.95f, "pico");
    }
    const char* names[] = { "PUA", "DEDOS", "PALMA", "ARMONICO", "SLIDE" }; double bright[5], life[5];
    for (int g : { 2, 8 }) for (int t = 0; t < kTechniques; ++t)
    {
        Rig x ("guitar " + std::to_string (g) + PURE + "tech " + std::to_string (t)); x.on (t == 3 ? 57 : 45).go (2.f); bright[t] = centre (x.l, 0.f, 0.15f); life[t] = dbOf (rms (x.l, 0.8f, 0.9f) / rms (x.l, 0.02f, 0.1f));
        std::printf ("%s %d: brillo %.0f Hz, volumen %.1f, a 0.8 s %.1f dB\n", names[t], g, bright[t], dbOf (loudness (x.l)), life[t]);
        if (t == 4) { check (bright[1] < bright[0], "los dedos son mas suaves que la pua"); check (life[2] < life[0] - 8, "la palma acorta"); }
    }
    { Rig h (PURE "guitar 8 tech 3"); h.on (64).go (1.5f); std::printf ("ARMONICO: 330 Hz %.0f dB, 165 Hz %.0f dB\n", dbOf (level (h.l, FS, 329.6, 0.2, 1.2)), dbOf (level (h.l, FS, 164.8, 0.2, 1.2))); check (level (h.l, FS, 329.6, 0.2, 1.2) > 8 * level (h.l, FS, 164.8, 0.2, 1.2), "el armonico suena en la nota pedida"); }
    auto bright2 = [] (const char* s) { Rig r (std::string (PURE "guitar 1 ") + s); r.on (45).go (0.6f); return centre (r.l, 0, 0.4f); };
    const double w0 = bright2 ("where 0"), w1 = bright2 ("where 1"), n0 = bright2 ("pick 0"), n1 = bright2 ("pick 1"), b0 = bright2 ("bright 0"), b1 = bright2 ("bright 1"), p0 = bright2 ("blend 0"), p1 = bright2 ("blend 1"), k0 = bright2 ("buzz 0 force 1"), k1 = bright2 ("buzz 1 force 1");
    std::printf ("PERILLAS (brillo): puente %.0f, mastil %.0f; blando %.0f, duro %.0f; viejas %.0f, nuevas %.0f; pastilla mastil %.0f, puente %.0f; trasteo %.0f a %.0f\n", w0, w1, n0, n1, b0, b1, p0, p1, k0, k1);
    check (w0 > w1 && n1 > n0 && b1 > b0 && p1 > p0 && k1 > k0, "sentido de las perillas");
    { Rig r (PURE); r.on (52).go (0.3f).off (52).go (1.2f); std::printf ("SOLTAR: queda %.0f dB\n", dbOf (rms (r.l, 1.0f, 1.4f))); check (rms (r.l, 1.0f, 1.4f) < 1e-4f && r.e->strings.sounding() == 0, "se apaga al soltar"); r.go (1); float t = 0; for (size_t i = r.l.size() - 4800; i < r.l.size(); ++i) t = std::max (t, std::abs (r.l[i])); check (t == 0.f, "silencio absoluto"); }
    { Rig h (PURE "legato 1"); h.on (57).go (0.4f).on (60).go (0.8f); check (h.e->strings.sounding() == 1 && std::abs (cents (seek (h.l, FS, noteHz (60), 0.03, 0.7, 1.15), noteHz (60))) < 5, "ligado"); h.off (60).go (0.8f); check (std::abs (cents (seek (h.l, FS, noteHz (57), 0.03, 1.5, 1.95), noteHz (57))) < 5, "vuelve al soltar el ligado"); h.off (57).go (1); check (h.e->strings.sounding() == 0, "ligado se apaga"); }
    { Rig c (PURE); for (int n : { 40, 47, 52, 56, 59, 64 }) c.on (n); c.go (0.3f); check (c.e->strings.sounding() == 6, "seis cuerdas a la vez"); for (int n : { 40, 47, 52, 56, 59, 64 }) c.off (n); c.go (1.2f); check (c.e->strings.sounding() == 0, "todo se apaga"); }
    { Rig b (PURE); b.on (52).go (0.05f).e->strings.bend (1); b.go (2); check (std::abs (cents (seek (b.l, FS, noteHz (54), 0.03, 0.8, 1.9), noteHz (54))) < 4, "palanca"); }
    { Rig s (PURE "guitar 13 tech 4"); s.on (55).go (0.4f).on (62).go (1.2f); check (s.e->strings.sounding() == 1, "el slide sigue en la misma cuerda"); std::printf ("SLIDE llega a %.1f centesimas\n", cents (seek (s.l, FS, noteHz (62), 0.03, 0.8, 1.5), noteHz (62))); }
    { Rig q (PURE); for (int i = 0; i < 40; ++i) q.on (40, 1.f).go (0.06f).off (40).go (0.01f); std::printf ("REPETIR: pico %.2f\n", peak (q.l)); check (peak (q.l) < 1.f, "repeticion"); }
    { Rig z (PURE "force 1 buzz 1 sus 1 pick 1"); z.on (40, 1.f).go (4); check (rms (z.l, 3, 4) < rms (z.l, 0.05f, 0.5f), "choque estable"); }
}

// Reparto por octavas y duracion medidos en guitarras reales con grabaciones libres (ver referencia.cpp)
struct Real { const char* name; const char* text; int note; double band[8]; double life[8]; };
static const Real reals[] = {
    { "acero Mi grave", "guitar 8 bright 0.3 where 0.6 pick 0.4", 40, { -13, 0, -1, -10, -11, -17, -37, -46 }, { 12.3, 7, 2.3, 6, 7.4, 3.1, 3.1, 2.3 } },
    { "acero La", "guitar 8 bright 0.3 where 0.6 pick 0.4", 45, { -44, -1, 0, -11, -17, -18, -37, -47 }, { 20, 4.9, 9.7, 3.5, 2.5, 1.6, 6.3, 4.2 } },
    { "acero La agudo", "guitar 8 bright 0.5 where 0.6 pick 0.4", 69, { -33, -9, -15, 0, -1, -7, -18, -7 }, { 10.4, 7.2, 2.7, 3, 3.2, 3, 2.9, 2.1 } },
    { "nailon Mi grave", "guitar 11 tech 1 where 0.6", 40, { -16, -1, 0, -2, -12, -20, -31, -48 }, { 6.4, 11, 5.3, 7.7, 13, 6.8, 2.1, 7 } },
    { "nailon Re", "guitar 11 tech 1 where 0.6", 50, { -28, 0, -3, -13, -19, -22, -36, -46 }, { 8.2, 7.5, 6.6, 8.1, 7.1, 2.6, 3, 3 } },
    { "nailon Mi agudo", "guitar 11 tech 1 where 0.6", 64, { -53, -49, 0, -12, -19, -12, -6, -28 }, { 4.8, 4.3, 5.1, 3.1, 2.3, 2, 1.3, 1.6 } },
    { "nailon La agudo", "guitar 11 tech 1 where 0.6", 69, { -86, -47, -31, 0, -18, -47, -41, -47 }, { 3.5, 2.1, 2.3, 2, 1.4, 1.8, 1.4, 1 } },
    { "electrica Mi grave", "guitar 2 blend 1", 40, { -5, 0, -2, -10, -14, -11, -32, -50 }, { 50, 20, 17, 25, 20, 15, 10, 20 } },
    { "electrica Re", "guitar 2 blend 1", 50, { -48, -4, -1, 0, -7, -18, -21, -46 }, { 24, 30, 7, 13, 10, 12, 12, 16 } },
    { "electrica Sol", "guitar 2 blend 1", 55, { -80, -64, -9, -3, -4, -5, -32, -62 }, { 8.4, 9, 11, 15, 7.5, 10, 6, 8 } },
    { "electrica Mi agudo", "guitar 2 blend 1", 64, { -69, -68, -9, -6, -2, 0, -8, -46 }, { 7.9, 6.7, 4.5, 6, 5.5, 4.4, 4, 4 } },
};
static void compare()
{
    double all = 0; int n = 0;
    for (const auto& real : reals)
    {
        Rig x (std::string (PURE) + real.text); x.on (real.note, 0.75f).go (1.5f); const auto t = study (x.l, FS, real.note); double miss = 0, w = 0, slow = 0; int m = 0;
        for (int k = 1; k < 8; ++k) if (real.band[k] > -40) { const double weight = std::pow (10., real.band[k] / 40.); miss += weight * std::abs (t.band[k] - real.band[k]); w += weight; }
        for (int k = 0; k < 8; ++k) if (t.life[k] > 0 && t.life[k] < 100) { slow += std::log2 (t.life[k] / real.life[k]); ++m; }
        std::printf ("REAL %-20s distancia %.1f dB, dura %.2f veces\n   suya", real.name, miss / w, std::pow (2., slow / std::max (1, m))); for (int k = 0; k < 8; ++k) std::printf (" %.0f", real.band[k]); std::printf (" |"); for (double v : real.life) std::printf (" %.1f", v);
        std::printf ("\n   mia "); for (int k = 0; k < 8; ++k) std::printf (" %.0f", t.band[k]); std::printf (" |"); for (int k = 0; k < 8; ++k) std::printf (" %.1f", t.life[k]); std::printf ("  rigidez %.1e\n", t.bend);
        all += miss / w; ++n; check (miss / w < 9, "se aleja de la guitarra real"); const double ratio = std::pow (2., slow / std::max (1, m)); check (ratio > 0.4 && ratio < 2.5, "dura distinto que la real");
    }
    std::printf ("REAL media: %.1f dB\n", all / n);
}

static void hands()
{
    struct Case { const char* name; std::vector<int> keys; const char* want; }; const Case cases[] { { "Do", { 48, 52, 55 }, "x32010" }, { "Sol", { 43, 47, 50 }, "320003" }, { "Mi", { 40, 44, 47 }, "022100" }, { "Mi menor", { 40, 43, 47 }, "022000" }, { "La menor", { 45, 48, 52 }, "x02210" }, { "Re", { 50, 54, 57 }, "xx0232" }, { "Fa", { 41, 45, 48 }, "133211" }, { "Si menor", { 47, 50, 54 }, "x24432" }, { "La", { 45, 49, 52 }, "x02220" }, { "Re menor", { 50, 53, 57 }, "xx0231" } };
    int good = 0;
    for (const auto& c : cases) { unsigned m = 0; for (int k : c.keys) m |= 1u << (k % 12); const auto s = findShape (tunings[0], m, c.keys[0] % 12, 0); std::string t; for (int f : s) t += f < 0 ? "x" : std::to_string (f); good += t == c.want; std::printf ("POSTURA %-9s %s%s\n", c.name, t.c_str(), t == c.want ? "" : (std::string ("  (la de siempre: ") + c.want + ")").c_str()); }
    check (good >= 8, "posturas normales");
    { int missing = 0; for (int t = 0; t < kTunings; ++t) for (int root = 0; root < 12; ++root) for (unsigned kind : { 0x91u, 0x89u, 0x491u, 0x489u, 0x891u, 0xA1u }) { const unsigned m = ((kind << root) | (kind << root >> 12)) & 0xFFFu; const auto s = findShape (tunings[t], m, root, 0); unsigned got = 0; for (int i = 0; i < 6; ++i) if (s[(size_t) i] >= 0) got |= 1u << ((tunings[t][i] + s[(size_t) i]) % 12); if ((got & ~m) != 0) check (false, "una nota que no es del acorde"); missing += got != m; } std::printf ("POSTURAS: %d de 432 sin alguna nota\n", missing); check (missing < 25, "acordes incompletos"); }
    for (int p = 1; p < kPatterns; ++p)
    {
        Rig x (std::string ("human 0 room 0 guitar ") + (patterns[p].mode == mStrum || patterns[p].mode == mArp ? "8 ampt 0" : "1") + " play " + std::to_string (p)); for (int n : { 45, 48, 52 }) x.on (n); x.go (4.f); const float sounding = rms (x.l, 0.05f, 3.9f), late = rms (x.l, 3.f, 3.9f);
        for (int n : { 45, 48, 52 }) x.off (n); x.go (1.6f); std::printf ("RITMO %2d nivel %.1f dB, pico %.2f, al soltar %.0f dB\n", p, dbOf (sounding), peak (x.l), dbOf (rms (x.l, 5.2f, 5.6f)));
        check (sounding > 0.02f && (patterns[p].perBeat == 0 || late > 0.015f), "el ritmo no suena"); check (rms (x.l, 5.2f, 5.6f) < 1e-3f, "el ritmo no para");
    }
    { // Con el programa sonando, los golpes caen en su rejilla, tambien si el acorde entra tarde
      Rig x ("human 0 room 0 ampt 0 guitar 1 play 2 strum 0.004 noise 0"); x.rolling = true; x.beat = 0; x.go (0.3f); for (int n : { 45, 48, 52 }) x.on (n); x.go (2.2f);
      std::string where; float before = 0; for (float t = 0.5f; t < 2.4f; t += 0.01f) { const float now = rms (x.l, t, t + 0.01f); if (now > 1.35f * before && now > 0.02f) where += " " + std::to_string (t).substr (0, 4); before = now; } std::printf ("REJILLA: golpes en%s\n", where.c_str()); }
    { Rig x ("play 3 guitar 8 ampt 0"); x.on (24).go (0.05f); x.on (57).go (0.3f); check (x.e->strings.sounding() == 1, "la tecla de notas cambia el modo"); x.on (16); check (x.e->hand.technique() == mute, "tecla de palma"); }
}

static void sounds()
{
    int bad = 0;
    for (int i = 0; i < kPresets; ++i)
    {
        Rig x (i); const bool chords = patterns[(int) x.e->target[pPlay]].mode != mNotes; float worst = 0;
        if (chords) { for (int n : { 45, 48, 52 }) x.on (n, 0.8f); x.go (2.f); for (int n : { 45, 48, 52 }) x.off (n); x.go (0.3f); } else for (int n : { 45, 52, 57, 64 }) { x.on (n, 0.85f).go (0.45f).off (n).go (0.1f); }
        const double loud = dbOf (loudness (x.l)) + 14 + 19; worst = 5.01f * std::max (peak (x.l), peak (x.r));
        std::printf ("NIVEL|%d|%s|%.1f|%.2f|brillo %.0f\n", i, presets[i].name, loud, worst, centre (x.l, 0, 0.4f)); if (std::abs (loud) > 1.5) ++bad;
    }
    std::printf ("PRESETS: %d, fuera de nivel %d\n", kPresets, bad); check (bad == 0, "nivel de los presets");
}
static void limits()
{
    Rand z; bool fine = true; float top = 0;
    for (float fs : { 22050.f, 44100.f, 96000.f, 192000.f })
    {
        Rig r ("", fs);
        for (int b = 0; b < 110; ++b)
        {
            for (int i = 0; i < ap::kParams; ++i) if (z.next() > 0.7f) { auto& d = defs[i]; const float v = d.lo + (z.next() * 0.5f + 0.5f) * (d.hi - d.lo); r.e->target[i] = d.kind == 'c' || d.kind == 'i' ? std::round (v) : v; }
            r.e->target[pLev] = 0; r.rolling = z.next() > 0; r.bpm = 60 + 120 * std::abs (z.next()); const int n = 10 + (int) (std::abs (z.next()) * 90); if (z.next() > -0.3f) r.on (n, std::abs (z.next())); else r.off (n);
            r.e->strings.bend (z.next()); r.e->strings.modWheel (std::abs (z.next())); r.go ((float) (200 + (int) (std::abs (z.next()) * 1400)) / fs);
        }
        for (float v : r.l) { fine &= std::isfinite (v); top = std::max (top, std::abs (v)); }
    }
    check (fine && top <= 1.001f, "resiste cambios al azar"); std::printf ("RESISTENCIA: %s, pico %.2f\n", fine ? "bien" : "MAL", top);
    for (const char* s : { "guitar 1", "guitar 8 ampt 0", "guitar 10 ampt 0", "guitar 2 comp 0.5 wah 0.5 drivet 4 ampt 3 modt 1 echo 0.5 room 0.5" })
    {
        Rig r (s); const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 8; ++i) { for (int n : { 40, 47, 52, 56, 59, 64 }) r.on (n); r.go (0.5f); }
        const double u = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 4; std::printf ("CPU seis cuerdas, %s: %.1f %% de un nucleo\n", s, 100 * u); check (u < 0.3, "CPU");
    }
}
int main (int argc, char** argv)
{
    const std::string only = argc > 1 ? argv[1] : "";
    if (only.empty() || only == "cuerdas") strings();
    if (only.empty() || only == "real") compare();
    if (only.empty() || only == "manos") hands();
    if (only.empty() || only == "sonidos") sounds();
    if (only.empty() || only == "limites") limits();
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
