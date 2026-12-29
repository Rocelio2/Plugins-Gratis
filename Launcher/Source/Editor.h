#pragma once
#include "VistaGrabar.h"
#include "Plantillas.h"

namespace olimpo
{
// El plugin con una franja encima que dice en que pista esta y lleva a sus notas
struct ConFranja : juce::Component
{
    static constexpr int kFranja = 36;
    ConFranja (juce::AudioProcessorEditor* x, const String& donde, juce::Colour c, bool instrumento, bool conNotas) : ed (x), texto (donde), color (c)
    {
        setLookAndFeel (&aspecto); addAndMakeVisible (*ed); auto pon = [this] (Boton& b, const char* t) { b.setTooltip (tx (t)); addAndMakeVisible (b); }; pon (tocar, "Toca o para la canción. También con espacio o Enter"); ponerTocar (false); tocar.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a)); if (instrumento) pon (notas, "Escribe las notas que toca este instrumento en la canción"); notas.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3f9c86)); notas.setColour (juce::TextButton::textColourOffId, col::crema); if (conNotas) pon (pasar, "Copia en la pista las notas del piano roll que hay dentro de este instrumento"); setSize (ed->getWidth(), ed->getHeight() + kFranja);
    }
    ~ConFranja() override { ed = nullptr; setLookAndFeel (nullptr); }
    void ponerTocar (bool suena) { tocar.setToggleState (suena, juce::dontSendNotification); tocar.setButtonText (tx (suena ? "■  Parar" : "▶  Play")); }
    void paint (juce::Graphics& g) override { g.setColour (col::crema); g.fillRect (0, 0, getWidth(), kFranja); g.setColour (color); g.fillRect (0, 0, 7, kFranja); const int fin = pasar.getWidth() > 0 ? pasar.getX() : notas.getWidth() > 0 ? notas.getX() : getWidth(), x = tocar.getRight() + 10; if (fin - x > 50) rotulo (g, texto, { x, 0, fin - x - 6, kFranja }, 14.f, col::tinta, true); }
    void resized() override { auto t = juce::Rectangle<int> (0, 0, getWidth(), kFranja).reduced (6).withTrimmedLeft (8); tocar.setBounds (t.removeFromLeft (92)); if (notas.getParentComponent() == this) { notas.setBounds (t.removeFromRight (juce::jmin (128, t.getWidth()))); t.removeFromRight (6); } if (pasar.getParentComponent() == this) pasar.setBounds (t.getWidth() >= 176 ? t.removeFromRight (176) : juce::Rectangle<int>()); repaint (0, 0, getWidth(), kFranja); if (ed == nullptr || dentro) return; const juce::ScopedValueSetter<bool> v (dentro, true); ed->setBounds (0, kFranja, getWidth(), juce::jmax (1, getHeight() - kFranja)); }
    void childBoundsChanged (juce::Component* c) override { if (dentro || ed == nullptr || c != ed.get()) return; { const juce::ScopedValueSetter<bool> v (dentro, true); ed->setTopLeftPosition (0, kFranja); setSize (ed->getWidth(), ed->getHeight() + kFranja); } }
    std::unique_ptr<juce::AudioProcessorEditor> ed; hefesto::Aspecto aspecto; String texto; juce::Colour color; Boton tocar, notas { "Notas de la pista" }, pasar { "Pasar sus notas a la pista" }; bool dentro = false; juce::TooltipWindow ayuda { this };
};

struct VentanaPlugin : juce::DocumentWindow // La ventana propia de cada instrumento o efecto
{
    VentanaPlugin (UnidadPtr q, const String& donde, juce::Colour color, bool instrumento, bool conNotas, std::function<void (VentanaPlugin*)> f) : DocumentWindow (q->nombre, col::fondo, DocumentWindow::closeButton), u (std::move (q)), cerrar (std::move (f))
    {
        setUsingNativeTitleBar (true); auto* ed = u->p->createEditorIfNeeded(); if (ed == nullptr) ed = new juce::GenericAudioProcessorEditor (*u->p); const bool estira = ed->isResizable(); franja = new ConFranja (ed, donde, color, instrumento, conNotas); setContentOwned (franja, true); setResizable (estira, false); setAlwaysOnTop (true); centreWithSize (getWidth(), getHeight()); setVisible (true); ++u->ventanas;
    }
    ~VentanaPlugin() override { --u->ventanas; clearContentComponent(); }
    void closeButtonPressed() override { cerrar (this); }
    // Lo que el plugin no use: espacio y Enter tocan la cancion. Al escribir un texto, el cuadro de texto se los queda antes
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) return false; return tecla && tecla (k); } std::function<bool (const juce::KeyPress&)> tecla;
    UnidadPtr u; std::function<void (VentanaPlugin*)> cerrar; ConFranja* franja = nullptr;
};

class Fichas : public juce::Component // Los WAV recien exportados: se arrastran a la pista del DAW
{
public:
    explicit Fichas (Estudio& x) : e (x) { carpeta.onClick = [this] { if (! e.exportados.empty()) e.exportados[0].archivo.revealToUser(); }; cerrar.onClick = [this] { e.exportados.clear(); ++e.revision; }; addAndMakeVisible (carpeta); addAndMakeVisible (cerrar); }
    juce::Rectangle<int> ficha (int i) const { const int n = juce::jmax (1, (int) e.exportados.size()), w = juce::jmin (230, (getWidth() - 330) / n); return { 116 + i * w, 5, w - 6, getHeight() - 10 }; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff2c5f54)); rotulo (g, "Archivo listo", { 14, 0, 100, getHeight() }, 14.f, col::crema, true); for (int i = 0; i < (int) e.exportados.size(); ++i) { const auto r = ficha (i); g.setColour (col::crema); g.fillRoundedRectangle (r.toFloat(), 5.f); g.setColour (juce::Colour (0xff3f9c86)); for (int k = 0; k < 7; ++k) { const float h = 5.f + 12.f * std::abs (std::sin ((float) k * 1.3f + 0.6f)); g.fillRect ((float) r.getX() + 9.f + (float) k * 3.f, (float) r.getCentreY() - h * 0.5f, 2.f, h); } rotulo (g, e.exportados[(size_t) i].nombre, r.withTrimmedLeft (36).withTrimmedRight (6), 12.5f, col::tinta, true); }
    }
    void mouseMove (const juce::MouseEvent& m) override { setMouseCursor (cual (m) >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseDrag (const juce::MouseEvent& m) override { if (yendo || m.getDistanceFromDragStart() < 6) return; const int i = cual (m.withNewPosition (m.getMouseDownPosition())); if (i < 0) return; yendo = true; juce::DragAndDropContainer::performExternalDragDropOfFiles ({ e.exportados[(size_t) i].archivo.getFullPathName() }, false, this, [s = SafePointer<Fichas> (this)] { if (s != nullptr) s->yendo = false; }); }
    void mouseUp (const juce::MouseEvent&) override { yendo = false; }
    void resized() override { auto r = getLocalBounds().reduced (8, 6); cerrar.setBounds (r.removeFromRight (28)); r.removeFromRight (6); carpeta.setBounds (r.removeFromRight (120)); }
private:
    int cual (const juce::MouseEvent& m) const { for (int i = 0; i < (int) e.exportados.size(); ++i) if (ficha (i).contains (m.getPosition())) return i; return -1; } Estudio& e; Boton carpeta { "Abrir carpeta" }, cerrar { "x" }; bool yendo = false;
};

// Al sacar un arrastre de la ventana se convierte en un archivo para el DAW
inline bool archivosDe (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& f, bool& mover) { const auto s = d.description.toString(); if (! s.startsWith ("audio:") && ! s.startsWith ("clip:")) return false; f.add (s.fromFirstOccurrenceOf (":", false, false)); mover = false; return true; }

// Un panel fuera de su sitio. Vuelve al arrastrarlo encima de donde estaba, o al cerrarlo
struct VentanaPanel : juce::DocumentWindow, juce::DragAndDropContainer
{
    VentanaPanel (const String& n, juce::Component& c, juce::LookAndFeel& l) : DocumentWindow (n, col::fondo, DocumentWindow::closeButton) { setLookAndFeel (&l); setUsingNativeTitleBar (true); setContentNonOwned (&c, false); setResizable (true, false); setAlwaysOnTop (true); }
    ~VentanaPanel() override { clearContentComponent(); setLookAndFeel (nullptr); }
    void closeButtonPressed() override { juce::MessageManager::callAsync ([v = volver] { v(); }); } void moved() override { DocumentWindow::moved(); movida = true; }
    bool keyPressed (const juce::KeyPress& k) override { return tecla && tecla (k); } bool keyStateChanged (bool) override { return teclas && teclas(); }
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& f, bool& m) override { return archivosDe (d, f, m); }
    std::function<void()> volver; std::function<bool (const juce::KeyPress&)> tecla; std::function<bool()> teclas; bool movida = false;
};

// La pestana o el titulo de un panel: un clic lo muestra, y arrastrarlo fuera lo suelta
struct Asa : Boton
{
    void mouseDrag (const juce::MouseEvent& m) override { if (! fuera && m.getDistanceFromDragStart() > 24 && soltar && soltar (m.getScreenPosition())) { fuera = true; setState (buttonNormal); } if (fuera && mover) mover (m.getScreenPosition()); else if (! fuera) Boton::mouseDrag (m); }
    void mouseUp (const juce::MouseEvent& m) override { if (fuera) { fuera = false; if (dejar) dejar (m.getScreenPosition()); setState (buttonNormal); return; } Boton::mouseUp (m); }
    std::function<bool (juce::Point<int>)> soltar; std::function<void (juce::Point<int>)> mover, dejar; bool fuera = false;
};
struct Divisor : juce::Component { explicit Divisor (bool h) : horizontal (h) { setMouseCursor (h ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::LeftRightResizeCursor); } void paint (juce::Graphics& g) override { g.fillAll (isMouseOverOrDragging() ? col::tenue : col::fondo); } void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent&) override { if (coger) coger(); } void mouseDrag (const juce::MouseEvent& m) override { if (tirar) tirar (horizontal ? m.getScreenY() - m.getMouseDownScreenY() : m.getScreenX() - m.getMouseDownScreenX()); } bool horizontal; std::function<void()> coger; std::function<void (int)> tirar; };

// Una ventana dentro de Olimpo, por encima de las pistas. Se mueve por su titulo y se estira por la esquina
class Flotante : public juce::Component
{
public:
    static constexpr int kTitulo = 32;
    Flotante()
    {
        auto pon = [this] (Boton& b, const char* t, const char* ayuda) { b.setButtonText (tx (t)); b.setTooltip (tx (ayuda)); addChildComponent (b); }; pon (tocar, "", "Toca o para la canción. También con espacio o Enter"); tocar.setVisible (true); tocar.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a)); ponerTocar (false); pon (accion, "", ""); pon (sacar, "Sacar", "Ponerlo en una ventana aparte, por ejemplo en otra pantalla"); pon (cerrar, "x", "Cerrar. También con Esc"); sacar.setVisible (true); cerrar.setVisible (true);
        accion.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3f9c86)); accion.setColour (juce::TextButton::textColourOffId, col::crema); limites.setMinimumSize (560, 220); limites.setMinimumOnscreenAmounts (kTitulo, 120, kTitulo, 120); esquina.setAlwaysOnTop (true); addAndMakeVisible (esquina);
    }
    void ponerTocar (bool suena) { tocar.setToggleState (suena, juce::dontSendNotification); tocar.setButtonText (tx (suena ? "■  Parar" : "▶  Play")); }
    void poner (juce::Component& x) { c = &x; addAndMakeVisible (x); resized(); }
    void paint (juce::Graphics& g) override { g.fillAll (col::fondo); auto r = getLocalBounds(); g.setColour (col::crema); g.fillRect (r.removeFromTop (kTitulo)); g.setColour (color); g.fillRect (0, 0, 7, kTitulo); rotulo (g, titulo, { 17, 0, juce::jmax (40, tocar.getX() - 24), kTitulo }, 15.f, col::tinta, true); }
    void paintOverChildren (juce::Graphics& g) override { g.setColour (col::crema); g.drawRect (getLocalBounds(), 2); }
    void mouseDown (const juce::MouseEvent& m) override { if (! fijo) arrastre.startDraggingComponent (this, m); }
    void mouseUp (const juce::MouseEvent& m) override { if (fuera) { fuera = false; if (dejar) dejar (m.getScreenPosition()); } }
    void mouseDrag (const juce::MouseEvent& m) override { if (fijo) { if (! fuera && m.getDistanceFromDragStart() > 24 && soltar && soltar (m.getScreenPosition())) fuera = true; if (fuera && mover) mover (m.getScreenPosition()); return; } if (m.getDistanceFromDragStart() < 4 && ! movida) return; movida = true; arrastre.dragComponent (this, m, &limites); }
    void mouseDoubleClick (const juce::MouseEvent& m) override { if (fijo || m.y > kTitulo || getParentComponent() == nullptr) return; const auto todo = zona ? zona() : getParentComponent()->getLocalBounds(); movida = true; if (getBounds() == todo) setBounds (antes); else { antes = getBounds(); setBounds (todo); } }
    void resized() override { auto r = getLocalBounds().reduced (2).withTrimmedTop (-2); auto t = r.removeFromTop (kTitulo).reduced (5, 4); cerrar.setBounds (t.removeFromRight (28)); t.removeFromRight (5); sacar.setBounds (t.removeFromRight (62)); t.removeFromRight (5); if (accion.isVisible()) { accion.setBounds (t.removeFromRight (juce::jmin (160, t.getWidth() / 3))); t.removeFromRight (5); } tocar.setBounds (t.removeFromRight (92)); if (c != nullptr && c->getParentComponent() == this) c->setBounds (r); esquina.setBounds (getWidth() - 16, getHeight() - 16, 16, 16); }
    String titulo; juce::Colour color = col::tenue; Boton tocar, accion, sacar, cerrar; bool movida = false; std::function<juce::Rectangle<int>()> zona;
    // Fijo: ocupa el sitio de abajo, y al arrastrar su titulo sale a su propia ventana
    void ponerFijo() { fijo = true; esquina.setVisible (false); } bool fuera = false; std::function<bool (juce::Point<int>)> soltar; std::function<void (juce::Point<int>)> mover, dejar;
private:
    struct Esquina : juce::ResizableCornerComponent { Esquina (Flotante& f, juce::ComponentBoundsConstrainer& l) : ResizableCornerComponent (&f, &l), dueno (f) {} void mouseDrag (const juce::MouseEvent& m) override { dueno.movida = true; ResizableCornerComponent::mouseDrag (m); } Flotante& dueno; };
    juce::Component* c = nullptr; juce::ComponentDragger arrastre; bool fijo = false; juce::ComponentBoundsConstrainer limites; Esquina esquina { *this, limites }; juce::Rectangle<int> antes { 60, 60, 900, 380 };
};

// Los proyectos abiertos, uno en cada pestana
class Pestanas : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Pestanas (Estudio& x) : e (x) { mas.setTooltip ("Proyecto nuevo"); mas.onClick = [this] { if (nuevo) nuevo(); }; addAndMakeVisible (mas); }
    int ancho() const { return juce::jlimit (70, 170, (getWidth() - 40) / juce::jmax (1, (int) e.abiertos.size())); }
    void paint (juce::Graphics& g) override { const int w = ancho(); for (int i = 0; i < (int) e.abiertos.size(); ++i) { const juce::Rectangle<int> r (i * w, 3, w - 4, getHeight() - 3); const bool el = i == e.proyectoActual; g.setColour (el ? col::cremaOscura : col::panel.brighter (0.08f)); g.fillRoundedRectangle (r.toFloat(), 4.f); const bool cambios = (el ? e.sinGuardar : e.abiertos[(size_t) i].sinGuardar) > 0; rotulo (g, e.nombreAbierto (i) + (cambios ? " *" : ""), r.reduced (9, 0).withTrimmedRight (14), 12.5f, el ? col::tinta : col::crema, el); rotulo (g, "x", r.withTrimmedLeft (r.getWidth() - 19), 12.f, el ? col::tinta : col::tenue); } }
    void mouseDown (const juce::MouseEvent& m) override { const int w = ancho(), i = m.x / w; if (i < 0 || i >= (int) e.abiertos.size()) return; if (m.x % w > w - 24) { if (cerrar) cerrar (i); } else if (ir) ir (i); }
    void mouseDoubleClick (const juce::MouseEvent& m) override { const int w = ancho(); if (m.x / w == e.proyectoActual && m.x % w <= w - 24 && renombrar) renombrar(); }
    void resized() override { colocar(); } void colocar() { mas.setBounds (juce::jmin (getWidth() - 28, (int) e.abiertos.size() * ancho() + 2), 5, 26, getHeight() - 8); repaint(); }
    std::function<void()> nuevo, renombrar; std::function<void (int)> cerrar, ir;
private:
    Estudio& e; Boton mas { "+" };
};

class Contenido : public juce::Component, private juce::Timer
{
public:
    static constexpr int kAncho = 1280, kAlto = 780, kMinAncho = 1090, kMinAlto = 640; enum { pNotas, pPista, pMixer, pCurva, pAudios, pSonidos, kPaneles };
    explicit Contenido (Estudio& x) : e (x), tienda (x), cancion (x, sel), notas (x, sel), pista (x, sel), teoria (x, sel), plugins (x, tienda), fichas (x), grabadora (x, sel), mixer (x, sel), curva (x, sel), audios (x), sonidos (x, sel), portada (x), exportadora (x), pestanas (x)
    {
        setLookAndFeel (&aspecto); setWantsKeyboardFocus (true); auto boton = [this] (Boton& b, const String& t, const char* ayuda, std::function<void()> f) { b.setButtonText (t); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        boton (tocar, "Play", "Espacio o Enter", [this] { alternar(); }); tocar.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3f9c86)); tocar.setColour (juce::TextButton::textColourOffId, col::crema); tocar.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a)); for (auto* c : { &compas, &raiz, &escala_ }) c->setWantsKeyboardFocus (false); boton (inicio, "|<", "Volver al principio", [this] { const double b = e.c.bucle ? e.c.bucleDesde : 0; e.motor.saltar = b; if (! e.motor.tocando) e.motor.posicion = b; }); for (int i = 0; i < 2; ++i) { boton (compases_[i], i == 0 ? "<<" : ">>", i == 0 ? "Un compás hacia atrás. Mantenlo pulsado para seguir" : "Un compás hacia delante. Mantenlo pulsado para seguir", [this, i] { moverCompas (i == 0 ? -1 : 1); }); compases_[i].setRepeatSpeed (400, 110); } boton (grabar, "Grabar", "Graba tu voz, un instrumento o un teclado MIDI. El punto rojo de cada pista graba directo en ella", [this] { if (e.grabandoMicro()) { e.terminarToma(); return; } if (e.motor.grabando) { e.motor.grabando = false; return; } grabadora.abrir (nullptr); });
        boton (metro, tx ("Metrónomo"), "Marca el tiempo mientras suena la canción. Nunca entra en lo que exportas", [this] { e.motor.clicSiempre = ! e.motor.clicSiempre; }); boton (bucle, "Bucle", "Repite el trozo marcado. Arrastra sobre los números para marcarlo", [this] { e.cambiar ([&] { e.c.bucle = ! e.c.bucle; }, false); }); boton (atras, "Deshacer", "Ctrl+Z", [this] { e.deshacer(); }); boton (exportar, "Exportar", "Ctrl+E. Elige qué, en qué formato y con qué calidad", [this] { exportadora.abrir(); }); boton (proyecto, "Proyecto", "Guardar, abrir y plantillas", [this] { menuProyecto(); }); boton (pantalla, "Pantalla completa", "F11", [] { if (sistema.pantalla) sistema.pantalla(); });
        const char* t[] { "Volver a la canción", "Escalas y acordes", "Descargar" }; for (int i = 0; i < 3; ++i) boton (vistas[i], tx (t[i]), "", [this, i] { ver (vista == i ? 0 : i); }); vistas[2].setTooltip (tx ("Descargar, actualizar y borrar los plugins de Olimpo")); grabar.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a)); for (auto* b : { &bucle, &metro }) b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86));
        juce::Component* cs[] { &notas, &pista, &mixer, &curva, &audios, &sonidos }; const char* n[] { "Piano roll", "Instrumentos y efectos", "Mixer", "Automatización", "Audios", "VST" };
        for (int i = 0; i < kPaneles; ++i) { auto& q = paneles[i]; q.c = cs[i]; q.nombre = tx (n[i]); auto& b = asas[i]; b.setButtonText (q.nombre); b.setTooltip (tx (i == pNotas ? "Muestra u oculta las notas de la pista elegida" : "Muéstralo u ocúltalo. Arrástralo fuera para tenerlo en su propia ventana")); b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); b.onClick = [this, i] { pulsarAsa (i); }; b.soltar = [this, i] (juce::Point<int> m) { if (flota (i) || paneles[i].ventana != nullptr || (casa (i).contains (m) && ! enmarcado (i))) return false; soltar (i, m); return true; }; b.mover = [this, i] (juce::Point<int> m) { if (auto* v = paneles[i].ventana.get()) { v->setTopLeftPosition (m.translated (-60, 8)); v->movida = false; ponerAviso (casa (i).contains (m) ? i : -1); } }; b.dejar = [this, i] (juce::Point<int> m) { ponerAviso (-1); if (casa (i).contains (m)) volver (i); }; if (i != pPista && i != pCurva) addAndMakeVisible (b); q.abierto = i == pMixer || i == pSonidos; if (! enmarcado (i)) { addChildComponent (q.c); continue; }
            auto& f = flot[i]; if (acoplado (i)) { f.ponerFijo(); f.soltar = b.soltar; f.mover = b.mover; f.dejar = b.dejar; } f.poner (*q.c); f.titulo = q.nombre; f.zona = [this] { return zonaLibre(); }; f.cerrar.onClick = [this, i] { cerrarPanel (i); }; f.tocar.onClick = [this] { alternar(); }; f.sacar.onClick = [this, i] { soltar (i, flot[i].getScreenPosition().translated (60, 0)); }; }
        flot[pNotas].accion.onClick = [this] { auto p = sel.pista; if (p == nullptr || p->audio || p->automatica) return; if (! p->instrumentos.empty()) { abrirPlugin (p->instrumentos[0]); return; } juce::PopupMenu m; llenarPlugins (m, e, false, [this, p] (String id) { if (e.sumarUnidad (p->instrumentos, id)) sel.llega (p, true); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (flot[pNotas].accion)); };
        for (int i = 0; i < 12; ++i) raiz.addItem (nombreNota (i), i + 1); { String grupo; for (int i = 0; i < (int) escalas().size(); ++i) { const auto& q = escalas()[(size_t) i]; if (tx (q.grupo) != grupo) escala_.addSectionHeading (grupo = tx (q.grupo)); escala_.addItem (tx (q.nombre), i + 1); } } raiz.setTooltip (tx ("Nota principal de la canción")); escala_.setTooltip (tx ("Escala de la canción. Se ilumina en el piano roll"));
        raiz.onChange = escala_.onChange = [this] { const int a = raiz.getSelectedId() - 1, b = escala_.getSelectedId() - 1; if (a >= 0 && b >= 0 && (a != e.c.raiz || b != e.c.escala)) e.cambiar ([&] { e.c.raiz = a; e.c.escala = b; }, false); }; addAndMakeVisible (raiz); addAndMakeVisible (escala_);
        tempo.setColour (juce::Slider::backgroundColourId, col::cremaOscura); tempo.setColour (juce::Slider::textBoxTextColourId, col::tinta); tempo.onValueChange = [this] { e.ponerTempo (tempo.getValue()); }; addAndMakeVisible (tempo);
        compas.addItemList (compases(), 1); compas.setTooltip (tx ("Compás. Dentro de un DAW se pone solo")); compas.onChange = [this] { if (compas.getSelectedId() > 0) e.ponerCompas (Compas::leer (compas.getText())); cancion.lineas.repaint(); }; addAndMakeVisible (compas);
        volumen.setSliderStyle (juce::Slider::LinearBar); volumen.setRange (-60, 6, 0.1); volumen.setSkewFactorFromMidPoint (-12); volumen.textFromValueFunction = [] (double v) { return String (v, 1) + " dB"; }; volumen.setColour (juce::Slider::trackColourId, juce::Colour (0xff3f9c86)); volumen.setColour (juce::Slider::backgroundColourId, col::tenue.withAlpha (0.5f)); volumen.setColour (juce::Slider::textBoxTextColourId, col::tinta); volumen.onValueChange = [this] { e.motor.volumen = (float) volumen.getValue(); }; volumen.setTooltip ("Volumen general"); volumen.setDoubleClickReturnValue (true, 0); addAndMakeVisible (volumen);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &cancion, &teoria, &plugins, &divBajo, &divIzq, &divDer }) addAndMakeVisible (c); addChildComponent (fichas); cancion.lineas.addChildComponent (portada); if (Estudio::deEscritorio()) addAndMakeVisible (pestanas); for (int i : { pNotas, pMixer, pPista, pCurva }) addChildComponent (flot[i]); for (juce::Component* c : std::initializer_list<juce::Component*> { &fichas, &grabadora, &exportadora, &velo }) addChildComponent (c);
        divBajo.coger = divIzq.coger = divDer.coger = [this] { antes[0] = altoBajo; antes[1] = anchoIzq; antes[2] = anchoDer; }; divBajo.tirar = [this] (int d) { altoBajo = antes[0] - d; resized(); }; divIzq.tirar = [this] (int d) { anchoIzq = antes[1] + d; resized(); }; divDer.tirar = [this] (int d) { anchoDer = antes[2] - d; resized(); };
        grabadora.elegida = [this] (PistaPtr p) { sel.pista = p; sel.clip = p->clips.empty() ? -1 : 0; cambioSeleccion(); }; sel.grabar = [this] (PistaPtr p) { grabadora.abrir (p); }; audios.alUsar = [this] (juce::File f) { if (Lineas::esMidi (f.getFullPathName())) cancion.lineas.alMidi (f, 0); else if (e.ponerSample (f, sel.pista, std::floor (juce::jmax (0.0, e.motor.posicion.load())))) { if (sel.pista == nullptr || ! sel.pista->audio) sel.pista = e.c.pistas.back(); sel.clip = (int) sel.pista->clips.size() - 1; } sel.cambio(); }; audios.alTrocear = [this] (juce::File f) { if (auto p = e.trocear (f, std::floor (juce::jmax (0.0, e.motor.posicion.load())))) { sel.pista = p; sel.clip = 0; } sel.cambio(); }; portada.abrir = [this] (juce::File f) { abrirArchivo (f); };
        sel.cambio = [this] { cambioSeleccion(); }; sel.abrirNotas = [this] { ver (0); verAbajo (pNotas); notas.rollo.centrar(); notas.rollo.grabKeyboardFocus(); }; sel.abrirCurva = [this] { ver (0); verAbajo (pCurva); }; sel.abrirPista = [this] { ver (0); verAbajo (pPista); }; sel.puesto = [this] (PistaPtr p, UnidadPtr u, bool inst) { recienPuesto (p, u, inst); }; sel.abrir = [this] (UnidadPtr u) { abrirPlugin (u); }; sel.exportar = [this] (PistaPtr p) { elegirDestino (Estudio::unaPista, p, "wav"); }; cancion.irAPlugins = pista.irAPlugins = sonidos.irAPlugins = [this] { ver (2); };
        pestanas.nuevo = [this] { cerrarVentanas(); portada.oculta = false; e.nuevoProyecto(); pestanas.colocar(); }; pestanas.ir = [this] (int i) { if (i != e.proyectoActual) { cerrarVentanas(); e.irAProyecto (i); pestanas.repaint(); } }; pestanas.cerrar = [this] (int i) { cerrarProyecto (i); }; pestanas.renombrar = [this] { pedirNombre(); };
        leerPaneles(); if (! e.c.pistas.empty()) { sel.pista = e.c.pistas[0]; sel.clip = sel.pista->clips.empty() ? -1 : 0; } setSize (kAncho, kAlto); ver (0); cambioSeleccion(); startTimerHz (30); if (e.wrapperType != juce::AudioProcessor::wrapperType_Undefined) tienda.mirar (false); // sin conexion no pasa nada
    }
    ~Contenido() override { stopTimer(); notas.panel.teclas.soltarTodo(); e.motor.oir (nullptr); if (e.wrapperType != juce::AudioProcessor::wrapperType_Undefined) guardarPaneles(); for (auto& p : paneles) p.ventana = nullptr; cerrarVentanas(); setLookAndFeel (nullptr); }

    void alternar() { if (e.motor.sigueDaw) { e.aviso = tx ("Ahora manda tu DAW: usa su botón de reproducir."); return; } e.motor.oir (nullptr); if (const double fin = cancion.lineas.final_(); ! e.motor.tocando && fin > 0 && e.motor.posicion.load() >= fin - 0.01) { const double b = e.c.bucle ? e.c.bucleDesde : 0; e.motor.posicion = b; e.motor.saltar = b; } e.motor.tocando = ! e.motor.tocando; if (! e.motor.tocando) e.motor.grabando = false; }
    void moverCompas (int d) { if (e.motor.sigueDaw) return; const double cp = e.c.compas.negras(), p = e.motor.posicion.load() / cp, b = juce::jmax (0.0, d < 0 ? std::ceil (p - 0.05) - 1 : std::floor (p + 1e-6) + 1) * cp; e.motor.saltar = b; if (! e.motor.tocando) e.motor.posicion = b; cancion.lineas.asomar (b); cancion.lineas.repaint(); }
    void ver (int v) { vista = v; for (int i = 0; i < 3; ++i) vistas[i].setToggleState (i == v && v > 0, juce::dontSendNotification); vistas[0].setVisible (v > 0); cancion.setVisible (v == 0); teoria.setVisible (v == 1); plugins.setVisible (v == 2); if (v == 2) plugins.reconstruir(); acomodar(); }
    // Muestra un panel. De los que flotan, solo uno a la vez para no llenar la pantalla
    void verAbajo (int p)
    {
        if (paneles[p].ventana != nullptr) { paneles[p].ventana->toFront (true); return; } const bool estaba = paneles[p].abierto; if (flota (p) || p == pNotas) for (int i = 0; i < kPaneles; ++i) if (i != p && flota (i) && dentro (i)) paneles[i].abierto = false; if (acoplado (p)) apartar (p); paneles[p].abierto = true; titulos();
        if (flota (p)) { if (! flot[p].movida && ! estaba) flot[p].setBounds (sitioFlotante()); flot[p].setVisible (vista == 0); flot[p].toFront (false); for (juce::Component* c : std::initializer_list<juce::Component*> { &grabadora, &exportadora, &velo }) c->toFront (false); } acomodar(); if (p == pNotas && ! estaba) notas.rollo.centrar(); if (p == pMixer && sel.pista != nullptr) mixer.mostrar (sel.pista->canal);
    }
    void cerrarPanel (int i) { paneles[i].abierto = false; if (i == pNotas) { notas.panel.teclas.soltarTodo(); vuelveMixer(); } acomodar(); }
    static bool flota (int i) { return i == pPista || i == pCurva; } static bool acoplado (int i) { return i == pNotas || i == pMixer; } static bool enmarcado (int i) { return i < pAudios; }
    // El piano roll y la mixer comparten el sitio de abajo: al abrir uno se aparta el otro. Al cerrar el piano roll, la mixer vuelve si estaba
    void apartar (int p) { const int o = p == pNotas ? pMixer : pNotas; const bool habia = dentro (o) && paneles[o].abierto; if (p == pMixer) mixerAntes = false; else if (habia) mixerAntes = true; if (habia) { paneles[o].abierto = false; if (o == pNotas) notas.panel.teclas.soltarTodo(); } }
    void vuelveMixer() { if (mixerAntes && dentro (pMixer)) paneles[pMixer].abierto = true; mixerAntes = false; }
    int abajoAbierto() const { for (int i : { pNotas, pMixer }) if (dentro (i) && paneles[i].abierto) return i; return -1; }
    juce::Rectangle<int> zonaLibre() const { return getLocalBounds().withTrimmedTop (41).withTrimmedBottom (68).reduced (6, 4); }
    // Justo debajo de la pista elegida, para que se siga viendo; si no cabe, lo mas abajo posible
    juce::Rectangle<int> sitioFlotante() const
    {
        const auto z = zonaLibre(); const int alto = juce::jlimit (300, 520, z.getHeight() * 58 / 100), ancho = juce::jmin (1240, z.getWidth() - 20); int n = 0; for (int i = 0; i < (int) e.c.pistas.size(); ++i) if (e.c.pistas[(size_t) i] == sel.pista) n = i; const int y = cancion.getY() + Lineas::kRegla + (n + 1) * Lineas::kAlto - cancion.lineas.arriba + 4;
        return { z.getCentreX() - ancho / 2, juce::jlimit (z.getY(), juce::jmax (z.getY(), z.getBottom() - alto), y), ancho, juce::jmin (alto, z.getHeight()) };
    }
    void titulos()
    {
        const auto p = sel.pista; const String de = p != nullptr ? tx ("  ·  ") + p->nombre : String(); for (int i : { pNotas, pPista, pCurva }) { auto& f = flot[i]; f.titulo = i == pNotas && p != nullptr ? "Notas de la pista " + p->nombre + (notas.clip() != nullptr ? tx ("  ·  compás ") + String ((int) (notas.clip()->inicio / e.c.compas.negras() + 1e-6) + 1) : String()) : paneles[i].nombre + de; f.color = p != nullptr ? p->color : col::tenue; f.repaint(); }
        const bool toca = p != nullptr && ! p->audio && ! p->automatica; auto& b = flot[pNotas].accion; b.setVisible (toca && p->congelada == nullptr); if (toca) b.setButtonText (p->instrumentos.empty() ? String ("+ Elegir VST") : "Abrir " + p->instrumentos[0]->nombre); b.setTooltip (tx ("El instrumento que toca estas notas")); flot[pNotas].resized();
    }
    // Acaba de llegar un instrumento o un efecto: se abre solo, y con el instrumento tambien su piano roll
    void recienPuesto (PistaPtr p, UnidadPtr u, bool inst)
    {
        ver (0); sel.pista = p; if (inst && p->clips.empty()) { const double cp = e.c.compas.negras(); e.clipInicial (p, std::floor (juce::jmax (0.0, e.motor.posicion.load()) / cp + 1e-6) * cp); } sel.clip = (int) p->clips.size() - 1; cambioSeleccion(); if (! inst) { abrirPlugin (u); return; }
        paneles[pNotas].abierto = false; verAbajo (pNotas); notas.rollo.centrar(); abrirPlugin (u); VentanaPlugin* w = nullptr; for (auto* v : ventanas) if (v->u == u) w = v; if (w == nullptr) return;
        // El instrumento arriba y las notas debajo, para ver los dos
        const auto s = getScreenBounds(); w->setTopLeftPosition (juce::jmax (0, s.getCentreX() - w->getWidth() / 2), s.getY() + 30);
    }

    //==== Paneles que se sueltan y vuelven
    struct Panel { juce::Component* c = nullptr; String nombre; std::unique_ptr<VentanaPanel> ventana; bool abierto = false; };
    bool dentro (int i) const { return paneles[i].ventana == nullptr; }
    void pulsarAsa (int i) { if (auto* v = paneles[i].ventana.get()) { v->toFront (true); return; } if (paneles[i].abierto) cerrarPanel (i); else verAbajo (i); }
    void soltar (int i, juce::Point<int> m)
    {
        auto& p = paneles[i]; const int w = juce::jmax (p.c->getWidth(), i < pAudios ? 900 : 260), h = juce::jmax (p.c->getHeight(), i < pAudios ? 340 : 460); p.ventana = std::make_unique<VentanaPanel> (p.nombre, *p.c, aspecto); auto& v = *p.ventana; v.setResizeLimits (i < pAudios ? 520 : 200, 240, 4000, 2400); p.c->setVisible (true); v.setBounds (m.x - 60, m.y + 8, w, h); SafePointer<Contenido> yo (this); v.volver = [yo, i] { if (yo == nullptr) return; yo->volver (i); if (flota (i) || i == pNotas) yo->cerrarPanel (i); }; v.tecla = [this] (const juce::KeyPress& k) { return keyPressed (k); }; v.teclas = [this] { return notas.panel.teclas.mirar(); }; v.setVisible (true); v.movida = false; if (i == pNotas) vuelveMixer();
        acomodar();
    }
    void volver (int i) { auto& p = paneles[i]; if (p.ventana == nullptr) return; p.ventana = nullptr; if (acoplado (i)) apartar (i); if (enmarcado (i)) flot[i].poner (*p.c); else { addChildComponent (p.c); p.c->toBack(); } p.abierto = true; acomodar(); }
    juce::Rectangle<int> casa (int i) const { if (flota (i)) return {}; const auto r = localAreaToGlobal (i < pAudios ? zonaBajo : i == pAudios ? zonaCentro.withWidth (220) : zonaCentro.withTrimmedLeft (juce::jmax (0, zonaCentro.getWidth() - 220))); return r; }
    void ponerAviso (int i) { if (i != resalta) { resalta = i; repaint(); } }
    static juce::File archivoPaneles() { return Estudio::archivoCatalogo().getSiblingFile ("vistas.txt"); }
    void leerPaneles() { const auto l = juce::StringArray::fromLines (archivoPaneles().loadFileAsString()); if (l.size() < 6) return; altoBajo = l[0].getIntValue(); anchoIzq = l[1].getIntValue(); anchoDer = l[2].getIntValue(); paneles[pAudios].abierto = l[3] == "1"; paneles[pSonidos].abierto = l[4] == "1"; paneles[pMixer].abierto = l[5] == "1"; }
    void guardarPaneles() const { archivoPaneles().getParentDirectory().createDirectory(); archivoPaneles().replaceWithText (String (altoBajo) + "\n" + String (anchoIzq) + "\n" + String (anchoDer) + "\n" + (paneles[pAudios].abierto ? "1" : "0") + "\n" + (paneles[pSonidos].abierto ? "1" : "0") + "\n" + (paneles[pMixer].abierto || mixerAntes ? "1" : "0")); }

    void cambioSeleccion() { int n = -1; for (int i = 0; i < (int) e.c.pistas.size(); ++i) if (e.c.pistas[(size_t) i] == sel.pista) n = i; if (n < 0) { sel.pista = nullptr; sel.clip = -1; } int via = 0; for (int i = 0; i < n; ++i) via += ! e.c.pistas[(size_t) i]->automatica; e.motor.armada = n < 0 || sel.pista->automatica ? -1 : via; if (sel.pista != vistaPista) notas.panel.teclas.soltarTodo(); cancion.reconstruir(); pista.reconstruir(); notas.refrescar(); if (sel.pista != vistaPista || sel.clip != vistoClip) notas.rollo.centrar(); if (sel.pista != vistaPista && sel.pista != nullptr) mixer.elegido = sel.pista->canal; mixer.refrescar(); curva.repaint(); cancion.lineas.repaint(); vistaPista = sel.pista; vistoClip = sel.clip; titulos(); repaint(); }
    void abrirPlugin (UnidadPtr u) { if (u == nullptr || u->falta()) return; for (auto* v : ventanas) if (v->u == u) { v->toFront (true); return; } SafePointer<Contenido> yo (this); PistaPtr p; for (auto& x_ : e.c.pistas) if (std::find (x_->instrumentos.begin(), x_->instrumentos.end(), u) != x_->instrumentos.end()) p = x_; Pauta pauta; const bool suyas = p != nullptr && ! propios::es (u->tipo) && notasPropias (*u, pauta, false); String donde = p != nullptr ? "Pista: " + p->nombre : String ("Master"); juce::Colour color = p != nullptr ? p->color : juce::Colour (0xffc9861c); if (p == nullptr) { for (auto& x_ : e.c.pistas) if (std::find (x_->efectos.begin(), x_->efectos.end(), u) != x_->efectos.end()) { donde = "Pista: " + x_->nombre; color = x_->color; } for (int i = 1; i <= kCanales; ++i) { auto& v = e.c.canal (i)->efectos; if (std::find (v.begin(), v.end(), u) != v.end()) { donde = "Canal " + String (i); color = e.colorCanal (i); } } }
        auto* w = ventanas.add (new VentanaPlugin (u, donde, color, p != nullptr, suyas, [yo] (VentanaPlugin* v) { juce::MessageManager::callAsync ([yo, v] { if (yo != nullptr) yo->ventanas.removeObject (v); }); })); w->tecla = [this] (const juce::KeyPress& k) { return keyPressed (k); }; w->franja->tocar.onClick = [this] { alternar(); }; if (auto* cu = dynamic_cast<Cuaderno*> (u->p.get())) cu->tocarFuera = [yo] { if (yo != nullptr) yo->alternar(); }; { w->franja->notas.onClick = [yo, p] { if (yo == nullptr) return; yo->sel.pista = p; yo->sel.clip = (int) p->clips.size() - 1; yo->cambioSeleccion(); yo->sel.abrirNotas(); yo->notas.rollo.centrar(); }; w->franja->pasar.onClick = [yo, p, u] { if (yo != nullptr) yo->pasarNotas (p, u); }; } }
    // Las notas escritas dentro del instrumento, a su pista: en el clip vacio que haya, o en uno nuevo al final
    bool pasarNotas (PistaPtr p, UnidadPtr u)
    {
        Pauta s; if (e.congelada (p) || ! notasPropias (*u, s, false)) return false; if (s.notas.empty()) { e.aviso = tx ("El piano roll de ese instrumento está vacío. Con «Notas de la pista» escribes directamente en la canción."); return false; } notasPropias (*u, s, true); int c = -1; double fin = 0; const double cp = e.c.compas.negras(); for (int i = 0; i < (int) p->clips.size(); ++i) { const auto& k = p->clips[(size_t) i]; if (k.notas.empty() && c < 0) c = i; fin = juce::jmax (fin, k.inicio + k.largo); }
        e.cambiar ([&] { if (c < 0) { Clip k; k.inicio = std::ceil (fin / cp - 1e-6) * cp; p->clips.push_back (k); c = (int) p->clips.size() - 1; } auto& k = p->clips[(size_t) c]; k.notas = s.notas; double largo = s.largo; for (auto& o : p->clips) if (&o != &k && o.inicio > k.inicio + 1e-6) largo = juce::jmin (largo, o.inicio - k.inicio); k.largo = largo; }); sel.pista = p; sel.clip = c; cambioSeleccion(); sel.abrirNotas(); e.aviso = tx ("Notas puestas en la pista ") + p->nombre + "."; return true;
    }
    VentanaPlugin* pluginAbierto (int i) const { return ventanas[i]; }
    int pluginsAbiertos() const { return ventanas.size(); }
    void cerrarVentanas() { ventanas.clear(); }

    // Una pista suelta, desde su menu: se pregunta solo donde
    void elegirDestino (Estudio::Que que, PistaPtr p, const String& tipo)
    {
        const auto dir = e.carpetaExportar(); dir.createDirectory(); selector = std::make_unique<juce::FileChooser> ("Exportar en " + tipo.toUpperCase(), dir.getChildFile (e.nombreExportar (que, p) + "." + tipo).getNonexistentSibling(), "*." + tipo);
        selector->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, que, p, tipo] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) { e.soltarCarpeta(); return; } f = f.withFileExtension (tipo); Estudio::recordarCarpeta (f.getParentDirectory()); e.exportar (que, p, f, {}, tipo); });
    }
    void destinoMidi (PistaPtr p)
    {
        const auto dir = e.carpetaExportar(); dir.createDirectory(); selector = std::make_unique<juce::FileChooser> ("Guardar las notas en MIDI", dir.getChildFile (e.nombreExportar (p != nullptr ? Estudio::unaPista : Estudio::todaLaCancion, p) + ".mid").getNonexistentSibling(), "*.mid");
        selector->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, p] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) { e.soltarCarpeta(); return; } f = f.withFileExtension ("mid"); Estudio::recordarCarpeta (f.getParentDirectory()); e.exportarMidi (f, p); });
    }
    void menuProyecto()
    {
        juce::PopupMenu m, q; const bool pc = Estudio::deEscritorio(); for (int i = 0; i < (int) plantillas().size(); ++i) { const auto& p = plantillas()[(size_t) i]; q.addItem (tx (p.nombre) + "   (" + String ((int) p.tempo) + " BPM)", [this, i] { if (e.c.pistas.empty()) { ponerPlantilla (e, i); return; } if (Estudio::deEscritorio()) { cerrarVentanas(); e.nuevoProyecto(); pestanas.colocar(); ponerPlantilla (e, i); return; } preguntar (tx ("Empezar con una plantilla"), tx ("Se quitará lo que hay ahora en Olimpo."), [this, i] { cerrarVentanas(); e.vaciar(); ponerPlantilla (e, i); }); }); }
        m.addItem (pc ? "Proyecto nuevo   (Ctrl+N)" : "Empezar de cero", [this] { nuevo(); }); m.addSubMenu ("Empezar con una plantilla", q); m.addItem ("Abrir...   (Ctrl+O)", [this] { elegir (false); }); if (pc) { juce::PopupMenu u; std::vector<juce::File> v; for (const auto& x : juce::RangedDirectoryIterator (Estudio::proyectos(), true, "*.olimpo")) if (x.getFile().getParentDirectory().getFileName() != "Versiones anteriores") v.push_back (x.getFile()); std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.getLastModificationTime() > b.getLastModificationTime(); }); for (int i = 0; i < juce::jmin (20, (int) v.size()); ++i) { const auto f = v[(size_t) i]; u.addItem (f.getParentDirectory().getFileName() + (f.getFileName() == "Autoguardado.olimpo" ? " (autoguardado)" : f.getFileNameWithoutExtension() == f.getParentDirectory().getFileName() ? "" : " - " + f.getFileNameWithoutExtension()), [this, f] { abrirArchivo (f); }); } m.addSubMenu ("Abrir reciente", u, ! v.empty()); }
        m.addSeparator(); m.addItem ("Guardar   (Ctrl+S)", [this] { guardar(); }); m.addItem ("Guardar con otro nombre", [this] { if (Estudio::deEscritorio()) pedirNombre(); else elegir (true); }); if (pc) m.addItem ("Ver la carpeta de proyectos", [] { Estudio::proyectos().startAsProcess(); }); m.addSeparator(); m.addItem ("Guardar las notas en MIDI", e.c.final_() > 0, false, [this] { destinoMidi (nullptr); }); m.addItem ("Rehacer   (Ctrl+Y)", [this] { e.deshacer (true); }); if (sistema.pantalla) m.addItem ("Pantalla completa   (F11)", [] { sistema.pantalla(); }); m.addSeparator(); m.addItem (juce::otroIdioma(), [this] { juce::cambiarIdioma (this); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (proyecto));
    }
    void preguntar (const String& t, const String& q, std::function<void()> si) { SafePointer<Contenido> yo (this); juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle (t).withMessage (q).withButton ("Seguir").withButton ("Cancelar").withAssociatedComponent (this), [yo, si] (int r) { if (r == 1 && yo != nullptr) si(); }); }
    void nuevo() { if (Estudio::deEscritorio()) { pestanas.nuevo(); return; } auto f = [this] { cerrarVentanas(); portada.oculta = false; e.vaciar(); }; if (e.c.pistas.empty()) f(); else preguntar (tx ("Empezar de cero"), tx ("Se quitará lo que hay ahora en Olimpo. Guárdalo antes si lo quieres conservar."), f); }
    void cerrarProyecto (int i) { const bool sin = (i == e.proyectoActual ? e.sinGuardar : e.abiertos[(size_t) i].sinGuardar) > 0; const bool vacio = i == e.proyectoActual ? e.c.pistas.empty() : e.abiertos[(size_t) i].estado.getSize() == 0; auto f = [this, i] { if (i == e.proyectoActual) cerrarVentanas(); e.cerrarProyecto (i); pestanas.colocar(); portada.refrescar(); }; if (sin && ! vacio) preguntar ("Cerrar " + e.nombreAbierto (i), tx ("Tiene cambios sin guardar. Si sigues, se pierden."), f); else f(); }
    void abrirArchivo (const juce::File& f)
    {
        if (e.trabajando()) return; cerrarVentanas(); const bool aparte = Estudio::deEscritorio() && ! (e.c.pistas.empty() && e.nombre.isEmpty()); if (aparte) e.nuevoProyecto(); const String n = f.getFileName() == "Autoguardado.olimpo" ? f.getParentDirectory().getFileName() : f.getFileNameWithoutExtension(); if (e.abrir (f)) { e.nombre = n; ++e.revision; } else { if (aparte) e.cerrarProyecto (e.proyectoActual); e.aviso = tx ("Ese archivo no es un proyecto de Olimpo."); } pestanas.colocar();
    }
    void guardar() { if (! Estudio::deEscritorio()) { elegir (true); return; } if (e.nombre.isEmpty()) { pedirNombre(); return; } e.guardarProyecto(); e.aviso = e.sinGuardar == 0 ? "Proyecto guardado." : tx ("No se pudo guardar."); pestanas.repaint(); }
    void pedirNombre()
    {
        auto* w = new juce::AlertWindow ("Guardar proyecto", tx ("¿Cómo se llama?"), juce::MessageBoxIconType::NoIcon, this); w->addTextEditor ("n", e.nombre.isEmpty() ? tx ("Mi canción") : e.nombre); w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey)); SafePointer<Contenido> yo (this); w->enterModalState (true, juce::ModalCallbackFunction::create ([yo, w] (int r) { if (r == 1 && yo != nullptr) { yo->e.guardarComo (w->getTextEditorContents ("n")); yo->pestanas.repaint(); } }), true);
    }
    void elegir (bool guardar_)
    {
        const auto dir = Estudio::deEscritorio() ? Estudio::proyectos() : carpetaOlimpo().getChildFile ("Canciones"); dir.createDirectory(); selector = std::make_unique<juce::FileChooser> (guardar_ ? "Guardar proyecto" : "Abrir proyecto", guardar_ ? dir.getChildFile (e.nombre.isEmpty() ? tx ("Mi canción") : e.nombre).withFileExtension ("olimpo") : dir, "*.olimpo");
        selector->launchAsync (guardar_ ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, guardar_] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) return; if (! guardar_) { abrirArchivo (f); return; } f = f.withFileExtension ("olimpo"); e.nombre = f.getFileNameWithoutExtension(); const bool ok = e.guardar (f); if (ok) e.sinGuardar = 0; e.aviso = ok ? "Proyecto guardado." : tx ("No se pudo guardar ahí."); });
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        const auto ctrl = juce::ModifierKeys::commandModifier; if (k == juce::KeyPress::spaceKey || k == juce::KeyPress::returnKey) { alternar(); return true; } if (k == juce::KeyPress::F11Key && sistema.pantalla) { sistema.pantalla(); return true; } if (k == juce::KeyPress::escapeKey) for (int i : { pNotas, pPista, pCurva }) if (vista == 0 && dentro (i) && paneles[i].abierto) { cerrarPanel (i); return true; } if (k == juce::KeyPress ('z', ctrl, 0)) { e.deshacer(); return true; } if (k == juce::KeyPress ('y', ctrl, 0)) { e.deshacer (true); return true; } if (k == juce::KeyPress ('s', ctrl, 0)) { guardar(); return true; } if (k == juce::KeyPress ('e', ctrl, 0)) { exportadora.abrir(); return true; } if (k == juce::KeyPress ('o', ctrl, 0)) { elegir (false); return true; } if (k == juce::KeyPress ('n', ctrl, 0)) { nuevo(); return true; }
        if (vista == 0 && k.getModifiers().isCommandDown() && ! grabadora.isVisible() && ! exportadora.isVisible() && cancion.lineas.keyPressed (k)) return true;
        return vista == 0 && ! grabadora.isVisible() && ! exportadora.isVisible() && notas.panel.teclas.pulsada (k);
    }
    bool keyStateChanged (bool) override { return vista == 0 && notas.panel.teclas.mirar(); }
    void recogerGrabacion()
    {
        const double tarde = Estudio::deEscritorio() ? e.atraso (1) : 0; /* se toca siguiendo lo que se oye */ e.motor.recoger ([this, tarde] (Motor::Grabada g) { g.beat -= e.c.bucle && g.beat >= e.c.bucleDesde ? juce::jmin (tarde, g.beat - e.c.bucleDesde) : tarde; if (g.on) { abiertas[g.tono] = g; return; } const auto i = abiertas.find (g.tono); if (i == abiertas.end()) return; auto a = i->second; abiertas.erase (i); if (g.beat <= e.motor.grabaDesde) return; a.beat = juce::jmax (a.beat, e.motor.grabaDesde.load()); if (sel.pista == nullptr || sel.pista->audio || sel.pista->congelada != nullptr) return; double l = g.beat - a.beat; if (l <= 0) l = juce::jmax (0.1, e.c.bucleHasta - a.beat);
            e.cambiar ([&] { auto& v = sel.pista->clips; int c = -1; for (int q = 0; q < (int) v.size(); ++q) if (v[(size_t) q].audio == nullptr && a.beat >= v[(size_t) q].inicio && a.beat < v[(size_t) q].inicio + v[(size_t) q].largo) c = q; if (c < 0) { Clip k; const double cp = e.c.compas.negras(); k.inicio = std::floor (a.beat / cp) * cp; k.largo = cp; k.nombre = tx ("Grabación"); for (int q = 0; q < (int) v.size(); ++q) if (v[(size_t) q].audio == nullptr && std::abs (v[(size_t) q].inicio + v[(size_t) q].largo - k.inicio) < 0.01 && v[(size_t) q].nombre == k.nombre) c = q; if (c >= 0) v[(size_t) c].largo += cp; else { v.push_back (k); c = (int) v.size() - 1; } sel.clip = c; } auto& k = v[(size_t) c]; k.notas.push_back ({ a.beat - k.inicio, l, a.tono, a.vel }); }); });
        if (! e.motor.grabando && ! e.motor.tocando) abiertas.clear();
    }
    bool conFoco() const { if (hasKeyboardFocus (true)) return true; for (auto& p : paneles) if (p.ventana != nullptr && p.ventana->hasKeyboardFocus (true)) return true; return false; }
    void timerCallback() override
    {
        for (int i = ventanas.size(); --i >= 0;) { bool esta = false; e.cadaUnidad ([&] (Unidad& u) { esta = esta || &u == ventanas[i]->u.get(); }); if (! esta) ventanas.remove (i); }
        const bool suelto = ! juce::ModifierKeys::getCurrentModifiersRealtime().isLeftButtonDown(); int marca = -1; for (int i = 0; i < kPaneles; ++i) if (auto* v = paneles[i].ventana.get(); v != nullptr && v->movida && ! asas[i].fuera && ! flot[i].fuera) { const bool encima = casa (i).contains (juce::Desktop::getMousePosition()); if (! suelto) { if (encima) marca = i; } else { v->movida = false; if (encima) { volver (i); break; } } } bool conAsa = false; for (auto& a : asas) conAsa = conAsa || a.fuera; for (auto& a : flot) conAsa = conAsa || a.fuera; if (! conAsa) ponerAviso (marca);
        if (! conFoco()) notas.panel.teclas.mirar (false);
        if (! e.esPrograma() && e.motor.sigueDaw && ! e.trabajando()) { if (const double b = e.motor.bpmDaw.load(); b >= 40 && b <= 240 && std::abs (b - e.c.tempo) > 0.05) e.ponerTempo (b); if (const int n = e.motor.numDaw.load(); n > 0) e.ponerCompas (Compas::valido (n, e.motor.denDaw.load())); }
        e.vigilarToma(); if (e.carpeta != nullptr && carpetaVista != e.carpeta->cambios) { carpetaVista = e.carpeta->cambios; tienda.revivir(); sonidos.rehacer(); if (vista == 2) plugins.reconstruir(); }
        recogerGrabacion(); if (cancionVista != e.cambioCancion) { cancionVista = e.cambioCancion; sel.pista = e.c.pistas.empty() ? nullptr : e.c.pistas[0]; sel.clip = sel.pista != nullptr && ! sel.pista->clips.empty() ? 0 : -1; vistaPista = nullptr; cancion.lineas.desde = 0; cancion.lineas.arriba = 0; for (int i : { pNotas, pPista, pCurva }) if (dentro (i) && paneles[i].abierto) cerrarPanel (i); cambioSeleccion(); } if (revision != e.revision) { revision = e.revision; if (sel.pista != nullptr && sel.clip >= (int) sel.pista->clips.size()) sel.clip = sel.pista->clips.empty() ? -1 : 0; cambioListas(); }
        const bool daw = e.motor.sigueDaw, suena = e.motor.tocando || daw; tocar.setButtonText (daw ? String ("Con el DAW") : tx (suena ? "■  Parar" : "▶  Play")); for (auto* w : ventanas) if (w->franja->tocar.getToggleState() != suena) w->franja->ponerTocar (suena); for (int i : { pNotas, pMixer, pPista, pCurva }) if (flot[i].tocar.getToggleState() != suena) flot[i].ponerTocar (suena); tocar.setToggleState (suena, juce::dontSendNotification); grabar.setToggleState (e.motor.grabando || e.grabandoMicro(), juce::dontSendNotification); metro.setToggleState (e.motor.clicSiempre, juce::dontSendNotification); bucle.setToggleState (e.c.bucle, juce::dontSendNotification); if (! raiz.isPopupActive() && ! escala_.isPopupActive()) { raiz.setSelectedId (e.c.raiz + 1, juce::dontSendNotification); escala_.setSelectedId (juce::jlimit (0, (int) escalas().size() - 1, e.c.escala) + 1, juce::dontSendNotification); } if (! tempo.isMouseButtonDown() && ! tempo.hasKeyboardFocus (true)) tempo.setValue (e.c.tempo, juce::dontSendNotification); tempo.setEnabled (! daw); if (const auto t = e.c.compas.texto(); compas.getText() != t) compas.setText (t, juce::dontSendNotification); compas.setEnabled (! daw || e.motor.numDaw.load() == 0); if (! volumen.isMouseButtonDown()) volumen.setValue (e.motor.volumen.load(), juce::dontSendNotification);
        if (vista == 0) cancion.latir(); if (suena) { if (notas.isShowing()) notas.rollo.repaint(); if (curva.isShowing()) curva.repaint(); } if (vista == 2) plugins.latir(); if (const bool hay = ! e.exportados.empty() && vista == 0; hay != fichas.isVisible()) { fichas.setVisible (hay); resized(); } velo.setVisible (e.trabajando()); if (velo.isVisible()) { velo.texto = e.tarea; velo.avance = e.render.avance; velo.toFront (false); velo.repaint(); }
        if (e.aviso.isNotEmpty()) { mensaje = e.aviso; e.aviso = {}; vida = 210; repaint (0, getHeight() - 26, getWidth(), 26); } if (vida > 0 && --vida == 0) { mensaje = {}; repaint (0, getHeight() - 26, getWidth(), 26); } const int nuevos = ++latidos % 60 == 1 ? tienda.novedades() : novedades; if (nuevos != novedades || latidos == 1) { novedades = nuevos; vistas[2].setButtonText (nuevos > 0 ? "Descargar (" + String (nuevos) + ")" : String ("Descargar")); } if (latidos % 15 == 0) e.vigilarLatencia(); if (latidos % 5400 == 0) e.autoguardar();
        const float a = juce::jmax (e.motor.picoI.exchange (0), e.motor.picoD.exchange (0)), habia = nivel; mixer.nivelMaster = a; nivel = juce::jmax (nivel * 0.86f, a); if (nivel < 1e-4f) nivel = 0; if (nivel != habia) repaint (volumen.getX(), volumen.getBottom(), volumen.getWidth(), 8); if (const auto p = textoPosicion(); p != posVista) { posVista = p; repaint (zonaPos); }
    }
    String textoPosicion() const { const double b = e.motor.posicion.load(), cp = e.c.compas.negras(), q = e.c.compas.pulso(); if (b < -0.001) return "- " + String ((int) std::ceil (-b / q - 1e-6)); const int n = (int) (b / cp + 1e-6); return String (n + 1) + " . " + String ((int) (juce::jmax (0.0, b - n * cp) / q + 1e-6) + 1); }
    void cambioListas() { cancion.reconstruir(); pista.reconstruir(); notas.refrescar(); mixer.refrescar(); curva.repaint(); cancion.lineas.repaint(); pestanas.colocar(); acomodar(); }
    void acomodar()
    {
        const bool v0 = vista == 0; portada.setVisible (v0 && e.c.pistas.empty() && ! portada.oculta); for (int i = 0; i < kPaneles; ++i) { asas[i].setVisible ((v0 || ! dentro (i)) && i != pPista && i != pCurva); asas[i].setToggleState (paneles[i].abierto || ! dentro (i), juce::dontSendNotification); const bool se = v0 && dentro (i) && paneles[i].abierto; if (enmarcado (i)) flot[i].setVisible (se); else if (dentro (i)) paneles[i].c->setVisible (se); } divBajo.setVisible (v0 && abajoAbierto() >= 0); divIzq.setVisible (v0 && dentro (pAudios) && paneles[pAudios].abierto); divDer.setVisible (v0 && dentro (pSonidos) && paneles[pSonidos].abierto); resized(); repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); g.setColour (col::crema); g.fillRect (0, 0, getWidth(), 38); for (int i = 0; i < 8; ++i) { g.setColour (hefesto::colorPad (i)); g.fillRect (i * getWidth() / 8, 38, getWidth() / 8 + 1, 3); } rotulo (g, "OLIMPO", { 12, 0, 96, 38 }, 21.f, col::tinta, true);
        g.setColour (col::crema); g.fillRect (zonaBarra); g.setColour (col::cremaOscura); g.fillRoundedRectangle (zonaPos.toFloat(), 4.f); rotulo (g, textoPosicion(), zonaPos, 16.f, col::tinta, true, juce::Justification::centred);
        if (volumen.isVisible()) { const auto n = juce::Rectangle<int> (volumen.getX(), volumen.getBottom() + 2, volumen.getWidth(), 5); const float v = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (nivel, -48.f) + 48.f) / 48.f); g.setColour (col::cremaOscura); g.fillRect (n); g.setColour (nivel > 1.f ? juce::Colour (0xffb23a3a) : juce::Colour (0xff3f9c86)); g.fillRect (n.toFloat().withWidth ((float) n.getWidth() * v)); }
        g.setColour (col::panel); g.fillRect (0, getHeight() - 22, getWidth(), 22); rotulo (g, mensaje.isNotEmpty() ? mensaje : vista == 0 ? tx ("Arrastra un cuadro para elegir varios clips. Rueda: moverse. Ctrl + rueda, o la rueda sobre los números: acercar. Clic derecho: más opciones.") : String(), { 14, getHeight() - 22, getWidth() - 28, 22 }, 12.5f, mensaje.isNotEmpty() ? col::luz : col::tenue);
    }
    void paintOverChildren (juce::Graphics& g) override { if (resalta < 0) return; const auto r = getLocalArea (nullptr, casa (resalta)).toFloat(); g.setColour (col::luz.withAlpha (0.18f)); g.fillRect (r); g.setColour (col::luz); g.drawRect (r, 3.f); rotulo (g, tx ("Suéltalo aquí para devolverlo"), r.toNearestInt(), 17.f, col::luz, true, juce::Justification::centred); }
    void resized() override
    {
        // Arriba, el proyecto. En medio, las pistas. Debajo, la mixer o el piano roll, y al final la barra de tocar
        auto r = getLocalBounds(); auto a = r.removeFromTop (38).reduced (8, 6); r.removeFromTop (3); r.removeFromBottom (22); a.removeFromLeft (104); auto izq = [] (juce::Rectangle<int>& q, juce::Component& c, int w) { c.setBounds (q.removeFromLeft (w)); q.removeFromLeft (5); }; auto der = [] (juce::Rectangle<int>& q, juce::Component& c, int w) { c.setBounds (q.removeFromRight (w)); q.removeFromRight (5); };
        izq (a, proyecto, 78); izq (a, atras, 76); der (a, exportar, 78); pantalla.setVisible (sistema.pantalla != nullptr && getWidth() > 1200); if (pantalla.isVisible()) der (a, pantalla, 122); der (a, vistas[2], 96); der (a, vistas[1], 130); if (vista > 0) der (a, vistas[0], 146); a.removeFromLeft (8); pestanas.setBounds (a);
        velo.setBounds (getLocalBounds()); grabadora.setBounds (getLocalBounds()); exportadora.setBounds (getLocalBounds()); constexpr int kBarra = 44; const int abajo = vista == 0 ? abajoAbierto() : -1; zonaBarra = zonaBajo = r.removeFromBottom (kBarra);
        if (abajo >= 0) { auto b = r.removeFromBottom (juce::jlimit (232, juce::jmax (232, r.getHeight() - 170), altoBajo)); divBajo.setBounds (b.removeFromTop (5)); flot[abajo].setBounds (b); zonaBajo = b; }
        auto b = zonaBarra.reduced (8, 7); izq (b, tempo, 84); izq (b, compas, 62); izq (b, raiz, 60); izq (b, escala_, 104); izq (b, metro, 82);
        der (b, asas[pSonidos], 46); der (b, asas[pAudios], 58); der (b, asas[pMixer], 54); der (b, asas[pNotas], 76);
        { constexpr int kCentro = 30 + 30 + 104 + 30 + 62 + 60 + 52 + 6 * 5; auto c = b.withWidth (kCentro).withX (juce::jlimit (b.getX(), juce::jmax (b.getX(), b.getRight() - kCentro), (getWidth() - kCentro) / 2)); b.setLeft (c.getRight()); izq (c, inicio, 30); izq (c, compases_[0], 30); izq (c, tocar, 104); izq (c, compases_[1], 30); izq (c, grabar, 62); zonaPos = c.removeFromLeft (60); c.removeFromLeft (5); izq (c, bucle, 52); } // el centro de la ventana, si cabe
        b.removeFromRight (8); b.removeFromLeft (12); volumen.setVisible (b.getWidth() >= 80); volumen.setBounds (b.removeFromRight (juce::jmin (230, b.getWidth())).withHeight (22));
        teoria.setBounds (r); plugins.setBounds (r); zonaCentro = r; const int tope = juce::jmax (170, (r.getWidth() - 480) / 2); if (dentro (pAudios) && paneles[pAudios].abierto) { audios.setBounds (r.removeFromLeft (juce::jlimit (170, tope, anchoIzq))); divIzq.setBounds (r.removeFromLeft (5)); } if (dentro (pSonidos) && paneles[pSonidos].abierto) { sonidos.setBounds (r.removeFromRight (juce::jlimit (170, tope, anchoDer))); divDer.setBounds (r.removeFromRight (5)); }
        if (fichas.isVisible()) fichas.setBounds (r.removeFromBottom (38)); cancion.setBounds (r); portada.setBounds (cancion.lineas.getLocalBounds()); const auto z = zonaLibre(); for (int i : { pPista, pCurva }) { auto& f = flot[i]; if (f.getWidth() < 50) f.setBounds (sitioFlotante()); auto q = f.getBounds(); q.setSize (juce::jmin (q.getWidth(), z.getWidth()), juce::jmin (q.getHeight(), z.getHeight())); f.setBounds (q.constrainedWithin (z)); }
    }
    struct Velo : juce::Component { Velo() { setInterceptsMouseClicks (true, true); parar.onClick = [this] { if (cancelar) cancelar(); }; addAndMakeVisible (parar); } void paint (juce::Graphics& g) override { g.fillAll (col::fondo.withAlpha (0.8f)); const auto r = juce::Rectangle<int> (420, 100).withCentre (getLocalBounds().getCentre()); g.setColour (col::crema); g.fillRoundedRectangle (r.toFloat().expanded (20, 20), 10.f); rotulo (g, texto, r.withHeight (30), 17.f, col::tinta, true, juce::Justification::centred); const auto b = r.withTrimmedTop (40).withHeight (14).toFloat(); g.setColour (col::cremaOscura); g.fillRoundedRectangle (b, 6.f); g.setColour (juce::Colour (0xff3f9c86)); g.fillRoundedRectangle (b.withWidth (b.getWidth() * avance), 6.f); } void resized() override { parar.setBounds (juce::Rectangle<int> (100, 28).withCentre (getLocalBounds().getCentre().translated (0, 38))); } String texto; float avance = 0; Boton parar { "Cancelar" }; std::function<void()> cancelar; };
    Estudio& e; Tienda tienda; Seleccion sel; hefesto::Aspecto aspecto; VistaCancion cancion; PanelNotas notas; PanelPista pista; VistaTeoria teoria; VistaPlugins plugins; Fichas fichas; VistaGrabar grabadora; PanelMixer mixer; PanelCurva curva; PanelAudios audios; PanelPlugins sonidos; Portada portada; VistaExportar exportadora; Pestanas pestanas; Velo velo; Panel paneles[kPaneles]; Asa asas[kPaneles]; Flotante flot[kPaneles];
private:
    juce::TooltipWindow ayuda { this }; Boton tocar, inicio, compases_[2], grabar, metro, bucle, atras, exportar, proyecto, pantalla, vistas[3]; BarraTempo tempo; juce::Slider volumen; juce::ComboBox compas, raiz, escala_; Divisor divBajo { true }, divIzq { false }, divDer { false }; juce::OwnedArray<VentanaPlugin> ventanas; std::unique_ptr<juce::FileChooser> selector; std::map<int, Motor::Grabada> abiertas; PistaPtr vistaPista; juce::Rectangle<int> zonaBajo, zonaCentro, zonaPos, zonaBarra; String mensaje, posVista;
    int vistoClip = -1, vista = 0, revision = -1, cancionVista = 0, carpetaVista = 0, vida = 0, latidos = 0, novedades = 0, resalta = -1, altoBajo = 330, anchoIzq = 210, anchoDer = 200, antes[3] {}; bool mixerAntes = false; float nivel = 0;
};

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit Editor (Estudio& x) : AudioProcessorEditor (x), contenido (x)
    {
        contenido.velo.cancelar = [&x] { x.render.signalThreadShouldExit(); }; addAndMakeVisible (contenido); setResizable (true, true); setResizeLimits (800, 480, 4096, 2400);
        int w = Contenido::kAncho, h = Contenido::kAlto; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { w = juce::jlimit (800, x.esPrograma() ? 1600 : w, d->userArea.getWidth() - 40); h = juce::jlimit (480, x.esPrograma() ? 960 : h, d->userArea.getHeight() - 110); } setSize (w, h);
    }
    // Aprovecha todo el sitio; solo se encoge entera si la ventana es muy pequena
    void resized() override { const double s = juce::jmin (1.0, getWidth() / (double) Contenido::kMinAncho, getHeight() / (double) Contenido::kMinAlto); contenido.setTransform (juce::AffineTransform::scale ((float) s)); contenido.setBounds (0, 0, juce::roundToInt (getWidth() / s), juce::roundToInt (getHeight() / s)); }
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& f, bool& m) override { return archivosDe (d, f, m); }
    Contenido contenido;
};
}
