// Mide el motor real del plugin. Termina con error si algo no cumple.
#include "../Source/Mastering.h"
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

// Una cancion de mentira: bombo, palmas, platillos, bajo, acordes y una "voz" en el centro
struct Song { float bpm = 124, drums = 1, hats = 1, bass = 1, chords = 1, voice = 0, gain = 0.25f; };
static Stereo play (const Song& s, float seconds, float fs)
{
    Stereo o; Random r { 11 }; float last = 0, lastB = 0;
    for (int i = 0; i < (int) (seconds * fs); ++i)
    {
        const float t = (float) i / fs, beat = t * s.bpm / 60.f, in = (beat - std::floor (beat)) * 60.f / s.bpm, half = std::fmod (beat + 0.5f, 1.f) * 60.f / s.bpm, two = std::fmod (beat + 1.f, 2.f) * 60.f / s.bpm;
        const float n = r.bi(), bright = n - last; last = n; const float mid = 0.3f * n + 0.7f * lastB; lastB = mid;
        const float kick = 0.9f * std::sin (6.2831853f * (52.f * in + 3.f * (1.f - std::exp (-30.f * in)))) * std::exp (-9.f * in);
        const float m = s.drums * (kick + 0.5f * mid * std::exp (-22.f * two) + s.hats * 0.4f * bright * std::exp (-40.f * half)) + s.bass * 0.35f * (sine (82, t) + 0.2f * sine (164, t))
                      + s.voice * (0.5f + 0.5f * sine (4.3f, t)) * (0.4f * sine (700, t) + 0.35f * sine (1400, t) + 0.3f * sine (2100, t));
        const float a = s.chords * 0.22f, l = a * (sine (330, t) + sine (415, t) + 0.5f * sine (990, t)), q = a * (sine (330, t) + sine (494, t) + 0.5f * sine (1245, t));
        o.l.push_back (s.gain * (m + l)); o.r.push_back (s.gain * (m + q));
    }
    return o;
}
static SongTraits hear (const Stereo& x, float fs)
{
    SongListener ear; ear.prepare (fs); ear.start();
    for (int i = 0; i < (int) (0.7f * fs); ++i) ear.push (0.f, 0.f);
    check (ear.heard() == 0, "el silencio del principio no cuenta");
    for (size_t i = 0; i < x.l.size(); ++i) ear.push (x.l[i], x.r[i]);
    check (std::abs (ear.heard() - (int) (100.f * (float) x.l.size() / fs)) < 3, "escucha todo");
    return analyseSong (ear.data(), ear.heard());
}
static void print (const char* name, const SongTraits& t, int genre = -1)
{
    const auto a = adviseMaster (t, genre);
    std::printf ("CANCION %s: %.1f LUFS, %.0f bpm, %.1f golpes/s, graves %.1f, sub %.1f, agudos %.1f, voz %.1f, centro %.0f ->", name, t.loudness, t.bpm, t.onsets, t.low, t.sub, t.high, t.vocal, t.centred);
    std::printf (" [%s, %s], cambios %.1f dB\n", getGenres()[(size_t) a.genre].name, kCharacterInfo[a.character].name, t.range);
}
static void songs()
{
    for (float fs : { 44100.f, 96000.f })
    { Stereo s; for (int i = 0; i < (int) (16.5f * fs); ++i) { const float v = 0.1f * sine (1000, (float) i / fs); s.l.push_back (v); s.r.push_back (v); }
      const auto t = hear (s, fs); std::printf ("VOLUMEN de un tono de -20 a %.0f Hz: %.2f LUFS\n", fs, t.loudness); check (std::abs (t.loudness + 20) < 0.5f, "medir el volumen"); check (t.bpm == 0 && t.onsets < 0.3f, "un tono fijo no tiene golpes"); }
    const int house = 6, ballad = 14;
    const auto base = hear (play ({}, 17, FS), FS); print ("normal", base, house);
    check (std::abs (base.bpm - 124) < 2.5f, "tempo 124"); check (base.onsets > 3.2f && base.onsets < 5.2f, "golpes");
    for (float bpm : { 90.f, 105.f, 140.f }) { Song s; s.bpm = bpm; const auto t = hear (play (s, 17, 44100), 44100); print ("otro tempo", t); const float k = t.bpm / bpm; check (std::abs (k - 1) < 0.02f || std::abs (k - 2) < 0.04f || std::abs (k - 0.5f) < 0.01f, "seguir el tempo"); }
    { Song s; s.hats = 4; const auto t = hear (play (s, 17, FS), FS); print ("muchos agudos", t, house); check (t.high > base.high + 7, "notar los agudos"); check (adviseMaster (t, house).character == chBright, "recomendar suavizar agudos"); }
    { Song s; s.hats = 0.1f; s.drums = 0.5f; const auto t = hear (play (s, 17, FS), FS); print ("pocos agudos", t, house); check (t.high < base.high - 3, "notar que faltan agudos"); check (adviseMaster (t, house).character == chDull, "recomendar brillo"); }
    { Song s; s.bass = 4; const auto t = hear (play (s, 17, FS), FS); print ("mucho bajo", t, house); check (t.low > base.low + 5, "notar el bajo"); check (adviseMaster (t, house).character == chBass, "recomendar bajo"); }
    { Song s; s.voice = 3; s.drums = 0.6f; const auto t = hear (play (s, 17, FS), FS); print ("voz al frente", t, house); check (t.vocal > base.vocal + 5, "notar la voz"); check (adviseMaster (t, house).character == chVoice, "recomendar voz"); }
    { Song s; s.drums = 0; s.bass = 0.6f; const auto t = hear (play (s, 17, FS), FS); print ("sin golpes", t); check (t.onsets < 1 && t.bpm == 0, "sin golpes no inventa tempo");
      const auto c = characterOf (t, getGenres()[(size_t) ballad]); check (c[chCalm] > 1, "notar que es tranquila"); }

    { // Una cancion con partes distintas: una estrofa floja y sin golpes, y un coro con todo
      Song verse; verse.drums = 0; verse.gain = 0.08f; Song chorus; chorus.bass = 4; auto whole = play (verse, 40, 44100); const auto loud = play (chorus, 40, 44100);
      whole.l.insert (whole.l.end(), loud.l.begin(), loud.l.end()); whole.r.insert (whole.r.end(), loud.r.begin(), loud.r.end());
      const auto t0 = std::chrono::steady_clock::now(); const auto t = hear (whole, 44100); std::printf ("REVISAR 80 s de cancion tarda %.0f ms\n", 1000 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());
      print ("con estrofa y coro", t, house); check (t.range > 8, "notar los cambios"); check (std::abs (t.bpm - 124) < 2.5f, "tempo de la cancion completa"); check (adviseMaster (t, house).character == chBass, "pesa mas lo que suena fuerte"); check (t.onsets > 2.7f, "la intro floja no la vuelve tranquila"); check (drivingLoudness (t) >= t.loudness && t.loudest - drivingLoudness (t) < 2.01f, "el empuje respeta el coro"); }

    int n = 0;
    for (int g = 0; g < (int) getGenres().size(); ++g)
    {
        auto check1 = EffectChain::defaults(); check (readValues (getGenres()[(size_t) g].values, check1), getGenres()[(size_t) g].name);
        float worst = 0, top = 0;
        for (int c = 0; c < kCharacters; ++c, ++n)
            for (float gain : { 0.12f, 0.35f })
            {
                Song s; s.gain = gain; const auto in = play (s, 6, FS);
                auto chain = std::make_unique<EffectChain>(); Setup set ("", "");
                auto listen = [&] (const Stereo& x) { double e = 0; Biquad head, low; head.shelf (1500, 4, 1, FS); low.highPass (38, FS, 0.5f); for (size_t i = (size_t) FS; i < x.l.size(); ++i) { const float a = low.run (head.run (x.l[i], 0), 0), b = low.run (head.run (x.r[i], 1), 1); e += a * a + b * b; } return -0.691f + 10.f * (float) std::log10 (e / (double) (x.l.size() - (size_t) FS)); };
                const float before = listen (in); const char* on = buildMaster (g, c, set.v, before);
                for (int m = 0; m < kAllModules; ++m) set.v[(size_t) (pOnReverb + m)] = m >= mMRes && std::strchr (on, kModules[m].letter) != nullptr ? 1.f : 0.f;
                chain->setParams (set.v); chain->setOrder (set.order); chain->prepare (FS); Stereo out = in;
                for (size_t i = 0; i < out.l.size(); ++i) chain->process (out.l[i], out.r[i]);
                const float lift = c == chEnergetic ? 1.f : c == chCalm ? -2.f : c == chBass || c == chVoice ? -0.5f : 0.f, off = listen (out) - std::max (before, getGenres()[(size_t) g].loudness + lift);
                if (std::abs (off) > std::abs (worst)) worst = off;
                top = std::max (top, std::max (peak (out.l), peak (out.r)));
            }
        std::printf ("GENERO %s: lo mas lejos del volumen buscado %+.1f dB, pico %.2f\n", getGenres()[(size_t) g].name, worst, top);
        check (top <= 0.9f, "el limitador respeta el techo"); check (worst > -7 && worst < 3.5f, "volumen del genero");
    }
    std::printf ("MASTERIZACIONES por genero revisadas %d\n", n);
}
// Seco y Efecto: subir Seco suma exactamente el sonido original, y los valores de siempre no cambian nada
static void dryKnobs()
{
    const Signal in = [] (float t) { return voice (220, t) * (std::fmod (t, 1.f) < 0.7f ? 1.f : 0.f); };
    const auto original = run ({ "", "" }, in, 1.5f);
    for (const auto& p : EffectChain::kMixPairs)
    {
        const char on[] = { kModules[p.module].letter, 0 };
        float worst = 0;
        for (float wet : { 0.f, 40.f, 100.f })
        {
            Setup a (on, ""), b (on, ""); a.v[(size_t) p.wet] = b.v[(size_t) p.wet] = wet; a.v[(size_t) p.dry] = 0.f; b.v[(size_t) p.dry] = 100.f;
            const auto x = run (a, in, 1.5f), y = run (b, in, 1.5f);
            for (size_t i = 24000; i < x.l.size(); ++i) worst = std::max (worst, std::abs (y.l[i] - x.l[i] - original.l[i - (p.module == mThroat || p.module == mSpectral ? (size_t) (Slices::sizeFor (FS) - 1) : 0)]));
        }
        Setup full (on, ""); full.v[(size_t) p.wet] = 100.f; full.v[(size_t) p.dry] = 100.f; const auto f = run (full, in, 1.5f);
        std::printf ("SECO en %s: error %.5f, con todo arriba pico %.2f\n", kModules[p.module].name, worst, peak (f.l)); check (worst < 0.002f, "Seco suma el original"); check (peak (f.l) < 2.f, "los dos arriba");
        const auto def = EffectChain::defaults(); auto old = def; EffectChain::fillDry (old, p); if (p.module != mReverb && p.module != mCrystal) check (std::abs (old[(size_t) p.dry] - def[(size_t) p.dry]) < 0.01f, "valor inicial de Seco");
    }
    { const auto o = run ({ "R", "rmix=100 rdry=100 pre=80" }, [] (float t) { return t < 0.05f ? 0.3f * sine (1000, t) : 0.f; }, 0.05f), z = run ({ "R", "rmix=100 pre=80" }, [] (float t) { return t < 0.05f ? 0.3f * sine (1000, t) : 0.f; }, 0.05f);
      std::printf ("REVERB con Efecto al 100%%: el instrumento queda a %.1f dB con Seco arriba y a %.1f dB como antes\n", tone (o.l, 1000, 0.01f, 0.05f), tone (z.l, 1000, 0.01f, 0.05f)); check (tone (o.l, 1000, 0.01f, 0.05f) > -11.f, "el instrumento no desaparece"); }
}

// Paso alto y paso bajo: en las cuatro EQ, en los cinco modelos y con las pendientes que dicen
static void passFilters()
{
    struct Place { int module, model, hp, hps, lp, lps; };
    static const Place places[] = { { mReverb, pREqModel, pRHp, pRHpS, pRLp, pRLpS }, { mDelay, pDEqModel, pDHp, pDHpS, pDLp, pDLpS }, { mEq, pEqModel, pEqHp, pEqHpS, pEqLp, pEqLpS }, { mMEq, pQModel, pQCut, pQHpS, pQLp, pQLpS } };
    static const float wanted[] = { 0, 6, 12, 24, 48 };
    for (const auto& w : places)
        for (int model = 0; model < kEqModels; ++model)
        {
            auto v = EffectChain::defaults(); v[(size_t) w.model] = (float) model;
            const auto at = [&] (float hz) { EqSet e; e.build (eqStateOf (w.module, [&] (int p) { return v[(size_t) p]; }), FS); return e.magnitudeDb (hz, FS); };
            check (std::abs (at (40)) < 0.01f && std::abs (at (15000)) < 0.01f, "apagados no tocan nada");
            v[(size_t) w.hp] = 320; v[(size_t) w.lp] = 2000;
            for (int s = 1; s <= 4; ++s)
            {
                v[(size_t) w.hps] = v[(size_t) w.lps] = (float) s;
                const float low = at (80) - at (40), high = at (4000) - at (8000);
                if (w.module == mReverb && model == 0) std::printf ("PASOS pendiente %.0f: paso alto %.1f, paso bajo %.1f dB por octava\n", wanted[s], low, high);
                check (std::abs (low - wanted[s]) < 0.5f + 0.02f * wanted[s] && high > 0.85f * wanted[s] && high < 1.35f * wanted[s] + 1.f, "pendiente");
            }
            v[(size_t) w.hps] = v[(size_t) w.lps] = 0; check (at (40) < -25 && at (10000) < -20 && at (800) > -3, "la pendiente normal tambien corta");
        }
    // En el sonido real
    const Signal in = [] (float t) { return 0.1f * (sine (60, t) + sine (1000, t) + sine (12000, t)); };
    for (const char* s : { "E|eqhp=300 eqhps=3 eqlp=4000 eqlps=3", "q|qcut=300 qhps=3 qlp=4000 qlps=3" })
    { const char on[] = { s[0], 0 }; const auto o = run (Setup (on, s + 2), in, 2); std::printf ("PASOS en %s: 60 Hz %.1f, 1 kHz %.1f, 12 kHz %.1f dB (entran a -20)\n", on, tone (o.l, 60, 1, 2), tone (o.l, 1000, 1, 2), tone (o.l, 12000, 1, 2)); check (tone (o.l, 60, 1, 2) < -65 && tone (o.l, 12000, 1, 2) < -55 && std::abs (tone (o.l, 1000, 1, 2) + 20) < 0.5f, "filtrar de verdad"); }
    { const auto o = run ({ "D", "dtime=300 dfb=0 dlevel=100 dhp=300 dhps=4 dlp=4000 dlps=4" }, [&] (float t) { return t < 0.25f ? in (t) : 0.f; }, 0.6f); std::printf ("PASOS en el delay: eco 60 Hz %.1f, 1 kHz %.1f, 12 kHz %.1f dB\n", tone (o.l, 60, 0.35f, 0.5f), tone (o.l, 1000, 0.35f, 0.5f), tone (o.l, 12000, 0.35f, 0.5f)); check (tone (o.l, 1000, 0.35f, 0.5f) > tone (o.l, 60, 0.35f, 0.5f) + 30 && tone (o.l, 1000, 0.35f, 0.5f) > tone (o.l, 12000, 0.35f, 0.5f) + 30, "solo filtra el eco"); }
}

// Las versiones clasicas: que ninguna se dispare, que callen en silencio, que cambien el sonido y que cambiar de una a otra no chasquee
static void versions()
{
    struct Item { const char* module; const char* id; int count; const char* extra; };
    static const Item items[] = { { "C", "cmode", 10, "" }, { "H", "htype", 6, "" }, { "V", "vtype", 4, "" }, { "W", "wtype", 4, "" }, { "B", "btype", 5, "" }, { "M", "mtype", 3, "mdrop=0" },
                                  { "F", "ftype", 11, "fres=60 fcut=900" }, { "O", "otype", 9, "" }, { "X", "xtype", 11, "" }, { "N", "ntype", 7, "nfollow=0" } };
    const Signal in = [] (float t) { return voice (110, t) * (std::fmod (t, 1.f) < 0.7f ? 1.f : 0.f); };
    const auto dry = run ({ "", "" }, in, 2);
    for (auto& it : items) for (int k = 0; k < it.count; ++k)
    {
        const std::string s = std::string (it.id) + "=" + std::to_string (k) + " " + it.extra;
        const auto x = run ({ it.module, s.c_str() }, in, 2);
        const auto quiet = run ({ it.module, (s + (it.module[0] == 'N' ? " nfollow=100" : "")).c_str() }, [&] (float t) { return t < 0.5f ? in (t) : 0.f; }, 2.5f);
        // Al cambiar de version en mitad de un tono puro no debe aparecer nada muy agudo
        const Setup a { it.module, it.extra }, b { it.module, s.c_str() };
        const auto swap = run (a, [] (float t) { return 0.2f * sine (150, t); }, 1, FS, [&] (EffectChain& c, int i) { if (i == 24000) c.setParams (b.v); });
        float click = 0; for (int i = 23900; i < 34000; ++i) click = std::max (click, std::abs (swap.l[(size_t) i + 1] - swap.l[(size_t) i]));
        double diff = 0; for (size_t i = 0; i < x.l.size(); ++i) diff += std::abs (x.l[i] - dry.l[i]);
        const float level = rms (x.l, 0.1f, 2) - rms (dry.l, 0.1f, 2), rest = rms (quiet.l, 2, 2.5f);
        std::printf ("VERSION %s: %+.1f dB, pico %.2f, silencio %.0f dB, salto al cambiar %.3f\n", s.c_str(), level, peak (x.l), rest, click);
        check (peak (x.l) < 1.5f && level < 6 && (level > -14 || std::strchr ("FO", it.module[0]) != nullptr), s.c_str());
        check (rest < -70, "silencio"); check (diff / (double) x.l.size() > 1e-4, "hace algo");
        if (k > 0 && std::strchr ("CHVWM", it.module[0]) != nullptr) check (click < 0.05f, "chasquido al cambiar");
    }
    // Chorus de los 80: copia y original casi a partes iguales, copias al reves en cada lado, y la velocidad del aparato
    for (int k = 2; k <= 4; ++k)
    {
        const auto o = run ({ "C", ("cmode=" + std::to_string (k)).c_str() }, [] (float t) { return 0.3f * sine (880, t); }, 9);
        Track e; for (size_t i = 0; i + 480 < o.l.size(); i += 480) { double s = 0; for (size_t j = 0; j < 480; ++j) s += o.l[i + j] * o.l[i + j]; e.push_back ((float) std::sqrt (s / 480)); }
        double mid = 0; for (size_t i = 50; i < e.size(); ++i) mid += e[i]; mid /= (double) (e.size() - 50);
        double best = 0, top = -1; const double want = k == 2 ? 0.513 : k == 3 ? 0.863 : 9.75;
        for (double f = want * 0.75; f < want * 1.3; f += want * 0.01)
        { double p = 0; for (int h = 1; h <= (k == 4 ? 1 : 6); ++h) { double c = 0, s = 0; for (size_t i = 50; i < e.size(); ++i) { const double w = 6.283185307 * f * h * (double) i * 0.01; c += (e[i] - mid) * std::cos (w); s += (e[i] - mid) * std::sin (w); } p += c * c + s * s; } if (p > top) { top = p; best = f; } }
        double side = 0, all = 0; for (size_t i = 48000; i < o.l.size(); ++i) { side += std::pow (o.l[i] - o.r[i], 2); all += std::pow (o.l[i] + o.r[i], 2); }
        std::printf ("CHORUS 80s %d: %.2f Hz (original %.2f), estereo %.2f\n", k - 1, best, want, std::sqrt (side / all)); check (std::abs (best / want - 1) < 0.08 && (k == 4 ? side < 1e-6 * all : side > 0.02 * all), "chorus de los 80");
    }
    // Chorus calido: los tiempos, la velocidad y el tono medidos en el de verdad
    for (int k = 7; k <= 8; ++k)
    {
        const std::string s = "cmix=100 cmode=" + std::to_string (k); const auto o = run ({ "C", s.c_str() }, [] (float t) { const int i = (int) (t * FS + 0.5f); return i % 480 == 0 ? 0.25f : 0.f; }, 6);
        auto when = [&] (const Track& t) { std::vector<double> v; for (size_t i = 48000; i + 480 < t.size(); i += 480) { size_t q = 0; for (size_t j = 0; j < 480; ++j) if (std::abs (t[i + j]) > std::abs (t[i + q])) q = j; double e = 0, w = 0; for (size_t j = q > 3 ? q - 3 : 0; j <= q + 3; ++j) { const double z = (double) t[i + j] * t[i + j]; e += z * (double) j; w += z; } v.push_back (w > 0 ? e / w / 48.0 : 0); } return v; };
        const auto a = when (o.l), b = when (o.r); const auto m = std::minmax_element (a.begin(), a.end()); const double mid = (*m.first + *m.second) / 2; int turns = 0; double anti = 0; for (size_t i = 0; i < a.size(); ++i) { if (i > 0 && a[i - 1] < mid && a[i] >= mid) ++turns; anti = std::max (anti, std::abs (a[i] + b[i] - 2 * mid)); }
        const double lo = k == 7 ? 1.312 : 1.418, hi = k == 7 ? 5.204 : 5.60; std::printf ("CHORUS calido %d: de %.3f a %.3f ms (original %.3f a %.3f), %d vueltas en 5 s, lados al reves con error %.3f\n", k - 6, *m.first, *m.second, lo, hi, turns, anti);
        check (std::abs (*m.first - lo) < 0.05 && std::abs (*m.second - hi) < 0.05 && turns == (k == 7 ? 2 : 4) && anti < 0.12, "tiempos del chorus calido");
        if (k == 7) { const float hz[] { 30, 60, 200, 1000, 4000, 8000, 16000 }, want[] { -1.6f, 1.1f, 2.5f, 2.4f, -0.4f, -4.1f, -8.2f }; for (int i = 0; i < 7; ++i) { const float f = hz[i], g = rms (run ({ "C", s.c_str() }, [f] (float t) { return 0.1f * sine (f, t); }, 1.5f).l, 0.5f, 1.5f) + 23.01f; std::printf ("  %.0f Hz: %.1f dB (original %.1f)\n", f, g, want[i]); check (std::abs (g - want[i]) < (f > 12000.f ? 1.6f : 0.4f), "tono del chorus calido"); } }
    }
    // Filtros con caracter: la escalera cae 24 dB por octava y el japones 12
    for (int k = 8; k <= 10; ++k)
    {
        auto at = [&] (float hz) { return tone (run ({ "F", ("fcut=500 fres=0 ftype=" + std::to_string (k)).c_str() }, [hz] (float t) { return 0.05f * sine (hz, t); }, 1).l, hz, 0.4f, 0.9f); };
        const float slope = at (3000) - at (6000); std::printf ("FILTRO %d: cae %.1f dB por octava\n", k, slope); check (k == 9 ? std::abs (slope - 12) < 2 : std::abs (slope - 24) < 3, "pendiente");
    }
}

#include "raros.h"

int main (int argc, char** argv)
{
    const std::string only = argc > 1 ? argv[1] : "";
    if (only.empty() || only == "raros") rareEffects();
    if (only.empty() || only == "pedales") pedals();
    if (! only.empty()) { std::printf ("%d FALLOS\n", failures); return failures > 0; }
    const Signal impulse = [] (float t) { return t == 0.f ? 1.f : 0.f; };
    const Signal noise = [] (float) { return 0.3f * rng.bi(); };

    { auto o = run ({ "", "" }, noise, 0.5f); rng.state = 7; rng.state = 7; Track in; rng.state = 7;
      auto o2 = run ({ "", "" }, noise, 0.5f); rng.state = 7; float d = 0; for (float v : o2.l) d = std::max (d, std::abs (v - 0.3f * rng.bi()));
      std::printf ("TODO APAGADO diferencia con la entrada %.1e\n", d); check (d < 1e-6f, "apagado debe ser transparente"); }

    for (const char* s : { "size=5", "size=40", "size=100" })
    { const auto o = run ({ "R", (std::string ("rmix=100 decay=2.5 ") + s).c_str() }, impulse, 3.5f);
      const double p = 0.5 * (peaky (o.l, 0.9f, 2.5f) + peaky (o.r, 0.9f, 2.5f)); std::printf ("REVERB %s resonancias %.2f\n", s, p); check (p < 2.7, "suena metalica"); }

    { const char* names[] = { "Sala", "Plate", "Habitacion", "Camara", "Catedral", "Muelle", "Shimmer", "Vintage", "Abismo" };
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
      const auto a = run ({ "A", "" }, [=] (float t) { return voice (hz, t); }, 2), b = run ({ "A", "atmode=0 atamt=100 attol=5" }, [=] (float t) { return voice (hz, t); }, 2);
      if (base == 220.f || std::abs (c (a.l)) > 4) std::printf ("AFINACION %.0f Hz entra %+.0f -> con efecto %+.1f, natural %+.1f cents\n", base, cents, c (a.l), c (b.l));
      check (std::abs (c (a.l)) < 6, "el modo con efecto no afina"); check (std::abs (c (b.l)) < 12, "el modo natural no afina"); }
    { // Pureza: lo que queda fuera de los armonicos de la nota corregida
      const auto o = run ({ "A", "atmode=0 atamt=100 attol=0 attrans=5 atform=6 atspeed=0" }, [] (float t) { return voice (226.f, t); }, 2); const float f = pitch (o.l, 0.5f, 1.9f); double h = 0; for (int k = 1; k <= 4; ++k) h += std::pow (10., 0.1 * tone (o.l, f * (float) k, 0.5f, 1.5f)) / 2;
      std::printf ("AFINADOR limpieza: total %.1f dB, solo armonicos %.1f dB\n", rms (o.l, 0.5f, 1.5f), 10 * std::log10 (h)); }
    { // El modo Natural suena igual que el afinador de antes, que sigue vivo en proyectos antiguos
      const auto in = [] (float t) { return voice (226.f, t); }; const auto a = run ({ "A", "atmode=0 atamt=85" }, in, 1), b = run ({ "T", "" }, in, 1); float worst = 0; for (size_t i = 0; i < a.l.size(); ++i) worst = std::max (worst, std::abs (a.l[i] - b.l[i])); std::printf ("AFINADOR natural frente al antiguo: diferencia %.5f\n", worst); check (worst < 0.001f, "natural igual que el antiguo"); }
    { const auto o = run ({ "A", "attrans=12" }, [] (float t) { return voice (220, t); }, 2); std::printf ("AFINADOR +12: %.1f Hz (440)\n", pitch (o.l, 0.5f, 1.9f)); check (std::abs (pitch (o.l, 0.5f, 1.9f) - 440) < 5, "transponer"); }

    const char* modes[] = { "Overdrive", "Fuzz", "Metal", "Tubo", "Pliegue", "Octava", "Medios", "Rasposo", "Muro", "Filoso", "Roto" };
    for (int m = 0; m < 11; ++m)
    { const auto o = run ({ "X", ("xtone=100 xlow=20 xdrive=70 xtype=" + std::to_string (m)).c_str() }, [] (float t) { return 0.3f * sine (5000, t); }, 1);
      float alias = -200; for (float f : { 2000.f, 3000.f, 7000.f, 8000.f, 12000.f, 13000.f }) alias = std::max (alias, tone (o.l, f, 0.3f, 0.9f));
      const auto g = run ({ "X", ("xdrive=70 xtype=" + std::to_string (m)).c_str() }, [] (float t) { return voice (110, t); }, 1);
      std::printf ("DISTORSION %-9s nivel %.1f dB (entra %.1f), aliasing %.0f dB\n", modes[m], rms (g.l, 0.3f, 0.9f), rms (run ({ "", "" }, [] (float t) { return voice (110, t); }, 1).l, 0.3f, 0.9f), alias - rms (o.l, 0.3f, 0.9f)); if (m > 5) check (alias - rms (o.l, 0.3f, 0.9f) < -45 && std::abs (rms (g.l, 0.3f, 0.9f) + 14) < 8, "pedal"); }
    dryKnobs();
    passFilters();
    songs();
    versions();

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
      const char* names[] = { "Radio", "Telefono", "Tocadiscos", "Megafono", "Altavocito", "Ampli", "Walkie", "Tele", "Pared" };
      for (int t = 0; t < 9; ++t) { const std::string s = "odrive=0 otype=" + std::to_string (t); std::printf ("ALTAVOZ %-10s 60 Hz %.0f, 1.5 kHz %.0f, 12 kHz %.0f dB\n", names[t], gain ("O", s.c_str(), 60), gain ("O", s.c_str(), 1500), gain ("O", s.c_str(), 12000)); }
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
      const char* names[] = { "Limpio", "FET", "Optico", "Consola", "Valvulas", "VCA golpe", "Diodos", "Opto valv", "Multicar.", "Americano" }; float back[kCompKinds];
      for (int m = 0; m < kCompKinds; ++m)
      { const Setup s ("k", ("kthr=-24 kratio=4 katk=10 krel=100 kmod=" + std::to_string (m)).c_str());
        const auto o = run (s, [] (float t) { return (t < 2 ? 0.5f : 0.01f) * sine (1000, t); }, 4); double h = 0; for (int k = 2; k <= 6; ++k) h += std::pow (10., 0.1 * tone (o.l, 1000.f * (float) k, 1, 2));
        const float down = -6.02f - tone (o.l, 1000, 1, 2); back[m] = -40.f - tone (o.l, 1000, 2.15f, 2.25f); const float later = -40.f - tone (o.l, 1000, 3.8f, 4.f);
        std::printf ("MODELO COMP %-8s baja %.1f dB; a 0.2 s de soltar quedan %.1f, a 2 s %.1f; armonicos %.2f%%\n", names[m], down, back[m], later, 100 * std::sqrt (h / std::pow (10., 0.1 * tone (o.l, 1000, 1, 2)))); check (down > 4 && down < 20 && later < down * 0.6f, names[m]); }
      check (back[2] > back[0] + 2, "el optico debe soltar en dos tiempos"); }
    { const char* names[] = { "Limpio", "Pasiva", "Inglesa", "Americana", "Consola" };
      for (int m = 0; m < 5; ++m)
      { const Setup s ("E", ("low=6 lowf=100 mid=6 midf=1500 high=6 highf=8000 eqmod=" + std::to_string (m)).c_str()); std::printf ("MODELO EQ %-9s", names[m]);
        for (float hz : { 50.f, 100.f, 240.f, 400.f, 1500.f, 3500.f, 8000.f, 16000.f }) { const auto o = run (s, [hz] (float t) { return 0.02f * sine (hz, t); }, 1); std::printf (" %.0f:%+.1f", hz, tone (o.l, hz, 0.4f, 0.9f) + 33.98f); } std::printf ("\n"); } }
    { // Cada EQ hace lo que hace su equipo
      auto g = [] (const std::string& v, float hz) { const auto o = run (Setup ("E", v.c_str()), [hz] (float t) { return 0.02f * sine (hz, t); }, 1.2f); return tone (o.l, hz, 0.5f, 1.1f) + 33.98f; };
      const std::string pas = "eqmod=1 low=8 lowf=60 eqlatt=8"; const float a = g (pas, 30), b = g (pas, 300), c = g (pas, 5000); std::printf ("EQ PASIVA sube y atenua 60 Hz a la vez: 30 Hz %+.1f, 300 Hz %+.1f, 5 kHz %+.1f\n", a, b, c); check (a > 1.5f && b < -1.5f && std::abs (c) < 0.7f, "truco de la pasiva");
      const float narrow = g ("eqmod=1 high=8 highf=8000 eqhq=0", 4000), broad = g ("eqmod=1 high=8 highf=8000 eqhq=100", 4000); std::printf ("EQ PASIVA ancho de agudos: a una octava %+.1f estrecho, %+.1f ancho\n", narrow, broad); check (broad > narrow + 2, "ancho de la pasiva");
      const float x = g ("eqmod=2 high=6 highf=3000", 12000), y = g ("eqmod=2 high=6 highf=16000", 12000), hp = g ("eqmod=2 eqhp=85", 40), hc = g ("eqhp=80", 40); std::printf ("EQ INGLESA agudos fijos %+.2f = %+.2f; corte 80 Hz a una octava %.1f dB (limpia %.1f)\n", x, y, hp, hc); check (std::abs (x - y) < 0.05f && hp < -15 && hp > -22 && hc > -14, "inglesa");
      const float s1 = g ("eqmod=3 mid=4.9 midf=1400", 1500), q1 = g ("eqmod=3 mid=2 midf=1500", 3000) / 2, q2 = g ("eqmod=3 mid=12 midf=1500", 3000) / 12, bp = g ("eqmod=3 eqband=1", 20); std::printf ("EQ AMERICANA 4.9 dB se queda en %+.2f; a una octava queda %.0f%% con 2 dB y %.0f%% con 12; filtro a 20 Hz %.1f\n", s1, 100 * q1, 100 * q2, bp); check (std::abs (s1 - 4) < 0.1f && q1 > q2 + 0.1f && bp < -12, "americana");
      const float e1 = g ("eqmod=4 eqhp=100", 50), e2 = g ("eqmod=4 high=8 highf=4000", 4000), e3 = g ("eqmod=4 high=8 highf=4000 eqhbell=1", 4000), e4 = g ("eqmod=4 high=8 highf=4000 eqhbell=1", 16000), e5 = g ("eqmod=4 high=8 highf=4000", 16000), e6 = g ("eqmod=4 eqlp=5000", 10000); std::printf ("EQ CONSOLA corte 100 Hz a 50: %.1f; 4 kHz estante %+.1f y campana %+.1f; a 16 kHz %+.1f y %+.1f; corte agudos %.1f\n", e1, e2, e3, e5, e4, e6); check (e1 < -15 && std::abs (e3 - 8) < 0.2f && e5 > e4 + 4 && e6 < -10, "consola");
      check (std::abs (g ("eqm2=6 eqm2f=400", 400) - 6) < 0.2f && std::abs (g ("eqmod=2 eqm2=6 eqm2f=400 eqlatt=10 eqband=1 eqlp=3000", 400)) < 0.1f, "lo que el equipo no tiene no actua");
      const auto d1 = run ({ "q", "qm2f=3000 qm2=-10 qdyn2=100" }, [] (float t) { return (std::fmod (t, 1.f) > 0.8f ? 0.3f : 0.01f) * sine (3000, t); }, 4); std::printf ("EQ DINAMICA 3 kHz: normal %.1f, cuando sobresale %.1f dB\n", tone (d1.l, 3000, 3.4f, 3.75f) + 40, tone (d1.l, 3000, 3.84f, 3.95f) + 10.46f); check (tone (d1.l, 3000, 3.4f, 3.75f) + 40 > tone (d1.l, 3000, 3.84f, 3.95f) + 10.46f + 3, "banda dinamica"); }
    { // Compresores: cuanto tarda en bajar 63 % y en volver
      const char* names[] = { "Limpio", "FET", "Optico", "Consola", "Valvulas", "VCA golpe", "Diodos", "Opto valv", "Multicar.", "Americano" }; float up[kCompKinds];
      for (int m = 0; m < kCompKinds; ++m)
      { ModelComp comp2; float full = 0; for (int i = 0; i < 48000; ++i) full = comp2.reduce (15, 4, 10, 300, 0, m, FS); comp2.reset(); int a = 0, b = 0; while (a < 48000 && comp2.reduce (15, 4, 10, 300, 0, m, FS) < 0.63f * full) ++a; for (int i = 0; i < 9600; ++i) full = comp2.reduce (15, 4, 10, 300, 0, m, FS); while (b < 480000 && comp2.reduce (-60, 4, 10, 300, 0, m, FS) > 0.37f * full) ++b;
        float at[3]; int k = 0; for (float over : { 3.f, 10.f, 25.f }) { ModelComp c3; for (int i = 0; i < 96000; ++i) at[k] = c3.reduce (over, 4, 10, 300, 0, m, FS); ++k; }
        up[m] = (float) a / 48; std::printf ("COMP %-9s baja en %.2f ms, vuelve en %.0f ms; con 3/10/25 dB de exceso quita %.1f / %.1f / %.1f\n", names[m], up[m], (float) b / 48, at[0], at[1], at[2]); }
      check (up[cmFet] < 1 && up[cmPunch] > 2 && up[cmOpto] > 5, "tiempos de los modelos"); ModelComp pushed; pushed.allIn = true; float p = 0; for (int i = 0; i < 48000; ++i) p = pushed.reduce (10, 4, 10, 100, 0, cmFet, FS); std::printf ("COMP FET con todos los botones y 10 dB de exceso quita %.1f\n", p); check (p > 11, "todos los botones");
      auto low = [] (const char* v) { const auto o = run ({ "K", v }, [] (float t) { return 0.7f * sine (50, t); }, 2); return rms (o.l, 1, 2); }; const float full = low ("cmod=9 cratio=4 comp=50"), deaf = low ("cmod=9 cratio=4 comp=50 cside=300"), none = low ("cmod=9 cratio=4 comp=50 cpar=0"); std::printf ("COMP 50 Hz: %.1f dB, ignorando graves %.1f, mezcla en 0 %.1f\n", full, deaf, none); check (deaf > full + 4 && std::abs (none - rms (run ({ "", "" }, [] (float t) { return 0.7f * sine (50, t); }, 2).l, 1, 2)) < 0.1f, "ignorar graves y mezcla"); }
    { // Reverb vintage: los 22 modos y las tres epocas
      const float room = rms (run ({ "R", "rmix=100 decay=2.5 pre=0" }, noise, 2).l, 1, 2);
      for (int m = 0; m < kVintageModes; ++m)
      { const std::string v = "rmix=100 decay=2.5 pre=0 rtype=7 lowcut=20 highcut=20000 rvmode=" + std::to_string (m); const auto n = run (Setup ("R", v.c_str()), noise, 2.5f), i = run (Setup ("R", v.c_str()), impulse, 3.5f), old = run (Setup ("R", (v + " rvera=0").c_str()), noise, 2.5f), now = run (Setup ("R", (v + " rvera=2").c_str()), noise, 2.5f);
        const double p = 0.5 * (peaky (i.l, 0.9f, 2.5f) + peaky (i.r, 0.9f, 2.5f)); auto top = [] (const Track& x) { float e = -200; for (float f : { 11500.f, 12500.f, 13500.f }) e = std::max (e, tone (x, f, 1, 2)); return e; };
        const float fall = rms (i.l, 0.5f, 0.8f) - rms (i.l, 1.5f, 1.8f), same = rms (n.l, 1, 2.5f) - rms (n.r, 1, 2.5f); std::printf ("VINTAGE %2d nivel %+.1f dB (70s %+.1f, actual %+.1f) resonancias %.2f, baja %.0f dB/s, 12 kHz 70s %.0f actual %.0f\n", m, rms (n.l, 1, 2) - room, rms (old.l, 1, 2) - room, rms (now.l, 1, 2) - room, p, fall, top (old.l), top (now.l));
        check (std::abs (rms (n.l, 1, 2) - room) < 3 && std::abs (same) < 2, "nivel del modo vintage"); check (m == 14 || (fall > 12 && fall < 60), "caida del modo vintage"); check (m == 14 || p < 4, "vintage metalica"); check (top (old.l) < top (now.l) - 8, "los 70 son mas oscuros"); }
      const auto big = run ({ "R", "rmix=100 decay=30 rtype=7 rvmode=9 rvera=0 size=100 rvbass=4" }, [] (float t) { return t < 4 ? 0.4f * rng.bi() : 0.f; }, 20); std::printf ("VINTAGE al maximo: 5 s %.0f, 18 s %.0f dB\n", rms (big.l, 4, 6), rms (big.l, 17, 19)); check (peak (big.l) < 4 && rms (big.l, 17, 19) < rms (big.l, 4, 6), "vintage estable"); }
    { // Efectos nuevos
      auto lev = [] (const char* on, const char* v, float amp) { float a = 0; Random r { 5 }; const auto o = run ({ on, v }, [&] (float) { return amp * r.bi(); }, 3); a = rms (o.l, 1, 3); return a; };
      const float qu = lev ("U", "udepth=100 uout=0", 0.01f) - lev ("", "", 0.01f), lo = lev ("U", "udepth=100 uout=0", 0.8f) - lev ("", "", 0.8f), off = lev ("U", "udepth=0 uout=0", 0.3f) - lev ("", "", 0.3f); std::printf ("EXPRIMIDOR al 100%%: lo flojo %+.1f dB, lo fuerte %+.1f; en 0 cambia %+.2f\n", qu, lo, off); check (qu > lo + 8 && std::abs (off) < 0.3f, "exprimidor");
      { const Signal in = [] (float t) { return voice (220, t) + 0.05f * sine (3100, t); }; const auto o = run ({ "L", "lwid=150" }, in, 2), d = run ({ "", "" }, in, 2); Track side (o.l), sum (o.l); for (size_t i = 0; i < side.size(); ++i) { side[i] = 0.5f * (o.l[i] - o.r[i]); sum[i] = 0.5f * (o.l[i] + o.r[i]) - d.l[i]; } std::printf ("ENSANCHADOR lados %.1f dB, diferencia al pasar a mono %.0f dB\n", rms (side, 0.5f, 2), rms (sum, 0.5f, 2)); check (rms (side, 0.5f, 2) > -35 && rms (sum, 0.5f, 2) < -100, "ensanchador"); }
      { auto g = [] (float hz, float amp) { return tone (run ({ "1", "airmid=30 airhigh=60 airout=0" }, [=] (float t) { return amp * sine (hz, t); }, 1).l, hz, 0.4f, 0.9f) - 20 * std::log10 (amp); }; std::printf ("AIRE flojo: 100 Hz %+.1f, 4 kHz %+.1f, 14 kHz %+.1f; fuerte a 14 kHz %+.1f dB\n", g (100, 0.005f), g (4000, 0.005f), g (14000, 0.005f), g (14000, 0.5f)); check (std::abs (g (100, 0.005f)) < 0.5f && g (14000, 0.005f) > 3 && g (14000, 0.5f) < g (14000, 0.005f) - 1, "aire"); }
      { const Signal in = [] (float t) { return 0.5f * voice (200, t) + (std::fmod (t, 1.f) > 0.7f ? 0.3f : 0.002f) * sine (8000, t); }; const auto o = run ({ "2", "" }, in, 3); const float ess = tone (o.l, 8000, 2.75f, 2.95f) - 20 * std::log10 (0.3f), calm = tone (o.l, 400, 2.75f, 2.95f) - tone (run ({ "", "" }, in, 3).l, 400, 2.75f, 2.95f); std::printf ("DE-ESSER ese %+.1f dB, voz %+.2f dB\n", ess, calm); check (ess < -4 && std::abs (calm) < 0.7f, "de-esser"); }
      { const Signal hits = [] (float t) { return (std::fmod (t, 1.f) < 0.5f ? 0.5f : 0.03f) * rng.bi(); }; auto spread = [&] (const char* on, const char* v) { const auto o = run ({ on, v }, hits, 4); return rms (o.l, 2.2f, 2.5f) - rms (o.l, 2.8f, 3); }; std::printf ("APLASTADOR diferencia fuerte-flojo %.1f -> %.1f dB, nivel %.1f\n", spread ("", ""), spread ("3", "crush=80"), lev ("3", "crush=80", 0.5f)); check (spread ("3", "crush=80") < spread ("", "") - 6, "aplastador"); }
      { const auto o = run ({ "Q", "grpit=12 grfb=0 grmix=100" }, [] (float t) { return 0.3f * sine (440, t); }, 3), z = run ({ "Q", "grfb=90 grmix=100 grpit=12" }, [] (float t) { return t < 2 ? 0.4f * rng.bi() : 0.f; }, 14); auto band = [&] (float f) { double e = 0; for (int d = -20; d <= 20; ++d) e += std::pow (10., 0.1 * tone (o.l, f + (float) d, 1, 3)); return 10 * std::log10 (e); }; std::printf ("CRISTALES 440 Hz sale a 880: %.1f dB (440 queda %.1f); al maximo 3 s %.0f, 13 s %.0f dB\n", band (880), band (440), rms (z.l, 2, 4), rms (z.l, 12, 14)); check (band (880) > band (440) + 10 && rms (z.l, 12, 14) < rms (z.l, 2, 4) - 6 && peak (z.l) < 4, "cristales"); }
      { auto src = [] (float t) { float v = 0; for (int k = 1; k < 30; ++k) { const float f = 150.f * (float) k; v += sine (f, t) * (0.02f + std::exp (-0.5f * std::pow ((f - 900) / 150, 2.f))); } return 0.1f * v; };
        auto spectrum = [] (const Track& x) { const int n = 32768; std::vector<double> re (n), im (n), p (n / 2); for (int i = 0; i < n; ++i) re[(size_t) i] = x[(size_t) (i + 40000)] * (0.5 - 0.5 * std::cos (6.283185307 * i / n)); fft (re, im); for (size_t k = 0; k < p.size(); ++k) p[k] = re[k] * re[k] + im[k] * im[k]; return p; };
        auto centre = [&] (const Track& x, float) { const auto p = spectrum (x); double e = 0, w = 0; for (int k = 34; k < 2700; ++k) { e += p[(size_t) k] * k; w += p[(size_t) k]; } return e / w * FS / 32768; };
        const auto n = run ({ "", "" }, src, 2), f = run ({ "I", "imode=1 isemi=0 iform=5" }, src, 2), up = run ({ "I", "imode=1 isemi=5 iform=0" }, src, 2); std::printf ("GARGANTA zona fuerte %.0f Hz; +5 garganta %.0f; +5 tono %.0f; nivel %.1f / %.1f / %.1f dB\n", centre (n.l, 150), centre (f.l, 150), centre (up.l, 200.2f), rms (n.l, 0.7f, 1.7f), rms (f.l, 0.7f, 1.7f), rms (up.l, 0.7f, 1.7f)); check (centre (f.l, 150) > centre (n.l, 150) * 1.15 && centre (up.l, 200.2f) < centre (n.l, 150) * 1.2, "garganta"); check (std::abs (rms (f.l, 0.7f, 1.7f) - rms (n.l, 0.7f, 1.7f)) < 3 && std::abs (rms (up.l, 0.7f, 1.7f) - rms (n.l, 0.7f, 1.7f)) < 3, "volumen de la garganta");
        const auto r = run ({ "I", "imode=2 irobot=45" }, [] (float t) { return voice (150 + 40 * t, t); }, 2); const auto p = spectrum (r.l); double in = 0, all = 0; for (int k = 34; k < 1400; ++k) { all += p[(size_t) k]; const double h = k * (double) FS / 32768 / 110; if (std::abs (h - std::round (h)) < 0.06) in += p[(size_t) k]; }
        std::printf ("ROBOT entra 190-230 Hz; en la escalera de 110 Hz esta el %.0f%% del sonido\n", 100 * in / all); check (in > 0.9 * all, "robot"); }
      { const char* names[] = { "Limpio", "Cinta", "Espacial", "Analogico", "Aceite", "Digital", "Primitivo" }; for (int k = 0; k < 7; ++k) { const std::string v = "dtime=300 dfb=90 dlevel=100 dcolor=100 ddif=50 dstyle=" + std::to_string (k); const auto o = run (Setup ("D", v.c_str()), [] (float t) { return t < 1 ? 0.4f * rng.bi() : 0.f; }, 14); std::printf ("DELAY %-9s 2 s %.0f, 13 s %.0f dB, pico %.2f\n", names[k], rms (o.l, 1.3f, 3), rms (o.l, 12, 14), peak (o.l)); check (peak (o.l) < 3 && rms (o.l, 12, 14) < rms (o.l, 1.3f, 3) - 3, "delay estable"); } }
      { std::printf ("SATURA nivel por tipo:"); for (int k = 0; k < 8; ++k) { const auto o = run (Setup ("S", ("sdrive=50 smix=100 stype=" + std::to_string (k)).c_str()), [] (float t) { return voice (150, t); }, 1); std::printf (" %.1f", rms (o.l, 0.4f, 1)); check (std::abs (rms (o.l, 0.4f, 1) + 13.7f) < 7 && peak (o.l) < 1.5f, "nivel de satura"); } std::printf (" (entra -13.7)\n"); }
      { auto real = [] (const char* v) { const auto o = run ({ "l", v }, [] (float t) { return 1.3f * std::sin (6.2831853f * std::fmod (12000.f * t, 1.f) + 0.7853982f); }, 1); return tone (o.l, 12000, 0.4f, 0.9f); }; std::printf ("LIMITADOR pico real con techo -1: sin la opcion %+.1f, con ella %+.1f dB\n", real ("lceil=-1"), real ("lceil=-1 ltrue=1")); check (real ("lceil=-1 ltrue=1") < -0.6f, "pico real"); }
      for (int k = 0; k < 4; ++k) { const auto o = run (Setup ("l", ("lgain=12 lceil=-1 lstyle=" + std::to_string (k)).c_str()), [] (float t) { return 0.8f * drum (t) + 0.5f * sine (55, t); }, 3); std::printf ("LIMITADOR estilo %d: nivel %.1f dB, pico %.2f dB\n", k, rms (o.l, 0.5f, 3), 20 * std::log10 (peak (o.l))); check (peak (o.l) <= 0.8914f, "techo del estilo"); } }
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
      auto base = EffectChain::defaults(); readValues ("", base); for (int i = 0; i < pOnReverb; ++i) if (s.v[(size_t) i] != base[(size_t) i]) check (kParams[i].module == m, p.name);
      const Signal in = [] (float t) { return voice (220, t) * (std::fmod (t, 1.f) < 0.7f ? 1.f : 0.f); }; const auto x = run (s, in, 2), d = run ({ "", "" }, in, 2); const float diff = rms (x.l, 0.5f, 2) - rms (d.l, 0.5f, 2);
      if (std::abs (diff) > 6 || peak (x.l) > 1) std::printf ("PRESET DE EFECTO %c %s: %+.1f dB, pico %.2f\n", p.module, p.name, diff, peak (x.l)); check (peak (x.l) < 1.6f, p.name); }
    for (int m = 0; m < kNumModules; ++m) if (m != mTune) check (count[m] >= 3, kModules[m].name);
    // Bateria: a buen volumen, y el paralelo conserva el golpe seco
    for (auto& p : getPresets()) if (std::strcmp (p.category, getPresets().back().category) == 0)
    { const Signal in = [] (float t) { return 0.8f * drum (t) + 0.004f * rng.bi(); }; const auto x = run (Setup (p.active, p.values, p.order), in, 3), d = run ({ "", "" }, in, 3); const float diff = rms (x.l, 0, 3) - rms (d.l, 0, 3);
      std::printf ("PRESET DE BATERIA %s: %+.1f dB, pico %.2f (entra %.2f)\n", p.name, diff, peak (x.l), peak (d.l)); check (peak (x.l) < 1.6f && diff < 7 && diff > -5, p.name); }
    { const Signal in = [] (float t) { return 0.8f * drum (t); }; const auto d = run ({ "", "" }, in, 3); for (auto& p : getModulePresets()) if (p.module == 'K' && p.group != nullptr && std::strstr (p.values, "cpdry=100") != nullptr)
      { const auto x = run (Setup ("K", p.values), in, 3); const float hit = rms (x.l, 0, 0.03f) - rms (d.l, 0, 0.03f), tail = rms (x.l, 0.12f, 0.2f) - rms (d.l, 0.12f, 0.2f); std::printf ("PARALELO %s: golpe %+.1f dB, cola %+.1f dB\n", p.name, hit, tail); check (hit > -1 && hit < 7 && tail > hit + 0.5f, p.name); } }

    for (auto& p : getMasterPresets())
    { const Signal in = [] (float t) { return 0.6f * drum (t) + 0.5f * voice (110, t) + 0.04f * rng.bi(); }; const auto x = run (Setup (p.active, p.values), in, 3), d = run ({ "", "" }, in, 3); const float diff = rms (x.l, 1, 3) - rms (d.l, 1, 3);
      std::printf ("PRESET DE MASTER %s: %+.1f dB, pico %.2f\n", p.name, diff, peak (x.l)); check (peak (x.l) < 1.3f && diff < 8 && diff > -12, p.name); }

    { Setup all { "RDCSEKGATXNWBMVFOPHZJIYULQ123sqkl", "" }; const auto t0 = std::chrono::steady_clock::now(); run (all, noise, 5); const auto t1 = std::chrono::steady_clock::now(); run ({ "R", "shimmer=50" }, noise, 5); const auto t2 = std::chrono::steady_clock::now();
      std::printf ("CONSUMO de un nucleo: todo encendido %.0f%%, solo reverb con shimmer %.0f%%\n", 20 * std::chrono::duration<double> (t1 - t0).count(), 20 * std::chrono::duration<double> (t2 - t1).count()); }
    std::printf ("%s (%d fallos)\n", failures == 0 ? "TODO BIEN" : "HAY FALLOS", failures);
    return failures == 0 ? 0 : 1;
}
