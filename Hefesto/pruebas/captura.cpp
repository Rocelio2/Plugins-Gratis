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
        if (s.numero > 0) continue;
        p.reset(); p.ponerSonido (0, s); const auto b = correr (p, 9, nota (kNotaPad)); const float pico = b.getMagnitude (0, b.getNumSamples()), cola = rms (b, 8.8f, 9.f);
        std::printf ("  %-22s pico %.2f  rms %.3f\n", s.nombre, pico, rms (b, 0, 0.2f));
        if (! std::isfinite (pico) || pico < 0.06f || pico > 1.001f || cola > 0.003f) raros.add (tx (s.nombre) + " " + juce::String (pico) + "/" + juce::String (cola));
    }
    ver (raros.isEmpty(), "los " + juce::String (sonidos().size() - std::size (kRecreados)) + " sonidos de siempre suenan y se apagan: " + raros.joinIntoString (", "));
    { // Los recreados, con la voz suelta para no tardar. Unos cuantos se guardan para compararlos con el original
      raros.clear(); const auto wavs = dir.getChildFile ("recreados"); wavs.createDirectory(); std::vector<float> y; int i = 0, mudos = 0; juce::StringArray iguales; std::set<juce::String> vistos;
      for (auto& s : sonidos())
      {
          if (s.numero == 0) continue; std::array<float, kAjustes> a {}; a[aTipo] = (float) s.tipo; for (size_t k = 0; k < 13; ++k) a[k + 1] = s.v[k]; for (size_t k = 0; k < 5; ++k) a[(size_t) aCuerpo + k] = s.x[k]; for (int k = 0; k < kDetalles; ++k) a[(size_t) (aDetalle + k)] = s.detalle (k);
          for (int k = 0; k < kAjustes; ++k) if (k != aNivel && (a[(size_t) k] < kDefs[k].min - 1e-3f || a[(size_t) k] > kDefs[k].max * 1.0001f + 1e-3f)) raros.add (nombreSonido (s) + " fuera " + kDefs[k].id);
          Voz v; v.tocar (44100, a, 0.9f, 128, nullptr); y.clear(); const float g = juce::Decibels::decibelsToGain (a[aVol]); float pico = 0; bool mal = false; while (v.activa && y.size() < 44100 * 17) { const float x = v.paso (44100) * g; mal = mal || ! std::isfinite (x); pico = juce::jmax (pico, std::abs (x)); y.push_back (x); }
          if (mal || pico > 1.f || v.activa) raros.add (nombreSonido (s) + " " + juce::String (pico)); if (pico < 0.06f) ++mudos; if (! vistos.insert (nombreSonido (s)).second) iguales.add (nombreSonido (s));
          if (i++ % juce::jmax (1, (int) std::size (kRecreados) / 60) == 0) { juce::FileOutputStream o (wavs.getChildFile (juce::String (s.familia) + "_" + juce::String (s.genero) + "_" + juce::String (s.numero) + ".f32")); o.write (y.data(), y.size() * 4); }
      }
      ver (raros.isEmpty() && iguales.isEmpty() && mudos == 0, "los " + juce::String (i) + " recreados suenan, se apagan y caben en sus perillas; flojos " + juce::String (mudos) + ": " + raros.joinIntoString (", ").substring (0, 400) + iguales.joinIntoString (", ").substring (0, 200)); }
    { // Cuanto trabajo da al procesador: 32 pasos con las 8 filas sonando a la vez, con los sonidos nuevos
      auto mide = [&] (bool todo) { p.reset(); p.ponerKit (20); if (todo) for (int s = 0; s < kPads; ++s) for (int i = 0; i < kPasos; ++i) p.pasos[0][(size_t) s][(size_t) i] = 110; p.tocando = true; const double t = juce::Time::getMillisecondCounterHiRes(); correr (p, 10); const double ms = juce::Time::getMillisecondCounterHiRes() - t; p.tocando = false; p.reset(); return ms / 100.0; };
      const double a = mide (false), b = mide (true); const double t = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) p.ponerKit (20 + i); const double k = (juce::Time::getMillisecondCounterHiRes() - t) / 20; const double u = juce::Time::getMillisecondCounterHiRes(); { std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); } const double v = juce::Time::getMillisecondCounterHiRes() - u;
      ver (b < 50, "carga: ritmo normal " + juce::String (a, 2) + " % de un nucleo, todo lleno " + juce::String (b, 2) + " %, cambiar de kit " + juce::String (k, 1) + " ms, abrir la ventana " + juce::String (v, 0) + " ms"); p.reset(); }
    { // Toda perilla del modo detallado cambia el sonido: con todas a medias, moverla a un extremo se nota (vol, pan y reverb van fuera de la voz)
      juce::StringArray quietas; auto suena = [] (std::array<float, kAjustes> a) { Voz v; v.tocar (44100, a, 0.9f, 128, nullptr); std::vector<float> y; while (v.activa && y.size() < 44100) y.push_back (v.paso (44100)); y.resize (44100); return y; };
      for (int t : { (int) tKick, (int) tCaja, (int) tClap, (int) tHat, (int) tHatAbierto, (int) tTom })
      {
          std::array<float, kAjustes> a {}; a[aTipo] = (float) t; for (int k = 1; k < kAjustes; ++k) a[(size_t) k] = kDefs[k].min + (kDefs[k].max - kDefs[k].min) * 0.3f; a[aDetalle] = 1; a[aGolpes] = 3; a[aCaida] = a[aCaeRuido] = a[aCaeArm] = a[aCaeCola] = 0.3f; a[aGraveRuido] = 300; a[aEq] = 6; const auto base = suena (a);
          for (int k : { aTono, aOctava, aNTono, aCaida, aAguante, aForma, aGolpe, aTiempoGolpe, aGolpe2, aTGolpe2, aCuerpo, aArm2, aNArm2, aArm3, aNArm3, aCaeArm, aSube, aRuido, aGraveRuido, aBrillo, aResRuido, aCaeRuido, aCierre, aFormaRuido, aMetal, aGolpes, aEntre, aCola, aCaeCola, aBrilloCola, aAtaque, aLargoClic, aClicTono, aMadera, aSat, aParalela, aSinGrave, aEq, aEqHz })
          { auto b = a; b[(size_t) k] = kDefs[k].max; const auto y = suena (b); double d = 0, e = 0; for (size_t i = 0; i < y.size(); ++i) { d += (y[i] - base[i]) * (y[i] - base[i]); e += base[i] * base[i]; } if (! (d > e * 1e-4)) quietas.add (juce::String (t) + " " + kDefs[k].id); }
      }
      ver (quietas.isEmpty(), "todas las perillas de un golpe cambian el sonido: " + quietas.joinIntoString (", ")); }
    ver (juce::Idioma::enIngles ("Caja Hip hop 3") == "Snare Hip hop 3" && juce::Idioma::enIngles (juce::String::fromUTF8 ("Hat cerrado Reguetón 12")) == "Closed hat Reggaeton 12", "nombres recreados en ingles");
    { // Cada kit encuentra sus sonidos y su ritmo suena
      juce::StringArray claves, mal; for (auto& s : sonidos()) claves.add (claveSonido (s)); for (auto& k : kits()) { bool alguno = false; for (int s = 0; s < kPads; ++s) { if (! claves.contains (juce::String::fromUTF8 (k.pads[s]))) mal.add (nombreKit (k) + ": " + juce::String::fromUTF8 (k.pads[s])); const auto n = std::strlen (k.pasos[s]); if (n != 0 && n != 16 && n != 32) mal.add (nombreKit (k) + " pasos"); alguno = alguno || n > 0; } if (! alguno) mal.add (nombreKit (k) + " vacio"); }
      ver (mal.isEmpty(), juce::String (kits().size()) + " kits completos " + mal.joinIntoString (", ").substring (0, 400));
      { const auto oir = dir.getChildFile ("kits"); oir.createDirectory(); std::map<juce::String, int> van; for (int i = 0; i < (int) kits().size(); ++i) { const auto g = grupoKit (kits()[(size_t) i]); const int n = g.isEmpty() ? 1 : van[g]++; if (n != 0 && n != 6) continue; p.reset(); p.ponerKit (i); p.tocando = true; const auto b = correr (p, (float) (32 * 15.0 / kits()[(size_t) i].tempo)); p.tocando = false; oir.getChildFile (juce::File::createLegalFileName (juce::String::fromUTF8 (kits()[(size_t) i].nombre)) + ".f32").replaceWithData (b.getReadPointer (0), (size_t) b.getNumSamples() * 4); } }
      p.reset(); p.ponerKit ((int) kits().size() - 1); p.tocando = true; ver (rms (correr (p, 2), 0, 2) > 0.02f && p.nombre (0).isNotEmpty(), "el ultimo kit suena"); p.tocando = false; }
    { // Las transiciones: su sonido existe, suenan, y no tocan los sonidos del kit
      juce::StringArray claves, mal; for (auto& s : sonidos()) claves.add (claveSonido (s)); const auto oir = dir.getChildFile ("transiciones"); oir.createDirectory(); std::set<int> generos;
      for (int i = 0; i < (int) transiciones().size(); ++i)
      {
          const auto& t = transiciones()[(size_t) i]; if (! claves.contains (juce::String::fromUTF8 (t.sonido))) mal.add (juce::String (i) + " sin sonido"); int k = 0; while (k + 1 < (int) kits().size() && generoKit (kits()[(size_t) k]) != t.genero) ++k; if (generoKit (kits()[(size_t) k]) != t.genero) { mal.add (juce::String (i) + " sin kit"); continue; }
          p.reset(); p.ponerKit (k); juce::StringArray a, b; for (int s = 0; s < kPads - 1; ++s) a.add (p.nombre (s)); p.ponerTransicion (i); for (int s = 0; s < kPads - 1; ++s) b.add (p.nombre (s)); if (a != b) mal.add (juce::String (i) + " cambia el kit");
          p.tocando = true; const auto x = correr (p, (float) (p.largos[(size_t) p.patron.load()] * 15.0 / kits()[(size_t) k].tempo)); p.tocando = false; const float pico = x.getMagnitude (0, x.getNumSamples()); if (! (pico > 0.06f && pico < 1.001f)) mal.add (juce::String (i) + " pico " + juce::String (pico));
          if (generos.insert (t.genero).second) oir.getChildFile (juce::File::createLegalFileName (tx (kGeneros[t.genero])) + ".f32").replaceWithData (x.getReadPointer (0), (size_t) x.getNumSamples() * 4);
      }
      ver (mal.isEmpty() && (int) generos.size() == kCuantosGeneros, juce::String (transiciones().size()) + " transiciones, en todos los generos: " + mal.joinIntoString (", ").substring (0, 300)); }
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
      captura (*e, dir.getChildFile ("1_hefesto.png")); c.elegir (6); captura (*e, dir.getChildFile ("2_subida.png")); c.elegir (0); const auto antesN = p.nombre (0); const float antesT = p.valor (0, aTono); p.reset(); c.sonidosLista.abrir (0, antesN); captura (*e, dir.getChildFile ("3_lista.png")); { const int antesF = c.sonidosLista.cuantas(); c.sonidosLista.filtrar ("kick trap"); const int f = c.sonidosLista.cuantas(); captura (*e, dir.getChildFile ("5_buscar.png")); ver (f > 5 && f != antesF, "buscar en la lista: " + juce::String (f)); c.sonidosLista.filtrar ({}); c.sonidosLista.soloGenero (0); const int gen = c.sonidosLista.cuantas(); captura (*e, dir.getChildFile ("7_genero.png")); c.sonidosLista.soloGenero (-1); ver (gen > 5 && gen < c.sonidosLista.cuantas(), "la lista por genero: " + juce::String (gen)); c.sonidosLista.setVisible (false); for (auto& s : sonidos()) if (s.numero > 0 && s.tipo == tCaja) { p.ponerSonido (1, s); break; } c.elegir (1); captura (*e, dir.getChildFile ("6_detalle.png")); ver (p.valor (1, aDetalle) > 0.5f, "un sonido recreado abre sus perillas"); c.elegir (0); p.reset(); c.sonidosLista.abrir (0, antesN); } c.sonidosLista.oir (20); ver (rms (correr (p, 0.5f), 0, 0.2f) > 0.01f && p.nombre (0) == antesN && p.valor (0, aTono) == antesT, "escuchar un sonido de la lista no cambia nada"); }
    { // El ritmo a la playlist y samples soltados en el secuenciador
      auto hq = std::make_unique<Completo>(); auto& q = static_cast<Procesador&> (*hq); auto& cuaderno = static_cast<olimpo::Cuaderno&> (*hq); q.prepareToPlay (48000, 480); q.ponerKit (2); Editor e (q); auto& c = e.contenido; int golpes = 0; for (auto& s : q.pasos[0]) for (int i = 0; i < q.largos[0]; ++i) golpes += s[(size_t) i] > 0 ? 1 : 0;
      const auto f = c.archivoRitmo (false); juce::MidiFile m; { juce::FileInputStream in (f); ver (f.existsAsFile() && in.openedOk() && m.readFrom (in), "el ritmo sale como MIDI"); } int notas = 0; if (m.getNumTracks() > 1) for (auto* x : *m.getTrack (1)) notas += x->message.isNoteOn() ? 1 : 0; ver (golpes > 5 && notas == golpes * 16 / q.largos[0] * 4 && std::abs (m.getLastTimestamp() - 16 * 960) < 1, "cuatro compases justos: " + juce::String (notas) + " golpes"); f.deleteFile();
      const auto w = c.archivoRitmo (true); { juce::AudioFormatManager am; am.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (am.createReaderFor (w)); const double seg = r != nullptr ? (double) r->lengthInSamples / r->sampleRate : 0, largo = q.largos[0] / 4.0 * 60.0 / q.gen (gTempo); juce::AudioBuffer<float> b (2, 48000); if (r != nullptr) r->read (&b, 0, 48000, 0, true, true); ver (r != nullptr && std::abs (seg - largo) < 0.001 && b.getMagnitude (0, 48000) > 0.05f, "y como loop de audio, justo del largo del ritmo: " + juce::String (seg, 2) + " s"); r.reset(); }
      { // Dos compases, y la cola del ultimo golpe entra por el principio: con un solo golpe al final, el loop empieza sonando
        q.largos[0] = 32; for (auto& s : q.pasos[0]) for (auto& x : s) x = 0; q.pasos[0][0][31] = 110; const auto w2 = c.archivoRitmo (true); juce::AudioFormatManager am; am.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (am.createReaderFor (w2)); const double largo = 8 * 60.0 / q.gen (gTempo); juce::AudioBuffer<float> b (2, 2400); if (r != nullptr) r->read (&b, 0, 2400, 0, true, true);
        ver (r != nullptr && std::abs ((double) r->lengthInSamples / r->sampleRate - largo) < 0.001 && b.getMagnitude (0, 2400) > 0.02f, "el loop de dos compases se repite sin cortes: " + juce::String (b.getMagnitude (0, 2400), 3)); r.reset(); w2.deleteFile(); q.ponerKit (2); }
      juce::StringArray dos { w.getFullPathName(), w.getFullPathName() }; const int y = c.rejillaParaPruebas().getY() + 3 * 40 + 20; const auto primero = q.nombre (0); ver (c.isInterestedInFileDrag (dos) && ! c.isInterestedInFileDrag ({ "C:\\nota.txt" }), "solo acepta audio"); c.fileDragMove (dos, 500, y); captura (e, dir.getChildFile ("4_soltar.png")); c.filesDropped (dos, 500, y);
      ver (q.nombre (3) == w.getFileNameWithoutExtension() && q.nombre (4) == q.nombre (3) && q.nombre (0) == primero && (int) q.valor (3, aTipo) == tSample, "dos samples cambian la fila donde caen y la siguiente"); w.deleteFile();
      double puesto = 0; cuaderno.enCancion = [&] (std::vector<olimpo::Nota> n, double l) { puesto = l; return "Listo " + juce::String (n.size()); }; q.poner ("modo", 0); c.ponerEnPlaylist(); ver (puesto == 16 && q.gen (gModo) > 0.5f, "un clic lo pone en la cancion"); }
    std::printf (fallos ? "%d FALLOS\n" : "TODO BIEN (%d fallos)\n", fallos); return fallos;
}
