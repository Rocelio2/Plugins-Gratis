// Mide los sonidos y el secuenciador, prueba la ventana y guarda capturas.
#include "../Source/Plugin.cpp"
#include <cstdio>
using namespace hefesto;
static int fallos = 0;
static void ver (bool ok, const juce::String& que) { if (! ok) ++fallos; std::printf ("%s %s\n", ok ? "bien " : "FALLA", que.toRawUTF8()); }

struct Cabeza : juce::AudioPlayHead
{
    double ppq = 0, bpm = 120; bool toca = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setPpqPosition (ppq); i.setBpm (bpm); i.setIsPlaying (toca); return i; }
};
static juce::AudioBuffer<float> correr (Procesador& p, float seg, juce::MidiBuffer primero = {}, Cabeza* c = nullptr)
{
    const int n = (int) (seg * 48000) / 480; juce::AudioBuffer<float> todo (2, n * 480), b (2, 480);
    for (int i = 0; i < n; ++i) { juce::MidiBuffer m; if (i == 0) m = primero; p.processBlock (b, m); if (c) c->ppq += 480 * c->bpm / 60 / 48000; for (int k = 0; k < 2; ++k) todo.copyFrom (k, i * 480, b, k, 0, 480); }
    return todo;
}
static float rms (const juce::AudioBuffer<float>& b, float a, float z) { return b.getRMSLevel (0, (int) (a * 48000), (int) ((z - a) * 48000)); }
static void captura (juce::Component& c, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds()), o); }

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]); dir.createDirectory();
    auto hp = std::make_unique<Procesador>(); auto& p = *hp; p.prepareToPlay (48000, 480);
    auto nota = [] (int n) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0); return m; };
    juce::StringArray raros;
    for (auto& s : sonidos())
    {
        p.reset(); p.ponerSonido (0, s); const auto b = correr (p, 9, nota (kNotaPad)); const float pico = b.getMagnitude (0, b.getNumSamples()), cola = rms (b, 8.8f, 9.f);
        std::printf ("  %-22s pico %.2f  rms %.3f\n", s.nombre, pico, rms (b, 0, 0.2f));
        if (! std::isfinite (pico) || pico < 0.06f || pico > 1.001f || cola > 0.003f) raros.add (tx (s.nombre) + " " + juce::String (pico) + "/" + juce::String (cola));
    }
    ver (raros.isEmpty(), "los " + juce::String (sonidos().size()) + " sonidos suenan y se apagan: " + raros.joinIntoString (", "));
    { p.reset(); p.ponerSonido (0, "Kick Pop"); p.poner ("p1nivel", -6); const float a = rms (correr (p, 0.4f, nota (36)), 0, 0.3f); p.reset(); p.poner ("p1nivel", -18); const float b = rms (correr (p, 0.4f, nota (36)), 0, 0.3f); ver (std::abs (b / a - 0.251f) < 0.02f, "el volumen de la pista baja 12 dB: " + juce::String (b / a)); p.ponerSonido (0, "Kick House"); ver (std::abs (p.valor (0, aNivel) + 18) < 0.1f, "cambiar de sonido no toca el volumen de la pista"); p.reset(); p.poner ("p1nivel", -40); ver (rms (correr (p, 0.4f, nota (36)), 0, 0.3f) < 1e-5f, "abajo del todo, mudo"); p.poner ("p1nivel", 0); }
    { p.ponerSonido (0, "Kick Reguetón"); const float t = p.valor (0, aTono); int raras = 0; for (int i = 0; i < 40; ++i) { p.ponerSonido (0, "Kick Reguetón"); p.variar (0); p.reset(); const auto b = correr (p, 1, nota (36)); const float m = b.getMagnitude (0, b.getNumSamples()); if (! std::isfinite (m) || m < 0.06f || m > 1.001f) ++raras; } ver (raras == 0 && p.valor (0, aTono) != t, "40 variaciones suenan bien"); }
    { p.ponerSonido (0, "Kick Reguetón"); juce::MemoryBlock m; p.getStateInformation (m); auto v = juce::ValueTree::readFromData (m.getData(), m.getSize()); auto a = v.getChildWithName ("Hefesto"); for (int i = a.getNumChildren(); --i >= 0;) { const auto k = a.getChild (i)["id"].toString(); for (int q = aCuerpo; q < kAjustes; ++q) if (k.endsWith (kDefs[q].id)) { a.removeChild (i, nullptr); break; } } juce::MemoryOutputStream o; v.writeToStream (o); p.setStateInformation (o.getData(), (int) o.getDataSize()); ver (p.valor (0, aMadera) == 0 && std::abs (p.valor (0, aClicTono) - 1500) < 1 && p.valor (0, aNivel) == 0, "un proyecto antiguo suena como antes"); }
    { p.reset(); p.ponerSonido (0, "Kick House"); p.poner ("p1paralela", 0); const float a = rms (correr (p, 0.5f, nota (36)), 0.1f, 0.3f); p.reset(); p.poner ("p1paralela", 60); const float b = rms (correr (p, 0.5f, nota (36)), 0.1f, 0.3f); ver (b > a * 1.3f, "la compresión paralela levanta el cuerpo"); }
    { p.reset(); p.ponerSonido (1, "Caja 80s enorme"); p.poner ("corte", 260); const auto a = correr (p, 1.5f, nota (37)); p.reset(); p.poner ("p2reverb", 0); const auto s = correr (p, 1.5f, nota (37));
      ver (rms (a, 0.15f, 0.25f) > rms (s, 0.15f, 0.25f) * 1.3f && rms (a, 0.6f, 0.8f) < rms (a, 0.15f, 0.25f) * 0.03f, "la reverb 80s llena y luego se corta"); }
    { // El secuenciador sigue a la cancion y cae en su sitio
      p.reset(); p.ponerKit (1); for (int s = 1; s < kPads; ++s) for (auto& x : p.pasos[0][(size_t) s]) x = 0; p.poner ("swing", 0);
      Cabeza c; p.setPlayHead (&c); const auto b = correr (p, 2, {}, &c); p.setPlayHead (nullptr); p.poner ("modo", 1); p.reset(); const auto solo = correr (p, 0.5f, nota (36)); p.poner ("modo", 0); p.setPlayHead (&c);
      // Cada golpe tiene que ser el bombo suelto, en su sitio y sin nada mas entre medias
      bool bien = true; juce::String restos; for (int g = 0; g < 4; ++g) { double sb = 0, ss = 0, bb = 0; for (int i = 0; i < 23500; ++i) { const double x = solo.getSample (0, i), y = b.getSample (0, g * 24000 + i); sb += x * y; ss += x * x; bb += y * y; } const double resto = std::sqrt (juce::jmax (0.0, 1.0 - sb * sb / juce::jmax (1e-9, ss * bb))); restos << " " << juce::String (resto, 3); bien = bien && bb > 1 && resto < 0.3; } ver (bien, "cuatro bombos a tiempo a 120 BPM, diferencia:" + restos);
      p.poner ("modo", 1); p.reset(); c.ppq = 0; ver (rms (correr (p, 1, {}, &c), 0, 1) < 1e-4f, "con notas: callado sin nota"); c.ppq = 0; ver (rms (correr (p, 1, nota (60), &c), 0, 1) > 0.02f, "con notas: suena el patrón A");
      c.toca = false; p.poner ("modo", 0); p.reset(); ver (rms (correr (p, 1, {}, &c), 0, 1) < 1e-4f, "callado con la canción parada"); p.setPlayHead (nullptr); }
    { p.reset(); p.tocando = true; ver (rms (correr (p, 1), 0, 1) > 0.02f, "botón Play"); p.tocando = false; }
    { // Sample y guardado
      const auto f = juce::File::createTempFile (".wav"); { juce::AudioBuffer<float> a (1, 24000); for (int i = 0; i < 24000; ++i) a.setSample (0, i, 0.5f * std::sin (0.05f * (float) i)); std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (new juce::FileOutputStream (f), 48000, 1, 24, {}, 0)); w->writeFromAudioSampleBuffer (a, 0, 24000); }
      ver (p.cargarSample (5, f), "cargar un sample"); f.deleteFile(); p.reset(); const float antes = rms (correr (p, 1, nota (41)), 0, 0.3f); ver (antes > 0.05f, "el sample suena");
      p.pasos[3][2][7] = 99; p.largos[3] = 32; p.patron = 3; juce::MemoryBlock m; p.getStateInformation (m); auto hq = std::make_unique<Procesador>(); auto& q = *hq; q.prepareToPlay (48000, 480); q.setStateInformation (m.getData(), (int) m.getSize());
      ver (q.pasos[3][2][7] == 99 && q.largos[3] == 32 && q.patron == 3 && q.nombre (5) == p.nombre (5) && std::abs (rms (correr (q, 1, nota (41)), 0, 0.3f) - antes) < 0.01f, "guardar y recuperar con el sample dentro"); }
    { p.patron = 0; p.ponerKit (8); std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto& c = dynamic_cast<Editor&> (*e).contenido;
      const auto antes = p.pasos[0][0][1].load(); const auto r = c.rejillaParaPruebas().caja (0, 1).getCentre();
      auto raton = [&] (juce::Point<float> a) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), a, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &c.rejillaParaPruebas(), &c.rejillaParaPruebas(), {}, a, {}, 1, false); };
      c.rejillaParaPruebas().mouseDown (raton (r)); c.rejillaParaPruebas().mouseUp (raton (r)); ver (antes == 0 && p.pasos[0][0][1] > 0, "poner un paso con el ratón");
      c.rejillaParaPruebas().mouseDown (raton (r)); c.rejillaParaPruebas().mouseUp (raton (r)); ver (p.pasos[0][0][1] == 0, "quitar un paso con el ratón");
      captura (*e, dir.getChildFile ("1_hefesto.png")); c.elegir (6); captura (*e, dir.getChildFile ("2_subida.png")); c.elegir (0); const auto antesN = p.nombre (0); const float antesT = p.valor (0, aTono); p.reset(); c.sonidosLista.abrir (0, antesN); captura (*e, dir.getChildFile ("3_lista.png")); c.sonidosLista.oir (20); ver (rms (correr (p, 0.5f), 0, 0.2f) > 0.01f && p.nombre (0) == antesN && p.valor (0, aTono) == antesT, "escuchar un sonido de la lista no cambia nada"); }
    { // El ritmo a la playlist y samples soltados en el secuenciador
      auto hq = std::make_unique<Completo>(); auto& q = static_cast<Procesador&> (*hq); auto& cuaderno = static_cast<olimpo::Cuaderno&> (*hq); q.prepareToPlay (48000, 480); q.ponerKit (2); Editor e (q); auto& c = e.contenido; int golpes = 0; for (auto& s : q.pasos[0]) for (int i = 0; i < q.largos[0]; ++i) golpes += s[(size_t) i] > 0 ? 1 : 0;
      const auto f = c.archivoRitmo (false); juce::MidiFile m; { juce::FileInputStream in (f); ver (f.existsAsFile() && in.openedOk() && m.readFrom (in), "el ritmo sale como MIDI"); } int notas = 0; if (m.getNumTracks() > 1) for (auto* x : *m.getTrack (1)) notas += x->message.isNoteOn() ? 1 : 0; ver (golpes > 5 && notas == golpes * 16 / q.largos[0] * 4 && std::abs (m.getLastTimestamp() - 16 * 960) < 1, "cuatro compases justos: " + juce::String (notas) + " golpes"); f.deleteFile();
      const auto w = c.archivoRitmo (true); { juce::AudioFormatManager am; am.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (am.createReaderFor (w)); const double seg = r != nullptr ? (double) r->lengthInSamples / r->sampleRate : 0, largo = 16 * 60.0 / q.gen (gTempo); juce::AudioBuffer<float> b (2, 48000); if (r != nullptr) r->read (&b, 0, 48000, 0, true, true); ver (r != nullptr && seg >= largo - 0.01 && seg < largo + 8 && b.getMagnitude (0, 48000) > 0.05f, "y como audio: " + juce::String (seg, 2) + " s"); r.reset(); }
      juce::StringArray dos { w.getFullPathName(), w.getFullPathName() }; const int y = c.rejillaParaPruebas().getY() + 3 * 40 + 20; const auto primero = q.nombre (0); ver (c.isInterestedInFileDrag (dos) && ! c.isInterestedInFileDrag ({ "C:\\nota.txt" }), "solo acepta audio"); c.fileDragMove (dos, 500, y); captura (e, dir.getChildFile ("4_soltar.png")); c.filesDropped (dos, 500, y);
      ver (q.nombre (3) == w.getFileNameWithoutExtension() && q.nombre (4) == q.nombre (3) && q.nombre (0) == primero && (int) q.valor (3, aTipo) == tSample, "dos samples cambian la fila donde caen y la siguiente"); w.deleteFile();
      double puesto = 0; cuaderno.enCancion = [&] (std::vector<olimpo::Nota> n, double l) { puesto = l; return "Listo " + juce::String (n.size()); }; q.poner ("modo", 0); c.ponerEnPlaylist(); ver (puesto == 16 && q.gen (gModo) > 0.5f, "un clic lo pone en la cancion"); }
    std::printf (fallos ? "%d FALLOS\n" : "TODO BIEN (%d fallos)\n", fallos); return fallos;
}
