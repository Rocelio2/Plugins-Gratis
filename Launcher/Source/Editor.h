#pragma once
#include "VistaGrabar.h"

namespace olimpo
{
struct VentanaPlugin : juce::DocumentWindow // La ventana propia de cada instrumento o efecto
{
    VentanaPlugin (UnidadPtr q, std::function<void (VentanaPlugin*)> f) : DocumentWindow (q->nombre, col::fondo, DocumentWindow::closeButton), u (std::move (q)), cerrar (std::move (f))
    {
        setUsingNativeTitleBar (true); auto* ed = u->p->createEditorIfNeeded(); if (ed == nullptr) ed = new juce::GenericAudioProcessorEditor (*u->p); setContentOwned (ed, true); setResizable (ed->isResizable(), false); setAlwaysOnTop (true); centreWithSize (getWidth(), getHeight()); setVisible (true);
    }
    ~VentanaPlugin() override { clearContentComponent(); }
    void closeButtonPressed() override { cerrar (this); }
    UnidadPtr u; std::function<void (VentanaPlugin*)> cerrar;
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

class Contenido : public juce::Component, private juce::Timer
{
public:
    static constexpr int kAncho = 1280, kAlto = 780;
    explicit Contenido (Estudio& x) : e (x), tienda (x), cancion (x, sel), notas (x, sel), pista (x, sel), teoria (x, sel), plugins (x, tienda), fichas (x), grabadora (x, sel)
    {
        setLookAndFeel (&aspecto); setWantsKeyboardFocus (true); auto boton = [this] (Boton& b, const String& t, const char* ayuda, std::function<void()> f) { b.setButtonText (t); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        boton (tocar, "Tocar", "Barra espaciadora", [this] { alternar(); }); boton (inicio, "|<", "Volver al principio", [this] { const double b = e.c.bucle ? e.c.bucleDesde : 0; e.motor.saltar = b; if (! e.motor.tocando) e.motor.posicion = b; }); boton (grabar, "Grabar", "Graba tu voz, un instrumento o un teclado MIDI", [this] { if (e.grabandoMicro()) { e.terminarToma(); return; } if (e.motor.grabando) { e.motor.grabando = false; return; } grabadora.abrir (nullptr); });
        boton (bucle, "Bucle", "Repite el trozo marcado. Arrastra sobre los números para marcarlo", [this] { e.cambiar ([&] { e.c.bucle = ! e.c.bucle; }, false); }); boton (atras, "Deshacer", "Ctrl+Z", [this] { e.deshacer(); }); boton (exportar, "Exportar", "Crea el archivo de audio. Luego lo puedes arrastrar a tu pista", [this] { menuExportar(); }); boton (proyecto, "Proyecto", "Guardar y abrir canciones", [this] { menuProyecto(); });
        const char* t[] { "Canción", "Escalas y acordes", "Plugins" }; for (int i = 0; i < 3; ++i) boton (vistas[i], tx (t[i]), "", [this, i] { ver (i); }); const char* s[] { "Notas", "Instrumentos y efectos" }; for (int i = 0; i < 2; ++i) { boton (abajo[i], s[i], "", [this, i] { verAbajo (i); }); abajo[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); } for (auto* b : { &grabar }) b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a)); bucle.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86));
        tempo.setSliderStyle (juce::Slider::LinearBar); tempo.setRange (40, 240, 0.1); tempo.setSliderSnapsToMousePosition (false); tempo.setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack); tempo.setColour (juce::Slider::backgroundColourId, col::cremaOscura); tempo.setColour (juce::Slider::textBoxTextColourId, col::tinta); tempo.textFromValueFunction = [] (double v) { return String (v, 1) + " BPM"; }; tempo.setTooltip (tx ("Tempo. Arrastra o haz doble clic para escribirlo")); tempo.onDragEnd = [this] { e.ponerTempo (tempo.getValue()); }; tempo.onValueChange = [this] { if (! tempo.isMouseButtonDown()) e.ponerTempo (tempo.getValue()); }; addAndMakeVisible (tempo);
        volumen.setSliderStyle (juce::Slider::LinearBar); volumen.setRange (-60, 6, 0.1); volumen.setSkewFactorFromMidPoint (-12); volumen.textFromValueFunction = [] (double v) { return String (v, 1) + " dB"; }; volumen.setColour (juce::Slider::trackColourId, juce::Colour (0xff3f9c86)); volumen.setColour (juce::Slider::backgroundColourId, col::tenue.withAlpha (0.5f)); volumen.setColour (juce::Slider::textBoxTextColourId, col::tinta); volumen.onValueChange = [this] { e.motor.volumen = (float) volumen.getValue(); }; volumen.setTooltip ("Volumen general"); volumen.setDoubleClickReturnValue (true, 0); addAndMakeVisible (volumen);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &cancion, &notas, &pista, &teoria, &plugins }) addAndMakeVisible (c); addChildComponent (fichas); addChildComponent (grabadora); addChildComponent (velo); grabadora.elegida = [this] (PistaPtr p) { sel.pista = p; sel.clip = p->clips.empty() ? -1 : 0; cambioSeleccion(); }; sel.grabar = [this] (PistaPtr p) { grabadora.abrir (p); };
        sel.cambio = [this] { cambioSeleccion(); }; sel.abrirNotas = [this] { ver (0); verAbajo (0); notas.rollo.centrar(); }; sel.abrir = [this] (UnidadPtr u) { abrirPlugin (u); }; sel.exportar = [this] (PistaPtr p) { elegirDestino (Estudio::unaPista, p, "wav"); }; cancion.irAPlugins = pista.irAPlugins = [this] { ver (2); };
        if (! e.c.pistas.empty()) { sel.pista = e.c.pistas[0]; sel.clip = sel.pista->clips.empty() ? -1 : 0; } setSize (kAncho, kAlto); ver (0); verAbajo (1); cambioSeleccion(); startTimerHz (30); if (e.wrapperType != juce::AudioProcessor::wrapperType_Undefined) tienda.mirar (false); // sin conexion no pasa nada
    }
    ~Contenido() override { stopTimer(); cerrarVentanas(); setLookAndFeel (nullptr); }

    void alternar() { if (e.motor.sigueDaw) { e.aviso = tx ("Ahora manda tu DAW: usa su botón de reproducir."); return; } e.motor.tocando = ! e.motor.tocando; if (! e.motor.tocando) e.motor.grabando = false; }
    void ver (int v) { vista = v; for (int i = 0; i < 3; ++i) vistas[i].setToggleState (i == v, juce::dontSendNotification); cancion.setVisible (v == 0); notas.setVisible (v == 0 && panel == 0); pista.setVisible (v == 0 && panel == 1); for (auto& b : abajo) b.setVisible (v == 0); teoria.setVisible (v == 1); plugins.setVisible (v == 2); if (v == 2) plugins.reconstruir(); repaint(); }
    void verAbajo (int p) { panel = p; for (int i = 0; i < 2; ++i) abajo[i].setToggleState (i == p, juce::dontSendNotification); notas.setVisible (vista == 0 && p == 0); pista.setVisible (vista == 0 && p == 1); }
    void cambioSeleccion() { int n = -1; for (int i = 0; i < (int) e.c.pistas.size(); ++i) if (e.c.pistas[(size_t) i] == sel.pista) n = i; if (n < 0) { sel.pista = nullptr; sel.clip = -1; } e.motor.armada = n; cancion.reconstruir(); pista.reconstruir(); notas.refrescar(); if (sel.pista != vistaPista || sel.clip != vistoClip) notas.rollo.centrar(); vistaPista = sel.pista; vistoClip = sel.clip; repaint(); }
    void abrirPlugin (UnidadPtr u) { if (u == nullptr || u->falta()) return; for (auto* v : ventanas) if (v->u == u) { v->toFront (true); return; } SafePointer<Contenido> yo (this); ventanas.add (new VentanaPlugin (u, [yo] (VentanaPlugin* v) { juce::MessageManager::callAsync ([yo, v] { if (yo != nullptr) yo->ventanas.removeObject (v); }); })); }
    void cerrarVentanas() { ventanas.clear(); }

    void menuExportar()
    {
        juce::PopupMenu m; const bool hay = e.c.final_() > 0; auto formatos = [&] (const String& n, bool si, Estudio::Que que, PistaPtr p) { juce::PopupMenu f; static const char* t[] { "mp3", "wav", "flac", "ogg" }; static const char* d[] { "MP3 (320 kbps)", "WAV (24 bits)", "FLAC", "OGG" }; for (int i = 0; i < 4; ++i) f.addItem (d[i], [this, que, p, tipo = String (t[i])] { elegirDestino (que, p, tipo); }); m.addSubMenu (n, f, si); }; m.addSectionHeader ("Audio"); formatos (tx ("Toda la canción"), hay, Estudio::todaLaCancion, nullptr); formatos ("Solo el bucle", hay && e.c.bucle, Estudio::soloBucle, nullptr); formatos ("Solo la pista elegida", sel.pista != nullptr && ! sel.pista->clips.empty(), Estudio::unaPista, sel.pista); formatos ("Cada pista por separado", hay, Estudio::cadaPista, nullptr); m.addSectionHeader ("Notas en MIDI (.mid)"); m.addItem (tx ("De toda la canción"), hay, false, [this] { destinoMidi (nullptr); }); m.addItem ("De la pista elegida", sel.pista != nullptr && ! sel.pista->audio && ! sel.pista->clips.empty(), false, [this] { destinoMidi (sel.pista); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (exportar));
    }
    // Pregunta donde guardar el audio, empezando por la ultima carpeta usada
    void elegirDestino (Estudio::Que que, PistaPtr p, const String& tipo)
    {
        const auto dir = e.carpetaExportar(); dir.createDirectory(); const bool varios = que == Estudio::cadaPista;
        selector = std::make_unique<juce::FileChooser> (varios ? tx ("Elige la carpeta para las pistas") : "Exportar en " + tipo.toUpperCase(), varios ? dir : dir.getChildFile (e.nombreExportar (que, p) + "." + tipo).getNonexistentSibling(), varios ? String() : "*." + tipo);
        selector->launchAsync (varios ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories : juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, que, p, varios, tipo] (const juce::FileChooser& c)
        {
            auto f = c.getResult(); if (f == juce::File()) { e.soltarCarpeta(); return; } if (! varios) f = f.withFileExtension (tipo); Estudio::recordarCarpeta (varios ? f : f.getParentDirectory()); e.exportar (que, p, f, {}, tipo);
        });
    }
    void destinoMidi (PistaPtr p)
    {
        const auto dir = e.carpetaExportar(); dir.createDirectory(); selector = std::make_unique<juce::FileChooser> ("Guardar las notas en MIDI", dir.getChildFile (e.nombreExportar (p != nullptr ? Estudio::unaPista : Estudio::todaLaCancion, p) + ".mid").getNonexistentSibling(), "*.mid");
        selector->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, p] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) { e.soltarCarpeta(); return; } f = f.withFileExtension ("mid"); Estudio::recordarCarpeta (f.getParentDirectory()); e.exportarMidi (f, p); });
    }
    void menuProyecto()
    {
        juce::PopupMenu m; SafePointer<Contenido> yo (this); m.addItem (tx ("Nueva canción"), [this, yo] { juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle (tx ("Nueva canción")).withMessage (tx ("Se cerrará la canción actual. Guárdala antes si la quieres conservar.")).withButton ("Empezar de cero").withButton ("Cancelar").withAssociatedComponent (this), [yo] (int r) { if (r == 1 && yo != nullptr) { yo->cerrarVentanas(); yo->e.vaciar(); } }); });
        m.addItem (tx ("Abrir canción"), [this] { elegir (false); }); m.addItem (tx ("Guardar canción"), [this] { elegir (true); }); m.addSeparator(); m.addItem ("Rehacer  (Ctrl+Y)", [this] { e.deshacer (true); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (proyecto));
    }
    void elegir (bool guardar)
    {
        const auto dir = ! Estudio::deEscritorio() ? carpetaOlimpo().getChildFile ("Canciones") : guardar && e.proyecto != juce::File() ? e.proyecto : Estudio::exportaciones(); dir.createDirectory(); selector = std::make_unique<juce::FileChooser> (guardar ? tx ("Guardar canción") : tx ("Abrir canción"), dir.getChildFile (e.nombre.isEmpty() ? tx ("Mi canción") : e.nombre).withFileExtension (guardar ? "olimpo" : ""), "*.olimpo");
        selector->launchAsync (guardar ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, guardar] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) return; if (guardar) { f = f.withFileExtension ("olimpo"); e.nombre = f.getFileNameWithoutExtension(); if (Estudio::deEscritorio() && f.getParentDirectory() == Estudio::exportaciones()) f = e.carpetaCancion().getChildFile (f.getFileName()); // cada cancion en su carpeta
             e.aviso = e.guardar (f) ? tx ("Canción guardada.") : tx ("No se pudo guardar ahí."); } else { cerrarVentanas(); if (e.abrir (f)) e.nombre = f.getFileNameWithoutExtension(); else e.aviso = tx ("Ese archivo no es una canción de Olimpo."); } });
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::spaceKey) { alternar(); return true; } if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { e.deshacer(); return true; } if (k == juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0)) { e.deshacer (true); return true; } return false;
    }
    void recogerGrabacion()
    {
        e.motor.recoger ([this] (const Motor::Grabada& g) { if (g.on) { abiertas[g.tono] = g; return; } const auto i = abiertas.find (g.tono); if (i == abiertas.end()) return; auto a = i->second; abiertas.erase (i); if (g.beat <= e.motor.grabaDesde) return; a.beat = juce::jmax (a.beat, e.motor.grabaDesde.load()); if (sel.pista == nullptr || sel.pista->audio || sel.pista->congelada != nullptr) return; double l = g.beat - a.beat; if (l <= 0) l = juce::jmax (0.1, e.c.bucleHasta - a.beat);
            e.cambiar ([&] { auto& v = sel.pista->clips; int c = -1; for (int q = 0; q < (int) v.size(); ++q) if (v[(size_t) q].audio == nullptr && a.beat >= v[(size_t) q].inicio && a.beat < v[(size_t) q].inicio + v[(size_t) q].largo) c = q; if (c < 0) { Clip k; k.inicio = std::floor (a.beat / 4) * 4; k.largo = 4; k.nombre = tx ("Grabación"); for (int q = 0; q < (int) v.size(); ++q) if (v[(size_t) q].audio == nullptr && std::abs (v[(size_t) q].inicio + v[(size_t) q].largo - k.inicio) < 0.01 && v[(size_t) q].nombre == k.nombre) c = q; if (c >= 0) v[(size_t) c].largo += 4; else { v.push_back (k); c = (int) v.size() - 1; } sel.clip = c; } auto& k = v[(size_t) c]; k.notas.push_back ({ a.beat - k.inicio, l, a.tono, a.vel }); }); });
        if (! e.motor.grabando && ! e.motor.tocando) abiertas.clear();
    }
    void timerCallback() override
    {
        for (int i = ventanas.size(); --i >= 0;) { bool esta = false; e.cadaUnidad ([&] (Unidad& u) { esta = esta || &u == ventanas[i]->u.get(); }); if (! esta) ventanas.remove (i); }
        if (! e.esPrograma() && e.motor.sigueDaw && ! e.trabajando()) if (const double b = e.motor.bpmDaw.load(); b >= 40 && b <= 240 && std::abs (b - e.c.tempo) > 0.05) e.ponerTempo (b);
        e.vigilarToma(); if (e.carpeta != nullptr && carpetaVista != e.carpeta->cambios) { carpetaVista = e.carpeta->cambios; tienda.revivir(); if (vista == 2) plugins.reconstruir(); }
        recogerGrabacion(); if (cancionVista != e.cambioCancion) { cancionVista = e.cambioCancion; sel.pista = e.c.pistas.empty() ? nullptr : e.c.pistas[0]; sel.clip = sel.pista != nullptr && ! sel.pista->clips.empty() ? 0 : -1; vistaPista = nullptr; cambioSeleccion(); } if (revision != e.revision) { revision = e.revision; if (sel.pista != nullptr && sel.clip >= (int) sel.pista->clips.size()) sel.clip = sel.pista->clips.empty() ? -1 : 0; cambioListas(); }
        const bool daw = e.motor.sigueDaw, suena = e.motor.tocando || daw; tocar.setButtonText (daw ? "Con el DAW" : suena ? "Parar" : "Tocar"); tocar.setToggleState (suena, juce::dontSendNotification); grabar.setToggleState (e.motor.grabando || e.grabandoMicro(), juce::dontSendNotification); bucle.setToggleState (e.c.bucle, juce::dontSendNotification); if (! tempo.isMouseButtonDown() && ! tempo.hasKeyboardFocus (true)) tempo.setValue (e.c.tempo, juce::dontSendNotification); tempo.setEnabled (! daw); volumen.setValue (e.motor.volumen.load(), juce::dontSendNotification);
        if (vista == 0) { cancion.latir(); if (panel == 0 && suena) notas.rollo.repaint(); } if (vista == 2) plugins.latir(); fichas.setVisible (! e.exportados.empty() && vista == 0); velo.setVisible (e.trabajando()); if (velo.isVisible()) { velo.texto = e.tarea; velo.avance = e.render.avance; velo.toFront (false); velo.repaint(); }
        if (e.aviso.isNotEmpty()) { mensaje = e.aviso; e.aviso = {}; vida = 210; } if (vida > 0 && --vida == 0) mensaje = {}; const int nuevos = ++latidos % 60 == 1 ? tienda.novedades() : novedades; if (nuevos != novedades || latidos == 1) { novedades = nuevos; vistas[2].setButtonText (nuevos > 0 ? "Plugins (" + String (nuevos) + ")" : String ("Plugins")); } if (latidos % 15 == 0) e.vigilarLatencia();
        const float a = e.motor.picoI.exchange (0), b = e.motor.picoD.exchange (0); nivel = juce::jmax (nivel * 0.86f, a, b); repaint (0, 0, getWidth(), 63); repaint (0, getHeight() - 26, getWidth(), 26);
    }
    void cambioListas() { cancion.reconstruir(); pista.reconstruir(); notas.refrescar(); cancion.lineas.repaint(); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); g.setColour (col::crema); g.fillRect (0, 0, getWidth(), 58); for (int i = 0; i < 8; ++i) { g.setColour (hefesto::colorPad (i)); g.fillRect (i * getWidth() / 8, 58, getWidth() / 8 + 1, 5); } rotulo (g, "OLIMPO", { 16, 7, 110, 28 }, 23.f, col::tinta, true); rotulo (g, e.nombre.isEmpty() ? tx ("estudio de los dioses") : e.nombre, { 17, 34, 118, 16 }, 11.5f, col::tinta);
        const double b = e.motor.posicion.load(); rotulo (g, b < -0.001 ? "- " + String ((int) std::ceil (-b)) : String ((int) (b / 4) + 1) + " . " + String ((int) std::fmod (juce::jmax (0.0, b), 4.0) + 1), { 414, 14, 62, 30 }, 17.f, col::tinta, true, juce::Justification::centred); const float v = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (nivel, -48.f) + 48.f) / 48.f); g.setColour (col::cremaOscura); g.fillRect (volumen.getX(), 44, volumen.getWidth(), 5); g.setColour (nivel > 1.f ? juce::Colour (0xffb23a3a) : juce::Colour (0xff3f9c86)); g.fillRect ((float) volumen.getX(), 44.f, (float) volumen.getWidth() * v, 5.f);
        g.setColour (col::panel); g.fillRect (0, getHeight() - 26, getWidth(), 26); rotulo (g, mensaje.isNotEmpty() ? mensaje : vista == 0 ? tx ("Rueda: moverse. Ctrl + rueda: acercar. Clic derecho: más opciones. Ctrl + arrastrar en las notas: elegir varias.") : String(), { 14, getHeight() - 26, getWidth() - 28, 26 }, 13.f, mensaje.isNotEmpty() ? col::luz : col::tenue);
    }
    void resized() override
    {
        auto r = getLocalBounds(); auto a = r.removeFromTop (58).reduced (0, 14); r.removeFromTop (5); r.removeFromBottom (26); a.removeFromLeft (140); auto izq = [&] (juce::Component& c, int w) { c.setBounds (a.removeFromLeft (w)); a.removeFromLeft (5); }; izq (inicio, 34); izq (tocar, 90); izq (grabar, 66); izq (bucle, 62); a.removeFromLeft (70); izq (tempo, 92); a.removeFromLeft (8); izq (vistas[0], 82); izq (vistas[1], 138); izq (vistas[2], 90); a.removeFromRight (14); auto der = [&] (juce::Component& c, int w) { c.setBounds (a.removeFromRight (w)); a.removeFromRight (5); }; der (exportar, 112); der (proyecto, 80); der (atras, 80); volumen.setBounds (a.withTrimmedLeft (6).withTrimmedRight (6).withHeight (26));
        teoria.setBounds (r); plugins.setBounds (r); auto bajo = r.removeFromBottom (366); cancion.setBounds (r); auto f = bajo.removeFromTop (34).reduced (8, 4); abajo[0].setBounds (f.removeFromLeft (90)); f.removeFromLeft (5); abajo[1].setBounds (f.removeFromLeft (180)); f.removeFromLeft (8); fichas.setBounds (f.withY (f.getY() - 4).withHeight (34)); notas.setBounds (bajo); pista.setBounds (bajo); velo.setBounds (getLocalBounds()); grabadora.setBounds (getLocalBounds());
    }
    struct Velo : juce::Component { Velo() { setInterceptsMouseClicks (true, true); parar.onClick = [this] { if (cancelar) cancelar(); }; addAndMakeVisible (parar); } void paint (juce::Graphics& g) override { g.fillAll (col::fondo.withAlpha (0.8f)); const auto r = juce::Rectangle<int> (420, 100).withCentre (getLocalBounds().getCentre()); g.setColour (col::crema); g.fillRoundedRectangle (r.toFloat().expanded (20, 20), 10.f); rotulo (g, texto, r.withHeight (30), 17.f, col::tinta, true, juce::Justification::centred); const auto b = r.withTrimmedTop (40).withHeight (14).toFloat(); g.setColour (col::cremaOscura); g.fillRoundedRectangle (b, 6.f); g.setColour (juce::Colour (0xff3f9c86)); g.fillRoundedRectangle (b.withWidth (b.getWidth() * avance), 6.f); } void resized() override { parar.setBounds (juce::Rectangle<int> (100, 28).withCentre (getLocalBounds().getCentre().translated (0, 38))); } String texto; float avance = 0; Boton parar { "Cancelar" }; std::function<void()> cancelar; };
    Estudio& e; Tienda tienda; Seleccion sel; hefesto::Aspecto aspecto; VistaCancion cancion; PanelNotas notas; PanelPista pista; VistaTeoria teoria; VistaPlugins plugins; Fichas fichas; VistaGrabar grabadora; Velo velo;
private:
    juce::TooltipWindow ayuda { this }; Boton tocar, inicio, grabar, bucle, atras, exportar, proyecto, vistas[3], abajo[2]; juce::Slider tempo, volumen; juce::OwnedArray<VentanaPlugin> ventanas; std::unique_ptr<juce::FileChooser> selector; std::map<int, Motor::Grabada> abiertas; PistaPtr vistaPista; int vistoClip = -1, vista = 0, panel = 1, revision = -1, cancionVista = 0, carpetaVista = 0, vida = 0, latidos = 0, novedades = 0; String mensaje; float nivel = 0;
};

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit Editor (Estudio& x) : AudioProcessorEditor (x), contenido (x)
    {
        contenido.velo.cancelar = [&x] { x.render.signalThreadShouldExit(); }; addAndMakeVisible (contenido); setResizable (true, true); setResizeLimits (800, 488, 2560, 1560); getConstrainer()->setFixedAspectRatio ((double) Contenido::kAncho / Contenido::kAlto);
        int w = Contenido::kAncho; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) w = juce::jlimit (800, w, juce::jmin (d->userArea.getWidth() - 40, (d->userArea.getHeight() - 110) * Contenido::kAncho / Contenido::kAlto)); setSize (w, w * Contenido::kAlto / Contenido::kAncho);
    }
    void resized() override { contenido.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) Contenido::kAncho)); contenido.setTopLeftPosition (0, 0); }
    Contenido contenido;
};
inline juce::AudioProcessorEditor* Estudio::createEditor() { return new Editor (*this); }
}
