// Mide el motor real del sintetizador. Termina con error si algo no cumple.
#include "../Source/Synth.h"
#include "../Source/Presets.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
using namespace zeus;

static const float FS = 48000.f;
static int failures = 0;
static void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  >>> FALLA: %s\n", what); } }
using Track = std::vector<float>;

struct Rig
{
    std::unique_ptr<Engine> e { new Engine };
    Track l, r;
    Rig (const char* layer, const char* glob = "", const char* lower = nullptr, float fs = FS)
    {
        check (readValues (layerDefs, layer, e->target[0]), layer);
        check (readValues (layerDefs, lower ? lower : layer, e->target[1]), lower ? lower : "");
        check (readValues (globalDefs, glob, e->global), glob);
        e->analogico = std::strstr (glob, "vol 0") == nullptr; e->changed(); e->prepare (fs); e->changed();
    }
    Rig& go (float seconds, float fs = FS) { for (int i = 0, n = (int) (seconds * fs); i < n; ++i) { float a, b; e->process (a, b); l.push_back (a); r.push_back (b); } return *this; }
    Rig& on (int n) { e->noteOn (n, 1.f); return *this; }
    Rig& off (int n) { e->noteOff (n); return *this; }
};
static float rms (const Track& x, float a, float b) { double s = 0; const size_t i0 = (size_t) (a * FS), i1 = std::min (x.size(), (size_t) (b * FS)); for (size_t i = i0; i < i1; ++i) s += x[i] * x[i]; return (float) std::sqrt (s / (double) (i1 - i0)); }
// Amplitud de una frecuencia (ventana de Blackman-Harris)
static double amp (const Track& x, double hz, float a, float b)
{
    double c = 0, s = 0, w0 = 0; const size_t i0 = (size_t) (a * FS), n = (size_t) ((b - a) * FS);
    for (size_t i = 0; i < n; ++i)
    {
        const double t = 6.283185307179586 * (double) i / (double) n, w = 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t);
        const double ph = 6.283185307179586 * hz * (double) i / FS;
        c += w * x[i0 + i] * std::cos (ph); s += w * x[i0 + i] * std::sin (ph); w0 += w;
    }
    return 2.0 * std::sqrt (c * c + s * s) / w0;
}
static double db (double x) { return 20.0 * std::log10 (std::max (1e-9, x)); }
static double findHz (const Track& x, double guess, float a, float b, double range = 0.06)
{
    double best = guess, lo = guess * (1 - range), hi = guess * (1 + range);
    for (int pass = 0; pass < 5; ++pass)
    {
        double top = -1; const double step = (hi - lo) / 24;
        for (int i = 0; i <= 24; ++i) { const double f = lo + step * i, m = amp (x, f, a, b); if (m > top) { top = m; best = f; } }
        lo = best - step; hi = best + step;
    }
    return best;
}
static double noteHz (double n) { return 440.0 * std::pow (2.0, (n - 69.0) / 12.0); }
static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }

#define CLEAN "var 0 spread 0 vol 0 "
#define ONE "mix 0 cut 1 fkey 0 a2 0.001 s2 1 r2 0.05 lev 0.8 "

int main()
{
    {
        double worst = 0;
        for (int n : { 24, 36, 48, 60, 72, 84, 96 }) { Rig r (ONE "wav1 0", CLEAN); r.on (n).go (0.6f); worst = std::max (worst, std::abs (cents (findHz (r.l, noteHz (n), 0.1f, 0.55f), noteHz (n)))); }
        for (int o = 0; o < 4; ++o) { char t[200]; std::snprintf (t, 200, ONE "wav1 0 rng1 %d", o); Rig r (t, CLEAN); r.on (60).go (0.6f); worst = std::max (worst, std::abs (cents (findHz (r.l, noteHz (48 + 12 * o), 0.1f, 0.55f), noteHz (48 + 12 * o)))); }
        std::printf ("AFINACION: error maximo %.3f centesimas en 7 notas y 4 octavas\n", worst);
        check (worst < 0.5, "afinacion");
    }
    {
        Rig r (ONE "wav1 1", CLEAN); r.on (57).go (0.8f);
        const double f = noteHz (57), a1 = amp (r.l, f, 0.1f, 0.7f); double worst = 0;
        for (int h = 2; h <= 20; ++h) worst = std::max (worst, std::abs (db (amp (r.l, f * h, 0.1f, 0.7f) / a1 * h)));
        Rig q (ONE "wav1 3", CLEAN); q.on (57).go (0.8f);
        const double b1 = amp (q.l, f, 0.1f, 0.7f), even = db (amp (q.l, 2 * f, 0.1f, 0.7f) / b1), third = db (amp (q.l, 3 * f, 0.1f, 0.7f) / b1 * 3);
        std::printf ("ONDAS: sierra, 20 armonicos con desvio maximo %.2f dB; cuadrada: par %.0f dB, tercero %.2f dB de desvio\n", worst, even, third);
        check (worst < 2.0, "armonicos de la sierra"); check (even < -45 && std::abs (third) < 1.5, "cuadrada");
        // Ruido digital que no pertenece a la nota
        for (const char* w : { ONE "wav1 1", ONE "wav1 2 pw 0.5" })
        {
            Rig h (w, CLEAN); h.on (98).go (0.8f);
            const double g = findHz (h.l, noteHz (98), 0.1f, 0.7f), top = amp (h.l, g, 0.1f, 0.7f); double al = 0;
            for (double x = 60; x < 16000; x += 4.7) { const double d = std::abs (x / g - std::round (x / g)) * g; if (d > 40) al = std::max (al, amp (h.l, x, 0.1f, 0.4f)); }
            std::printf ("LIMPIEZA nota aguda (%.0f Hz): lo que sobra esta a %.0f dB\n", g, db (al / top));
            check (db (al / top) < -50, "aliasing");
        }
    }
    {
        // El caracter analogico: mas armonicos, sin continua, afinado y sin suciedad digital
        Rig a (ONE "wav1 1 cut 0.6", "var 0 spread 0"), b (ONE "wav1 1 cut 0.6", CLEAN "vol -3"); a.on (57).go (0.8f); b.on (57).go (0.8f); const double f = noteHz (57); auto brillo = [&] (Track& x) { double s = 0; for (int h = 10; h < 30; ++h) s += std::pow (amp (x, f * h, 0.1f, 0.7f), 2.0); return db (std::sqrt (s) / amp (x, f, 0.1f, 0.7f)); }; double c = 0; for (size_t i = 9600; i < a.l.size(); ++i) c += a.l[i]; c /= (double) (a.l.size() - 9600);
        const double mas = brillo (a.l) - brillo (b.l), des = cents (findHz (a.l, f, 0.1f, 0.7f), f); Rig h (ONE "wav1 1", "var 0 spread 0"); h.on (98).go (0.8f); const double g = findHz (h.l, noteHz (98), 0.1f, 0.7f), top = amp (h.l, g, 0.1f, 0.7f); double al = 0; for (double x = 60; x < 16000; x += 4.7) { const double d = std::abs (x / g - std::round (x / g)) * g; if (d > 40) al = std::max (al, amp (h.l, x, 0.1f, 0.4f)); }
        std::printf ("ANALOGICO: %.1f dB mas de armonicos altos, %.2f centesimas, continua %.5f, lo que sobra en la nota aguda a %.0f dB\n", mas, des, c, db (al / top)); check (mas > 4 && std::abs (des) < 3 && std::abs (c) < 0.003 && db (al / top) < -40, "caracter analogico");
    }
    {
        auto resp = [&] (const char* extra, double hz) { char t[300]; std::snprintf (t, 300, "%s%s", ONE "wav1 0 ", extra); const double n = 69 + 12 * std::log2 (hz / 440); Rig r (t, CLEAN); r.on ((int) std::lround (n)).go (0.5f); return db (amp (r.l, noteHz (std::lround (n)), 0.2f, 0.48f)); };
        // corte ~ 453 Hz
        const double p24 = resp ("cut 0.5 slope 0", 1760) - resp ("cut 0.5 slope 0", 3520), p12 = resp ("cut 0.5 slope 1", 1760) - resp ("cut 0.5 slope 1", 3520);
        const double hp = resp ("hpf 0.7", 220) - resp ("hpf 0.7", 110);
        std::printf ("FILTROS: %.1f y %.1f dB por octava; corte de graves %.1f dB por octava\n", p24, p12, hp);
        check (p24 > 20 && p24 < 25, "pendiente 24"); check (p12 > 10 && p12 < 13, "pendiente 12"); check (hp > 5 && hp < 6.5, "hpf");
        const double f0 = resp ("cut 0.5 res 0", 440), f1 = resp ("cut 0.5 res 0.9", 440), low0 = resp ("cut 0.5 res 0", 55), low1 = resp ("cut 0.5 res 0.9", 55);
        std::printf ("RESONANCIA: sube %.1f dB en el corte; los graves bajan %.1f dB\n", f1 - f0, low0 - low1);
        check (f1 - f0 > 10, "resonancia"); check (low0 - low1 < 8, "compensacion");
        Rig s ("wav2 3 mix 1 cut 0.5 res 1 a2 0.001 s2 1 r2 10", CLEAN); s.on (60).go (0.3f); s.e->target[0][oscMix] = 0; s.e->target[0][wave1] = 0; s.e->target[0][hpCut] = 1; s.e->changed(); s.go (2.f);
        std::printf ("AUTO-OSCILACION: resonancia al maximo, sin señal queda en %.0f dB\n", db (rms (s.l, 1.8f, 2.2f) + 1e-9));
        check (std::isfinite (s.l.back()), "filtro estable");
    }
    {
        auto when = [] (const Track& x, float from, bool up, float level) { for (size_t i = (size_t) (from * FS); i + 480 < x.size(); i += 24) { float m = 0; for (int k = 0; k < 480; ++k) m = std::max (m, std::abs (x[i + (size_t) k])); if (up ? m >= level : m <= level) return (float) i / FS - from + (up ? 0.01f : 0.f); } return -1.f; };
        Rig r (ONE "wav1 3 a2 0.5 d2 1 s2 0.25 r2 1", CLEAN); r.on (69).go (3.f).off (69).go (2.f);
        float top = 0; for (float v : r.l) top = std::max (top, std::abs (v));
        const float a = when (r.l, 0, true, top * 0.985f), sus = rms (r.l, 2.5f, 2.9f), peak = rms (r.l, 0.49f, 0.51f), rel = when (r.l, 3.f, false, top * 0.25f * 0.0183f * 1.02f);
        std::printf ("ENVOLVENTE: ataque pedido 0.50 s, medido %.2f; sostener pedido 0.25, medido %.2f; soltar pedido 1.00 s, medido %.2f\n", a, sus / peak, rel);
        check (std::abs (a - 0.5f) < 0.04f, "ataque"); check (std::abs (sus / peak - 0.25f) < 0.03f, "sostener"); check (std::abs (rel - 1.f) < 0.08f, "soltar");
        Rig q (ONE "wav1 3 a2 0.001", CLEAN); q.on (81).go (0.2f);
        const float t = when (q.l, 0, true, 0.9f * rms (q.l, 0.1f, 0.2f));
        check (t >= 0 && t < 0.0125f, "ataque de 1 ms");
    }
    {
        // LFO: el tremolo a 4 Hz deja bandas a los lados
        Rig r (ONE "wav1 0 vlfo 3 lrate 4", CLEAN); r.on (69).go (3.2f);
        const double c = amp (r.l, 440, 0.1f, 3.1f), s = amp (r.l, 444, 0.1f, 3.1f), wrong = amp (r.l, 442, 0.1f, 3.1f);
        std::printf ("LFO: bandas a 4 Hz %.1f dB (a 2 Hz %.0f dB)\n", db (s / c), db (wrong / c)); check (s / c > 0.25 && wrong < s * 0.05, "velocidad del LFO");
        Rig d (ONE "wav1 0 mlfo 0.5 lrate 6 ldel 2", CLEAN); d.on (69).go (3.f);
        const double early = amp (d.l, 440, 0.2f, 0.9f), late = amp (d.l, 440, 2.2f, 2.9f);
        std::printf ("RETARDO DEL LFO: nota limpia al principio, %.1f dB menos en el centro cuando ya vibra\n", db (early / late)); check (db (early / late) > 6, "retardo del LFO");
    }
    {
        // Sync: el VCO-2 a otra afinacion queda enganchado a la nota del VCO-1
        Rig r ("mix 1 wav2 1 sync 1 rng2 7 cut 1 a2 0.001 s2 1", CLEAN), n ("mix 1 wav2 1 sync 0 rng2 7 cut 1 a2 0.001 s2 1", CLEAN);
        r.on (57).go (0.8f); n.on (57).go (0.8f);
        const double a = db (amp (r.l, 220, 0.1f, 0.7f)), b = db (amp (n.l, 220, 0.1f, 0.7f)), loose = db (amp (r.l, noteHz (64), 0.1f, 0.7f));
        std::printf ("SYNC: la nota del VCO-1 a %.0f dB (sin sync %.0f); la del VCO-2 suelta a %.0f dB\n", a, b, loose); check (a - b > 30 && a - loose > 30, "sync");
        Rig x ("mix 0 wav1 0 wav2 0 xmod 0.5 rng2 7 cut 1 a2 0.001 s2 1", CLEAN), y ("mix 0 wav1 0 wav2 0 xmod 0 rng2 7 cut 1 a2 0.001 s2 1", CLEAN);
        x.on (57).go (0.8f); y.on (57).go (0.8f);
        const double ca = rms (x.l, 0.1f, 0.7f), carrier = amp (x.l, 220, 0.1f, 0.7f) / std::sqrt (2.0), pure = amp (y.l, 220, 0.1f, 0.7f) / std::sqrt (2.0) / rms (y.l, 0.1f, 0.7f);
        std::printf ("MODULACION CRUZADA: la nota pura es el %.0f %% del sonido (sin ella %.0f %%)\n", 100 * carrier / ca, 100 * pure); check (carrier / ca < 0.8 && pure > 0.95, "modulacion cruzada");
    }
    {
        // Reparto de voces
        Rig p (ONE, CLEAN); for (int i = 0; i < 10; ++i) p.on (48 + i); p.go (0.05f);
        check (p.e->gated (0) == 8, "8 voces"); bool h57 = false, h48 = false; for (auto& v : p.e->voice) if (v.gate) { h57 |= v.note == 57; h48 |= v.note == 48; } check (h57 && ! h48, "roba la mas vieja");
        Rig q (ONE, CLEAN "voices 1"); for (int i = 0; i < 20; ++i) q.on (48 + i); q.go (0.05f); check (q.e->gated (0) == 16, "16 voces");
        Rig d (ONE, CLEAN "keymode 1"); for (int i = 0; i < 6; ++i) d.on (48 + i); d.go (0.05f); check (d.e->gated (0) == 4 && d.e->gated (1) == 4, "dual 4+4");
        Rig s (ONE, CLEAN "keymode 2 split 60"); s.on (59).on (60).on (64).go (0.05f); check (s.e->gated (0) == 2 && s.e->gated (1) == 1, "split");
        Rig u (ONE "asg 1", CLEAN); u.on (60).go (0.05f); int c = 0; for (auto& v : u.e->voice) c += v.gate && v.note == 60; check (c == 8, "unison 8 en una nota");
        u.on (64).go (0.05f); c = 0; for (auto& v : u.e->voice) c += v.gate && v.note == 64; check (c == 4, "unison repartido"); u.off (64).go (0.05f); c = 0; for (auto& v : u.e->voice) c += v.gate && v.note == 60; check (c == 8, "unison vuelve");
        u.off (60).go (0.5f); check (u.e->sounding() == 0, "unison se apaga");
        Rig o (ONE "asg 0 wav1 0", CLEAN); o.on (60).go (0.2f).on (67).go (0.3f).off (67).go (0.3f);
        check (o.e->gated (0) == 1 && std::abs (cents (findHz (o.l, noteHz (67), 0.25f, 0.48f), noteHz (67))) < 1 && std::abs (cents (findHz (o.l, noteHz (60), 0.55f, 0.78f), noteHz (60))) < 1, "solo vuelve a la nota anterior");
        Rig a (ONE "r2 2 asg 2", CLEAN), b (ONE "r2 2 asg 3", CLEAN);
        for (auto* r : { &a, &b }) r->on (60).go (0.2f).off (60).on (72).go (0.3f);
        const double ta = amp (a.l, noteHz (60), 0.3f, 0.48f), tb = amp (b.l, noteHz (60), 0.3f, 0.48f);
        std::printf ("ASIGNACION: la cola de la nota anterior, Poly 1 %.0f dB, Poly 2 %.0f dB\n", db (ta), db (tb)); check (db (ta / tb) > 30, "Poly 2 corta la cola");
        Rig h (ONE, CLEAN); h.e->sustain (true); h.on (60).off (60).go (0.3f); check (h.e->gated (0) == 1, "pedal sostiene"); h.e->sustain (false); h.go (0.3f); check (h.e->sounding() == 0, "pedal suelta");
        Rig g (ONE "wav1 0", CLEAN "pmode 1 ptime 1"); g.on (48).go (0.3f).off (48).go (0.2f); for (int i = 0; i < 8; ++i) g.on (72); g.go (0.01f);
        Rig g2 (ONE "wav1 0 asg 0", CLEAN "pmode 1 ptime 1"); g2.on (48).go (0.3f).on (72).go (0.15f); const float mid = g2.e->voice[0].pitch; g2.go (1.5f); const float end = g2.e->voice[0].pitch;
        std::printf ("PORTAMENTO de 48 a 72 en 1 s: a 0.15 s va por %.1f, al final %.2f\n", mid, end); check (mid > 52 && mid < 66 && std::abs (end - 72) < 0.1f, "portamento");
        Rig w (ONE "wav1 0", CLEAN "bvco 2"); w.on (69).e->bend (1.f); w.go (0.6f); check (std::abs (cents (findHz (w.l, noteHz (71), 0.1f, 0.55f), noteHz (71))) < 1, "palanca de tono");
    }
    {
        // Arpegiador: orden y velocidad
        auto notes = [] (const char* g, float seconds) { Rig r (ONE, g); r.e->arpClock (r.e->global[arpRate], -1.0); r.on (60).on (64).on (67); std::vector<int> o; uint32_t seen = 0; for (int i = 0; i < (int) (seconds * FS); ++i) { r.go (1.01f / FS); for (auto& v : r.e->voice) if (v.gate && v.born > seen) { seen = v.born; o.push_back (v.note); } } r.off (60).off (64).off (67).go (0.5f); check (r.e->sounding() == 0, "arpegio se apaga"); return o; };
        const auto up = notes (CLEAN "arp 1 arng 1 arate 10", 0.95f), ud = notes (CLEAN "arp 1 amode 2 arate 10", 0.55f), dn = notes (CLEAN "arp 1 amode 1 arate 10", 0.35f);
        std::printf ("ARPEGIO: sube"); for (int n : up) std::printf (" %d", n); std::printf (" | sube y baja"); for (int n : ud) std::printf (" %d", n); std::printf (" | baja"); for (int n : dn) std::printf (" %d", n); std::printf ("\n");
        check (up == std::vector<int> ({ 60, 64, 67, 72, 76, 79, 60, 64, 67, 72 }), "arpegio sube"); check (ud == std::vector<int> ({ 60, 64, 67, 64, 60, 64 }), "arpegio sube y baja"); check (dn == std::vector<int> ({ 67, 64, 60, 67 }), "arpegio baja");
    }
    {
        // Los presets de melodia deben sonar en la nota tocada
        for (int i = 0; i < kPresets; ++i)
        {
            const auto& p = presets[i];
            bool mira = false; for (const char* f : { "Campanas", "Colchones", "Pop", "Trap", "House", "Progressive house", "Synthwave" }) mira = mira || std::strcmp (p.family, f) == 0; if (! mira) continue;
            if (std::strcmp (p.name, "Gong") == 0) continue;
            Rig r (p.upper, "var 0 spread 0"); r.on (69).go (1.2f);
            double best = 0, off = 99; for (double f : { 220.0, 440.0, 880.0 }) { const double h = findHz (r.l, f, 0.2f, 1.1f, 0.05), a = amp (r.l, h, 0.2f, 1.1f); if (a > best) { best = a; off = cents (h, f); } }
            if (std::abs (off) > 20) { std::printf ("  %s: %.0f centesimas\n", p.name, off); check (false, "preset desafinado"); }
        }
    }
    {
        // Todos los presets: suenan, no saturan, se apagan
        float low = 99, high = -99; std::string quiet, loud;
        for (int i = 0; i < kPresets; ++i)
        {
            const auto& p = presets[i];
            Rig r (p.upper, p.global ? p.global : "", p.lower && *p.lower ? p.lower : nullptr);
            for (int n : { 48, 60, 64, 67 }) r.on (n); r.go (1.6f);
            float top = 0; bool fine = true; for (float v : r.l) { fine &= std::isfinite (v); top = std::max (top, std::abs (v)); }
            float best = 0; for (int k = 0; k < 15; ++k) best = std::max (best, rms (r.l, 0.1f * (float) k, 0.1f * (float) k + 0.1f));
            const float d = (float) db (best);
            if (d < low) { low = d; quiet = p.name; } if (d > high) { high = d; loud = p.name; }
            if (! fine || top > 1.f || d < -36 || d > -4) { std::printf ("  %s: %.1f dB, pico %.2f\n", p.name, d, top); check (false, "preset"); }
            for (int n : { 48, 60, 64, 67 }) r.off (n);
            const float rl = std::max (r.e->target[0][rel2], r.e->target[1][rel2]);
            if (rl < 0.7f) { r.go (3.f); if (r.e->sounding()) check (false, p.name); }
        }
        std::printf ("PRESETS: %d, del mas bajo %.1f dB (%s) al mas alto %.1f dB (%s)\n", kPresets, low, quiet.c_str(), high, loud.c_str());
    }
    {
        // Mover todo a lo loco a varias frecuencias
        Noise z; bool fine = true;
        for (float fs : { 22050.f, 44100.f, 96000.f, 192000.f })
        {
            Rig r ("", "voices 1", nullptr, fs);
            for (int b = 0; b < 250; ++b)
            {
                for (int p = 0; p < 2; ++p) for (int i = 0; i < kLayer; ++i) if (z.next() > 0.6f) { auto& d = layerDefs[i]; float v = d.lo + (z.next() * 0.5f + 0.5f) * (d.hi - d.lo); r.e->target[p][i] = d.kind == 'c' || d.kind == 'i' ? std::round (v) : v; }
                for (int i = 0; i < kGlobal; ++i) if (z.next() > 0.9f) { auto& d = globalDefs[i]; float v = d.lo + (z.next() * 0.5f + 0.5f) * (d.hi - d.lo); r.e->global[i] = d.kind == 'c' || d.kind == 'i' ? std::round (v) : v; }
                r.e->changed();
                const int n = 64 + (int) (z.next() * 60); if (z.next() > 0) r.on (n); else r.off (n);
                r.e->bend (z.next()); r.e->modWheel (std::abs (z.next())); r.e->arpClock (12.f, z.next() > 0 ? -1.0 : b * 0.3);
                r.go (256 / fs, fs);
            }
            for (float v : r.l) fine &= std::isfinite (v) && std::abs (v) <= 1.001f;
        }
        check (fine, "resiste cambios al azar"); std::printf ("RESISTENCIA: %s\n", fine ? "bien" : "MAL");
    }
    for (int m = 0; m < 2; ++m)
    {
        Rig r ("xmod 0.3 mlfo 0.2 res 0.4 fenv 0.3", m ? "voices 1" : ""); for (int i = 0; i < 16; ++i) r.on (40 + 3 * i);
        r.l.reserve (300000); r.r.reserve (300000); const auto t0 = std::chrono::steady_clock::now(); r.go (4.f);
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 4.0;
        std::printf ("CPU: %d voces, %.1f %% de un nucleo\n", m ? 16 : 8, 100 * s); check (s < 0.6, "CPU");
    }
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
