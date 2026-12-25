// Mide el motor real del bajo. Termina con error si algo no cumple.
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
using namespace sb;
static const float FS = 48000.f;
static int failures = 0;
static void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  >>> FALLA: %s\n", what); } }
using Track = std::vector<float>;
// Sin azar, compresor ni amplificador: para medir la cuerda sola
#define PURE " human 0 noise 0 comp 0 amp 0 tone 1 vol -6 ghost 0 "
struct Rig
{
    std::unique_ptr<Engine> e { new Engine }; Track l, r; float fs;
    Rig (const std::string& text, float rate = FS) : fs (rate) { check (readValues (text.c_str(), e->target), text.c_str()); e->prepare (fs); }
    Rig (int preset, float rate = FS) : fs (rate) { check (presetValues (preset, e->target), presets[preset].name); e->target[pVol] = -14; e->prepare (fs); }
    Rig& go (float s) { const int n = (int) (s * fs); const size_t at = l.size(); l.resize (at + (size_t) n); r.resize (l.size()); e->render (l.data() + at, r.data() + at, n); return *this; }
    Rig& on (int n, float v = 0.8f) { e->noteOn (n, v); return *this; }
    Rig& off (int n) { e->noteOff (n); return *this; }
};
static double db (double x) { return 20 * std::log10 (std::max (1e-9, x)); }
static float rms (const Track& x, float a, float b) { double s = 0; size_t i0 = (size_t) (a * FS), i1 = std::min (x.size(), (size_t) (b * FS)); for (size_t i = i0; i < i1; ++i) s += x[i] * x[i]; return (float) std::sqrt (s / (double) std::max<size_t> (1, i1 - i0)); }
static float peak (const Track& x) { float p = 0; for (float v : x) { if (! std::isfinite (v)) return 1e9f; p = std::max (p, std::abs (v)); } return p; }
static double amp (const Track& x, double hz, float a, float b)
{
    const size_t i0 = (size_t) (a * FS), n = (size_t) ((b - a) * FS); double c = 0, s = 0; const double t = 6.283185307179586 / (double) n, w = 6.283185307179586 * hz / FS;
    double pr = 1, pi = 0, wr = 1, wi = 0; const double pc = std::cos (w), ps = std::sin (w), wc = std::cos (t), ws = std::sin (t);
    for (size_t i = 0; i < n; ++i) { const double v = (0.5 - 0.5 * wr) * x[i0 + i]; c += v * pr; s += v * pi; double q = pr * pc - pi * ps; pi = pr * ps + pi * pc; pr = q; q = wr * wc - wi * ws; wi = wr * ws + wi * wc; wr = q; }
    return 4 * std::sqrt (c * c + s * s) / (double) n;
}
static double findHz (const Track& x, double guess, float a, float b, double range = 0.03)
{
    double best = guess, lo = guess * (1 - range), hi = guess * (1 + range);
    for (int pass = 0; pass < 4; ++pass) { double top = -1; const double st = (hi - lo) / 16; for (int i = 0; i <= 16; ++i) { const double f = lo + st * i, m = amp (x, f, a, b); if (m > top) { top = m; best = f; } } lo = best - st; hi = best + st; }
    return best;
}
static double noteHz (double n) { return 440 * std::pow (2.0, (n - 69) / 12); }
static double cents (double a, double b) { return 1200 * std::log2 (a / b); }
// Centro de brillo entre 40 Hz y 9 kHz
static double centre (const Track& x, float a, float b) { double s = 0, t = 0; for (double f = 40; f < 9000; f *= 1.06) { const double m = amp (x, f, a, b); s += m * f * f; t += m * f; } return s / t; }
static float loudness (const Track& x)
{
    Track y = x; float lp = 0, hp = 0; const float k = 1 - std::exp (-6.2831853f * 90 / FS), h = 1 - std::exp (-6.2831853f * 1500 / FS);
    for (auto& v : y) { lp += k * (v - lp); const float u = v - lp; hp += h * (u - hp); v = u + 0.5f * (u - hp); }
    float best = 0; for (float t = 0; t + 0.2f <= (float) y.size() / FS; t += 0.05f) best = std::max (best, rms (y, t, t + 0.2f)); return best;
}

int main()
{
    // --- Afinacion de cada bajo, de la nota mas grave a la mas aguda
    for (int b = 0; b < kBasses; ++b)
    {
        double worst = 0;
        for (int n : { 28, 33, 40, 47, 55, 63 }) { Rig r ("bass " + std::to_string (b) + PURE "force 0.3"); r.on (n, 0.5f).go (2.2f); const double c = cents (findHz (r.l, noteHz (n), 0.8f, 2.1f), noteHz (n)); if (std::abs (c) > std::abs (worst)) worst = c; }
        std::printf ("AFINACION bajo %d: error maximo %.2f centesimas\n", b, worst); check (std::abs (worst) < 2, "afinacion");
    }
    // --- Duracion, brillo y forma del sonido segun como se toca
    {
        const char* names[] = { "DEDOS", "MUTE", "SLAP pulgar", "SLAP tiron", "FANTASMA", "ARMONICO" };
        double bright[6], life[6];
        for (int t = 0; t < 6; ++t)
        {
            Rig r (std::string (PURE) + (t == 1 ? "tech 1" : t == 2 || t == 3 ? "tech 2" : "tech 0"));
            if (t == 4) r.on (19); if (t == 5) r.on (21);
            const int n = t == 3 ? 47 : 33; r.on (n).go (2.5f);
            bright[t] = centre (r.l, 0.005f, 0.12f); const float a = rms (r.l, 0.02f, 0.1f); life[t] = db (rms (r.l, 0.5f, 0.6f) / a);
            std::printf ("%-12s pico %.2f, volumen %.1f dB, brillo %.0f Hz, a 0.1 s %.0f Hz, a medio segundo %.1f dB\n", names[t], peak (r.l), db (loudness (r.l)), bright[t], centre (r.l, 0.12f, 0.3f), life[t]);
            check (peak (r.l) < 0.8f && peak (r.l) > 0.03f, names[t]);
        }
        check (bright[2] > 1.4 * bright[0] && bright[3] > 1.2 * bright[0], "el slap brilla mas que los dedos"); check (bright[1] < bright[0], "el mute es mas oscuro");
        check (life[1] < life[0] - 10 && life[4] < -30, "mute y fantasma duran poco"); check (life[0] > -14, "los dedos sostienen");
        Rig h (PURE); h.on (21).on (28).go (1.5f); check (amp (h.l, noteHz (40), 0.3f, 1.4f) > 5 * amp (h.l, noteHz (28), 0.3f, 1.4f), "el armonico suena una octava arriba");
        // Tocar mas fuerte: mas volumen y mas brillo
        Rig soft (PURE), hard (PURE); soft.on (33, 0.4f).go (0.5f); hard.on (33, 1.f).go (0.5f); std::printf ("FUERZA: %.1f dB y brillo de %.0f a %.0f Hz\n", db (rms (hard.l, 0, 0.4f) / rms (soft.l, 0, 0.4f)), centre (soft.l, 0, 0.2f), centre (hard.l, 0, 0.2f));
        check (db (rms (hard.l, 0, 0.4f) / rms (soft.l, 0, 0.4f)) > 5, "dinamica");
    }
    // --- Los ocho bajos no suenan igual, y las perillas hacen lo que dicen
    {
        double all[kBasses]; for (int b = 0; b < kBasses; ++b) { Rig r ("bass " + std::to_string (b) + PURE); r.on (33).go (1); all[b] = centre (r.l, 0, 0.3f); std::printf ("BAJO %d: brillo %.0f Hz, volumen %.1f dB, a 0.8 s %.1f dB\n", b, all[b], db (loudness (r.l)), db (rms (r.l, 0.8f, 0.9f) / rms (r.l, 0.02f, 0.1f))); }
        for (int b = 0; b < kBasses; ++b) for (int c = 0; c < b; ++c) check (std::abs (all[b] / all[c] - 1) > 0.004, "dos bajos iguales");
        auto bright = [] (const char* s) { Rig r (std::string (PURE) + s); r.on (33).go (0.6f); return centre (r.l, 0, 0.4f); };
        const double w0 = bright ("where 0"), w1 = bright ("where 1"), n0 = bright ("nail 0"), n1 = bright ("nail 1"), b0 = bright ("bright 0"), b1 = bright ("bright 1"), k0 = bright ("buzz 0 force 0.9"), k1 = bright ("buzz 1 force 0.9");
        std::printf ("PERILLAS (brillo): puente %.0f, mastil %.0f; yema %.0f, una %.0f; viejas %.0f, nuevas %.0f; sin trasteo %.0f, con %.0f\n", w0, w1, n0, n1, b0, b1, k0, k1);
        check (w0 > w1 && n1 > n0 && b1 > b0 && k1 > k0, "sentido de las perillas");
    }
    // --- Cuerdas, ligados, soltar
    {
        Rig r (PURE); r.on (40).go (0.3f).off (40).go (0.6f); const double rest = db (rms (r.l, 0.6f, 0.9f)); std::printf ("SOLTAR: queda %.0f dB\n", rest); check (rest < -75 && r.e->sounding() == 0, "se apaga al soltar");
        r.go (1); float top = 0; for (size_t i = r.l.size() - 4800; i < r.l.size(); ++i) top = std::max (top, std::abs (r.l[i])); check (top == 0.f, "silencio absoluto");
        Rig h (PURE); h.on (40).go (0.4f).on (43).go (0.8f); check (h.e->sounding() == 1 && std::abs (cents (findHz (h.l, noteHz (43), 0.7f, 1.15f), noteHz (43))) < 4, "ligado"); h.off (43).go (0.8f); check (std::abs (cents (findHz (h.l, noteHz (40), 1.5f, 1.95f), noteHz (40))) < 4, "vuelve al soltar el ligado"); h.off (40).go (1); check (h.e->sounding() == 0, "ligado se apaga");
        Rig c (PURE "legato 0"); for (int n : { 28, 33, 38, 43 }) c.on (n); c.go (0.3f); check (c.e->sounding() == 4, "cuatro cuerdas a la vez"); c.e->releaseAll(); c.go (1); check (c.e->sounding() == 0, "todo se apaga");
        Rig p (PURE); p.e->setSustain (true); p.on (40).go (0.1f).off (40).go (0.3f); check (p.e->sounding() == 1, "pedal"); p.e->setSustain (false); p.go (1); check (p.e->sounding() == 0, "pedal suelta");
        Rig b (PURE); b.on (40).e->bend (1); b.go (2); check (std::abs (cents (findHz (b.l, noteHz (42), 0.8f, 1.9f), noteHz (42))) < 3, "palanca");
        Rig k (PURE); k.on (16); check (k.e->technique() == slap, "tecla de slap"); k.on (12); check (k.e->technique() == fingers, "tecla de dedos");
        // Repetir la misma nota muy rapido no chasquea ni crece
        Rig q (PURE); for (int i = 0; i < 30; ++i) q.on (28, 1.f).go (0.09f).off (28).go (0.01f); std::printf ("REPETIR: pico %.2f\n", peak (q.l)); check (peak (q.l) < 1.2f, "repeticion");
        // La colision con los trastes no crea energia
        Rig z (PURE "tech 2 force 1 buzz 1 sus 1 nail 1"); z.on (28, 1.f).go (4); check (rms (z.l, 3, 4) < rms (z.l, 0.05f, 0.5f), "choque estable");
    }
    // --- Con mucha suciedad, lo que queda entre armonicos es lo que se doblo
    for (const char* s : { "drive 1 amp 1", "drive 0.5 amp 0.5", "drive 0" })
    {
        Rig r (std::string (PURE "force 0.8 nail 1 bright 1 ") + s); r.on (57, 1.f).go (1.3f); double top = 0, dirt = 0;
        for (int n = 1; n < 16; ++n) { top = std::max (top, amp (r.l, findHz (r.l, n * noteHz (57), 0.3f, 1.2f, 0.01), 0.3f, 1.2f)); dirt = std::max (dirt, amp (r.l, (n + 0.45) * noteHz (57), 0.3f, 1.2f)); }
        std::printf ("ALIASING %s: %.0f dB\n", s, db (dirt / top)); check (db (dirt / top) < -50, "aliasing");
    }
    // --- Presets: volumen parejo y afinados
    {
        int bad = 0;
        for (int i = 0; i < kPresets; ++i)
        {
            Rig r (i); for (int n : { 33, 40, 45 }) { r.on (n, 0.85f).go (0.45f).off (n).go (0.1f); }
            const double loud = db (loudness (r.l)) + 14 + 19; const float p = 5.01f * peak (r.l);
            std::printf ("NIVEL|%d|%s|%.1f|%.2f|brillo %.0f\n", i, presets[i].name, loud, p, centre (r.l, 0, 0.3f));
            if (std::abs (loud) > 1.5) { ++bad; std::printf ("  fuera de nivel: %s\n", presets[i].name); }
            Rig t (i); t.on (40, 0.7f).go (1.4f); double best = 0, off = 99; for (int h = 1; h <= 4; ++h) { const double f = findHz (t.l, h * noteHz (40), 0.3f, 1.3f, 0.02), a = amp (t.l, f, 0.3f, 1.3f); if (a > best) { best = a; off = cents (f, h * noteHz (40)); } }
            if (std::abs (off) > 8) { std::printf ("  %s: %.0f centesimas\n", presets[i].name, off); check (false, "preset desafinado"); }
        }
        std::printf ("PRESETS: %d, fuera de nivel %d\n", kPresets, bad); check (bad == 0, "nivel de los presets");
    }
    // --- Todo al azar a varias frecuencias
    {
        Rand z; bool fine = true; float top = 0;
        for (float fs : { 22050.f, 44100.f, 96000.f, 192000.f })
        {
            Rig r ("", fs);
            for (int b = 0; b < 250; ++b)
            {
                for (int i = 0; i < kParams; ++i) if (z.next() > 0.7f) { auto& d = defs[i]; const float v = d.lo + (z.next() * 0.5f + 0.5f) * (d.hi - d.lo); r.e->target[i] = d.kind == 'c' || d.kind == 'i' ? std::round (v) : v; }
                r.e->target[pLev] = 0; const int n = 10 + (int) (std::abs (z.next()) * 70); if (z.next() > -0.2f) r.on (n, std::abs (z.next())); else r.off (n);
                r.e->bend (z.next()); r.e->modWheel (std::abs (z.next())); r.go ((float) (200 + (int) (std::abs (z.next()) * 900)) / fs);
            }
            for (float v : r.l) { fine &= std::isfinite (v); top = std::max (top, std::abs (v)); }
        }
        check (fine && top <= 1.001f, "resiste cambios al azar"); std::printf ("RESISTENCIA: %s, pico %.2f\n", fine ? "bien" : "MAL", top);
    }
    for (int t = 0; t < 3; ++t)
    {
        Rig r ("legato 0 wah 0.5 drive 0.5 tech " + std::to_string (t)); r.l.reserve (300000); r.r.reserve (300000);
        const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 16; ++i) { for (int n : { 28, 33, 38, 43 }) r.on (n); r.go (0.25f); }
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 4; std::printf ("CPU cuatro cuerdas, forma %d: %.1f %% de un nucleo\n", t, 100 * s); check (s < 0.25, "CPU");
    }
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
