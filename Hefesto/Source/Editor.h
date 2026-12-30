#pragma once
#include "Processor.h"
#include "../../Comun/Aspecto.h"
#include "../../Comun/Notas.h"
#include "../../Comun/Cuaderno.h"

namespace hefesto
{
class Rejilla : public juce::Component // Los pasos del patron elegido
{
public:
    explicit Rejilla (Procesador& x) : p (x) {}
    int pasosVistos() const { return p.largos[(size_t) p.patron.load()]; }
    juce::Rectangle<float> caja (int pad, int paso) const
    {
        const float w = (float) getWidth() / (float) pasosVistos(), h = (float) getHeight() / kPads;
        return { w * (float) paso + 1.f, h * (float) pad + 2.f, w - 2.f, h - 4.f };
    }
    void paint (juce::Graphics& g) override
    {
        const int q = p.patron, n = pasosVistos(), vivo = p.patronSonando == q ? p.pasoActual.load() : -1;
        for (int s = 0; s < kPads; ++s) for (int i = 0; i < n; ++i)
        {
            const auto c = caja (s, i); const int v = p.pasos[(size_t) q][(size_t) s][(size_t) i];
            g.setColour (v > 0 ? colorPad (s).withMultipliedBrightness (0.55f + 0.6f * (float) v / 127.f) : (i / 4) % 2 ? col::panel : col::panel.brighter (0.08f)); g.fillRoundedRectangle (c, 3.f);
            if (v > 0) { g.setColour (col::crema.withAlpha (0.75f)); g.fillRect (c.getX() + 3.f, c.getBottom() - 4.f, (c.getWidth() - 6.f) * (float) v / 127.f, 2.f); }
            if (i == vivo) { g.setColour (col::luz.withAlpha (v > 0 ? 0.55f : 0.16f)); g.fillRoundedRectangle (c, 3.f); }
        }
    }
    bool en (juce::Point<int> m, int& s, int& i) const { s = m.y * kPads / juce::jmax (1, getHeight()); i = m.x * pasosVistos() / juce::jmax (1, getWidth()); return getLocalBounds().contains (m) && s < kPads && i < pasosVistos(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        int s, i; if (! en (e.getPosition(), s, i)) return;
        auto& x = p.pasos[(size_t) p.patron.load()][(size_t) s][(size_t) i]; sonido = s; paso = i; antes = x;
        borra = antes > 0; pinta = antes > 0 ? 0 : e.mods.isRightButtonDown() || e.mods.isShiftDown() ? 60 : 110;
        if (! borra) x = (juce::uint8) pinta;
        vertical = false; repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (sonido < 0) return;
        auto& fila = p.pasos[(size_t) p.patron.load()][(size_t) sonido]; const auto d = e.getOffsetFromDragStart();
        if (! vertical && std::abs (d.y) > 8 && std::abs (d.y) > std::abs (d.x)) { vertical = true; if (! borra) antes = pinta; }
        if (vertical) fila[(size_t) paso] = (juce::uint8) juce::jlimit (8, 127, antes - d.y);
        else if (const int i = e.x * pasosVistos() / juce::jmax (1, getWidth()); i >= 0 && i < pasosVistos() && i != paso) { fila[(size_t) i] = (juce::uint8) pinta; if (borra) fila[(size_t) paso] = 0; }
        repaint();
    }
    void mouseUp (const juce::MouseEvent& e) override { if (sonido >= 0 && borra && ! vertical && ! e.mouseWasDraggedSinceMouseDown()) p.pasos[(size_t) p.patron.load()][(size_t) sonido][(size_t) paso] = 0; sonido = -1; repaint(); }
private:
    Procesador& p; int sonido = -1, paso = 0, antes = 0, pinta = 0; bool borra = false, vertical = false;
};

struct Perilla : juce::Component
{
    juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow }; juce::Label l;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> union_;
    Perilla() { addAndMakeVisible (s); addAndMakeVisible (l); s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 16); l.setJustificationType (juce::Justification::centred); l.setFont (juce::FontOptions (12.f)); l.setMinimumHorizontalScale (0.7f); }
    void unir (juce::AudioProcessorValueTreeState& a, const juce::String& id, const juce::String& nombre, juce::Colour c)
    {
        union_.reset(); union_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (a, id, s);
        l.setText (nombre, juce::dontSendNotification); s.setTitle (nombre); s.setColour (juce::Slider::rotarySliderFillColourId, c); s.setPopupMenuEnabled (false);
        if (auto* p = a.getParameter (id)) s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    }
    void resized() override { auto r = getLocalBounds(); l.setBounds (r.removeFromTop (16)); s.setBounds (r); }
};

// La lista de sonidos, por tipo y genero: un clic lo escucha sin cambiar nada, y Poner (o doble clic) lo usa
class ListaSonidos : public juce::Component, private juce::ListBoxModel
{
public:
    ListaSonidos()
    {
        lista.setModel (this); lista.setRowHeight (25); lista.setColour (juce::ListBox::backgroundColourId, col::panel); addAndMakeVisible (lista); fuera.setButtonText ("Cerrar"); fuera.onClick = [this] { setVisible (false); }; addAndMakeVisible (fuera);
        buscar.setTextToShowWhenEmpty (tx ("Buscar un sonido"), col::tenue); buscar.onTextChange = [this] { armar(); lista.getViewport()->setViewPosition (0, 0); }; buscar.onEscapeKey = [this] { setVisible (false); }; addAndMakeVisible (buscar);
        genero.addItem (tx ("Todos los géneros"), 1); for (int i = 0; i < kCuantosGeneros; ++i) genero.addItem (tx (kGeneros[i]), i + 2); genero.addItem (tx ("Básicos"), kBasicos + 2); genero.setSelectedId (1, juce::dontSendNotification); genero.onChange = [this] { armar(); lista.getViewport()->setViewPosition (0, 0); }; addAndMakeVisible (genero); armar();
    }
    ~ListaSonidos() override { lista.setModel (nullptr); }
    void abrir (int tipo, const juce::String& nombre)
    {
        buscar.setText ({}, false); int cual = -1; for (int i = 0; i < (int) sonidos().size(); ++i) if (nombreSonido (sonidos()[(size_t) i]) == nombre) { cual = i; const auto& s = sonidos()[(size_t) i]; abiertos.insert (grupoDe (s)); if (! delGenero (s)) genero.setSelectedId (1, juce::dontSendNotification); }
        armar(); int en = 0; for (int k = 0; k < (int) filas.size(); ++k) if (filas[(size_t) k] == (cual >= 0 ? cual : cabeza (esBarrido (tipo) ? (int) kSeccionTransicion : tipo))) en = k; setVisible (true); toFront (false); lista.getViewport()->setViewPosition (0, juce::jmax (0, en - (cual >= 0 ? 4 : 0)) * lista.getRowHeight()); if (cual >= 0) lista.selectRow (en, true); else lista.deselectAllRows();
    }
    std::function<void (int)> oir, usar;
    int cuantas() const { return (int) filas.size(); }
    void filtrar (const juce::String& s) { buscar.setText (s, false); armar(); }
    void plegar (int g) { if (! abiertos.insert (g).second) abiertos.erase (g); armar(); }
    void soloGenero (int g) { genero.setSelectedId (g + 2, juce::dontSendNotification); armar(); } // -1: todos
    static constexpr int kBasicos = kCuantosGeneros; // los sonidos sueltos de siempre van en su propio grupo
    static int grupo (int familia, int genero) { return (familia >= kTransicion ? (int) kTransicion : familia) * 100 + genero; }
    static constexpr int kTransicion = 11, kSeccionTransicion = kTipos; // de la familia 11 en adelante: subida, bajada e impacto
    static int seccion (const Sonido& s) { return esBarrido (s.tipo) || s.familia >= kTransicion ? kSeccionTransicion : s.tipo; }
    static int grupoDe (const Sonido& s) { return s.numero > 0 ? grupo (s.familia, s.genero) : (100 + seccion (s)) * 100 + kBasicos; }
    bool delGenero (const Sonido& s) const { const int g = genero.getSelectedId() - 2; return g < 0 || g == (s.numero > 0 ? s.genero : kBasicos); }
private:
    // Filas: un sonido (0 o mas), la cabeza de un tipo o un grupo plegable de un genero
    static int cabeza (int tipo) { return -1 - tipo; } static bool esGrupo (int q) { return q <= -1000; } static int filaGrupo (int g) { return -1000 - g; }
    void armar()
    {
        filas.clear(); juce::StringArray pide; pide.addTokens (buscar.getText().toLowerCase(), " ", {}); pide.removeEmptyStrings();
        auto vale = [&] (const Sonido& s) { const auto n = nombreSonido (s).toLowerCase(); for (auto& x : pide) if (! n.contains (x)) return false; return true; };
        for (int t = 0; t <= kSeccionTransicion; ++t)
        {
            if (t == tSample) continue; std::map<int, std::vector<int>> por; for (int i = 0; i < (int) sonidos().size(); ++i) { const auto& s = sonidos()[(size_t) i]; if (seccion (s) == t && delGenero (s) && vale (s)) por[grupoDe (s)].push_back (i); }
            if (por.empty()) continue; filas.push_back (cabeza (t));
            for (auto& [id, los] : por) { cuantos[id] = (int) los.size(); filas.push_back (filaGrupo (id)); if (! pide.isEmpty() || abiertos.count (id) > 0) filas.insert (filas.end(), los.begin(), los.end()); }
        }
        lista.updateContent(); lista.repaint();
    }
    int getNumRows() override { return (int) filas.size(); }
    int fila (int i) const { return i >= 0 && i < (int) filas.size() ? filas[(size_t) i] : -1; }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool el) override
    {
        if (i < 0 || i >= (int) filas.size()) return; const int q = filas[(size_t) i]; g.setFont (juce::FontOptions (13.f, q < 0 ? juce::Font::bold : juce::Font::plain));
        if (esGrupo (q)) { const int id = -1000 - q; const bool abierto = abiertos.count (id) > 0 || buscar.getText().isNotEmpty(); g.setColour (col::fondo); g.fillRoundedRectangle (1.f, 1.f, (float) w - 2.f, (float) h - 2.f, 4.f); juce::Path p; const float y = (float) h * 0.5f; if (abierto) p.addTriangle (9.f, y - 3.f, 19.f, y - 3.f, 14.f, y + 4.f); else p.addTriangle (11.f, y - 5.f, 11.f, y + 5.f, 18.f, y); g.setColour (col::crema); g.fillPath (p); g.drawText ((id % 100 == kBasicos ? tx ("Básicos") : (id / 100 == kTransicion ? tx ("Transición") : tx (kFamilias[id / 100].nombre)) + " " + tx (kGeneros[id % 100])) + "  (" + juce::String (cuantos[id]) + ")", 28, 0, w - 34, h, juce::Justification::centredLeft); return; }
        if (q < 0) { g.setColour (col::luz); g.drawText (-1 - q == kSeccionTransicion ? tx ("Transiciones") : -1 - q == tTom ? tx ("Toms, percusión y platos") : nombreTipo (-1 - q), 8, 0, w - 10, h, juce::Justification::centredLeft); return; }
        g.setColour (el ? col::panel.brighter (0.3f) : col::panel.brighter (0.08f)); g.fillRoundedRectangle (1.f, 1.f, (float) w - 2.f, (float) h - 2.f, 4.f); juce::Path p; const float y = (float) h * 0.5f; p.addTriangle (11.f, y - 6.f, 11.f, y + 6.f, 21.f, y); g.setColour (col::luz); g.fillPath (p); g.setColour (col::crema); g.drawText (nombreSonido (sonidos()[(size_t) q]), 31, 0, w - 100, h, juce::Justification::centredLeft); g.setColour (juce::Colour (0xff3f9c86)); g.fillRoundedRectangle ((float) w - 60.f, 3.f, 54.f, (float) h - 6.f, 4.f); g.setColour (col::crema); g.drawText ("Poner", w - 60, 0, 54, h, juce::Justification::centred);
    }
    void listBoxItemClicked (int i, const juce::MouseEvent& m) override { const int q = fila (i); if (esGrupo (q)) { plegar (-1000 - q); return; } if (q < 0) return; if (m.x > lista.getVisibleRowWidth() - 62) { if (usar) usar (q); setVisible (false); } else if (oir) oir (q); }
    void listBoxItemDoubleClicked (int i, const juce::MouseEvent&) override { const int q = fila (i); if (q < 0) return; if (usar) usar (q); setVisible (false); }
    void paint (juce::Graphics& g) override { g.setColour (col::fondo); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.f); g.setColour (col::crema); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.75f), 8.f, 1.5f); }
    void resized() override { auto r = getLocalBounds().reduced (8); auto a = r.removeFromTop (24); fuera.setBounds (a.removeFromRight (74)); a.removeFromRight (6); genero.setBounds (a.removeFromRight (130)); a.removeFromRight (6); buscar.setBounds (a); r.removeFromTop (6); lista.setBounds (r); }
    std::vector<int> filas; std::set<int> abiertos; std::map<int, int> cuantos; juce::ListBox lista; juce::TextButton fuera; juce::TextEditor buscar; juce::ComboBox genero;
};

// Se arrastra a la playlist del DAW o a una pista de Olimpo y deja alli el ritmo
struct FichaRitmo : juce::Component, juce::SettableTooltipClient
{
    FichaRitmo() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds(); g.setColour (juce::Colour (0xff3f9c86).brighter (isMouseOver() ? 0.15f : 0.f)); g.fillRoundedRectangle (r.toFloat(), 5.f); g.setColour (col::crema);
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 2; ++k) g.fillEllipse (9.f + (float) k * 6.f, (float) r.getCentreY() - 8.f + (float) i * 6.f, 3.f, 3.f);
        g.setFont (juce::FontOptions (14.f, juce::Font::bold)); g.drawText (vida > 0 ? pista : titulo, r.withTrimmedLeft (26).withTrimmedRight (6), juce::Justification::centredLeft);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent& m) override
    {
        if (yendo || m.getDistanceFromDragStart() < 6) return; yendo = true; const auto f = archivo ? archivo() : juce::File(); if (! f.existsAsFile()) { decir (tx ("El patrón está vacío")); return; } SafePointer<FichaRitmo> yo (this);
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [yo] { if (yo == nullptr) return; yo->yendo = false; if (auto* t = yo->getTopLevelComponent(); t != nullptr && ! t->getScreenBounds().toFloat().contains (juce::Desktop::getInstance().getMainMouseSource().getScreenPosition()) && yo->alSoltar) yo->alSoltar(); });
    }
    void mouseUp (const juce::MouseEvent&) override { if (! yendo && clic) clic(); yendo = false; }
    void decir (const juce::String& s) { pista = s; vida = 90; repaint(); } void latir() { if (vida > 0 && --vida == 0) repaint(); }
    juce::String titulo, pista; std::function<juce::File()> archivo; std::function<void()> clic, alSoltar; bool yendo = false; int vida = 0;
};

class Contenido : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit Contenido (Procesador& x) : p (x), rejilla (x)
    {
        setLookAndFeel (&aspecto);
        auto boton = [this] (juce::TextButton& b, const juce::String& t, std::function<void()> f) { b.setButtonText (t); b.onClick = std::move (f); b.setWantsKeyboardFocus (false); addAndMakeVisible (b); };
        boton (tocar, "Play", [this] { p.tocando = ! p.tocando; });
        boton (modo, "", [this] { p.poner ("modo", p.gen (gModo) > 0.5f ? 0.f : 1.f); });
        modo.setTooltip (tx ("\"Suena siempre\": el patrón elegido acompaña a la canción. \"Con notas\": cada patrón suena mientras dure su nota (C3 = patrón A)."));
        boton (largo, "", [this] { auto& l = p.largos[(size_t) p.patron.load()]; l = l == 16 ? 32 : 16; });
        boton (vaciar, "Vaciar", [this] { for (auto& f : p.pasos[(size_t) p.patron.load()]) for (auto& s : f) s = 0; });
        boton (copiar, "Copiar al siguiente", [this] { const int q = p.patron, d = (q + 1) % kPatrones; for (int s = 0; s < kPads; ++s) for (int i = 0; i < kPasos; ++i) p.pasos[(size_t) d][(size_t) s][(size_t) i] = p.pasos[(size_t) q][(size_t) s][(size_t) i].load(); p.largos[(size_t) d] = p.largos[(size_t) q].load(); p.patron = d; });
        boton (ritmos, "Ritmos", [this] { menuRitmos(); }); ritmos.setTooltip (tx ("Ritmos típicos ya hechos. Los sonidos no cambian"));
        for (int q = 0; q < kPatrones; ++q) boton (patrones[(size_t) q], juce::String::charToString ((juce::juce_wchar) ('A' + q)), [this, q] { p.patron = q; }), patrones[(size_t) q].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86));
        for (int s = 0; s < kPads; ++s) boton (pads[(size_t) s], "", [this, s] { p.probar (s); elegir (s); });
        boton (cargar, "Cargar sample", [this] { selector = std::make_unique<juce::FileChooser> ("Elige un sample", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) p.cargarSample (elegido, c.getResult()); }); });
        boton (otro, "Otro parecido", [this] { p.variar (elegido); p.probar (elegido); }); otro.setTooltip (tx ("Cambia un poco los mandos al azar: cada clic da un sonido nuevo"));
        boton (detalle, tx ("Más perillas"), [this] { p.poner (Procesador::id (elegido, aDetalle), p.valor (elegido, aDetalle) > 0.5f ? 0.f : 1.f); refrescar(); }); detalle.setTooltip (tx ("Cada parte del golpe con sus propias perillas: tono, ruido y salida. El sonido cambia al encenderlo o apagarlo")); detalle.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86));
        for (int i = 0; i < 3; ++i) { static const char* const n[] { "Tono", "Ruido", "Salida" }; boton (paginas[(size_t) i], tx (n[i]), [this, i] { pagina = i; refrescar(); }); paginas[(size_t) i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); }
        for (int s = 0; s < kPads; ++s) { auto& f = niveles[(size_t) s]; f.setSliderStyle (juce::Slider::LinearHorizontal); f.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); f.setPopupDisplayEnabled (true, true, this); f.setTooltip (tx ("Volumen de esta pista. Doble clic: como estaba")); f.setColour (juce::Slider::trackColourId, colorPad (s)); f.setColour (juce::Slider::thumbColourId, col::crema); addAndMakeVisible (f); uniones[(size_t) s] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.arbol, Procesador::id (s, aNivel), f); f.setDoubleClickReturnValue (true, 0); }
        for (auto* c : { &kit, &tipo }) c->setWantsKeyboardFocus (false);
        kit.setTextWhenNothingSelected ("Elegir kit y ritmo"); armarKits();
        kit.onChange = [this] { if (const int k = kit.getSelectedId(); k > 0) { if (k >= kIdTransicion) p.ponerTransicion (k - kIdTransicion); else p.ponerKit (k - 1); kit.setSelectedId (0, juce::dontSendNotification); elegir (elegido); } }; addAndMakeVisible (kit);
        boton (sonido, "", [this] { if (sonidosLista.isVisible()) sonidosLista.setVisible (false); else sonidosLista.abrir ((int) p.valor (elegido, aTipo), p.nombre (elegido)); }); sonido.setTooltip (tx ("Ver la lista de sonidos y escucharlos antes de elegir"));
        sonidosLista.oir = [this] (int i) { p.escuchar (i); }; sonidosLista.usar = [this] (int i) { p.ponerSonido (elegido, sonidos()[(size_t) i]); refrescar(); }; addChildComponent (sonidosLista);
        for (int t = 0; t < kTipos; ++t) tipo.addItem (nombreTipo (t), t + 1);
        tipo.onChange = [this] { p.poner (Procesador::id (elegido, aTipo), (float) tipo.getSelectedId() - 1.f); }; addAndMakeVisible (tipo);
        for (auto& k : perillas) addChildComponent (k);
        for (int g = 0; g < 5; ++g) { static const int cual[5] { gTempo, gSwing, gReverb, gCorte, gVol }; addAndMakeVisible (generales[(size_t) g]); generales[(size_t) g].unir (p.arbol, kGen[cual[g]].id, tx (kGen[cual[g]].nombre), col::crema); }
        for (auto* x : { &ritmo, &ritmoAudio }) { x->alSoltar = [this] { p.poner ("modo", 1.f); }; /* las notas de la pista mandan: el patron no suena doble */ addAndMakeVisible (x); }
        ritmo.titulo = "Ritmo a la playlist"; ritmo.archivo = [this] { return archivoRitmo (false); }; ritmo.clic = [this] { ponerEnPlaylist(); };
        ritmoAudio.titulo = "Audio"; ritmoAudio.setTooltip (tx ("El ritmo como loop de audio, de su mismo largo: se repite sin cortes. Arrástralo a una pista de audio")); ritmoAudio.archivo = [this] { return archivoRitmo (true); }; ritmoAudio.clic = [this] { ritmoAudio.decir (tx ("¡Arrástralo!")); };
        addAndMakeVisible (rejilla); elegir (0); setSize (1080, 690); startTimerHz (30); timerCallback();
    }
    ~Contenido() override { setLookAndFeel (nullptr); }

    ListaSonidos sonidosLista; FichaRitmo ritmo, ritmoAudio;
    // El patron que se ve, repetido hasta llenar cuatro compases. Vacio: lo que haya en el piano roll
    std::vector<olimpo::Nota> notasRitmo (double& largo, double hasta = 16, double* vuelta = nullptr) const
    {
        auto* c = dynamic_cast<olimpo::Cuaderno*> (&p); if (c == nullptr || ! c->deFabrica) return {}; const auto n = c->deFabrica (largo); const bool rollo = n.empty(); const auto& de = rollo ? c->p.notas : n; if (rollo) largo = c->p.largo; if (vuelta != nullptr) *vuelta = largo; if (rollo && vuelta == nullptr) return de;
        std::vector<olimpo::Nota> r; const double uno = largo; for (largo = 0; largo < hasta; largo += uno) for (auto x : de) { x.inicio += largo; r.push_back (x); } return r;
    }
    juce::File archivoRitmo (bool audio)
    {
        auto* c = dynamic_cast<olimpo::Cuaderno*> (&p); if (c == nullptr) return {}; const double bpm = c->dawManda() ? c->tempo() : (double) p.gen (gTempo); double largo = 4, vuelta = 4; notasRitmo (largo, 0, &vuelta); if (vuelta <= 0) return {};
        // El audio es una sola vuelta del ritmo y se repite sin cortes: suena varias veces y se guarda la ultima, que ya trae las colas de la anterior
        const double antes = std::ceil (4 * bpm / 60.0 / vuelta) * vuelta; const auto n = audio ? notasRitmo (largo, antes + vuelta * 0.5, &vuelta) : notasRitmo (largo); if (n.empty()) return {};
        const auto f = olimpo::carpetaCongelados().getChildFile ("Hefesto ritmo " + juce::String::charToString ((juce::juce_wchar) ('A' + p.patron.load())) + juce::Time::getCurrentTime().formatted (" %Y-%m-%d %H-%M-%S") + (audio ? ".wav" : ".mid")).getNonexistentSibling();
        if (! audio) return olimpo::guardarNotasMidi (f, n, largo, bpm, c->compas(), "Hefesto") ? f : juce::File();
        juce::MouseCursor::showWaitCursor(); auto otro_ = c->copia ? c->copia() : nullptr; juce::AudioBuffer<float> b; const double sr = p.getSampleRate() > 1000 ? p.getSampleRate() : 48000.0; bool bien = otro_ != nullptr && olimpo::rendirNotas (*otro_, n, largo, bpm, sr, b); const int desde = juce::roundToInt (antes * 60.0 / bpm * sr), cuantas = juce::roundToInt (vuelta * 60.0 / bpm * sr);
        if (bien) { juce::AudioBuffer<float> x (2, cuantas); x.clear(); for (int k = 0; k < 2; ++k) x.copyFrom (k, 0, b, k, desde, juce::jmin (cuantas, b.getNumSamples() - desde)); bien = olimpo::guardarWav (f, x, sr); } juce::MouseCursor::hideWaitCursor(); return bien ? f : juce::File();
    }
    void ponerEnPlaylist()
    {
        auto* c = dynamic_cast<olimpo::Cuaderno*> (&p); if (c == nullptr || ! c->enCancion) { ritmo.decir (tx ("Arrástralo a una pista")); return; }
        double largo = 4; const auto n = notasRitmo (largo); if (n.empty()) { ritmo.decir (tx ("El patrón está vacío")); return; } p.poner ("modo", 1.f); ritmo.decir (c->enCancion (n, largo));
    }
    Rejilla& rejillaParaPruebas() { return rejilla; }
    void elegir (int s)
    {
        elegido = s;
        for (int a = 1; a < kAjustes; ++a) perillas[(size_t) (a - 1)].unir (p.arbol, Procesador::id (s, a), tx (kDefs[a].nombre), colorPad (s));
        tipoVisto = -1; refrescar(); repaint();
    }
    void ponerRitmo (int cual)
    {
        const auto& r = olimpo::ritmosBateria()[(size_t) cual]; const auto q = (size_t) p.patron.load(); const int l = p.largos[q];
        for (int s = 0; s < 6; ++s) { const int n = (int) std::strlen (r.pads[s]); for (int i = 0; i < kPasos; ++i) { const char c = n > 0 && i < l ? r.pads[s][i % n] : (char) 46; p.pasos[q][(size_t) s][(size_t) i] = (juce::uint8) (c == 120 ? 110 : c == 111 ? 60 : 0); } }
    }
    // Primero el genero; dentro, sus ritmos y sus transiciones
    static constexpr int kIdTransicion = 10000;
    void armarKits()
    {
        auto& m = *kit.getRootMenu(); juce::PopupMenu basicos; for (int i = 0; i < (int) kits().size(); ++i) if (generoKit (kits()[(size_t) i]) < 0) basicos.addItem (i + 1, nombreKit (kits()[(size_t) i])); m.addSubMenu (tx ("Básicos"), basicos);
        for (int g = 0; g < kCuantosGeneros; ++g)
        {
            juce::PopupMenu de, tr; std::vector<std::pair<juce::String, juce::PopupMenu>> l; for (int i = 0; i < (int) kits().size(); ++i) { const auto& k = kits()[(size_t) i]; if (generoKit (k) != g) continue; const auto n = grupoKit (k); if (l.empty() || l.back().first != n) l.push_back ({ n, {} }); l.back().second.addItem (i + 1, nombreKit (k)); }
            for (auto& x : l) de.addSubMenu (l.size() > 1 ? x.first : tx ("Ritmos"), x.second);
            int n = 0; for (int i = 0; i < (int) transiciones().size(); ++i) if (transiciones()[(size_t) i].genero == g) tr.addItem (kIdTransicion + i, tx ("Transición") + " " + juce::String (++n)); de.addSubMenu (tx ("Transiciones"), tr); m.addSubMenu (tx (kGeneros[g]), de);
        }
    }
    void menuRitmos()
    {
        juce::PopupMenu m; std::vector<std::pair<juce::String, juce::PopupMenu>> g; const auto& l = olimpo::ritmosBateria();
        for (int i = 0; i < (int) l.size(); ++i) { const auto n = tx (l[(size_t) i].grupo); if (g.empty() || g.back().first != n) g.push_back ({ n, {} }); g.back().second.addItem (tx (l[(size_t) i].nombre), [this, i] { ponerRitmo (i); }); }
        for (auto& x : g) m.addSubMenu (x.first, x.second); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (ritmos));
    }
    void refrescar()
    {
        const int t = (int) p.valor (elegido, aTipo); tipo.setSelectedId (t + 1, juce::dontSendNotification);
        const auto n = p.nombre (elegido); sonido.setButtonText (n.isEmpty() ? "Elegir sonido" : n);
        // Solo se ven las perillas que cambian algo en este tipo de sonido
        const bool fino = p.valor (elegido, aDetalle) > 0.5f && t != tSample, barre = esBarrido (t); const int vista = t + (fino ? 100 * (pagina + 1) : 0); if (vista == tipoVisto) return; tipoVisto = vista;
        detalle.setVisible (t != tSample); detalle.setToggleState (fino, juce::dontSendNotification); for (int i = 0; i < 3; ++i) { paginas[(size_t) i].setVisible (fino); paginas[(size_t) i].setToggleState (i == pagina, juce::dontSendNotification); }
        if (fino)
        {
            static const std::vector<int> cuales[3] { { aTono, aOctava, aNTono, aCaida, aAguante, aForma, aGolpe, aTiempoGolpe, aGolpe2, aTGolpe2, aCuerpo, aArm2, aNArm2, aArm3, aNArm3, aCaeArm, aSube },
                { aRuido, aGraveRuido, aBrillo, aResRuido, aCaeRuido, aCierre, aFormaRuido, aMetal, aGolpes, aEntre, aCola, aCaeCola, aBrilloCola, aAtaque, aLargoClic, aClicTono, aMadera }, { aSat, aParalela, aSinGrave, aEq, aEqHz, aReverb, aVol, aPan } },
                deBarrido[3] { { aLargo, aTono, aOctava, aNTono, aGolpe, aCuerpo, aArm2, aNArm2, aForma, aSube, aPulso, aHondo }, { aRuido, aBrillo, aCierre, aGraveRuido, aGolpe2, aResRuido }, { aSat, aEq, aEqHz, aReverb, aVol, aPan } };
            for (auto& k : perillas) k.setVisible (false); auto zona = juce::Rectangle<int> (222, 454, 632, 216); auto f1 = zona.removeFromTop (106), f2 = zona.withTrimmedTop (4); int n = 0; for (int a : (barre ? deBarrido : cuales)[pagina]) { auto& k = perillas[(size_t) (a - 1)]; k.setVisible (true); k.setBounds ((n++ < 9 ? f1 : f2).removeFromLeft (70)); } return;
        }
        for (auto& k : perillas) k.setVisible (false); const bool sube = esBarrido (t), cuerpo = t == tKick || t == tTom || t == tCaja, hat = t == tHat || t == tHatAbierto;
        auto abajo = juce::Rectangle<int> (222, 454, 632, 216); auto f1 = abajo.removeFromTop (106), f2 = abajo.withTrimmedTop (4); int puestas = 0;
        for (int a : { aTono, aCaida, aAguante, aGolpe, aTiempoGolpe, aCuerpo, aAtaque, aClicTono, aMadera, aRuido, aBrillo, aSinGrave, aSat, aParalela, aReverb, aVol, aPan, aLargo, aNivel })
        {
            bool on = a != aNivel; if (a == aAguante || a == aClicTono || a == aMadera) on = cuerpo; if (a == aCuerpo) on = t == tKick || t == tTom;
            if (a == aLargo) on = sube; if (a == aCaida) on = ! sube;
            if (a == aGolpe) on = ! hat && t != tSample; if (a == aTiempoGolpe) on = t == tKick || t == tTom || t == tCaja;
            if (a == aRuido || a == aAtaque) on = t != tSample; if (a == aTono) on = t != tClap;
            auto& k = perillas[(size_t) (a - 1)]; k.setVisible (on); if (on) k.setBounds ((puestas++ < 9 ? f1 : f2).removeFromLeft (70));
        }
    }
    void timerCallback() override
    {
        const int q = p.patron; const bool daw = p.dawTocando;
        tocar.setButtonText (daw ? tx ("Sigue la canción") : p.tocando ? "Parar" : "Play"); tocar.setToggleState (p.tocando || daw, juce::dontSendNotification);
        modo.setButtonText (textoGeneral (gModo, p.gen (gModo))); largo.setButtonText (juce::String (p.largos[(size_t) q].load()) + " pasos");
        for (int i = 0; i < kPatrones; ++i) patrones[(size_t) i].setToggleState (i == q, juce::dontSendNotification);
        for (int s = 0; s < kPads; ++s)
        {
            auto& l = p.motor.luz[(size_t) s]; const float v = l.load(); l = v * 0.82f;
            pads[(size_t) s].setButtonText (p.nombre (s)); pads[(size_t) s].setColour (juce::TextButton::buttonColourId, colorPad (s).withMultipliedBrightness (s == elegido ? 1.f : 0.6f).interpolatedWith (col::luz, v * 0.6f));
            pads[(size_t) s].setColour (juce::TextButton::textColourOffId, col::crema);
        }
        if (! tipo.isPopupActive()) refrescar();
        rejilla.repaint(); ritmo.latir(); ritmoAudio.latir(); if (auto* c = dynamic_cast<olimpo::Cuaderno*> (&p); (++latido % 30) == 1) { const bool dentro = c != nullptr && c->enCancion != nullptr; ritmo.titulo = dentro ? "Poner en la playlist" : "Ritmo a la playlist"; ritmo.setTooltip (dentro ? tx ("Un clic pone cuatro compases de este ritmo en la canción. También puedes arrastrarlo") : tx ("Mantén pulsado y arrástralo a una pista de tu DAW: deja cuatro compases de este ritmo. Pon la pista donde está Hefesto")); ritmo.repaint(); }
        if (vidaAviso > 0 && --vidaAviso == 0) { avisoSample = {}; repaint(); }
    }
    static bool esAudio (const juce::String& s) { for (auto* e : { ".wav", ".mp3", ".flac", ".aif", ".aiff", ".ogg" }) if (s.endsWithIgnoreCase (e)) return true; return false; }
    // La fila del secuenciador (con su nombre y su volumen) que hay a esa altura, o -1
    int filaDe (int y) const { const auto r = rejilla.getBounds(); return y >= r.getY() && y < r.getBottom() ? juce::jlimit (0, kPads - 1, (y - r.getY()) * kPads / r.getHeight()) : -1; }
    void marcarSuelta (int f, int cuantos) { if (f != sueltaEn || cuantos != sueltas) { sueltaEn = f; sueltas = cuantos; repaint(); } }
    void fileDragMove (const juce::StringArray& f, int, int y) override { int n = 0; for (auto& s : f) n += esAudio (s) ? 1 : 0; const int k = filaDe (y); marcarSuelta (k < 0 ? elegido : k, n); }
    void fileDragExit (const juce::StringArray&) override { marcarSuelta (-1, 0); }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (sueltaEn >= 0) for (int s = sueltaEn; s < juce::jmin (kPads, sueltaEn + sueltas); ++s) { const auto r = juce::Rectangle<int> (14, rejilla.getY() + s * rejilla.getHeight() / kPads, getWidth() - 28, rejilla.getHeight() / kPads).toFloat().reduced (1.f); g.setColour (col::fondo.withAlpha (0.72f)); g.fillRoundedRectangle (r, 5.f); g.setColour (col::luz); g.drawRoundedRectangle (r, 5.f, 2.f); g.setFont (juce::FontOptions (16.f, juce::Font::bold)); g.drawText (tx ("Suelta aquí para cambiar «") + p.nombre (s) + tx ("»"), r, juce::Justification::centred); }
        if (avisoSample.isNotEmpty()) { const auto r = rejilla.getBounds().withSizeKeepingCentre (420, 40).toFloat(); g.setColour (col::fondo); g.fillRoundedRectangle (r, 6.f); g.setColour (col::luz); g.drawRoundedRectangle (r, 6.f, 1.5f); g.setFont (juce::FontOptions (15.f)); g.drawText (avisoSample, r, juce::Justification::centred); }
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& s : f) if (esAudio (s)) return true; return false; }
    // Un sample cambia la fila donde cae; varios, esa y las siguientes
    void filesDropped (const juce::StringArray& f, int, int y) override
    {
        marcarSuelta (-1, 0); const int k = filaDe (y); int en = k < 0 ? elegido : k, primera = -1; bool mal = false;
        for (auto& s : f) { if (! esAudio (s) || en >= kPads) continue; if (p.cargarSample (en, juce::File (s))) { if (primera < 0) primera = en; ++en; } else mal = true; }
        if (primera >= 0) { tipoVisto = -1; elegir (primera); p.probar (primera); } if (mal) { avisoSample = tx ("No se pudo leer ese audio"); vidaAviso = 90; } repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); g.setColour (col::crema); g.fillRect (0, 0, getWidth(), 58);
        for (int i = 0; i < 8; ++i) { g.setColour (colorPad (i)); g.fillRect (i * getWidth() / 8, 58, getWidth() / 8 + 1, 5); }
        g.setColour (col::tinta); g.setFont (juce::FontOptions (22.f, juce::Font::bold)); g.drawText ("HEFESTO", 20, 8, 180, 28, juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (12.f)); g.drawText ("forja de ritmos", 21, 34, 180, 16, juce::Justification::centredLeft);
        g.setColour (col::crema.withAlpha (0.7f)); g.drawText (tx ("Sonido"), 16, 82, 130, 16, juce::Justification::centredLeft); g.drawText (tx ("Volumen"), 160, 82, 90, 16, juce::Justification::centred);
        g.setColour (col::panel); g.fillRoundedRectangle (juce::Rectangle<int> (14, 444, getWidth() - 28, 234).toFloat(), 8.f);
        g.setColour (colorPad (elegido)); g.fillRoundedRectangle (14.f, 444.f, 6.f, 234.f, 3.f);
    }
    void resized() override
    {
        auto r = getLocalBounds(); auto alto = r.removeFromTop (58).reduced (0, 14);
        alto.removeFromLeft (170); tocar.setBounds (alto.removeFromLeft (130)); alto.removeFromLeft (8); modo.setBounds (alto.removeFromLeft (120)); alto.removeFromLeft (16); ritmo.setBounds (alto.removeFromLeft (230)); alto.removeFromLeft (6); ritmoAudio.setBounds (alto.removeFromLeft (118)); alto.removeFromLeft (8);
        kit.setBounds (alto.removeFromRight (200).withTrimmedRight (14)); 
        auto fila = getLocalBounds().withTrimmedTop (74).withHeight (26).reduced (14, 0); fila.removeFromLeft (248);
        for (auto& b : patrones) { b.setBounds (fila.removeFromLeft (38)); fila.removeFromLeft (4); }
        fila.removeFromLeft (10); largo.setBounds (fila.removeFromLeft (84)); fila.removeFromLeft (6); copiar.setBounds (fila.removeFromLeft (140)); fila.removeFromLeft (6); vaciar.setBounds (fila.removeFromLeft (76)); fila.removeFromLeft (6); ritmos.setBounds (fila.removeFromLeft (84));
        const juce::Rectangle<int> zona (14, 110, getWidth() - 28, 320); auto izquierda = zona; auto nombres = izquierda.removeFromLeft (142); izquierda.removeFromLeft (4); auto faders = izquierda.removeFromLeft (94); izquierda.removeFromLeft (8); rejilla.setBounds (izquierda);
        for (int s = 0; s < kPads; ++s) { pads[(size_t) s].setBounds (nombres.removeFromTop (40).reduced (0, 2)); niveles[(size_t) s].setBounds (faders.removeFromTop (40).reduced (0, 6)); }
        auto abajo = juce::Rectangle<int> (30, 454, getWidth() - 56, 216); auto lado = abajo.removeFromLeft (180);
        tipo.setBounds (lado.removeFromTop (28)); lado.removeFromTop (8); sonido.setBounds (lado.removeFromTop (28)); sonidosLista.setBounds (22, 108, 400, 340); lado.removeFromTop (8); otro.setBounds (lado.removeFromTop (28)); lado.removeFromTop (8); cargar.setBounds (lado.removeFromTop (28)); lado.removeFromTop (8); detalle.setBounds (lado.removeFromTop (28)); lado.removeFromTop (6); for (auto& b : paginas) { b.setBounds (lado.removeFromLeft (57)); lado.removeFromLeft (4); }
        abajo.removeFromLeft (12); auto derecha = abajo.removeFromRight (200);
        int i = 0; for (auto& k : generales) { k.setBounds (derecha.getX() + (i % 2) * 100, derecha.getY() + (i / 2) * 72, 98, 70); ++i; }
    }
private:
    Procesador& p; Aspecto aspecto; Rejilla rejilla; int elegido = 0, sueltaEn = -1, sueltas = 0, latido = 0, vidaAviso = 0; juce::String avisoSample; juce::TooltipWindow ayuda { this };
    juce::TextButton tocar, modo, largo, vaciar, copiar, cargar, ritmos, otro, detalle; std::array<juce::TextButton, 3> paginas; int pagina = 0; int tipoVisto = -1; std::array<juce::Slider, kPads> niveles; std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, kPads> uniones; std::array<juce::TextButton, kPatrones> patrones; std::array<juce::TextButton, kPads> pads;
    juce::TextButton sonido; juce::ComboBox kit, tipo; std::array<Perilla, kAjustes - 1> perillas; std::array<Perilla, 5> generales; std::unique_ptr<juce::FileChooser> selector;
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Procesador& p) : AudioProcessorEditor (p), contenido (p)
    {
        addAndMakeVisible (contenido); setResizable (true, true); setResizeLimits (720, 460, 2160, 1380); getConstrainer()->setFixedAspectRatio (1080.0 / 690.0); setSize (1080, 690);
    }
    void resized() override { contenido.setTransform (juce::AffineTransform::scale ((float) getWidth() / 1080.f)); contenido.setTopLeftPosition (0, 0); }
    Contenido contenido;
};
inline juce::AudioProcessorEditor* Procesador::createEditor() { return new Editor (*this); }
}
