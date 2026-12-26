// Mide la voz cambiada, el vocoder, el talk box, los presets y la exportacion, y guarda capturas de la ventana
#include "../Source/Plugin.cpp"
#include <cstdio>
#include <future>
#include <thread>
using namespace hermes; using juce::String;
static int fallos = 0;
static void ver (bool ok, const String& que) { if (! ok) ++fallos; static const double t0 = juce::Time::getMillisecondCounterHiRes(); std::printf ("%s %s  [%.0f s]\n", ok ? "bien " : "FALLA", que.toRawUTF8(), (juce::Time::getMillisecondCounterHiRes() - t0) / 1000); std::fflush (stdout); }
static std::atomic<bool> acabado { false };
static void girar (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static void captura (juce::Component& c, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds()), o); }

// Voz inventada: golpes de garganta que pasan por tres resonancias, con consonantes entre medias
static juce::AudioBuffer<float> vozFalsa (double fs, double seg, double hz, bool silabas, double forma = 1, bool sola = false)
{
    juce::AudioBuffer<float> b (2, (int) (fs * seg)); juce::Random r (3); Biq f[3]; double fase = 0; static const double v[4][3] { { 730, 1090, 2440 }, { 300, 2200, 2900 }, { 450, 850, 2500 }, { 550, 1800, 2500 } }; int antes = -1;
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = i / fs; const int s = silabas ? (int) (t / 0.35) % 4 : 0; if (s != antes) { antes = s; for (int k = 0; k < 3; ++k) f[k].banda (v[s][k] * forma, sola ? 5 : 9, fs); } const double q = silabas ? std::fmod (t, 0.35) : 0.2; const bool calla = silabas && q > 0.23; const double nota = silabas ? hz * (1 + 0.12 * std::sin (t * 2.1)) : hz; fase += nota / fs; float golpe = 0; if (fase >= 1) { fase -= 1; golpe = 1; }
        const float ruido = r.nextFloat() * 2 - 1; float y = 0; if (q > 0.09) for (int k = 0; k < (sola ? 1 : 3); ++k) y += f[k].pasar (golpe * 14.f + ruido * 0.004f) * (k == 0 ? 1.f : 0.55f); else y = q > 0.02 && q < 0.075 ? ruido * 0.05f : 0; if (calla) y *= juce::jmax (0.f, 1.f - (float) (q - 0.23) * 200.f); b.setSample (0, i, y * 0.5f); b.setSample (1, i, y * 0.5f);
    }
    return b;
}
static double medirTono (const juce::AudioBuffer<float>& b, double fs, double de, double a)
{
    Cinta c; c.entera (b); Analizador n; n.preparar (fs); n.avanzar (c, true); std::vector<double> v; for (juce::int64 k = 0; k < c.cuantas; ++k) { const auto& m = c.marca (k); if (m.sonora && m.pos > de * fs && m.pos < a * fs) v.push_back (fs / m.periodo); } if (v.empty()) return 0; std::sort (v.begin(), v.end()); return v[v.size() / 2];
}
// Donde esta la resonancia: el centro de la energia, para que no dependa de donde caen los armonicos
static double resonancia (const juce::AudioBuffer<float>& b, double fs, double de, double desde, double hasta)
{
    double suma = 0, peso = 0; for (double f = desde; f < hasta; f *= 1.03) { Biq q; q.banda (f, 5, fs); double e = 0; for (int i = (int) (de * fs); i < (int) ((de + 0.7) * fs); ++i) { const float y = q.pasar (b.getSample (0, i)); e += y * y; } suma += e * e * std::log (f); peso += e * e; } return std::exp (suma / juce::jmax (1e-30, peso));
}
static GrabacionPtr hacer (const juce::AudioBuffer<float>& b, double fs) { auto g = std::make_shared<Grabacion>(); g->audio = b; g->sr = fs; g->nombre = "prueba"; g->dibujar(); g->comprimir(); return g; }
static juce::AudioBuffer<float> sacar (Procesador& p) { auto c = p.copia(); juce::AudioBuffer<float> o; c->rendir (o, {}); return o; }
static float rms (const juce::AudioBuffer<float>& b, double a, double z, double fs = 48000) { const int i = (int) (a * fs), n = juce::jmin (b.getNumSamples() - i, (int) ((z - a) * fs)); return n > 0 ? b.getRMSLevel (0, i, n) : 0; }
static double cents (double a, double b) { return 1200 * std::log2 (juce::jmax (1.0, a) / b); }

struct Cabezal : juce::AudioPlayHead { double t = 0; bool toca = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setTimeInSeconds (t); i.setBpm (120); i.setPpqPosition (t * 2); i.setIsPlaying (toca); return i; } };

int main (int, char** argv)
{
    // Si algo se queda atascado, se corta y se ve por donde iba
    std::thread ([] { for (int i = 0; i < 4800 && ! acabado; ++i) std::this_thread::sleep_for (std::chrono::milliseconds (100)); if (! acabado) { std::printf ("FALLA atascado despues de la linea anterior\n"); std::fflush (stdout); std::_Exit (3); } }).detach();
    juce::ScopedJuceInitialiser_GUI gui; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]); dir.createDirectory(); const double fs = 48000; auto hp = std::make_unique<Procesador>(); auto& p = *hp; p.prepareToPlay (fs, 480);
    const auto fija = vozFalsa (fs, 2, 130, false), habla = vozFalsa (fs, 4.2, 125, true); auto limpiar = [&] { for (int i = 0; i < kParams; ++i) p.poner (i, kDefs[i].def); };
    for (double hz : { 80.0, 130.0, 220.0, 440.0 }) { const double m = medirTono (vozFalsa (fs, 1.2, hz, false), fs, 0.3, 1.0); ver (std::abs (cents (m, hz)) < 15, "mide el tono de " + String (hz) + ": " + String (m, 2)); }

    p.ponerGrabacion (hacer (fija, fs));
    { const auto o = sacar (p); double d = 0, e = 0; for (int i = 24000; i < 72000; ++i) { const double a = fija.getSample (0, i), b = o.getSample (0, i); d += (a - b) * (a - b); e += a * a; } ver (d / e < 1e-3, "sin cambios la voz sale igual: " + String (10 * std::log10 (d / e + 1e-12), 1) + " dB de diferencia"); }
    p.ponerGrabacion (hacer (vozFalsa (fs, 2, 130, false, 1, true), fs)); const double f1 = resonancia (sacar (p), fs, 0.6, 300, 1800);
    for (float st : { -12.f, -5.f, 5.f, 12.f }) { limpiar(); p.poner (iTono, st); const auto o = sacar (p); const double m = medirTono (o, fs, 0.4, 1.6), quiere = 130 * std::pow (2.0, st / 12.0), r = resonancia (o, fs, 0.6, 300, 1800); ver (std::abs (cents (m, quiere)) < 25, "tono " + String (st) + ": " + String (m, 1) + " de " + String (quiere, 1)); ver (std::abs (cents (r, f1)) < 250, "el tono no mueve la formante: " + String (r, 0) + " y era " + String (f1, 0)); ver (std::abs (o.getNumSamples() / fs - 2) < 0.9, "misma duracion"); }
    for (float st : { -5.f, 5.f }) { limpiar(); p.poner (iFormante, st); const auto o = sacar (p); const double m = medirTono (o, fs, 0.4, 1.6), r = resonancia (o, fs, 0.6, 300, 1800); ver (std::abs (cents (m, 130)) < 25 && std::abs (cents (r, f1) - st * 100) < 260, "formante " + String (st) + ": tono " + String (m, 1) + ", resonancia " + String (r, 0) + " y era " + String (f1, 0)); }
    p.ponerGrabacion (hacer (habla, fs));
    auto dura = [&] (const juce::AudioBuffer<float>& o) { int z = o.getNumSamples() - 1; while (z > 0 && std::abs (o.getSample (0, z)) < 0.004f) --z; return z / fs; }; limpiar(); const double base = dura (sacar (p)); const double tonoBase = medirTono (sacar (p), fs, 0.2, 3.9);
    for (float v : { 50.f, 75.f, 150.f, 250.f }) { limpiar(); p.poner (iVeloc, v); const auto o = sacar (p); const double d = dura (o), m = medirTono (o, fs, 0.1, d); ver (std::abs (d / (base * 100 / v) - 1) < 0.05 && std::abs (cents (m, tonoBase)) < 60, "velocidad " + String (v) + " %: dura " + String (d, 2) + " s, tono " + String (m, 1) + " de " + String (tonoBase, 1)); }
    { limpiar(); p.poner (iCinta, 150); const double d = dura (sacar (p)); p.ponerGrabacion (hacer (fija, fs)); const double m = medirTono (sacar (p), fs, 0.2, 1.2); p.ponerGrabacion (hacer (habla, fs)); ver (std::abs (d / (base / 1.5) - 1) < 0.05 && std::abs (cents (m, 195)) < 25, "cinta 150 %: dura " + String (d, 2) + " s, tono " + String (m, 1) + " de 195"); }
    { limpiar(); p.poner (iModo, 1); p.poner (iRobotNota, 48); const double m = medirTono (sacar (p), fs, 0.2, 3.9); ver (std::abs (cents (m, aHz (48))) < 25, "robot en una sola nota: " + String (m, 1)); }

    // Vocoder y talk box: afinan donde se les pide y siguen las silabas
    auto silabas = [&] (const juce::AudioBuffer<float>& o) { double a = 0, b = 0; for (int s = 1; s < 11; ++s) { a += rms (o, s * 0.35 + 0.12, s * 0.35 + 0.22); b += rms (o, s * 0.35 + 0.305, s * 0.35 + 0.345); } return b / juce::jmax (1e-9, a); };
    for (int q : { (int) iLVoc, (int) iLTalk })
    {
        const String n = q == iLVoc ? "vocoder" : "talk box"; limpiar(); p.poner (iLVoz, -60); p.poner (q, 0); p.poner (iNModo, 2); p.poner (iNAcorde, 0); p.poner (iNTono, 9); p.poner (iVSub, 0); p.poner (iTOctava, 0); p.poner (iTVib, 0); p.poner (iVDet, 0); p.poner (iVDoble, 0); p.poner (iVCoro, 0); p.poner (iTCoro, 0); p.poner (iTAncho, 0);
        const auto o = sacar (p); const double m = medirTono (o, fs, 0.3, 3.9), quiere = q == iLVoc ? 220 : 440, mira = juce::jmin (std::abs (cents (m, quiere)), std::abs (cents (m, quiere / 2))); ver (mira < 30, n + " en su nota: " + String (m, 1)); ver (rms (o, 0.5, 3.8) > rms (habla, 0.5, 3.8) * 0.5f && rms (o, 0.5, 3.8) < rms (habla, 0.5, 3.8) * 2.f, n + " al volumen de la voz: " + String (rms (o, 0.5, 3.8), 3) + " y " + String (rms (habla, 0.5, 3.8), 3)); ver (silabas (o) < 0.45, n + " calla entre silabas: " + String (silabas (o), 2));
        p.ponerGrabacion (hacer (vozFalsa (fs, 1.6, 125, false, 1.0, true), fs)); const double r1 = resonancia (sacar (p), fs, 0.6, 250, 1800); p.ponerGrabacion (hacer (vozFalsa (fs, 1.6, 125, false, 0.62, true), fs)); const double r2 = resonancia (sacar (p), fs, 0.6, 250, 1800); ver (r2 < r1 * 0.85, n + " dice las vocales: " + String (r1, 0) + " y " + String (r2, 0)); p.ponerGrabacion (hacer (habla, fs));
    }
    { limpiar(); p.poner (iLVoz, -60); p.poner (iLVoc, 0); p.poner (iNModo, 0); const auto callado = sacar (p); ver (rms (callado, 0.5, 3.8) < rms (habla, 0.5, 3.8) * 0.5f, "vocoder sin teclas no canta"); p.tocar (true); p.grabaNotas = true; juce::AudioBuffer<float> b (2, 480); for (int i = 0; i < 300; ++i) { juce::MidiBuffer m; if (i == 30) m.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0); if (i == 250) m.addEvent (juce::MidiMessage::noteOff (1, 57), 0); b.clear(); p.processBlock (b, m); } p.grabaNotas = false; p.tocar (false); { juce::MidiBuffer m; p.processBlock (b, m); } ver (p.notasGrabadas().size() == 2, "se guardan las notas tocadas"); const auto o = sacar (p); ver (rms (o, 0.5, 2.3) > rms (callado, 0.5, 2.3) * 1.5f, "las notas salen al exportar"); }

    // Todos los presets: sanos, a buen volumen y sin quedarse sonando
    String niveles; juce::StringArray raros; p.borrarNotas(); std::vector<std::unique_ptr<Procesador>> cs; for (int k = 0; k < (int) presets().size(); ++k) { p.ponerPreset (k); cs.push_back (p.copia()); cs.back()->tecladoFijo (57); }
    std::vector<juce::AudioBuffer<float>> os (cs.size()); { std::atomic<size_t> turno { 0 }; std::vector<std::thread> h; for (int t = 0; t < 4; ++t) h.emplace_back ([&] { for (size_t k; (k = turno++) < cs.size();) cs[k]->rendir (os[k], {}); }); for (auto& t : h) t.join(); }
    for (int k = 0; k < (int) presets().size(); ++k)
    {
        const auto& q = presets()[(size_t) k]; auto& o = os[(size_t) k]; const float r = juce::Decibels::gainToDecibels (o.getRMSLevel (0, 0, (int) (fs * 4)) / habla.getRMSLevel (0, 0, (int) (fs * 4))), pico = o.getMagnitude (0, o.getNumSamples()); niveles << hermes::tx (q.nombre) << " " << String (r, 1) << "/" << String (pico, 2) << ", "; if (! std::isfinite (r) || r < -9 || r > 12 || pico > 1.f) raros.add (hermes::tx (q.nombre) + " " + String (r, 1));
    }
    std::printf ("niveles %s\n", niveles.toRawUTF8()); ver (raros.isEmpty(), "los " + String ((int) presets().size()) + " presets suenan bien de volumen: " + raros.joinIntoString (", "));

    { // En directo, con otro tamano de bloque y otra frecuencia
      auto q = std::make_unique<Procesador>(); q->prepareToPlay (44100, 333); const auto x = vozFalsa (44100, 2.4, 140, false); juce::AudioBuffer<float> o (2, x.getNumSamples()), b (2, 333); juce::MidiBuffer m; q->poner (iTono, 7); for (int i = 0; i + 333 <= x.getNumSamples(); i += 333) { for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, x, c, i, 333); q->processBlock (b, m); for (int c = 0; c < 2; ++c) o.copyFrom (c, i, b, c, 0, 333); } const double t = medirTono (o, 44100, 0.6, 2.2), quiere = 140 * std::pow (2.0, 7 / 12.0); ver (std::abs (cents (t, quiere)) < 25, "en directo a 44100: " + String (t, 1) + " de " + String (quiere, 1)); ver (q->getLatencySamples() > 0, "avisa de su retraso al DAW");
      q->poner (iTono, 0); q->prepareToPlay (44100, 333); for (int i = 0; i + 333 <= x.getNumSamples(); i += 333) { for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, x, c, i, 333); q->processBlock (b, m); for (int c = 0; c < 2; ++c) o.copyFrom (c, i, b, c, 0, 333); } double d = 0, e = 0; const int l = q->getLatencySamples(); for (int i = 44100; i < 88200; ++i) { const double a = x.getSample (0, i - l), y = o.getSample (0, i); d += (a - y) * (a - y); e += a * a; } ver (d / e < 0.02, "en directo sin cambios sale igual: " + String (10 * std::log10 (d / e + 1e-12), 1) + " dB"); }
    { // Siguiendo la cancion del DAW, desde la mitad
      auto q = std::make_unique<Procesador>(); q->prepareToPlay (fs, 480); q->ponerGrabacion (hacer (habla, fs)); q->sigue = true; Cabezal c; c.t = 1; q->setPlayHead (&c); juce::AudioBuffer<float> b (2, 480), o (2, 96000); juce::MidiBuffer m; for (int i = 0; i < 200; ++i) { b.clear(); q->processBlock (b, m); c.t += 0.01; for (int k = 0; k < 2; ++k) o.copyFrom (k, i * 480, b, k, 0, 480); } double xy = 0, xx = 0, yy = 0; const int l = q->getLatencySamples(); for (int i = 24000; i < 90000; ++i) { const double a = habla.getSample (0, 48000 + i - l), y = o.getSample (0, i); xy += a * y; xx += a * a; yy += y * y; } ver (xy / std::sqrt (xx * yy) > 0.97, "sigue la cancion en su sitio: " + String (xy / std::sqrt (xx * yy), 3)); q->setPlayHead (nullptr); }
    { // Grabar
      auto q = std::make_unique<Procesador>(); q->prepareToPlay (fs, 480); q->empezarToma(); juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m; for (int i = 0; i < 200; ++i) { for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, habla, c, i * 480, 480); q->processBlock (b, m); } ver (q->terminarToma() && std::abs (q->grabacion()->segundos() - 2) < 0.02, "grabar una toma"); q->empezarToma(); for (int i = 0; i < 100; ++i) { b.clear(); q->processBlock (b, m); } ver (! q->terminarToma() && q->grabacion() != nullptr, "una toma en silencio no borra la anterior"); }
    { p.ponerPreset (0); juce::MemoryBlock d; p.getStateInformation (d); auto q = std::make_unique<Procesador>(); q->prepareToPlay (fs, 480); q->setStateInformation (d.getData(), (int) d.getSize()); ver (std::abs (q->valor (iTono) + 5) < 0.01f && q->grabacion() != nullptr && std::abs (q->grabacion()->segundos() - 4.2) < 0.01, "guardar y recuperar todo"); q->setStateInformation ("basura", 6); ver (q->grabacion() != nullptr, "un proyecto roto no rompe nada"); }
    { // Exportar en cada formato y volver a abrirlo
      p.ponerPreset (0); const auto o = sacar (p); for (auto& t : exportar::tipos()) { const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("hermes-prueba." + t); f.deleteFile(); String error; const bool ok = exportar::guardar (f, o, fs, error); auto q = std::make_unique<Procesador>(); q->prepareToPlay (fs, 480); const bool abre = q->cargar (f); const double s = abre ? q->grabacion()->segundos() : 0; ver (ok && abre && std::abs (s - o.getNumSamples() / fs) < 0.15 && std::abs (q->grabacion()->audio.getRMSLevel (0, 0, (int) (3 * fs)) / o.getRMSLevel (0, 0, (int) (3 * fs)) - 1) < 0.1f, "exportar en " + t + ": " + String (f.getSize() / 1024) + " KB, " + String (s, 2) + " s " + error); f.deleteFile(); }
      String error; const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("hermes-96.mp3"); ver (exportar::guardar (f, o, 96000, error), "MP3 desde 96000"); f.deleteFile(); }
    { // Ventana
      esPrograma() = true; auto q = std::make_unique<Procesador>(); q->prepareToPlay (fs, 480); Contenido v (*q); girar (200); captura (v, dir.getChildFile ("5_vacio.png")); q->ponerGrabacion (hacer (habla, fs)); q->ponerPreset (0); q->irA (1.4); juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m; auto foto = [&] (const char* n) { std::printf ("captura %s\n", n); std::fflush (stdout); q->tocar (true); for (int i = 0; i < 40; ++i) { b.clear(); q->processBlock (b, m); } girar (120); captura (v, dir.getChildFile (n)); }; foto ("1_voz.png"); v.ver (1); foto ("2_vocoder.png"); v.ver (2); foto ("3_talkbox.png"); v.ver (3); foto ("4_efectos.png"); q->tocar (false);
      const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("hermes-ventana.mp3"); f.deleteFile(); v.probarExportar (f); for (int i = 0; i < 400 && v.exportando(); ++i) girar (50); ver (f.existsAsFile() && ! v.exportando(), "exportar desde la ventana"); v.ver (0); girar (100); captura (v, dir.getChildFile ("6_exportado.png")); f.deleteFile(); esPrograma() = false; }
    { // Cuanto trabaja el procesador con todo encendido
      limpiar(); p.poner (iLVoc, 0); p.poner (iLTalk, 0); p.poner (iCNivel, 80); p.poner (iCVoces, 8); p.poner (iDoble, 50); p.poner (iAbajo, 50); p.poner (iRMix, 40); p.poner (iVUnison, 7); p.poner (iVBandas, 40); auto c = p.copia(); juce::AudioBuffer<float> o; const auto t = juce::Time::getMillisecondCounterHiRes(); c->rendir (o, {}); const double s = (juce::Time::getMillisecondCounterHiRes() - t) / 1000; 
#ifdef __SANITIZE_ADDRESS__
      const double tope = 20; // aqui se busca memoria mal usada; este compilado va mucho mas lento y la velocidad se mide en la otra prueba
#else
      const double tope = 0.5;
#endif
      ver (s < o.getNumSamples() / fs * tope, "todo encendido usa el " + String (100 * s / (o.getNumSamples() / fs), 1) + " % de un nucleo"); }
    acabado = true; std::printf ("%s (%d fallos)\n", fallos ? "HAY FALLOS" : "TODO BIEN", fallos); return fallos ? 1 : 0;
}
