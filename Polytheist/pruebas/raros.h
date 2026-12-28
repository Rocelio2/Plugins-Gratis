// Medidas de los efectos raros y de la pedalera. Lo incluye medir.cpp.
#pragma once

// Una guitarra de mentira: cuerdas pulsadas con ruido filtrado, un acorde y luego notas sueltas; al final, silencio
static const Track& guitar()
{
    static const Track all = []
    {
        Track out ((size_t) (6.f * FS), 0.f);
        Random r { 99 };
        auto pluck = [&] (float at, float midi, float level)
        {
            const float hz = 440.f * std::pow (2.f, (midi - 69.f) / 12.f), exact = FS / hz - 0.5f;
            const int n = (int) exact; const float part = exact - (float) n;
            Track ring ((size_t) n + 1, 0.f);
            float soft = 0.f;
            for (auto& v : ring) { soft += 0.45f * (r.bi() - soft); v = soft; }
            float last = 0.f; size_t p = 0;
            for (size_t i = (size_t) (at * FS); i < out.size() && (float) i < 4.6f * FS; ++i)
            {
                const size_t next = (p + 1) % ring.size();
                const float now = ring[p] + part * (ring[next] - ring[p]), v = 0.9965f * 0.5f * (now + last);
                last = now; ring[p] = v; p = next;
                out[i] += level * v;
            }
        };
        for (int k = 0; k < 6; ++k) { static const float chord[] = { 40, 47, 52, 56, 59, 64 }; pluck (0.02f + 0.012f * (float) k, chord[k], 0.5f); }
        for (int k = 0; k < 4; ++k) { static const float line[] = { 52, 55, 57, 59 }; pluck (2.f + 0.6f * (float) k, line[k], 0.9f); }
        const float top = peak (out);
        for (float& v : out) v *= 0.4f / top;
        return out;
    }();
    return all;
}
static float playGuitar (float t) { const auto& g = guitar(); const size_t i = (size_t) (t * FS + 0.5f); return i < g.size() ? g[i] : 0.f; }
static float centre (const Track& x, float at)
{
    std::vector<double> re (32768), im (32768);
    for (size_t i = 0; i < re.size(); ++i) re[i] = x[(size_t) (at * FS) + i] * (0.5 - 0.5 * std::cos (6.283185307 * (double) i / 32768.));
    fft (re, im);
    double a = 0, b = 0; for (size_t k = 20; k < 12000; ++k) { const double e = re[k] * re[k] + im[k] * im[k]; a += e * (double) k; b += e; }
    return (float) (a / b * FS / 32768.);
}

static void rareEffects()
{
    const auto dry = run ({ "", "" }, playGuitar, 6);
    const float base = rms (dry.l, 0.1f, 4.4f);
    for (const auto& p : getModulePresets())
    {
        if (std::strchr ("456789", p.module) == nullptr) continue;
        const char active[] = { p.module, 0 };
        const auto x = run ({ active, p.values }, playGuitar, 6);
        const auto quiet = run ({ active, p.values }, [] (float) { return 0.f; }, 1);
        const float level = rms (x.l, 0.1f, 4.4f) - base;
        std::printf ("RARO %c %-34s nivel %+5.1f dB, pico %.2f, silencio %.0f dB\n", p.module, p.name, level, peak (x.l), rms (quiet.l, 0.2f, 1));
        check (peak (x.l) < 1.6f && peak (x.r) < 1.6f, "se dispara"); check (level > -14 && level < 6, "nivel fuera de sitio"); check (rms (quiet.l, 0.2f, 1) < -90, "suena sin nada");
    }
    for (int m = 0; m < Spectral::kModes; ++m) for (const char* extra : { "", " eshold=1", " esamt=100", " esamt=0" })
    { const auto x = run ({ "5", ("esmode=" + std::to_string (m) + extra).c_str() }, playGuitar, 5);
      if (*extra == 0 || rms (x.l, 0.3f, 4) - base > 7) std::printf ("ESPECTRO modo %d%s: nivel %+.1f dB, pico %.2f\n", m, extra, rms (x.l, 0.3f, 4) - base, peak (x.l)); check (peak (x.l) < 1.8f, "el espectro se dispara"); }
    { // La garganta no mueve la nota, y sin cambios no toca el sonido
      const Signal in = [] (float t) { return voice (150, t); };
      const auto a = run ({ "4", "thform=-7" }, in, 2), b = run ({ "4", "thform=7" }, in, 2), c = run ({ "4", "thform=0 thchar=100" }, in, 2), d = run ({ "", "" }, in, 2);
      const int late = Slices::sizeFor (FS) - 1; float worst = 0; for (size_t i = 24000; i < 90000; ++i) worst = std::max (worst, std::abs (c.l[i] - d.l[i - (size_t) late]));
      std::printf ("GARGANTA nota %.2f y %.2f Hz (150), centro %.0f / %.0f / %.0f Hz, sin cambio %.4f\n", pitch (a.l, 0.5f, 1.9f), pitch (b.l, 0.5f, 1.9f), centre (a.l, 0.6f), centre (d.l, 0.6f), centre (b.l, 0.6f), worst);
      check (std::abs (tone (a.l, 150, 0.5f, 1.8f)) < 60 && centre (a.l, 0.6f) < centre (d.l, 0.6f) && centre (b.l, 0.6f) > centre (d.l, 0.6f), "la garganta no cambia"); check (worst < 0.02f, "sin cambios debe ser transparente"); }
    { // El original sale retrasado lo mismo que dice el plugin
      const auto x = run ({ "4", "thdry=100 thmix=0" }, [] (float t) { return t == 0.f ? 1.f : 0.f; }, 0.3f); int at = 0; for (size_t i = 0; i < x.l.size(); ++i) if (std::abs (x.l[i]) > std::abs (x.l[(size_t) at])) at = (int) i;
      EffectChain c; auto v = EffectChain::defaults(); v[pOnThroat] = 1.f; v[pOnReverb] = 0.f; c.setParams (v); c.prepare (FS); std::printf ("RETRASO medido %d, dicho %d\n", at, c.latency()); check (at == c.latency(), "retraso mal dicho"); }
    { const Signal in = [] (float t) { return 0.3f * sine (1000, t); };
      const auto up = run ({ "6", "frhz=430 frdry=0 frmix=100" }, in, 2), down = run ({ "6", "frmode=1 frhz=430 frdry=0 frmix=100" }, in, 2);
      std::printf ("FRECUENCIAS subir: 1430 %.0f, 570 %.0f; bajar: 1430 %.0f, 570 %.0f dB\n", tone (up.l, 1430, 0.5f, 1.5f), tone (up.l, 570, 0.5f, 1.5f), tone (down.l, 1430, 0.5f, 1.5f), tone (down.l, 570, 0.5f, 1.5f));
      check (tone (up.l, 1430, 0.5f, 1.5f) > tone (up.l, 570, 0.5f, 1.5f) + 35 && tone (down.l, 570, 0.5f, 1.5f) > tone (down.l, 1430, 0.5f, 1.5f) + 35, "los hercios van al reves"); }
    { // Notas y golpes separados
      const Signal in = [] (float t) { return 0.2f * sine (440, t) + (std::fmod (t, 0.5f) < 0.004f ? 0.5f * rng.bi() : 0.f); };
      const auto n = run ({ "5", "esmode=5 esamt=100" }, in, 3), h = run ({ "5", "esmode=6 esamt=100" }, in, 3); std::printf ("SEPARAR: la nota queda a %.1f dB en Notas y a %.1f dB en Golpes\n", tone (n.l, 440, 1, 2.8f), tone (h.l, 440, 1, 2.8f)); check (tone (n.l, 440, 1, 2.8f) > tone (h.l, 440, 1, 2.8f) + 15, "separar notas y golpes"); }
    for (int t = 0; t < Resonator::kTypes; ++t)
    { const auto x = run ({ "7", ("ronote=45 rochord=0 rowid=0 rotime=2 rodry=0 romix=100 rotype=" + std::to_string (t)).c_str() }, [] (float t2) { return t2 < 0.05f ? 0.4f * rng.bi() : 0.f; }, 3);
      float best = -200, at = 0; for (float hz = 90; hz < 135; hz += 0.25f) if (const float v = tone (x.l, hz, 0.1f, 1.f); v > best) { best = v; at = hz; }
      std::printf ("RESONADOR %d: lo mas fuerte cerca de La en %.2f Hz (110)\n", t, at); if (t != Resonator::kBell) check (std::abs (at - 110) < 1.2f, "resonador desafinado"); }
    { const auto x = run ({ "9", "glprob=0" }, playGuitar, 3); float d = 0; for (size_t i = 10; i < x.l.size(); ++i) d = std::max (d, std::abs (x.l[i] - dry.l[i - 1])); float e = 0; for (size_t i = 10; i < x.l.size(); ++i) e = std::max (e, std::abs (x.l[i] - dry.l[i])); std::printf ("GLITCH sin travesuras: %.4f\n", std::min (d, e)); check (std::min (d, e) < 1e-3f, "glitch a 0 no debe cambiar nada"); }
}

static std::string onePedal (int type, int knob = -1, float v = 0)
{
    std::string s = "pd1t=" + std::to_string (type);
    for (int k = 0; k < kPedalKnobs; ++k) s += std::string (" pd1") + "abcd"[k] + "=" + std::to_string (k == knob ? v : kPedals[type].def[k]);
    return s;
}
static void pedals()
{
    const auto dry = run ({ "", "" }, playGuitar, 6);
    const float base = rms (dry.l, 0.1f, 4.4f);
    for (int t = 1; t < kPedalTypes; ++t)
    {
        const auto x = run ({ "", onePedal (t).c_str() }, playGuitar, 6);
        const auto quiet = run ({ "", onePedal (t).c_str() }, [] (float) { return 0.f; }, 1);
        const float level = rms (x.l, 0.1f, 4.4f) - base;
        std::printf ("PEDAL %2d %-22s nivel %+5.1f dB, pico %.2f, centro %.0f Hz, silencio %.0f dB\n", t, kPedals[t].name, level, peak (x.l), centre (x.l, 0.3f), rms (quiet.l, 0.2f, 1));
        check (peak (x.l) < 1.6f && peak (x.r) < 1.6f, "el pedal se dispara"); check (level > -6 && level < 6, "nivel del pedal fuera de sitio"); check (rms (quiet.l, 0.2f, 1) < -90, "el pedal suena sin nada");
        for (int k = 0; k < kPedalKnobs; ++k) for (float v : { 0.f, 100.f })
        { const auto y = run ({ "", onePedal (t, k, v).c_str() }, playGuitar, 3); if (! (peak (y.l) < 4.f)) std::printf ("  perilla %d a %.0f: pico %.2f\n", k + 1, v, peak (y.l)); check (peak (y.l) < 4.f, "una perilla al extremo se dispara"); }
    }
    for (const auto& p : getBoardPresets())
    {
        PedalBoard::Slots s; check (readBoard (p.pedals, s), p.name);
        std::string text; for (int i = 0; i < kPedalSlots; ++i) { text += "pd" + std::to_string (i + 1) + "t=" + std::to_string (s[(size_t) i].type) + " "; for (int k = 0; k < 4; ++k) text += "pd" + std::to_string (i + 1) + "abcd"[k] + "=" + std::to_string (s[(size_t) i].knob[(size_t) k]) + " "; }
        text.pop_back();
        const auto x = run ({ "", text.c_str() }, playGuitar, 6);
        std::printf ("PEDALERA %-26s nivel %+5.1f dB, pico %.2f\n", p.name, rms (x.l, 0.1f, 4.4f) - base, peak (x.l));
        check (peak (x.l) < 2.f, "la pedalera se dispara"); check (std::abs (rms (x.l, 0.1f, 4.4f) - base) < 8, "nivel de la pedalera");
    }
    const Signal note = [] (float t) { return t < 2.5f ? voice (165, t) : 0.f; };
    auto has = [&] (const std::string& s, float hz) { const auto x = run ({ "", s.c_str() }, note, 3); return tone (x.l, hz, 1, 2.3f); };
    std::printf ("OCTAVADOR 82.5 Hz: %.0f dB; LATIGO 330 Hz: %.0f dB; REALIMENTACION 330 Hz: %.0f sobre %.0f dB\n", has ("pd1t=25 pd1a=100 pd1b=0 pd1c=0 pd1d=50", 82.5f), has ("pd1t=27 pd1a=100 pd1b=85 pd1c=0 pd1d=0", 330.f), has ("pd1t=36 pd1a=100 pd1b=25 pd1c=10 pd1d=50", 330.f), has ("pd1t=16", 330.f));
    check (has ("pd1t=25 pd1a=100 pd1b=0 pd1c=0 pd1d=50", 82.5f) > -24, "el octavador no baja la octava"); check (has ("pd1t=27 pd1a=100 pd1b=85 pd1c=0 pd1d=0", 330.f) > -24, "el latigo no sube la octava");
    { // Pisar un pedal en mitad de una nota no chasquea, y apagarlo devuelve el sonido limpio
      const auto x = run ({ "", onePedal (pdDriveSoft).c_str() }, [] (float t) { return 0.2f * sine (200, t); }, 2, FS, [] (EffectChain& c, int i) { if (i == 48000) { auto v = EffectChain::defaults(); v[pOnReverb] = 0.f; v[pPd1T] = (float) pdDriveSoft; v[pPd1On] = 0.f; c.setParams (v); } });
      float jump = 0; for (size_t i = 47000; i < 60000; ++i) jump = std::max (jump, std::abs (x.l[i] - x.l[i - 1])); float left = 0; for (size_t i = 80000; i < 90000; ++i) left = std::max (left, std::abs (x.l[i] - 0.2f * sine (200, (float) i / FS)));
      std::printf ("PISAR EL PEDAL: salto %.3f, al apagar queda %.5f\n", jump, left); check (jump < 0.06f && left < 0.001f, "al pisar chasquea"); }
    { const auto t0 = std::chrono::steady_clock::now(); run ({ "456789", "pd1t=42 pd2t=33 pd3t=38 pd4t=29 pd5t=26 pd6t=17 pd7t=28 pd8t=36" }, playGuitar, 5); const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); std::printf ("CARGA con seis efectos raros y ocho pedales: %.0f %% de un nucleo\n", s * 20); check (s < 3.5, "gasta demasiado"); }
}
