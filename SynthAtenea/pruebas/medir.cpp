// Mide el motor real de los cuatro sintes. Termina con error si algo no cumple.
#include "../Source/Synth.h"
#include "../Source/Presets.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
using namespace ss;

static const float FS = 48000.f;
static int failures = 0;
static void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  >>> FALLA: %s\n", what); } }
using Track = std::vector<float>;
static const char* const names[] = { "MINI", "POLY", "FIVE", "FM" };

struct Rig
{
    std::unique_ptr<Engine> e { new Engine };
    Track l, r; float fs;
    Rig (int model, const char* text, float rate = FS) : fs (rate) { check (readValues (model, text, e->target[model]), text); e->analogico = false; init (model); }
    Rig (int model, int preset, float rate = FS) : fs (rate) { check (presetValues (model, preset, e->target[model]), presetName (model, preset)); init (model); }
    void init (int model) { e->global[gModel] = (float) model; e->global[gVar] = 0; e->global[gSpread] = 0; e->global[gVol] = 0; e->global[gVel] = 0; e->prepare (fs); }
    Rig& go (float seconds) { int n = (int) (seconds * fs); const size_t at = l.size(); l.resize (at + (size_t) n); r.resize (at + (size_t) n); e->render (l.data() + at, r.data() + at, n); return *this; }
    Rig& on (int n, float v = 0.8f) { e->noteOn (n, v); return *this; }
    Rig& off (int n) { e->noteOff (n); return *this; }
};
static float rms (const Track& x, float a, float b) { double s = 0; const size_t i0 = (size_t) (a * FS), i1 = std::min (x.size(), (size_t) (b * FS)); for (size_t i = i0; i < i1; ++i) s += x[i] * x[i]; return (float) std::sqrt (s / (double) std::max<size_t> (1, i1 - i0)); }
static double amp (const Track& x, double hz, float a, float b)
{
    // Ventana de Blackman-Harris con osciladores recursivos: rapido
    const size_t i0 = (size_t) (a * FS), n = (size_t) ((b - a) * FS);
    const double t = 6.283185307179586 / (double) n, p = 6.283185307179586 * hz / FS;
    double c = 0, s = 0, wr = 1, wi = 0, pr = 1, pi = 0; const double wc = std::cos (t), ws = std::sin (t), pc = std::cos (p), ps = std::sin (p);
    for (size_t i = 0; i < n; ++i)
    {
        const double c2 = 2 * wr * wr - 1, w = 0.35875 - 0.48829 * wr + 0.14128 * c2 - 0.01168 * wr * (2 * c2 - 1), v = w * x[i0 + i];
        c += v * pr; s += v * pi;
        double q = wr * wc - wi * ws; wi = wr * ws + wi * wc; wr = q; q = pr * pc - pi * ps; pi = pr * ps + pi * pc; pr = q;
    }
    return 2.0 * std::sqrt (c * c + s * s) / (0.35875 * (double) n);
}
static double db (double x) { return 20.0 * std::log10 (std::max (1e-9, x)); }
static double findHz (const Track& x, double guess, float a, float b, double range = 0.05)
{
    double best = guess, lo = guess * (1 - range), hi = guess * (1 + range);
    for (int pass = 0; pass < 5; ++pass)
    {
        double top = -1; const double step = (hi - lo) / 20;
        for (int i = 0; i <= 20; ++i) { const double f = lo + step * i, m = amp (x, f, a, b); if (m > top) { top = m; best = f; } }
        lo = best - step; hi = best + step;
    }
    return best;
}
static double noteHz (double n) { return 440.0 * std::pow (2.0, (n - 69.0) / 12.0); }
static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }
// Volumen parecido a como se oye: los graves cuentan menos
static float loudness (const Track& x, float a, float b)
{
    Track y (x.begin() + (long) (a * FS), x.begin() + (long) std::min ((float) x.size(), b * FS));
    float lp = 0, hp = 0; const float k = 1.f - std::exp (-6.2831853f * 90.f / FS), h = 1.f - std::exp (-6.2831853f * 1500.f / FS);
    for (auto& v : y) { lp += k * (v - lp); const float u = v - lp; hp += h * (u - hp); v = u + 0.5f * (u - hp); }
    float best = 0; for (float t = 0; t + 0.2f <= b - a; t += 0.1f) best = std::max (best, rms (y, t, t + 0.2f));
    return best;
}
// Lo mas fuerte que suena y no pertenece a la nota
static double dirt (const Track& x, double f, float a, float b, double top)
{
    double worst = 0; const double main = amp (x, f, a, b);
    for (double h = 70; h < top; h += 23.7) { const double d = std::abs (h / f - std::round (h / f)) * f; if (d > 60) worst = std::max (worst, amp (x, h, a, b)); }
    return db (worst / main);
}

// Un tono puro de cada sinte, para medir sin adornos
static const char* const pure[] = {
    "w1 0 v1 0.5 cut 1 a2 0.001 s2 1 d2 0.05", "saw 0 sub 1 cut 1 key 0 a 0 s 1 r 0.1 cho 0", "sawa 0 vb 0 pula 1 pwa 0.5 cut 1 key 0 a2 0.001 s2 1 r2 0.05", "alg 1" };
static const char* const saws[] = {
    "w1 2 v1 0.4 cut 1 a2 0.001 s2 1 d2 0.05", "saw 1 cut 1 key 0 a 0 s 1 r 0.1 cho 0", "sawa 1 vb 0 cut 1 key 0 a2 0.001 s2 1 r2 0.05", "alg 1" };
static void sineOp (Rig& r, int op, float level) { r.e->target[fm][opIndex (op, oLvl)] = level; r.e->prepare (r.fs); }

int main()
{
    // --- Afinacion
    for (int m = 0; m < kModels; ++m)
    {
        double worst = 0;
        for (int n : { 29, 45, 60, 76, 93 })
        {
            Rig r (m, pure[m]); if (m == fm) sineOp (r, 0, 99);
            r.on (n).go (0.6f); const double want = noteHz (n - (m == poly ? 12 : 0)); worst = std::max (worst, std::abs (cents (findHz (r.l, want, 0.1f, 0.55f), want)));
        }
        std::printf ("AFINACION %s: error maximo %.3f centesimas\n", names[m], worst); check (worst < 0.6, "afinacion");
    }
    // --- Aliasing y ruido
    for (int m = 0; m < 3; ++m)
    {
        double worst = -200;
        for (int n : { 84, 96, 103 }) { Rig r (m, saws[m]); r.on (n).go (0.5f); worst = std::max (worst, dirt (r.l, noteHz (n), 0.1f, 0.45f, 16000)); }
        std::printf ("LIMPIEZA %s, sierra muy aguda: lo que sobra queda a %.0f dB\n", names[m], worst); check (worst < -65, "aliasing");
    }
    {
        double worst = -200;
        for (int n : { 72, 84, 96 }) { Rig r (fm, "alg 1 fb 0"); sineOp (r, 0, 99); sineOp (r, 1, 76); r.on (n).go (0.5f); worst = std::max (worst, dirt (r.l, noteHz (n), 0.1f, 0.45f, 16000)); }
        Rig p (fm, "alg 1 fb 0"); sineOp (p, 0, 99); p.on (69).go (0.5f);
        double rest = 0; for (double h = 60; h < 20000; h += 31.3) if (std::abs (h - 440) > 40) rest = std::max (rest, amp (p.l, h, 0.1f, 0.45f));
        std::printf ("LIMPIEZA FM: modulado %.0f dB; seno puro %.0f dB\n", worst, db (rest / amp (p.l, 440, 0.1f, 0.45f))); check (worst < -65 && db (rest / amp (p.l, 440, 0.1f, 0.45f)) < -85, "limpieza del FM");
    }
    {
        // Sin notas: silencio absoluto, tambien con el chorus encendido
        Rig r (poly, "cho 2 noise 0"); r.go (0.2f).on (60).go (0.3f).off (60).go (4.f); float top = 0; for (size_t i = r.l.size() - 4800; i < r.l.size(); ++i) top = std::max (top, std::abs (r.l[i]));
        check (top == 0.f, "silencio absoluto al terminar"); std::printf ("SILENCIO al soltar todo: pico %.1e\n", top);
    }
    // --- Ondas
    {
        for (int m = 0; m < 3; ++m)
        {
            Rig r (m, saws[m]); r.on (45).go (0.8f); const double f = noteHz (45), a1 = amp (r.l, f, 0.1f, 0.7f); double worst = 0;
            for (int h = 2; h <= 30; ++h) worst = std::max (worst, std::abs (db (amp (r.l, f * h, 0.1f, 0.7f) / a1 * h)));
            std::printf ("SIERRA %s: 30 armonicos, desvio maximo %.1f dB\n", names[m], worst); check (worst < 3, "sierra");
        }
        // Profundidad de modulacion del FM: nivel 80 son 0.8 vueltas... comprobado con funciones de Bessel
        Rig r (fm, "alg 1 fb 0"); sineOp (r, 0, 99); sineOp (r, 1, 70); r.e->target[fm][opIndex (1, oCoarse)] = 5; r.e->prepare (FS); r.on (57).go (0.6f);
        const double c = amp (r.l, 220, 0.1f, 0.55f), s = amp (r.l, 220 * 6, 0.1f, 0.55f), want = 0.4455 / 0.7575;   // J1/J0 de 1.018 radianes
        std::printf ("FM: banda lateral / centro %.3f (teoria %.3f)\n", s / c, want); check (std::abs (s / c - want) < 0.08, "indice del FM");
    }
    // --- El caracter analogico: mas armonicos, sin continua, afinado y sin suciedad digital; el FM conserva el golpe
    for (int m = 0; m < 3; ++m)
    {
        const std::string t = std::string (saws[m]) + " cut 0.6"; Rig a (m, t.c_str()), b (m, t.c_str()), h (m, saws[m]); a.e->analogico = h.e->analogico = true; a.on (57).go (0.8f); b.on (57).go (0.8f); h.on (96).go (0.8f);
        const double f = noteHz (57), g = findHz (h.l, noteHz (96), 0.1f, 0.7f), top = amp (h.l, g, 0.1f, 0.7f), des = cents (findHz (a.l, f, 0.1f, 0.7f), f);
        auto brillo = [&] (const Track& x) { double s = 0; for (int k = 10; k < 30; ++k) s += std::pow (amp (x, f * k, 0.1f, 0.7f), 2.0); return db (std::sqrt (s) / amp (x, f, 0.1f, 0.7f)); };
        double c = 0, al = 0; for (size_t i = 9600; i < a.l.size(); ++i) c += a.l[i]; c /= (double) (a.l.size() - 9600);
        for (double x = 60; x < 16000; x += 4.7) if (std::abs (x / g - std::round (x / g)) * g > 40 + 0.004 * x) al = /* los armonicos de la copia, a 4.5 centesimas, no son suciedad */ std::max (al, amp (h.l, x, 0.1f, 0.4f));
        const double mas = brillo (a.l) - brillo (b.l); std::printf ("ANALOGICO %s: %.1f dB mas de armonicos altos, %.2f centesimas, continua %.5f, lo que sobra en la nota aguda a %.0f dB\n", names[m], mas, des, c, db (al / top));
        check (mas > 4 && std::abs (des) < 3 && std::abs (c) < 0.003 && db (al / top) < -40, "caracter analogico");
    }
    {
        double peor = 0; std::string cual;
        for (int i = 0; i < kPresetCount[fm]; ++i) { double q[2]; for (int v = 0; v < 2; ++v) { Rig r (fm, i); r.e->analogico = v > 0; r.e->target[fm][levelIndex (fm)] = -20; r.e->prepare (FS); r.on (60).go (0.5f); float t = 0; for (float x : r.l) t = std::max (t, std::abs (x)); q[v] = t / rms (r.l, 0.f, 0.5f); } const double d = db (q[1] / q[0]); if (d < peor) { peor = d; cual = presetName (fm, i); } }
        std::printf ("FM: el golpe que mas pierde con la saturacion, %.1f dB (%s)\n", peor, cual.c_str()); check (peor > -3, "golpe del FM");
    }
    // --- Filtros
    {
        const char* flat[] = { "w1 0 v1 0.1 a2 0.001 s2 1", "saw 0 sub 0.3 key 0 a 0 s 1 cho 0", "sawa 0 sawb 0 trib 1 fb 0 va 0 vb 0.3 key 0 a2 0.001 s2 1" };
        for (int m = 0; m < 3; ++m)
        {
            auto at = [&] (const char* extra, int n) { Rig r (m, (std::string (flat[m]) + " " + extra).c_str()); r.on (n).go (0.5f); return db (amp (r.l, noteHz (n - (m == poly ? 12 : 0)), 0.2f, 0.48f)); };
            const int up = m == poly ? 12 : 0;
            const double slope = at ("cut 0.4", 81 + up) - at ("cut 0.4", 93 + up), peak = at ("cut 0.5 res 0.85", 69 + up) - at ("cut 0.5 res 0", 69 + up), bass = at ("cut 0.5 res 0", 33 + up) - at ("cut 0.5 res 0.85", 33 + up);
            std::printf ("FILTRO %s: %.1f dB por octava; la resonancia sube %.1f dB y quita %.1f dB de graves\n", names[m], slope, peak, bass);
            check (slope > 19 && slope < 26, "pendiente"); check (peak > 7, "resonancia");
        }
        Rig h0 (poly, "model 0 hpf 0 saw 0 sub 1 cho 0 cut 1 a 0 s 1"), h3 (poly, "model 0 hpf 3 saw 0 sub 1 cho 0 cut 1 a 0 s 1"), b (poly, "model 1 hpf 0 saw 0 sub 1 cho 0 cut 1 a 0 s 1"), z (poly, "model 1 hpf 1 saw 0 sub 1 cho 0 cut 1 a 0 s 1");
        for (auto* r : { &h0, &h3, &b, &z }) r->on (45).go (0.6f);
        const double cut = db (amp (h0.l, 55, 0.1f, 0.55f) / amp (h3.l, 55, 0.1f, 0.55f)), boost = db (amp (b.l, 55, 0.1f, 0.55f) / amp (z.l, 55, 0.1f, 0.55f));
        std::printf ("POLY: HPF en 3 quita %.1f dB a 55 Hz; el de 1984 en 0 suma %.1f dB\n", cut, boost); check (cut > 20 && cut < 24, "hpf"); check (boost > 2.5 && boost < 7, "refuerzo del de 1984");
    }
    // --- Chorus del Poly 82: la velocidad se ve en como sube y baja el volumen de un tono
    {
        for (int mode = 1; mode <= 3; ++mode)
        {
            Rig r (poly, ("saw 0 sub 1 cut 0.4 key 0 a 0 s 1 cho " + std::to_string (mode)).c_str()); r.on (93).go (8.5f);
            Track e; for (size_t i = 0; i + 480 < r.l.size(); i += 480) { double s = 0; for (size_t k = 0; k < 480; ++k) s += r.l[i + k] * r.l[i + k]; e.push_back ((float) std::sqrt (s / 480)); }
            double mid = 0; for (size_t i = 50; i < e.size(); ++i) mid += e[i]; mid /= (double) (e.size() - 50);
            double best = 0, top = -1; const double lo = mode == 1 ? 0.38 : mode == 2 ? 0.65 : 7, hi = mode == 1 ? 0.65 : mode == 2 ? 1.2 : 12;
            for (double f = lo; f <= hi; f += 0.01) { double p = 0; for (int h = 1; h <= (mode == 3 ? 1 : 6); ++h) { double c = 0, s = 0; for (size_t i = 50; i < e.size(); ++i) { const double w = 6.283185307 * f * h * (double) i * 0.01; c += (e[i] - mid) * std::cos (w); s += (e[i] - mid) * std::sin (w); } p += c * c + s * s; } if (p > top) { top = p; best = f; } }
            double diff = 0, sum = 0; for (size_t i = 48000; i < r.l.size(); ++i) { diff += (r.l[i] - r.r[i]) * (r.l[i] - r.r[i]); sum += (r.l[i] + r.r[i]) * (r.l[i] + r.r[i]); }
            const double want = mode == 1 ? 0.513 : mode == 2 ? 0.863 : 9.75;
            std::printf ("CHORUS %d: %.2f Hz (original %.2f), estereo %.2f\n", mode, best, want, std::sqrt (diff / sum));
            check (std::abs (best / want - 1) < 0.08, "velocidad del chorus"); check (mode == 3 ? diff < 1e-6 * sum : diff > 0.02 * sum, "estereo del chorus");
        }
    }
    // --- Envolventes
    {
        auto when = [] (const Track& x, float from, bool up, float level) { for (size_t i = (size_t) (from * FS); i + 480 < x.size(); i += 24) { float t = 0; for (int k = 0; k < 480; ++k) t = std::max (t, std::abs (x[i + (size_t) k])); if (up ? t >= level : t <= level) return (float) i / FS - from + (up ? 0.01f : 0.f); } return -1.f; };
        Rig r (poly, "saw 0 sub 1 cut 1 key 0 a 0.5 d 0.3 s 1 r 0.5 cho 0"); r.on (81).go (1.5f).off (81).go (2.f);
        const float top = rms (r.l, 1.f, 1.4f) , a = when (r.l, 0, true, top * 0.97f), rel = when (r.l, 1.5f, false, top * 0.02f);
        std::printf ("ENVOLVENTE POLY: ataque a la mitad %.2f s (medido en uno real 0.24), soltar %.2f s (0.98)\n", a, rel); check (a > 0.18f && a < 0.32f, "ataque"); check (rel > 0.7f && rel < 1.25f, "soltar");
        // Clics al soltar y al robar voces
        for (int m = 0; m < kModels; ++m)
        {
            Rig c (m, pure[m]); if (m == fm) sineOp (c, 0, 99); c.on (57).go (0.3f).off (57).go (0.4f);
            double click = 0; for (double h = 5000; h < 16000; h += 397) click = std::max (click, amp (c.l, h, 0.28f, 0.36f));
            const double rel2 = db (click / amp (c.l, noteHz (57 - (m == poly ? 12 : 0)), 0.1f, 0.28f)); if (m == fm || m == mini) { std::printf ("SOLTAR %s: chasquido a %.0f dB\n", names[m], rel2); check (rel2 < -50, "chasquido al soltar"); }
        }
    }
    // --- Voces
    {
        const int many[] = { 1, 6, 5, 16 };
        for (int m = 0; m < kModels; ++m)
        {
            Rig p (m, pure[m]); if (m == fm) sineOp (p, 0, 99); for (int i = 0; i < 20; ++i) p.on (48 + i); p.go (0.05f); check (p.e->gated() == many[m], "numero de voces");
            for (int i = 0; i < 20; ++i) p.off (48 + i); p.go (1.5f); check (p.e->sounding() == 0, "todas se apagan");
            Rig h (m, pure[m]); if (m == fm) sineOp (h, 0, 99); h.e->sustain (true); h.on (60).off (60).go (0.3f); check (h.e->gated() == 1, "pedal sostiene"); h.e->sustain (false); h.go (1.f); check (h.e->sounding() == 0, "pedal suelta");
            Rig w (m, pure[m]); if (m == fm) sineOp (w, 0, 99); w.on (69).e->bend (1.f); w.go (0.6f); const double f = noteHz (71 - (m == poly ? 12 : 0)); check (std::abs (cents (findHz (w.l, f, 0.1f, 0.55f), f)) < 1, "palanca de tono");
        }
        Rig o (mini, pure[mini]); o.on (60).go (0.3f).on (67).go (0.3f).off (67).go (0.3f);
        check (std::abs (cents (findHz (o.l, noteHz (67), 0.35f, 0.58f), noteHz (67))) < 1 && std::abs (cents (findHz (o.l, noteHz (60), 0.65f, 0.88f), noteHz (60))) < 1, "vuelve a la nota anterior");
        Rig u (five, "keys 1"); u.on (60).go (0.05f); check (u.e->gated() == 5, "unison"); u.off (60).go (2.f); check (u.e->sounding() == 0, "unison se apaga");
        Rig g (mini, "glon 1 glide 1"); g.on (48).go (0.3f).on (72).go (0.15f); const float mid = g.e->voice[0].pitch; g.go (1.5f); check (mid > 52 && mid < 66 && std::abs (g.e->voice[0].pitch - 72) < 0.1f, "glide");
        Rig s (five, "sawa 1 vb 0 sync 1 ta 7 cut 1 a2 0.001 s2 1"); s.on (57).go (0.6f); const double in = db (amp (s.l, 220, 0.1f, 0.55f)), out = db (amp (s.l, noteHz (64), 0.1f, 0.55f)); std::printf ("SYNC: nota del maestro %.0f dB, suelta %.0f dB\n", in, out); check (in - out > 30, "sync");
        Rig x (five, "sawa 0 pula 1 vb 0 sawb 0 trib 1 tb 7 xosc 0.6 xfreq 1 cut 1 a2 0.001 s2 1"), y (five, "sawa 0 pula 1 vb 0 sawb 0 trib 1 tb 7 cut 1 a2 0.001 s2 1"); x.on (57).go (0.6f); y.on (57).go (0.6f);
        const double px = amp (x.l, 220, 0.1f, 0.55f) / rms (x.l, 0.1f, 0.55f), py = amp (y.l, 220, 0.1f, 0.55f) / rms (y.l, 0.1f, 0.55f); check (px < 0.75 * py, "poly-mod");
        // Cambiar de sinte con notas sonando
        Rig z (mini, pure[mini]); z.on (60).go (0.2f); z.e->global[gModel] = (float) fm; z.go (0.2f); check (z.e->current() == fm && z.e->sounding() == 0, "cambia de sinte y calla"); z.on (60).go (0.1f); check (z.e->sounding() == 1, "suena el nuevo");
        z.e->global[gModel] = (float) poly; z.on (64); check (z.e->current() == poly && z.e->sounding() == 1, "nota justo al cambiar");
    }
    // --- Todos los presets
    {
        int bad = 0;
        for (int m = 0; m < kModels; ++m) for (int i = 0; i < kPresetCount[m]; ++i)
        {
            const std::string family = presetFamily (m, i), name = presetName (m, i);
            Rig r (m, i); const bool bass = family == "Bajos" || name.rfind ("Bajo", 0) == 0, solo = bass || family == "Solos" || m == mini;
            std::vector<int> play; if (bass) play = { m == fm ? 45 : m == mini ? 45 : 45 }; else if (solo) play = { 60 }; else play = { 55, 60, 64, 67 };
            for (int n : play) r.on (n); r.go (3.f);
            float top = 0; bool fine = true; for (float v : r.l) { fine &= std::isfinite (v); top = std::max (top, std::abs (v)); }
            const double loud = db (loudness (r.l, 0, 3.f)), goal = solo ? -17 : -16;
            // Desafinacion media y brillo: para encontrar los que no suenan a lo que dicen
            double lo = 0, all = 0; for (int h = 0; h < 60; ++h) { const double f = 60 * std::pow (2.0, h / 7.0), a = amp (r.l, f, 0.05f, 0.45f); lo += a * a * std::log2 (f); all += a * a; }
            const float early = rms (r.l, 0.02f, 0.12f), late = rms (r.l, 0.9f, 1.f);
            for (int n : play) r.off (n); r.go (0.5f);
            std::printf ("NIVEL|%d|%d|%s|%.1f|%.2f|brillo %.0f|1s %.0f|suelta %.0f\n", m, i, name.c_str(), loud - goal, top, std::pow (2.0, lo / std::max (1e-20, all)), db (late / std::max (1e-9f, early)), db (rms (r.l, 3.4f, 3.5f) / std::max (1e-9f, rms (r.l, 2.9f, 3.f))));
            if (! fine || top > 1.f || loud - goal > 2.5 || (loud - goal < -2.5 && top < 0.75f)) { ++bad; std::printf ("  fuera de nivel: %s\n", name.c_str()); }
            if (family != "Efectos" && family != "Campanas" && name.rfind ("Campana", 0) != 0 && name.find ("quintas") == std::string::npos)
            {
                Rig t (m, i); t.on (69).go (1.3f); double best = 0, off = 99; for (double f : { 110.0, 220.0, 440.0, 880.0, 1760.0 }) { const double h = findHz (t.l, f, 0.3f, 1.2f, 0.04), a = amp (t.l, h, 0.3f, 1.2f); if (a > best) { best = a; off = cents (h, f); } }
                if (std::abs (off) > 14) { std::printf ("  %s: %.0f centesimas\n", name.c_str(), off); check (false, "preset desafinado"); }
            }
        }
        std::printf ("PRESETS: %d en total, %d fuera de nivel\n", kPresets, bad); check (bad == 0, "nivel de los presets");
    }
    // --- Mover todo a lo loco a varias frecuencias
    {
        Noise z; bool fine = true; float worst = 0;
        for (float fs : { 22050.f, 44100.f, 96000.f, 192000.f }) for (int m = 0; m < kModels; ++m)
        {
            Rig r (m, "", fs);
            for (int b = 0; b < 200; ++b)
            {
                for (int i = 0; i < kCount[m]; ++i) if (z.next() > 0.6f) { auto& d = defOf (m, i); const float v = d.lo + (z.next() * 0.5f + 0.5f) * (d.hi - d.lo); r.e->target[m][i] = d.kind == 'c' || d.kind == 'i' || d.kind == 'w' ? std::round (v) : v; }
                r.e->target[m][levelIndex (m)] = 0; if (z.next() > 0.96f) r.e->global[gModel] = (float) ((int) (std::abs (z.next()) * 3.99f)); else r.e->global[gModel] = (float) m;
                r.e->changed(); const int n = 64 + (int) (z.next() * 60); if (z.next() > 0) r.on (n); else r.off (n);
                r.e->bend (z.next()); r.e->modWheel (std::abs (z.next())); r.go ((float) (100 + (int) (std::abs (z.next()) * 300)) / fs);
            }
            for (float v : r.l) { fine &= std::isfinite (v); worst = std::max (worst, std::abs (v)); }
        }
        check (fine && worst <= 1.001f, "resiste cambios al azar"); std::printf ("RESISTENCIA: %s\n", fine ? "bien" : "MAL");
    }
    // --- Consumo
    for (int m = 0; m < kModels; ++m)
    {
        Rig r (m, 0); r.e.reset (new Engine); r.e->analogico = true; readValues (m, m == mini ? "v2 0.8 v3 0.8 noise 0.1 res 0.5 wheel 0.3 fmod 1" : m == poly ? "pulse 1 sub 0.5 noise 0.1 res 0.4 voices 1 s 1" : m == five ? "pula 1 pulb 1 xosc 0.4 xfreq 1 xcut 1 res 0.4 voices 1 s2 1" : "alg 5 fb 6", r.e->target[m]); r.init (m);
        if (m == fm) for (int i = 0; i < 6; ++i) sineOp (r, i, 85);
        for (int i = 0; i < 16; ++i) r.on (40 + 3 * i);
        r.l.reserve (300000); r.r.reserve (300000); const auto t0 = std::chrono::steady_clock::now(); r.go (4.f);
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 4.0;
        std::printf ("CPU %s: %d voces, %.1f %% de un nucleo\n", names[m], r.e->sounding(), 100 * s); check (s < 0.35, "CPU");
    }
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
