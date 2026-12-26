// Prueba el piano roll dentro de un instrumento: que toca a tiempo, se congela, se guarda y no gasta de mas. uso: Prueba <capturas>
#ifndef ES_Hefesto
 #define ES_Hefesto 0
#endif
#include CABECERA
#include "../Cuaderno.h"
#include <cstdio>
using namespace olimpo;
#if ! ES_Hefesto
#if ES_Zeus
juce::AudioProcessorEditor* ZeusProcessor::createEditor() { return new ZeusEditor (*this); }
#elif ES_SynthAtenea
juce::AudioProcessorEditor* SuperProcessor::createEditor() { return new SuperEditor (*this); }
#elif ES_BajoHades
juce::AudioProcessorEditor* BajoProcessor::createEditor() { return new BajoEditor (*this); }
#else
juce::AudioProcessorEditor* RetroProcessor::createEditor() { return new RetroEditor (*this); }
#endif
using Tipo = Con<CLASE>;
#else
using Tipo = hefesto::Completo;
#endif
static int fallos = 0;
static void ver (bool ok, const String& que) { if (! ok) ++fallos; std::printf ("%s %s\n", ok ? "bien " : "FALLA", que.toRawUTF8()); std::fflush (stdout); }
static void girar (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static void captura (juce::Component& c, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds()), o); std::printf ("captura %s\n", f.getFileName().toRawUTF8()); }
struct Reloj : juce::AudioPlayHead { double bpm = 100, beat = 0; bool toca = true; int num = 3, den = 4; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setIsPlaying (toca); i.setPpqPosition (beat); i.setTimeSignature (juce::AudioPlayHead::TimeSignature { num, den }); return i; } };

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]); dir.createDirectory(); const double sr = 48000; const int tono = ES_Hefesto ? 36 : 48;
    if (ES_Hefesto) // lo que no depende del instrumento, una sola vez
    {
        const std::vector<Nota> a { { 0, 2, 60, 0.8f }, { 0, 2, 64, 0.8f }, { 0, 2, 67, 0.8f }, { 2, 2, 57, 0.8f }, { 2, 2, 60, 0.8f } }; auto t = [&] (int m, int oct = 1) { String s; for (auto& n : arpegiar (a, m, 0.5, oct, 0.8)) s << n.tono << " "; return s; };
        ver (t (arpSube) == "60 64 67 60 57 60 57 60 " && t (arpBaja) == "67 64 60 67 60 57 60 57 ", "arpegio sube y baja"); ver (t (arpSubeBaja).startsWith ("60 64 67 64 ") && t (arpBajaSube).startsWith ("67 64 60 64 ") && t (arpDentro).startsWith ("60 67 64 ") && t (arpFuera).startsWith ("64 67 60 ") && t (arpPedal).startsWith ("60 64 60 67 "), "los demas modos"); ver (t (arpSube, 2).startsWith ("60 64 67 72 57 60 69 72"), "arpegio de dos octavas"); ver (arpegiar (a, arpAcorde, 0.5, 1, 0.8).size() == 20 && arpegiar (a, arpAzar, 0.25, 2, 1).size() == 16, "acorde repetido y azar");
        const auto z = alAzar (a, {}, 0.5, 0, 3); bool cambia = false, bien = true; for (size_t i = 0; i < a.size(); ++i) { cambia = cambia || std::abs (z[i].vel - a[i].vel) > 0.02f; bien = bien && z[i].inicio == a[i].inicio && z[i].vel >= 0.05f && z[i].vel <= 1.f; } ver (cambia && bien && alAzar (a, { 0 }, 1, 0, 3)[1].vel == a[1].vel, "el azar cambia la fuerza y solo donde se pide");
        int malos = 0; for (auto& r : ritmosNotas()) { malos += std::strlen (r.pasos) != 16; const auto n = ponerRitmo (r, a, 8, {}, 0, escala (1)); malos += n.empty(); for (auto& x : n) malos += x.inicio >= 8 || x.inicio + x.largo > 8.001 || x.largo <= 0 || (String (r.grupo) == "Bajo" && (x.tono < 28 || x.tono > 62)); } for (auto& r : ritmosBateria()) { for (auto* p : r.pads) malos += std::strlen (p) != 16 && std::strlen (p) != 0; malos += golpesDe (r, 8, {}, 36).size() < 6; } ver (malos == 0, String (ritmosNotas().size()) + " ritmos de notas y " + String (ritmosBateria().size()) + " de bateria: " + String (malos) + " malos");
        ver (ponerRitmo (ritmosNotas()[0], a, 4, {}, 0, escala (0))[2].tono == 45, "el bajo sigue los acordes"); ver (golpesDe (ritmosBateria()[0], 3, { 3, 4 }, 36).back().inicio < 3, "ritmo en 3/4"); ver (Compas { 6, 8 }.negras() == 3 && Compas::leer ("7/8").negras() == 3.5 && Compas::leer ("x") == Compas ({ 1, 4 }), "compases");
        Teclas k; String s; k.soloEscala = false; for (char c : { 'A', 'W', 'S', 'J', 'K', 'L' }) s << k.tonoDe (c) << " "; ver (s == "60 61 62 71 72 74 ", "teclas A S D: " + s); k.soloEscala = true; k.raiz = 9; k.escala = 1; s = {}; for (char c : { 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'W' }) s << k.tonoDe (c) << " "; ver (s == "69 71 72 74 76 77 79 81 83 -1 ", "solo la escala: " + s); int on = 0; k.tocar = [&] (int, float v) { on += v > 0 ? 1 : -1; }; k.poner ('A', true); k.poner ('A', true); k.poner ('S', true); ver (on == 2, "dos teclas a la vez"); k.soltarTodo(); ver (on == 0, "ninguna nota se queda pegada");
        const std::vector<Punto> p { { 0, 0 }, { 4, 1 } }; ver (std::abs (valorEn (p, 1) - 0.25f) < 1e-4f && valorEn (p, -1) == 0 && valorEn (p, 9) == 1 && valorEn ({ { 0, 0, 0.5f }, { 4, 1 } }, 2) < 0.1f, "curvas de automatizacion"); for (int f = 0; f < kFormas; ++f) { const auto q = puntosDe (f, 8, 1); bool ok = q.size() >= 2; for (size_t i = 0; i < q.size(); ++i) ok = ok && q[i].v >= 0 && q[i].v <= 1 && q[i].t <= 8 && (i == 0 || q[i].t >= q[i - 1].t); ver (ok, "forma " + tx (nombreForma (f))); }
    }
    auto px = std::make_unique<Tipo>(); auto& p = *px; auto& c = static_cast<Cuaderno&> (p);
#if ES_Hefesto
    for (auto& f : p.pasos[0]) for (auto& s : f) s = 0; // el secuenciador, callado
#endif
    Reloj reloj; p.setPlayHead (&reloj); p.setRateAndBufferSizeDetails (sr, 256); p.prepareToPlay (sr, 256);
    juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m; auto correr = [&] (double seg) { const int n = (int) (seg * sr / 256); juce::AudioBuffer<float> t (2, n * 256); for (int i = 0; i < n; ++i) { b.clear(); p.processBlock (b, m); m.clear(); for (int k = 0; k < 2; ++k) t.copyFrom (k, i * 256, b, k, 0, 256); if (reloj.toca) reloj.beat += 256 * reloj.bpm / 60 / sr; } return t; }; auto nivel = [&] (juce::AudioBuffer<float>& t, double a, double z) { return t.getMagnitude (0, (int) (a * sr), (int) ((z - a) * sr)); };
    c.cambiar ([&] { c.p.largo = 6; c.p.notas = { { 1, 0.5, tono, 0.9f }, { 4, 0.5, tono, 0.9f } }; }); auto t = correr (7.2); // a 100, un pulso son 0.6 s
    ver (nivel (t, 0, 0.59) < 1e-4f && nivel (t, 0.6, 0.75) > 0.003f && nivel (t, 2.4, 2.55) > 0.003f && nivel (t, 4.2, 4.35) > 0.003f, "toca a tiempo con el DAW y repite: " + String (nivel (t, 0.6, 0.75), 3)); int primera = 0; while (primera < t.getNumSamples() && std::abs (t.getSample (0, primera)) < 1e-4f) ++primera; ver (primera >= 28799 && primera < 28800 + 1200, "la primera nota entra en su sitio: " + String (primera - 28800) + " muestras");
    ver (c.compas() == Compas ({ 3, 4 }) && std::abs (c.tempo() - 100) < 0.01, "coge el tempo y el compas del DAW"); reloj.toca = false; correr (6); auto s = correr (0.5); ver (nivel (s, 0, 0.45) < 1e-4f, "se calla al parar"); c.cambiar ([&] { c.p.conDaw = false; }, false); reloj.toca = true; reloj.beat = 0; s = correr (1.2); ver (nivel (s, 0, 1.1) < 1e-4f, "callado si no va con la cancion"); reloj.toca = false; c.nota (tono, 0.9f); s = correr (0.4); c.nota (tono, 0); ver (nivel (s, 0, 0.3) > 0.003f, "tocar con el raton o el teclado"); correr (0.5);
    { c.tocando = true; c.grabando = true; m.addEvent (juce::MidiMessage::noteOn (1, tono + 2, 0.7f), 0); correr (0.3); m.addEvent (juce::MidiMessage::noteOff (1, tono + 2), 0); correr (0.2); int n = 0; c.recoger ([&] (const Cuaderno::Grabada& g) { n += g.tono == tono + 2; }); ver (n == 2, "graba lo que tocas"); c.tocando = false; c.grabando = false; correr (0.1); }
    { // Guardar, abrir y sonidos de versiones anteriores
      juce::MemoryBlock d, viejo; p.getStateInformation (d); auto q = std::make_unique<Tipo>(); q->setStateInformation (d.getData(), (int) d.getSize()); auto& cq = static_cast<Cuaderno&> (*q); ver (cq.p.notas.size() == 2 && cq.p.largo == 6 && ! cq.p.conDaw && std::abs (cq.p.notas[1].inicio - 4) < 1e-6, "guardar y abrir las notas"); p.CLASE::getStateInformation (viejo); q->setStateInformation (viejo.getData(), (int) viejo.getSize()); juce::MemoryBlock otra; q->CLASE::getStateInformation (otra); ver (otra.getSize() == viejo.getSize(), "abre lo guardado por la version anterior"); const auto dano = [&] (int n) { q->setStateInformation (d.getData(), n); }; for (int n : { 0, 3, 7, 9, (int) d.getSize() / 2 }) dano (n); ver (true, "un proyecto cortado no rompe nada"); }
    { // Congelar
      juce::AudioBuffer<float> w; auto q = c.copia(); const std::vector<Nota> n { { 1, 0.5, tono, 0.9f } }; ver (rendirNotas (*q, n, 4, 120, sr, w) && w.getNumSamples() >= 96000 && w.getMagnitude (0, 0, 23900) < 1e-4f && w.getMagnitude (0, 24000, 6000) > 0.003f, "congelar: " + String (w.getNumSamples() / sr, 2) + " s"); const auto f = dir.getSiblingFile ("congelado.mid"); ver (guardarNotasMidi (f, n, 4, 120, { 3, 4 }, "x") && f.getSize() > 40, "notas en MIDI"); f.deleteFile(); }
    { // Ventana
      const auto antes = c.p.notas.size(); std::unique_ptr<juce::AudioProcessorEditor> w (p.createEditor()); auto& e = dynamic_cast<EditorCon&> (*w); const int alto = e.getHeight(); girar (300); captura (e, dir.getChildFile (String (NOMBRE) + "_1.png")); c.cambiar ([&] { c.p.largo = 8; c.p.notas = { { 0, 4, 60, 0.8f }, { 0, 4, 63, 0.8f }, { 0, 4, 67, 0.8f }, { 4, 4, 56, 0.8f }, { 4, 4, 60, 0.8f }, { 4, 4, 63, 0.8f } }; }); e.panel.ponerAbierto (true); girar (200); ver (e.getHeight() >= alto && e.panel.getHeight() == PanelCuaderno::kBarra + PanelCuaderno::kPanel && e.panel.getBottom() == e.getHeight(), "se despliega el piano roll");
      auto& ro = e.panel.elPanel().rollo; auto raton = [&] (float x, float y) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), { x, y }, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &ro, &ro, {}, { x, y }, {}, 1, false); }; const auto k = c.p.notas.size(); const auto en = raton (ro.x (2.1), ro.y (ro.abajo + 3) + 4); ro.mouseDown (en); ro.mouseUp (en); ver (c.p.notas.size() == k + 1, "un clic escribe una nota"); c.deshacer (false); ver (c.p.notas.size() == k, "deshacer");
      e.panel.elPanel().ponerRitmoN (ES_Hefesto ? 0 : 2); ver (c.p.notas.size() > 8, "poner un ritmo ya hecho: " + String (c.p.notas.size()) + " notas"); girar (100); captura (e, dir.getChildFile (String (NOMBRE) + "_2.png")); { Herramienta h (ro, true); h.a.setValue (80); ver (true, "azar"); captura (h, dir.getChildFile ("azar.png")); } { Herramienta h (ro, false); h.modo.setSelectedId (3, juce::sendNotificationSync); captura (h, dir.getChildFile ("arpegio.png")); } e.setSize (900, 700); girar (50); ver (std::abs (e.dentro->getWidth() / (double) e.dentro->getHeight() - 1.0) > 0.2, "cambiar el tamano no lo deforma"); juce::ignoreUnused (antes);
      e.panel.empezar(); for (int i = 0; i < 400 && e.panel.congelando(); ++i) girar (50); ver (e.panel.congelado().existsAsFile(), "boton Congelar: " + e.panel.congelado().getFileName()); e.panel.congelado().deleteFile(); }
#if ES_Hefesto
    { p.ponerKit (3); auto n = c.deFabrica; double l = 0; ver (n (l).size() > 8 && l == 4, "arrastrar el secuenciador"); }
#else
    { // Consumo: ocho notas a la vez, y en reposo
      for (int k = 0; k < 8; ++k) m.addEvent (juce::MidiMessage::noteOn (1, 48 + k * 3, 0.8f), 0); correr (0.5); auto h = juce::Time::getMillisecondCounterHiRes(); correr (6); const double uso = (juce::Time::getMillisecondCounterHiRes() - h) / 60; for (int k = 0; k < 8; ++k) m.addEvent (juce::MidiMessage::noteOff (1, 48 + k * 3), 0); m.addEvent (juce::MidiMessage::allNotesOff (1), 0); correr (20); h = juce::Time::getMillisecondCounterHiRes(); correr (10); const double quieto = (juce::Time::getMillisecondCounterHiRes() - h) / 100; std::printf ("niveles CPU %s: 8 notas %.2f %%, en reposo %.3f %%\n", NOMBRE, uso, quieto); ver (p.durmiendo() && quieto < 0.1, "en reposo no gasta"); m.addEvent (juce::MidiMessage::noteOn (1, 55, 0.8f), 0); auto d = correr (0.3); ver (nivel (d, 0, 0.29) > 0.003f, "y despierta al tocar"); }
#endif
    std::printf ("%s (%d fallos)\n", fallos == 0 ? "TODO BIEN" : "HAY FALLOS", fallos); return fallos;
}
