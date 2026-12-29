#pragma once
#include "VistaNotas.h"

namespace olimpo
{
// Listas de favoritos que se recuerdan siempre, una linea por cada uno
struct Favoritos
{
    explicit Favoritos (const char* n) : f (Estudio::archivoCatalogo().getSiblingFile (n)) { lista.addLines (f.loadFileAsString()); lista.removeEmptyStrings(); }
    bool tiene (const String& s) const { return lista.contains (s); }
    void cambiar (const String& s) { if (! lista.contains (s)) lista.add (s); else lista.removeString (s); f.getParentDirectory().createDirectory(); f.replaceWithText (lista.joinIntoString ("\n")); }
    void vaciar() { lista.clear(); f.replaceWithText ({}); }
    juce::StringArray lista; juce::File f;
};

inline void estrella (juce::Graphics& g, juce::Rectangle<float> r, bool llena) { juce::Path p; p.addStar (r.getCentre(), 5, r.getWidth() * 0.21f, r.getWidth() * 0.5f); g.setColour (llena ? col::luz : col::tenue); if (llena) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.f)); }

// Los instrumentos y efectos, para elegirlos o arrastrarlos a la cancion o a la mixer
class PanelPlugins : public juce::Component, private juce::ListBoxModel
{
public:
    PanelPlugins (Estudio& x, Seleccion& s) : e (x), sel (s), favoritos ("favoritos-plugins.txt")
    {
        lista.setModel (this); lista.setRowHeight (27); lista.setColour (juce::ListBox::backgroundColourId, col::panel); addAndMakeVisible (lista); filtro.setTextToShowWhenEmpty ("Buscar", col::tenue); filtro.onTextChange = [this] { rehacer(); }; filtro.onEscapeKey = [this] { filtro.clear(); lista.grabKeyboardFocus(); }; addAndMakeVisible (filtro);
        const char* t[] { "Instrumentos", "Efectos" }; for (int i = 0; i < 2; ++i) { tipos[i].setButtonText (t[i]); tipos[i].onClick = [this, i] { tipo = i; rehacer(); }; tipos[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); addAndMakeVisible (tipos[i]); }
        anadir.setButtonText (tx ("+ Añadir VST")); anadir.setTooltip (tx ("De dónde salen los plugins de esta lista")); anadir.onClick = [this] { menuAnadir(); }; addAndMakeVisible (anadir); rehacer();
    }
    ~PanelPlugins() override { lista.setModel (nullptr); }
    void rehacer()
    {
        filas.clear(); const auto q = filtro.getText().trim(); auto pone = [&] (const Producto& p) { return p.efecto == (tipo == 1) && e.cargador.disponible (p) && (q.isEmpty() || p.nombre.containsIgnoreCase (q)); }; const auto todos = e.todos(); auto titulo = [&] (const String& s) { filas.push_back ({ {}, s, 0 }); };
        bool hay = false; for (auto& p : todos) if (pone (p) && favoritos.tiene (p.id)) { if (! hay) titulo ("Favoritos"); hay = true; filas.push_back ({ p.id, p.nombre, p.color }); }
        for (int g = 0; g < 3; ++g) { hay = false; for (auto& p : todos) if (pone (p) && (! p.propio ? 0 : p.delPc() ? 1 : 2) == g) { if (! hay) titulo (g == 0 ? "De Olimpo" : g == 1 ? "Instalados en tu PC" : "De tu carpeta"); hay = true; filas.push_back ({ p.id, p.nombre, p.color }); } }
        for (int i = 0; i < 2; ++i) tipos[i].setToggleState (i == tipo, juce::dontSendNotification); lista.updateContent(); lista.repaint(); repaint();
    }
    void usar (const String& id)
    {
        if (tipo == 0) { if (auto q = sel.pista; q != nullptr && ! q->audio && ! q->automatica && q->congelada == nullptr && q->instrumentos.empty()) { Cabecera::soltar (e, sel, q, "inst:" + id, this); return; } if (auto p = e.nuevaPista (id)) sel.llega (p, true); else sel.cambio(); return; }
        auto p = sel.pista; if (p == nullptr || p->automatica) { e.aviso = tx ("Elige primero la pista que llevará el efecto."); return; } if (e.congelada (p)) return; Cabecera::soltar (e, sel, p, "fx:" + id, this);
    }
    void menuAnadir()
    {
        juce::PopupMenu m; if (Estudio::deEscritorio()) { m.addSectionHeader (tx ("Los VST3 instalados en tu PC salen aquí solos")); m.addItem (tx ("Abrir la carpeta Plugins, para poner ahí otros VST3"), [] { propios::raiz().getChildFile ("Plugins").startAsProcess(); }); m.addItem ("Abrir la carpeta SoundFonts", [] { propios::raiz().getChildFile ("SoundFonts").startAsProcess(); }); } m.addItem ("Descargar los plugins de Olimpo", [this] { if (irAPlugins) irAPlugins(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (anadir));
    }
    std::function<void()> irAPlugins;
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); rotulo (g, tx (tipo == 0 ? "Arrástralo a la canción" : "Arrástralo a una pista"), getLocalBounds().removeFromBottom (18).reduced (8, 0), 11.5f, col::tenue); }
    void resized() override { auto r = getLocalBounds().reduced (6); r.removeFromBottom (12); anadir.setBounds (r.removeFromBottom (24)); r.removeFromBottom (5); auto a = r.removeFromTop (24); tipos[0].setBounds (a.removeFromLeft (a.getWidth() / 2).withTrimmedRight (2)); tipos[1].setBounds (a.withTrimmedLeft (2)); r.removeFromTop (5); filtro.setBounds (r.removeFromTop (24)); r.removeFromTop (5); lista.setBounds (r); }
    int tipo = 0; int cuantos() const { int n = 0; for (auto& f : filas) n += f.id.isNotEmpty(); return n; }
private:
    struct Fila { String id, texto; juce::uint32 color; };
    int getNumRows() override { return (int) filas.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool el) override
    {
        if (i < 0 || i >= (int) filas.size()) return; const auto& f = filas[(size_t) i]; if (f.id.isEmpty()) { rotulo (g, f.texto, { 6, 4, w - 10, h - 4 }, 12.f, juce::Colour (0xff5fc4b0), true); return; }
        g.setColour (el ? col::panel.brighter (0.25f) : col::panel.brighter (0.07f)); g.fillRoundedRectangle (1.f, 1.f, (float) w - 2.f, (float) h - 2.f, 4.f); g.setColour (juce::Colour (f.color)); g.fillRoundedRectangle (1.f, 1.f, 5.f, (float) h - 2.f, 2.f); rotulo (g, f.texto, { 13, 0, w - 38, h }, 13.f, col::crema); estrella (g, { (float) w - 21.f, (float) h * 0.5f - 7.f, 14.f, 14.f }, favoritos.tiene (f.id));
    }
    void listBoxItemClicked (int i, const juce::MouseEvent& m) override { if (i < 0 || i >= (int) filas.size() || filas[(size_t) i].id.isEmpty()) return; if (m.x > lista.getVisibleRowWidth() - 26) { favoritos.cambiar (filas[(size_t) i].id); rehacer(); } }
    void listBoxItemDoubleClicked (int i, const juce::MouseEvent& m) override { if (i >= 0 && i < (int) filas.size() && filas[(size_t) i].id.isNotEmpty() && m.x <= lista.getVisibleRowWidth() - 26) usar (filas[(size_t) i].id); }
    juce::var getDragSourceDescription (const juce::SparseSet<int>& s) override { const int i = s.isEmpty() ? -1 : s[0]; if (i < 0 || i >= (int) filas.size() || filas[(size_t) i].id.isEmpty()) return {}; return (tipo == 0 ? "inst:" : "fx:") + filas[(size_t) i].id; }
    String getTooltipForRow (int i) override { if (i < 0 || i >= (int) filas.size() || filas[(size_t) i].id.isEmpty()) return {}; return tx (tipo == 0 ? "Arrástralo a la canción" : "Arrástralo a una pista o a un canal de la mixer"); }
    Estudio& e; Seleccion& sel; Favoritos favoritos; std::vector<Fila> filas; juce::ListBox lista; juce::TextEditor filtro; Boton tipos[2], anadir;
};

// Las carpetas de audios del PC. Cada una se abre en su sitio, debajo de su nombre, y puede haber varias abiertas: escuchar antes de usar y arrastrar a la cancion o al DAW
class PanelAudios : public juce::Component, private juce::ListBoxModel, private juce::Thread, private juce::Timer
{
public:
    explicit PanelAudios (Estudio& x) : Thread ("Olimpo audios"), e (x), favoritos ("favoritos.txt"), abiertas ("audios-abiertos.txt")
    {
        lista.setModel (this); lista.setRowHeight (23); lista.setColour (juce::ListBox::backgroundColourId, col::panel); addAndMakeVisible (lista); filtro.setTextToShowWhenEmpty (tx ("Buscar en todas tus carpetas"), col::tenue); filtro.onTextChange = [this] { pedir(); }; filtro.onEscapeKey = [this] { filtro.clear(); lista.grabKeyboardFocus(); }; addAndMakeVisible (filtro);
        auto boton = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (tx (t)); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); }; boton (casa, "Cerrar todas", "Cierra las carpetas abiertas", [this] { ir ({}); }); boton (nueva, "+ Carpeta", "Añade una carpeta a tus favoritas", [this] { elegir(); });
        boton (oir, "Oír", "Escuchar o parar", [this] { if (e.motor.oyendo()) e.motor.oir (nullptr); else if (puesto != nullptr) e.motor.oir (puesto); }); boton (sola, "Al tocar", "Suena en cuanto eliges un audio", [this] { alTocar = ! alTocar; sola.setToggleState (alTocar, juce::dontSendNotification); }); sola.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); sola.setToggleState (true, juce::dontSendNotification);
        { SafePointer<PanelAudios> primero (this); } if (Estudio::deEscritorio()) base = propios::raiz().getChildFile ("Audios"); startThread (juce::Thread::Priority::low); pedir(); startTimerHz (20);
    }
    ~PanelAudios() override { stopTimer(); lista.setModel (nullptr); signalThreadShouldExit(); notify(); stopThread (8000); }
    // Abre esa carpeta, sin cerrar las demas. Vacio: las cierra todas
    void ir (const juce::File& d) { if (d == juce::File()) abiertas.vaciar(); else if (! abiertas.tiene (d.getFullPathName())) abiertas.cambiar (d.getFullPathName()); filtro.setText ({}, juce::dontSendNotification); pedir(); }
    static bool sirve (const juce::File& f) { return f.hasFileExtension ("wav;mp3;flac;ogg;aif;aiff;mid;midi"); }
    void elegir() { selector = std::make_unique<juce::FileChooser> ("Elige una carpeta con audios", juce::File::getSpecialLocation (juce::File::userMusicDirectory)); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c) { const auto d = c.getResult(); if (! d.isDirectory()) return; if (! favoritos.tiene (d.getFullPathName())) favoritos.cambiar (d.getFullPathName()); ir (d); }); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); if (filas.empty() && ! leyendo.load()) { g.setColour (col::tenue); g.setFont (juce::FontOptions (13.f)); g.drawFittedText (filtro.isEmpty() ? tx ("Añade tus carpetas de sonidos con + Carpeta. Se quedan aquí siempre.") : tx ("Aquí no hay audios."), lista.getBounds().reduced (12), juce::Justification::centred, 4); }
        g.setColour (col::fondo); g.fillRoundedRectangle (zona.toFloat(), 5.f); if (puesto != nullptr && ! puesto->dibujo.empty()) { const auto z = zona.reduced (4, 3).toFloat(); const auto& w = puesto->dibujo; g.setColour (juce::Colour (0xff3f9c86)); for (float x = 0; x < z.getWidth(); x += 2) { const float v = juce::jmin (1.f, w[(size_t) (x / z.getWidth() * (float) w.size())]) * z.getHeight(); g.fillRect (z.getX() + x, z.getCentreY() - v * 0.5f, 1.4f, juce::jmax (1.f, v)); } if (e.motor.oyendo()) { g.setColour (col::luz); g.fillRect (z.getX() + z.getWidth() * (float) (e.motor.oirEn.load() / juce::jmax (1, puesto->datos.getNumSamples())), z.getY(), 1.5f, z.getHeight()); } rotulo (g, puesto->nombre + "   " + String (puesto->segundos(), 1) + " s", pie, 11.5f, col::crema); }
        else rotulo (g, "Elige un audio para verlo y escucharlo", zona, 12.f, col::tenue, false, juce::Justification::centred);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (6); auto a = r.removeFromTop (24); nueva.setBounds (a.removeFromRight (86)); a.removeFromRight (4); casa.setBounds (a); r.removeFromTop (5); filtro.setBounds (r.removeFromTop (24)); r.removeFromTop (4); auto b = r.removeFromBottom (24); oir.setBounds (b.removeFromLeft (b.getWidth() / 2 - 2)); b.removeFromLeft (4); sola.setBounds (b); r.removeFromBottom (4); pie = r.removeFromBottom (16); zona = r.removeFromBottom (getHeight() < 270 ? 0 : 52); r.removeFromBottom (5); lista.setBounds (r);
    }
    void mouseDown (const juce::MouseEvent& m) override { if (zona.contains (m.getPosition()) && puesto != nullptr) { e.motor.oir (puesto); e.motor.oirEn = juce::jlimit (0.0, 1.0, (m.x - zona.getX() - 4) / juce::jmax (1.0, zona.getWidth() - 8.0)) * puesto->datos.getNumSamples(); } }
    void mouseDrag (const juce::MouseEvent& m) override { if (m.getDistanceFromDragStart() > 6 && puesto != nullptr && zona.contains (m.getMouseDownPosition())) if (auto* d = juce::DragAndDropContainer::findParentDragContainerFor (this); d != nullptr && ! d->isDragAndDropActive()) d->startDragging ("audio:" + puesto->archivo.getFullPathName(), this, juce::ScaledImage(), true); }
    int cuantos() const { return (int) filas.size(); } bool listo() const { return ! leyendo.load(); } void tocarFila (int i) { elegida (i); } AudioPtr elegido() const { return puesto; }
    // El triangulo de cada fila: se oye aunque "Al tocar" este apagado. Otro clic lo para
    bool sonando (const juce::File& f) const { return puesto != nullptr && puesto->archivo == f && e.motor.oyendo(); }
    void escuchar (int i) { if (i < 0 || i >= (int) filas.size() || filas[(size_t) i].carpeta) return; const auto f = filas[(size_t) i].f; if (sonando (f)) { e.motor.oir (nullptr); return; } if (puesto != nullptr && puesto->archivo == f) { e.motor.oir (puesto); return; } siempre = f; if (pideAhora != f) elegida (i); }
    juce::File siempre, pideAhora;
private:
    struct Fila { juce::File f; bool carpeta; String texto; int nivel = 0; bool abierta = false; };
    void pedir() { { const juce::ScopedLock l (cerrojo); pideAbiertas = abiertas.lista; pideFiltro = filtro.getText().trim(); ++pedido; } leyendo = true; notify(); repaint(); }
    void elegida (int i) { if (i < 0 || i >= (int) filas.size()) return; const auto f = filas[(size_t) i]; if (f.carpeta) { abiertas.cambiar (f.f.getFullPathName()); pedir(); return; } { const juce::ScopedLock l (cerrojo); pideAudio = f.f; } pideAhora = f.f; notify(); }
    // Leer carpetas y audios nunca frena la ventana ni el sonido
    void run() override
    {
        int hecho = 0; String busco; while (! threadShouldExit())
        {
            juce::File a; juce::StringArray ab; String q; int n; { const juce::ScopedLock l (cerrojo); ab = pideAbiertas; q = pideFiltro; n = pedido; a = pideAudio; pideAudio = juce::File(); } const auto yo = yoMismo;
            if (n != hecho)
            {
                hecho = n; const bool otraBusca = q != busco; busco = q; std::vector<Fila> v; auto cambio = [&] { const juce::ScopedLock l (cerrojo); return threadShouldExit() || pedido != n || pideAudio != juce::File(); };
                if (q.isEmpty())
                {
                    std::function<void (const juce::File&, int)> leer; auto poner = [&] (const juce::File& c, const String& t, int nivel) { const bool si = ab.contains (c.getFullPathName()); v.push_back ({ c, true, t, nivel, si }); if (si && nivel < 20) leer (c, nivel + 1); };
                    leer = [&] (const juce::File& d, int nivel)
                    {
                        std::vector<Fila> c, f; for (const auto& x : juce::RangedDirectoryIterator (d, false, "*", juce::File::findFilesAndDirectories | juce::File::ignoreHiddenFiles)) { if (threadShouldExit()) return; if (x.isDirectory()) c.push_back ({ x.getFile(), true, x.getFile().getFileName() }); else if (sirve (x.getFile())) f.push_back ({ x.getFile(), false, x.getFile().getFileName(), nivel }); if (v.size() + c.size() + f.size() > 8000) break; } auto orden = [] (auto& x, auto& y) { return x.texto.compareNatural (y.texto) < 0; }; std::sort (c.begin(), c.end(), orden); std::sort (f.begin(), f.end(), orden); for (auto& x : c) poner (x.f, x.texto, nivel); v.insert (v.end(), f.begin(), f.end());
                    };
                    if (base.isDirectory()) poner (base, "Audios de Olimpo", 0); for (auto& s : favoritosAhora()) if (juce::File::isAbsolutePath (s)) poner (juce::File (s), juce::File (s).getFileName(), 0);
                }
                else { auto donde_ = favoritosAhora(); if (base.isDirectory()) donde_.insert (0, base.getFullPathName()); for (auto& s : donde_) if (juce::File::isAbsolutePath (s)) for (const auto& x : juce::RangedDirectoryIterator (juce::File (s), true, "*", juce::File::findFiles | juce::File::ignoreHiddenFiles)) { if (cambio()) break; if (sirve (x.getFile()) && x.getFile().getFileName().containsIgnoreCase (q)) v.push_back ({ x.getFile(), false, x.getFile().getFileName() }); if (v.size() >= 800) break; } }
                juce::MessageManager::callAsync ([yo, v, n, otraBusca] { if (yo == nullptr || yo->pedido != n) return; yo->filas = v; yo->leyendo = false; yo->lista.deselectAllRows(); yo->lista.updateContent(); if (otraBusca) yo->lista.scrollToEnsureRowIsOnscreen (0); yo->repaint(); });
            }
            if (a != juce::File() && ! a.hasFileExtension ("mid;midi")) { auto x = leerAudio (a); juce::MessageManager::callAsync ([yo, x, a] { if (yo == nullptr) return; if (x == nullptr) { yo->e.aviso = "No se pudo leer " + a.getFileName(); return; } yo->puesto = x; if (yo->alTocar || yo->siempre == a) yo->e.motor.oir (x); yo->siempre = juce::File(); yo->repaint(); }); }
            { const juce::ScopedLock l (cerrojo); if (pedido != hecho || pideAudio != juce::File()) continue; } wait (-1);
        }
    }
    juce::StringArray favoritosAhora() { return juce::StringArray::fromLines (favoritos.f.loadFileAsString()); }
    void timerCallback() override { const bool o = e.motor.oyendo(); if (o || o != oia) { oia = o; oir.setButtonText (o ? "Parar" : tx ("Oír")); repaint (zona); lista.repaint(); } }
    int getNumRows() override { return (int) filas.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool el) override
    {
        if (i < 0 || i >= (int) filas.size()) return; const auto& f = filas[(size_t) i]; el = ! f.carpeta && (el || f.f == pideAhora); const float s = (float) juce::jmin (f.nivel * 11, w / 3); if (el) { g.setColour (col::crema); g.fillRoundedRectangle (1.f, 1.f, (float) w - 2.f, (float) h - 2.f, 4.f); } const auto c = el ? col::tinta : col::crema;
        if (f.carpeta) { { juce::Path p; const float x = s + 4.f, y = (float) h * 0.5f; if (f.abierta) p.addTriangle (x, y - 2.5f, x + 8.f, y - 2.5f, x + 4.f, y + 3.f); else p.addTriangle (x + 1.5f, y - 4.f, x + 1.5f, y + 4.f, x + 7.f, y); g.setColour (col::crema); g.fillPath (p); } g.setColour (juce::Colour (0xffc9861c)); g.fillRoundedRectangle (s + 16.f, 7.f, 13.f, 10.f, 2.f); g.fillRect (s + 16.f, 5.f, 6.f, 4.f); estrella (g, { (float) w - 20.f, (float) h * 0.5f - 7.f, 14.f, 14.f }, favoritos.tiene (f.f.getFullPathName())); } else { g.setColour (juce::Colour (0xff3f9c86)); for (int k = 0; k < 4; ++k) { const float a = 4.f + 3.f * (float) ((k * 5) % 3); g.fillRect (s + 16.f + (float) k * 3.f, (float) h * 0.5f - a * 0.5f, 2.f, a); } } if (! f.carpeta && ! f.f.hasFileExtension ("mid;midi")) { const auto z = juce::Rectangle<float> ((float) w - 21.f, (float) h * 0.5f - 6.f, 12.f, 12.f); g.setColour (el ? col::tinta : col::luz); if (sonando (f.f)) g.fillRect (z.reduced (1.f)); else { juce::Path t; t.addTriangle (z.getX(), z.getY(), z.getX(), z.getBottom(), z.getRight(), z.getCentreY()); g.fillPath (t); } } rotulo (g, f.texto, { (int) s + 33, 0, w - 57 - (int) s, h }, 13.f, c, f.carpeta);
    }
    void selectedRowsChanged (int i) override { if (i >= 0 && i < (int) filas.size() && ! filas[(size_t) i].carpeta) elegida (i); }
    void listBoxItemClicked (int i, const juce::MouseEvent& m) override { if (i < 0 || i >= (int) filas.size()) return; if (! filas[(size_t) i].carpeta) { if (m.mods.isPopupMenu()) menuAudio (filas[(size_t) i].f); else if (m.x > lista.getVisibleRowWidth() - 26) escuchar (i); return; } if (m.mods.isPopupMenu() || m.x > lista.getVisibleRowWidth() - 24) { if (filas[(size_t) i].f != base) favoritos.cambiar (filas[(size_t) i].f.getFullPathName()); pedir(); return; } elegida (i); }
    void menuAudio (const juce::File& f) { juce::PopupMenu m; if (! f.hasFileExtension ("mid;midi")) { m.addItem ("Escuchar", [this, f] { for (int i = 0; i < (int) filas.size(); ++i) if (filas[(size_t) i].f == f) { if (! sonando (f)) escuchar (i); break; } }); m.addSeparator(); } m.addItem (tx ("Poner en la canción"), [this, f] { if (alUsar) alUsar (f); }); if (! f.hasFileExtension ("mid;midi")) m.addItem ("Trocear con Dioniso", [this, f] { if (alTrocear) alTrocear (f); }); m.addItem ("Ver en su carpeta", [f] { f.revealToUser(); }); m.showMenuAsync ({}); }
    void listBoxItemDoubleClicked (int i, const juce::MouseEvent&) override { if (i >= 0 && i < (int) filas.size() && ! filas[(size_t) i].carpeta && alUsar) alUsar (filas[(size_t) i].f); }
    juce::var getDragSourceDescription (const juce::SparseSet<int>& s) override { const int i = s.isEmpty() ? -1 : s[0]; if (i < 0 || i >= (int) filas.size() || filas[(size_t) i].carpeta) return {}; return "audio:" + filas[(size_t) i].f.getFullPathName(); }
    String getTooltipForRow (int i) override { return i >= 0 && i < (int) filas.size() ? (filas[(size_t) i].carpeta ? tx ("Clic: abrirla o cerrarla. La estrella la deja siempre a mano, arriba del todo") : filas[(size_t) i].texto + tx (". Arrástralo a la canción o a tu DAW")) : String(); }
    bool mayDragToExternalWindows() const override { return true; }
    const SafePointer<PanelAudios> yoMismo { this }; Estudio& e; Favoritos favoritos, abiertas; juce::File base, pideAudio; juce::StringArray pideAbiertas; String pideFiltro; std::atomic<int> pedido { 0 }; std::atomic<bool> leyendo { false }; bool alTocar = true, oia = false; juce::CriticalSection cerrojo; std::vector<Fila> filas; AudioPtr puesto; juce::ListBox lista; juce::TextEditor filtro; Boton casa, nueva, oir, sola; juce::Rectangle<int> zona, pie; std::unique_ptr<juce::FileChooser> selector;
public:
    std::function<void (juce::File)> alTrocear, alUsar;
};
}
