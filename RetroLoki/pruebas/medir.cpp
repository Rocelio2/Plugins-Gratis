// Mide el motor real de Retro Loki. Termina con error si algo no cumple.
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
using namespace sr;
static const float FS = 48000.f;
static int failures = 0;
static void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  >>> FALLA: %s\n", what); } }
using Track = std::vector<float>;
// Sin grano ni sala: para medir la fuente sola
#define PURE " grain 0 vel 0 wide 0 vol 0 r 0.03 s 1 "
struct Rig
{
    std::unique_ptr<Engine> e { new Engine }; Track l, r; float fs;
    Rig (const std::string& text, float rate = FS) : fs (rate) { check (readValues (text.c_str(), e->target), text.c_str()); if (text.find ("wear") == std::string::npos) e->target[pWear] = 0; e->prepare (fs); } // sin desgaste, para medir el motor limpio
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

// Lo mas fuerte que hay entre armonicos, frente al armonico mayor
static double between (const Track& x, double f0, float a, float b) { double top = 0, dirt = 0; for (int n = 1; n * f0 < 15000 && n < 40; ++n) { top = std::max (top, amp (x, n * f0, a, b)); for (double q : { 0.27, 0.5, 0.73 }) dirt = std::max (dirt, amp (x, (n + q) * f0, a, b)); } return db (dirt / top); }

int main()
{
    // --- Afinacion y limpieza de cada fuente en cada epoca
    for (int e = 0; e < kEras; ++e)
    {
        double worst = 0, dirt = -200;
        for (const char* s : { "src 0 duty 0.25", "src 1 wave 1", "src 4 inst 0", "src 3 alg 5 l1 0.6 d1 1" }) for (int n : { 36, 60, 84, 96 })
        {
            Rig r ("era " + std::to_string (e) + PURE + s); r.on (n).go (1.1f); const double f = noteHz (n), c = cents (findHz (r.l, f, 0.1f, 1.05f), f); if (std::abs (c) > std::abs (worst)) worst = c;
            const double d = between (r.l, f, 0.1f, 1.05f); if (d > dirt) dirt = d; if (d > -55) std::printf ("  sucio: epoca %d, %s, nota %d: %.0f dB\n", e, s, n, d);
        }
        std::printf ("EPOCA %d: afinacion %.2f centesimas, aliasing con la rejilla en cero %.0f dB\n", e, worst, dirt); check (std::abs (worst) < 1, "afinacion"); check (dirt < -55, "aliasing");
    }
    // --- El caracter de los chips
    {
        Rig q (PURE "src 0 duty 0.25 era 1"); q.on (48).go (1); const double f = noteHz (48); std::printf ("PULSO 25%%: armonicos 2, 3 y 4 a %.1f, %.1f y %.1f dB\n", db (amp (q.l, 2 * f, 0.1f, 0.9f) / amp (q.l, f, 0.1f, 0.9f)), db (amp (q.l, 3 * f, 0.1f, 0.9f) / amp (q.l, f, 0.1f, 0.9f)), db (amp (q.l, 4 * f, 0.1f, 0.9f) / amp (q.l, f, 0.1f, 0.9f)));
        check (amp (q.l, 4 * f, 0.1f, 0.9f) < 0.02 * amp (q.l, f, 0.1f, 0.9f), "al pulso de 25 % le falta el cuarto armonico");
        Rig t (PURE "src 1 wave 0 era 1"); t.on (48).go (1); check (amp (t.l, 31 * f, 0.1f, 0.9f) > 3 * amp (t.l, 27 * f, 0.1f, 0.9f), "la escalera de 32 pasos se oye en el armonico 31");
        Rig m (PURE "src 2 noise 1 era 1"); m.on (57).go (1); std::printf ("RUIDO METALICO: tono a %.2f Hz (nota 220)\n", findHz (m.l, 220, 0.1f, 0.9f)); check (std::abs (cents (findHz (m.l, 220, 0.1f, 0.9f), 220)) < 5, "el ruido corto se afina");
        Rig g (PURE "src 4 inst 0 era 6 grain 1"), h (PURE "src 4 inst 0 era 6"); g.e->target[pGrain] = 1; g.on (60).go (1); h.on (60).go (1); const double c0 = between (h.l, noteHz (60), 0.1f, 0.9f), c1 = between (g.l, noteHz (60), 0.1f, 0.9f); std::printf ("REJILLA en la portatil 01: de %.0f a %.0f dB\n", c0, c1); check (c1 > c0 + 20, "la rejilla ensucia");
        Rig a (PURE "src 0 arp 1 arphz 60 era 1"); a.on (60).go (1); auto near = [&] (int n) { return amp (a.l, findHz (a.l, noteHz (n), 0.1f, 0.9f), 0.1f, 0.9f); }; std::printf ("ARPEGIO: %.3f %.3f %.3f\n", near (60), near (64), near (67)); check (near (64) > 0.3 * near (60) && near (67) > 0.3 * near (60), "el arpegio toca las tres notas");
        Rig k (PURE "src 0 keys 2 arphz 30"); k.on (60).on (65).on (69).go (1); check (k.e->sounding() == 1 && amp (k.l, noteHz (65), 0.1f, 0.9f) > 0.02 && amp (k.l, noteHz (69), 0.1f, 0.9f) > 0.02, "acorde a arpegio"); k.off (60).off (65).off (69).go (1); check (k.e->sounding() == 0, "el arpegio se suelta");
        Rig w (PURE "src 0 sweep 12 swt 0.1"); w.on (60).go (0.6f); check (amp (w.l, noteHz (60), 0.2f, 0.55f) > 0.05, "el barrido termina en la nota");
        Rig b (PURE "src 0"); b.on (60).e->bend (1); b.go (1); check (std::abs (cents (findHz (b.l, noteHz (62), 0.2f, 0.9f), noteHz (62))) < 1, "palanca");
        double all[kInsts]; for (int i = 0; i < kInsts; ++i) { Rig r (PURE "src 4 era 5 inst " + std::to_string (i)); r.on (60).go (0.5f); all[i] = centre (r.l, 0, 0.3f); std::printf ("INSTRUMENTO %d: brillo %.0f Hz, volumen %.1f dB\n", i, all[i], db (rms (r.l, 0.05f, 0.4f))); }
        for (int i = 0; i < kInsts; ++i) for (int j = 0; j < i; ++j) check (std::abs (all[i] / all[j] - 1) > 0.002, "dos instrumentos iguales");
    }
    // --- Teclas
    {
        Rig r (PURE "src 0"); for (int n : { 60, 64, 67 }) r.on (n); r.go (0.3f); check (r.e->sounding() == 3, "acordes"); r.off (60).off (64).off (67).go (1.5f); check (r.e->sounding() == 0, "se suelta");
        float top = 0; for (size_t i = r.l.size() - 4800; i < r.l.size(); ++i) top = std::max (top, std::abs (r.l[i])); check (top == 0.f, "silencio absoluto");
        Rig p (PURE "src 0"); p.e->setSustain (true); p.on (60).go (0.1f).off (60).go (0.3f); check (p.e->sounding() == 1, "pedal"); p.e->setSustain (false); p.go (0.6f); check (p.e->sounding() == 0, "pedal suelta");
        Rig m (PURE "src 0 keys 1"); m.on (60).go (0.2f).on (64).go (0.5f); check (m.e->sounding() == 1 && std::abs (cents (findHz (m.l, noteHz (64), 0.25f, 0.65f), noteHz (64))) < 3, "solo"); m.off (64).go (0.5f); check (std::abs (cents (findHz (m.l, noteHz (60), 0.75f, 1.15f), noteHz (60))) < 3, "solo vuelve a la anterior"); m.off (60).go (0.5f); check (m.e->sounding() == 0, "solo se suelta");
        Rig e (PURE "src 4 echo 0.8 echof 0.8 room 0.6"); e.on (60).go (0.2f).off (60).go (1); check (rms (e.l, 0.6f, 1.1f) > 0.001f, "eco y sala"); e.go (12); top = 0; for (size_t i = e.l.size() - 4800; i < e.l.size(); ++i) top = std::max (top, std::abs (e.l[i])); check (top == 0.f, "el eco acaba en silencio");
        for (int n = 36; n < 50; ++n) { Rig d (PURE "src 5"); d.on (n).go (9); if (peak (d.l) < 0.05f || d.e->sounding() != 0) { std::printf ("  golpe %d: pico %.2f\n", n, peak (d.l)); check (false, "bateria"); } }
    }
    // --- Desgaste: calienta sin desafinar ni dejar continua, y se calla
    {
        Rig a ("src 0 duty 0.5 wear 0.3 vel 0 s 1"), b ("src 0 duty 0.5 vel 0 s 1"), z ("src 0 wear 1 r 0.05"); a.on (57).go (0.8f); b.on (57).go (0.8f); const double f = noteHz (57), more = db (amp (a.l, 2 * f, 0.1f, 0.7f) / amp (a.l, f, 0.1f, 0.7f)) - db (amp (b.l, 2 * f, 0.1f, 0.7f) / amp (b.l, f, 0.1f, 0.7f)), off = cents (findHz (a.l, f, 0.1f, 0.7f), f);
        double dc = 0; for (float v : a.l) dc += v; dc /= (double) a.l.size(); z.on (57).go (1).off (57).go (3); float left = 0; for (size_t i = z.l.size() - 4800; i < z.l.size(); ++i) left = std::max (left, std::abs (z.l[i]));
        std::printf ("DESGASTE: segundo armonico +%.1f dB, %.1f centesimas, continua %.5f, al callar %.1e\n", more, off, dc, left); check (more > 10 && std::abs (off) < 6 && std::abs (dc) < 0.003 && left < 1e-5f, "desgaste");
    }
    // --- Presets: volumen parejo y afinados
    {
        int bad = 0;
        for (int i = 0; i < kPresets; ++i)
        {
            Rig r (i); const bool drums = r.e->target[pSrc] > 4.5f, bass = std::string (presets[i].family) == "Bajos", noise = std::abs (r.e->target[pSrc] - 2) < 0.1f; r.e->target[pVol] = -14;
            if (drums) for (int n : { 36, 42, 38, 42 }) r.on (n, 0.85f).go (0.2f).off (n); else for (int n : { 48, 60, 67 }) { const int k = bass ? n - 12 : n; r.on (k, 0.85f).go (0.45f).off (k).go (0.1f); }
            const double loud = db (loudness (r.l)) + 14 + 18; const float p = 5.01f * peak (r.l);
            std::printf ("NIVEL|%d|%s|%.1f|%.2f|brillo %.0f\n", i, presets[i].name, loud, p, centre (r.l, 0, 0.3f)); if (std::abs (loud) > 1.5) ++bad;
            if (drums || noise || r.e->target[pSweep] != 0 || r.e->target[pArp] > 0 || r.e->target[pVib] > 1) continue;
            Rig t (i); t.e->target[pEcho] = t.e->target[pRoom] = 0; t.on (57, 0.8f).go (1); double best = 0, off = 99; for (int h = 1; h <= 4; ++h) for (double k : { 0.5, 1.0 }) { const double f = findHz (t.l, h * k * 220, 0.02f, 0.9f, 0.02), a = amp (t.l, f, 0.02f, 0.9f); if (a > best) { best = a; off = cents (f, h * k * 220); } }
            if (std::abs (off) > 12) { std::printf ("  %s: %.0f centesimas\n", presets[i].name, off); check (false, "preset desafinado"); }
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
                r.e->target[pLev] = 0; const int n = (int) (std::abs (z.next()) * 127); if (z.next() > -0.2f) r.on (n, std::abs (z.next())); else r.off (n);
                r.e->bend (z.next()); r.e->modWheel (std::abs (z.next())); r.go ((float) (200 + (int) (std::abs (z.next()) * 900)) / fs);
            }
            for (float v : r.l) { fine &= std::isfinite (v); top = std::max (top, std::abs (v)); }
        }
        check (fine && top <= 1.001f, "resiste cambios al azar"); std::printf ("RESISTENCIA: %s, pico %.2f\n", fine ? "bien" : "MAL", top);
    }
    for (const char* s : { "src 0 layer 1", "src 3 alg 5", "src 4 inst 2 layer 1 echo 0.5 room 0.5 cut 4000" })
    {
        Rig r (s); r.l.reserve (300000); r.r.reserve (300000); for (int n = 0; n < 8; ++n) r.on (48 + 4 * n);
        const auto t0 = std::chrono::steady_clock::now(); r.go (4); const double c = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 4; std::printf ("CPU 8 voces, %s: %.1f %% de un nucleo\n", s, 100 * c); check (c < 0.25, "CPU");
    }
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
