#pragma once
#include "Processor.h"
#include "../../Comun/Teclas.h"

namespace dioniso
{
using olimpo::Boton; using olimpo::rotulo; using hefesto::colorPad;
inline juce::File carpetaTrozos() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Olimpo").getChildFile ("Trozos"); }

// La onda con sus cortes: clic para oir, arrastrar una linea para moverla, doble clic para cortar
class Onda : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Onda (Procesador& x) : p (x) {}
    double n() const { return p.muestra != nullptr ? p.muestra->n : 1; } double zoom = 1, desde = 0; // desde: fraccion del audio
    float x (double en) const { return (float) ((en / n() - desde) * zoom * getWidth()); } double en (float px) const { return (px / (zoom * juce::jmax (1, getWidth())) + desde) * n(); }
    void ajustar() { zoom = juce::jlimit (1.0, 64.0, zoom); desde = juce::jlimit (0.0, 1 - 1 / zoom, desde); }
    int borde (float px) const { int mejor = -1; float d = 6; for (int i = 0; i < (int) p.trozos.size(); ++i) if (const float k = std::abs (x (p.trozos[(size_t) i].ini) - px); k < d && (i > 0 || p.trozos[0].ini > 0 || k < 4)) { d = k; mejor = i; } return mejor; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); if (p.muestra == nullptr) { rotulo (g, tx ("Arrastra aquí una canción, una voz o un ritmo"), getLocalBounds().withTrimmedBottom (30), 22.f, col::crema, true, juce::Justification::centred); rotulo (g, tx ("O pulsa «Voz de ejemplo» para probar"), getLocalBounds().withTrimmedTop (30), 15.f, col::tenue, false, juce::Justification::centred); return; }
        const int alto = getHeight(), arriba = 24; const float medio = arriba + (alto - arriba) * 0.5f, amp = (alto - arriba) * 0.46f; const auto& d = p.muestra->dibujo;
        for (int i = 0; i < (int) p.trozos.size(); ++i)
        {
            const auto& t = p.trozos[(size_t) i]; const float a = x (t.ini), z = x (t.fin); if (z < 0 || a > getWidth()) continue; const auto c = colorPad (i); const bool el = i == p.elegido; const juce::Rectangle<float> r (a, 0, z - a, (float) alto); g.setColour (c.withAlpha ((el ? 0.42f : 0.16f) + 0.35f * p.luz[(size_t) i].load())); g.fillRect (r); g.setColour (c.withMultipliedBrightness (el ? 1.f : 0.75f)); g.fillRect (r.withHeight ((float) arriba));
            const int tecla = p.teclaDe (i); const String s = p.si (gMelodia) ? (el ? tx ("Melodía") : String()) : tecla > 0 ? String::charToString ((juce::juce_wchar) tecla) : String (i + 1); if (z - a > 9) rotulo (g, s, r.withHeight ((float) arriba).toNearestInt().reduced (3, 0), 14.f, col::crema, true, juce::Justification::centredLeft);
        }
        g.setColour (col::crema); const int q = (int) d.size(); if (q > 0) for (int i = 0; i < getWidth(); ++i) { const int a = juce::jlimit (0, q - 1, (int) (en ((float) i) / n() * q)), z = juce::jlimit (a, q - 1, (int) (en ((float) i + 1) / n() * q)); float v = 0; for (int k = a; k <= z; ++k) v = juce::jmax (v, d[(size_t) k]); g.fillRect ((float) i, medio - juce::jmin (1.f, v) * amp, 1.f, juce::jmax (1.f, juce::jmin (1.f, v) * amp * 2)); }
        for (int i = 0; i < (int) p.trozos.size(); ++i) { const float a = x (p.trozos[(size_t) i].ini); g.setColour (i == sobre ? col::luz : col::fondo); g.fillRect (a - (i == sobre ? 1.5f : 0.75f), 0.f, i == sobre ? 3.f : 1.5f, (float) alto); } g.setColour (col::luz); for (auto& c : p.cabezas) if (const float v = c.load(); v >= 0) g.fillRect (x (v * n()) - 0.75f, (float) arriba, 1.5f, (float) (alto - arriba));
    }
    void mouseMove (const juce::MouseEvent& m) override { const int b = p.muestra != nullptr ? borde (m.position.x) : -1; if (b != sobre) { sobre = b; setMouseCursor (b >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); repaint(); } } void mouseExit (const juce::MouseEvent&) override { sobre = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& m) override
    {
        if (auto* q = getParentComponent()) q->grabKeyboardFocus(); if (p.muestra == nullptr) { if (alPedir) alPedir(); return; } moviendo = -1; const int b = borde (m.position.x), i = p.enPosicion (en (m.position.x)); if (m.mods.isPopupMenu()) { if (i >= 0) { elegir (i); if (menu) menu (i); } return; } if (b >= 0) { moviendo = b; p.anotar(); return; } if (i >= 0) { elegir (i); if (m.getNumberOfClicks() == 1) { suena = p.si (gMelodia) ? kNotaMelodia : p.notaDe (i); if (p.tocar) p.tocar (suena, 0.85f); } }
    }
    void mouseDrag (const juce::MouseEvent& m) override { if (moviendo >= 0) p.moverBorde (moviendo, en (m.position.x)); } void mouseUp (const juce::MouseEvent&) override { if (suena >= 0 && p.tocar) p.tocar (suena, 0); suena = -1; if (moviendo >= 0 && p.muestra != nullptr) { p.moverBorde (moviendo, alCero (*p.muestra, p.trozos[(size_t) moviendo].ini, 60)); moviendo = -1; } }
    void mouseDoubleClick (const juce::MouseEvent& m) override { if (p.muestra != nullptr && borde (m.position.x) < 0) p.partir (en (m.position.x)); }
    void mouseWheelMove (const juce::MouseEvent& m, const juce::MouseWheelDetails& w) override { if (p.muestra == nullptr) return; const double a = en (m.position.x) / n(); if (std::abs (w.deltaX) > std::abs (w.deltaY) || m.mods.isShiftDown()) desde -= (w.deltaX + w.deltaY) * 0.3 / zoom; else { zoom *= std::pow (2.0, w.deltaY * 1.5); ajustar(); desde = a - m.position.x / (zoom * getWidth()); } ajustar(); repaint(); }
    void elegir (int i) { p.elegido = i; p.publicar(); }
    std::function<void()> alPedir; std::function<void (int)> menu;
private:
    Procesador& p; int sobre = -1, moviendo = -1, suena = -1;
};

struct Perilla : juce::Component
{
    juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow }; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> union_;
    Perilla() { addAndMakeVisible (s); addAndMakeVisible (l); s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16); l.setJustificationType (juce::Justification::centred); l.setFont (juce::FontOptions (12.5f)); l.setInterceptsMouseClicks (false, false); }
    void nombre (const char* n, const char* ayuda, juce::Colour c) { l.setText (tx (n), juce::dontSendNotification); s.setTitle (tx (n)); s.setTooltip (tx (ayuda)); s.setColour (juce::Slider::rotarySliderFillColourId, c); } void resized() override { auto r = getLocalBounds(); l.setBounds (r.removeFromTop (16)); s.setBounds (r); }
};

// Se arrastra a la pista del DAW
struct Ficha : juce::Component, juce::SettableTooltipClient
{
    Ficha() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); } void paint (juce::Graphics& g) override { g.setColour (col::tinta); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.f); rotulo (g, "Arrastrar trozo", getLocalBounds(), 13.f, col::crema, true, juce::Justification::centred); }
    void mouseDrag (const juce::MouseEvent& m) override { if (yendo || m.getDistanceFromDragStart() < 6 || ! archivo) return; const auto f = archivo(); if (! f.existsAsFile()) return; yendo = true; SafePointer<Ficha> yo (this); juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [yo] { if (yo != nullptr) yo->yendo = false; }); } void mouseUp (const juce::MouseEvent&) override { yendo = false; }
    std::function<juce::File()> archivo; bool yendo = false;
};

class Contenido : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    static constexpr int kAncho = 1080, kAlto = 610;
    explicit Contenido (Procesador& x) : p (x), onda (x)
    {
        setLookAndFeel (&aspecto); setWantsKeyboardFocus (true); auto boton = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (tx (t)); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        boton (abrir, "Cargar audio", "WAV, MP3, FLAC, AIFF u OGG. También puedes arrastrarlo a la onda", [this] { pedir(); }); boton (ejemplo, "Voz de ejemplo", "Una voz generada, para probar", [this] { p.ponerMuestra (vozDeEjemplo()); }); boton (estilo, "Estilos", "Ajustes ya hechos: hip-hop, voz cortada, melodía...", [this] { menuEstilos(); }); boton (deshacer, "Deshacer", "Deshace el último cambio de cortes o de trozos (Ctrl+Z)", [this] { p.deshacer(); });
        boton (escribir_, "Escribir notas", "Escribe los trozos en el piano roll: en su orden, al azar, con tartamudeo...", [this] { menuNotas(); }); addAndMakeVisible (ficha); ficha.setTooltip (tx ("Suéltalo en una pista: sale el trozo elegido, con sus cambios, como archivo de audio")); ficha.archivo = [this] { return hacerTrozo(); };
        for (int i = 0; i < kCortes; ++i) { static const char* t[] { "Por golpes", "Por tempo", "Partes iguales", "A mano" }; static const char* h[] { "Corta donde empieza cada golpe o cada sílaba", "Corta cada cierto tiempo, según el tempo del audio", "Reparte el audio en trozos iguales", "Doble clic en la onda para cortar. Clic derecho para más" }; boton (cortes[(size_t) i], t[i], h[i], [this, i] { p.corte = i; if (i != cMano) p.recortar(); poner(); }); cortes[(size_t) i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff80559b)); }
        sens.setSliderStyle (juce::Slider::LinearBar); sens.setRange (0, 100, 1); sens.textFromValueFunction = [] (double v) { return "Sensibilidad " + String ((int) v); }; sens.setTooltip (tx ("Más alto: corta también en los golpes flojos")); sens.onValueChange = [this] { p.sensibilidad = (float) sens.getValue(); if (p.corte == cGolpes) p.recortar (! sens.isMouseButtonDown()); }; sens.onDragStart = [this] { p.anotar(); }; partes.setSliderStyle (juce::Slider::LinearBar); partes.setRange (1, kMaxTrozos, 1); partes.textFromValueFunction = [] (double v) { return String ((int) v) + " partes"; }; partes.onValueChange = [this] { p.partes = (int) partes.getValue(); if (p.corte == cPartes) p.recortar (! partes.isMouseButtonDown()); };
        for (int i = 0; i < (int) divisiones().size(); ++i) div.addItem (tx (divisiones()[(size_t) i].nombre), i + 1); div.setTooltip ("Cada cuanto se corta"); div.onChange = [this] { p.division = div.getSelectedId() - 1; if (p.corte == cTempo) p.recortar(); };
        bpm.setSliderStyle (juce::Slider::LinearBar); bpm.setRange (40, 240, 0.01); bpm.textFromValueFunction = [] (double v) { return "Audio a " + String (v, 1) + " BPM"; }; bpm.setTooltip (tx ("El tempo del audio. Si no lo acertó, escríbelo con doble clic")); bpm.onValueChange = [this] { if (! bpm.isMouseButtonDown()) p.ponerBpm (bpm.getValue()); }; bpm.onDragEnd = [this] { p.ponerBpm (bpm.getValue()); }; mitad.setButtonText ("1/2"); mitad.setTooltip (tx ("El tempo es la mitad")); mitad.onClick = [this] { if (p.muestra != nullptr) p.ponerBpm (p.muestra->bpm * 0.5); }; doble.setButtonText ("x2"); doble.setTooltip ("El tempo es el doble"); doble.onClick = [this] { if (p.muestra != nullptr) p.ponerBpm (p.muestra->bpm * 2); };
        for (auto* s : { &sens, &partes, &bpm }) { s->setSliderSnapsToMousePosition (false); s->setColour (juce::Slider::trackColourId, juce::Colour (0xff80559b)); s->setColour (juce::Slider::backgroundColourId, col::tenue.withAlpha (0.35f)); } for (juce::Component* c : std::initializer_list<juce::Component*> { &sens, &partes, &div, &bpm, &mitad, &doble, &onda }) addAndMakeVisible (c); for (auto* b : { &mitad, &doble }) b->setWantsKeyboardFocus (false);
        onda.alPedir = [this] { pedir(); }; onda.menu = [this] (int i) { menuTrozo (i); };
        // El trozo elegido
        struct T { const char *n, *a; double lo, hi, paso; }; static const T tt[5] { { "Tono", "Sube o baja este trozo", -24, 24, 0.1 }, { "Formante", "Voz más pequeña o más grande", -12, 12, 0.1 }, { "Duración", "Alarga o acorta sin cambiar el tono", 25, 400, 1 }, { "Volumen", "", -40, 12, 0.1 }, { "Paneo", "Izquierda o derecha", -100, 100, 1 } };
        for (int i = 0; i < 5; ++i) { auto& k = propias[(size_t) i]; k.nombre (tt[i].n, tt[i].a, col::luz); k.s.setRange (tt[i].lo, tt[i].hi, tt[i].paso); if (i == 2) k.s.setSkewFactorFromMidPoint (100); k.s.setDoubleClickReturnValue (true, i == 2 ? 100 : 0); k.s.textFromValueFunction = [i] (double v) { return i == 4 ? (std::abs (v) < 0.5 ? String ("Centro") : (v < 0 ? "Izq " : "Der ") + String (juce::roundToInt (std::abs (v)))) : textoGeneral (i == 0 ? gTono : i == 1 ? gFormante : i == 2 ? gLargo : gVol, (float) v); }; k.s.onDragStart = [this] { p.anotar(); }; k.s.onValueChange = [this, i] { const auto v = (float) propias[(size_t) i].s.getValue(); p.cambiarTrozo (p.elegido, [&] (Trozo& t) { (i == 0 ? t.tono : i == 1 ? t.formante : i == 2 ? t.largo : i == 3 ? t.vol : t.pan) = v; }, false); }; addAndMakeVisible (k); }
        boton (reves, "Al revés", "Suena de atrás hacia delante", [this] { p.cambiarTrozo (p.elegido, [] (Trozo& t) { t.reves = ! t.reves; }); }); boton (tecla, "", "Pulsa aquí y luego la tecla o la nota de tu teclado MIDI que quieras para este trozo", [this] { empezarAprender(); });
        static const int cuales[7] { gTono, gFormante, gLargo, gAtaque, gFinal, gFiltro, gVol }; for (int i = 0; i < 7; ++i) { auto& k = todas[(size_t) i]; const int g = cuales[i]; k.nombre (kGen[g].nombre, kGen[g].ayuda, juce::Colour (0xffa877c4)); k.union_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.arbol, kGen[g].id, k.s); k.s.setDoubleClickReturnValue (true, kGen[g].def); addAndMakeVisible (k); }
        for (int i = 0; i < kModos; ++i) { boton (modos[(size_t) i], nombreModo (i), ayudaModo (i), [this, i] { p.poner (gModo, (float) i); }); modos[(size_t) i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff80559b)); } for (int i = 0; i < 4; ++i) { const int g = gUno + i; boton (llaves[(size_t) i], kGen[g].nombre, kGen[g].ayuda, [this, g] { p.poner (g, p.si (g) ? 0.f : 1.f); }); llaves[(size_t) i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); }
        teclas.propia = [this] (char c) { return p.si (gMelodia) ? -2 : p.notaDeTecla (c); }; teclas.tocar = [this] (int t, float v) { if (p.tocar) p.tocar (t, v); }; setSize (kAncho, kAlto); poner(); startTimerHz (30);
    }
    ~Contenido() override { p.aprender = -1; teclas.soltarTodo(); setLookAndFeel (nullptr); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (p.aprender.load() >= 0) { const auto c = juce::CharacterFunctions::toUpperCase (k.getTextCharacter()); if (k == juce::KeyPress::escapeKey) p.aprender = -1; else if (c >= 'A' && c <= 'Z') { const int i = p.aprender.exchange (-1); ignorar = true; p.cambiarTrozo (i, [&] (Trozo& t) { for (auto& o : p.trozos) if (o.tecla == (int) c) o.tecla = 0; t.tecla = (int) c; }); } return true; }
        if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { p.deshacer(); return true; } if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { p.juntar (p.elegido); return true; } return teclas.pulsada (k);
    }
    bool keyStateChanged (bool) override { if (ignorar || p.aprender.load() >= 0) { bool alguna = false; for (const char* c = teclas.letras(); *c; ++c) alguna = alguna || juce::KeyPress::isKeyCurrentlyDown (*c); if (! alguna) ignorar = false; return true; } return teclas.mirar(); }
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() == 1; } void filesDropped (const juce::StringArray& f, int, int) override { cargar (juce::File (f[0])); }
    void cargar (const juce::File& f) { String e; const bool ok = p.cargar (f, e); if (e.isNotEmpty()) decir (e); else if (ok) decir (String (p.trozos.size()) + " trozos a " + String (p.muestra->bpm, 1) + " BPM"); onda.zoom = 1; onda.desde = 0; }
    void pedir() { selector = std::make_unique<juce::FileChooser> ("Elige un audio", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg;*.m4a;*.wma"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) cargar (c.getResult()); }); }
    void decir (const String& s) { mensaje = s; vida = 210; repaint(); }
    void empezarAprender() { if (p.muestra == nullptr) return; teclas.soltarTodo(); p.aprendida = -1; p.aprender = p.aprender.load() >= 0 ? -1 : p.elegido; grabKeyboardFocus(); }
    void menuEstilos() { juce::PopupMenu m; for (int i = 0; i < (int) estilos().size(); ++i) m.addItem (tx (estilos()[(size_t) i].nombre) + ":  " + tx (estilos()[(size_t) i].para), [this, i] { ponerEstilo (i); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (estilo)); }
    void ponerEstilo (int i) { if (p.muestra == nullptr) p.ponerMuestra (vozDeEjemplo()); p.ponerEstilo (i); decir (tx (estilos()[(size_t) i].para) + "."); }
    void escribirNotas (int o) { double l = 4; const auto n = p.notasDe (o, l, juce::Random::getSystemRandom().nextInt()); if (n.empty()) { decir ("Carga primero un audio."); return; } if (p.si (gMelodia)) p.poner (gMelodia, 0); if (p.ponerNotas) p.ponerNotas (n, l); decir (tx ("Notas escritas. Pulsa «Tocar» abajo, o abre el piano roll para cambiarlas.")); }
    void menuNotas() { juce::PopupMenu m; for (int i = 0; i < kOrdenes; ++i) m.addItem (tx (nombreOrden (i)), [this, i] { escribirNotas (i); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (escribir_)); }
    void menuTrozo (int i)
    {
        juce::PopupMenu m; m.addSectionHeader ("Trozo " + String (i + 1)); m.addItem (tx ("Al revés"), true, p.trozos[(size_t) i].reves, [this, i] { p.cambiarTrozo (i, [] (Trozo& t) { t.reves = ! t.reves; }); }); m.addItem ("Unir con el anterior   (Supr)", i > 0, false, [this, i] { p.juntar (i); }); m.addItem ("Partir por la mitad", [this, i] { const auto t = p.trozos[(size_t) i]; p.partir ((t.ini + t.fin) * 0.5); }); m.addItem ("Elegir su tecla o su nota MIDI", [this] { empezarAprender(); }); m.addItem ("Volver a su tecla de siempre", p.trozos[(size_t) i].nota >= 0 || p.trozos[(size_t) i].tecla != 0, false, [this, i] { p.cambiarTrozo (i, [] (Trozo& t) { t.nota = -1; t.tecla = 0; }); }); m.addItem ("Quitar sus cambios", [this, i] { p.cambiarTrozo (i, [] (Trozo& t) { Trozo n; n.ini = t.ini; n.fin = t.fin; n.nota = t.nota; n.tecla = t.tecla; t = n; }); }); m.addItem ("Copiar sus cambios a todos", [this, i] { p.anotar(); const auto o = p.trozos[(size_t) i]; for (auto& t : p.trozos) { t.tono = o.tono; t.formante = o.formante; t.largo = o.largo; t.vol = o.vol; t.pan = o.pan; t.reves = o.reves; } p.publicar(); }); m.showMenuAsync (juce::PopupMenu::Options());
    }
    // El trozo elegido, con sus cambios, como archivo
    juce::File hacerTrozo()
    {
        if (p.muestra == nullptr) return {}; auto q = std::make_unique<Procesador>(); { juce::MemoryBlock m; p.Procesador::getStateInformation (m); q->setStateInformation (m.getData(), (int) m.getSize()); } q->poner (gModo, mGolpe); q->tempoLibre = p.tempoVisto.load(); const double sr = 48000; q->setRateAndBufferSizeDetails (sr, 512); q->prepareToPlay (sr, 512); const int tope = (int) (sr * 120); juce::AudioBuffer<float> t (2, tope), b (2, 512); t.clear(); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, p.si (gMelodia) ? kNotaMelodia : p.notaDe (p.elegido), 1.f), 0); int n = 0; for (; n + 512 <= tope; n += 512) { q->processBlock (b, m); for (int c = 0; c < 2; ++c) t.copyFrom (c, n, b, c, 0, 512); if (q->cabezas[0].load() < 0) { n += 512; break; } }
        while (n > 1 && t.getMagnitude (n - 1, 1) < 1.0e-5f) --n; const auto f = carpetaTrozos().getChildFile (juce::File::createLegalFileName (p.muestra->nombre + " " + String (p.elegido + 1)) + ".wav").getNonexistentSibling(); if (! f.getParentDirectory().createDirectory()) return {}; auto o = std::make_unique<juce::FileOutputStream> (f); if (! o->openedOk()) return {}; std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (o.get(), sr, 2, 24, {}, 0)); if (w == nullptr) return {}; o.release(); w->writeFromAudioSampleBuffer (t, 0, n); w.reset(); return f;
    }
    void poner()
    {
        const bool hay = p.muestra != nullptr; for (int i = 0; i < kCortes; ++i) cortes[(size_t) i].setToggleState (p.corte == i, juce::dontSendNotification); sens.setVisible (p.corte == cGolpes); div.setVisible (p.corte == cTempo); partes.setVisible (p.corte == cPartes); sens.setValue (p.sensibilidad, juce::dontSendNotification); partes.setValue (p.partes, juce::dontSendNotification); div.setSelectedId (p.division + 1, juce::dontSendNotification); if (hay && ! bpm.isMouseButtonDown()) bpm.setValue (p.muestra->bpm, juce::dontSendNotification); for (juce::Component* c : std::initializer_list<juce::Component*> { &bpm, &mitad, &doble, &ficha, &escribir_, &tecla, &reves }) c->setEnabled (hay);
        if (p.elegido < (int) p.trozos.size()) { const auto& t = p.trozos[(size_t) p.elegido]; const float v[5] { t.tono, t.formante, t.largo, t.vol, t.pan }; for (int i = 0; i < 5; ++i) { propias[(size_t) i].setEnabled (true); if (! propias[(size_t) i].s.isMouseButtonDown()) propias[(size_t) i].s.setValue (v[i], juce::dontSendNotification); } reves.setToggleState (t.reves, juce::dontSendNotification); } else for (auto& k : propias) k.setEnabled (false); onda.repaint(); repaint();
    }
    void timerCallback() override
    {
        if (vista != p.revision) { vista = p.revision; poner(); } if (const int n = p.aprendida.exchange (-1); n >= 0) if (const int i = p.aprender.exchange (-1); i >= 0) p.cambiarTrozo (i, [&] (Trozo& t) { t.nota = n; }); if (! hasKeyboardFocus (true)) teclas.mirar (false);
        const int m = (int) p.gen (gModo); for (int i = 0; i < kModos; ++i) modos[(size_t) i].setToggleState (i == m, juce::dontSendNotification); for (int i = 0; i < 4; ++i) llaves[(size_t) i].setToggleState (p.si (gUno + i), juce::dontSendNotification); if (const bool mel = p.si (gMelodia); mel != melodia) { melodia = mel; teclas.soltarTodo(); if (p.alCambiar) p.alCambiar(); onda.repaint(); }
        const int i = p.elegido, k = p.teclaDe (i), n = p.notaDe (i); tecla.setButtonText (p.aprender.load() >= 0 ? tx ("Pulsa una tecla...") : n < 0 ? String ("Tecla") : (k > 0 ? "Tecla " + String::charToString ((juce::juce_wchar) k) + ", " : String()) + "nota " + juce::MidiMessage::getMidiNoteName (n, true, true, 3)); tecla.setToggleState (p.aprender.load() >= 0, juce::dontSendNotification);
        bool vivo = false; for (auto& c : p.cabezas) vivo = vivo || c.load() >= 0; for (auto& l : p.luz) { const float v = l.load(); if (v > 0.01f) { l = v * 0.85f; vivo = true; } else if (v > 0) l = 0.f; } if (vivo || antesVivo) onda.repaint(); antesVivo = vivo; if (vida > 0 && --vida == 0) { mensaje = {}; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); g.setColour (col::crema); g.fillRect (0, 0, kAncho, 58); for (int i = 0; i < 8; ++i) { g.setColour (colorPad (i)); g.fillRect (i * kAncho / 8, 58, kAncho / 8 + 1, 4); } rotulo (g, "DIONISO", { 16, 7, 150, 30 }, 27.f, col::tinta, true); rotulo (g, tx ("trocea voces y canciones"), { 17, 36, 180, 16 }, 12.f, col::tinta); rotulo (g, mensaje.isNotEmpty() ? mensaje : p.muestra != nullptr ? p.muestra->nombre : String(), { 712, 10, 352, 38 }, 14.f, col::tinta, mensaje.isEmpty(), juce::Justification::centredRight);
        g.setColour (col::panel); g.fillRoundedRectangle (juce::Rectangle<float> (12, 414, 452, 184), 6.f); g.fillRoundedRectangle (juce::Rectangle<float> (474, 414, 594, 184), 6.f); rotulo (g, p.trozos.empty() ? String ("Trozo") : "Trozo " + String (p.elegido + 1) + " de " + String (p.trozos.size()), { 26, 420, 160, 22 }, 15.f, col::luz, true); rotulo (g, "Todos los trozos", { 488, 420, 160, 22 }, 15.f, juce::Colour (0xffc9a3e0), true);
    }
    void resized() override
    {
        int a = 200; auto pon = [&] (juce::Component& c, int w) { c.setBounds (a, 14, w, 30); a += w + 6; }; pon (abrir, 100); pon (ejemplo, 108); pon (estilo, 74); pon (escribir_, 106); pon (deshacer, 80); a = 12; auto fila = [&] (juce::Component& c, int w) { c.setBounds (a, 72, w, 28); a += w + 6; }; for (auto& c : cortes) fila (c, 104); a += 8; sens.setBounds (a, 72, 170, 28); partes.setBounds (a, 72, 170, 28); div.setBounds (a, 72, 170, 28); a += 190; fila (bpm, 150); fila (mitad, 40); fila (doble, 40); ficha.setBounds (kAncho - 12 - 120, 72, 120, 28); onda.setBounds (12, 110, kAncho - 24, 294);
        for (int i = 0; i < 5; ++i) propias[(size_t) i].setBounds (20 + i * 88, 446, 84, 98); reves.setBounds (24, 558, 90, 28); tecla.setBounds (122, 558, 190, 28); for (int i = 0; i < 7; ++i) todas[(size_t) i].setBounds (480 + i * 84, 446, 80, 98); a = 484; const int wm[4] { 66, 118, 164, 136 }; for (int i = 0; i < kModos; ++i) { modos[(size_t) i].setBounds (a, 566, wm[i], 26); a += wm[i] + 4; } a = 640; const int wl[4] { 98, 118, 72, 80 }; for (int i = 0; i < 4; ++i) { llaves[(size_t) i].setBounds (a, 419, wl[i], 23); a += wl[i] + 5; }
    }
    Procesador& p; Onda onda; olimpo::Teclas teclas;
private:
    hefesto::Aspecto aspecto; Boton abrir, ejemplo, estilo, deshacer, escribir_, reves, tecla; juce::TextButton mitad, doble; Ficha ficha; std::array<Boton, kCortes> cortes; std::array<Boton, kModos> modos; std::array<Boton, 4> llaves; juce::Slider sens, partes, bpm; juce::ComboBox div; std::array<Perilla, 5> propias; std::array<Perilla, 7> todas; std::unique_ptr<juce::FileChooser> selector; String mensaje; int vida = 0, vista = -1; bool melodia = false, antesVivo = false, ignorar = false;
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Procesador& p) : AudioProcessorEditor (p), contenido (p) { addAndMakeVisible (contenido); setResizable (true, true); setResizeLimits (720, 407, 2160, 1220); getConstrainer()->setFixedAspectRatio ((double) Contenido::kAncho / Contenido::kAlto); setSize (Contenido::kAncho, Contenido::kAlto); }
    void resized() override { contenido.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) Contenido::kAncho)); contenido.setTopLeftPosition (0, 0); } Contenido contenido;
};
inline juce::AudioProcessorEditor* Procesador::createEditor() { return new Editor (*this); }
}
