#pragma once
#include "Explorador.h"

namespace olimpo
{
// La mixer: 40 canales y el master. El cable de cada canal muestra adonde sale; se arrastra desde su punto a otro canal
class PanelMixer : public juce::Component, private juce::Timer
{
public:
    static constexpr int kAncho = 88, kCables = 46;
    PanelMixer (Estudio& x, Seleccion& s) : e (x), sel (s), cuerpo (*this)
    {
        master = std::make_unique<Tira> (*this, 0); addAndMakeVisible (*master); for (int i = 1; i <= kCanales; ++i) cuerpo.addAndMakeVisible (tiras.add (new Tira (*this, i))); vista.setViewedComponent (&cuerpo, false); vista.setScrollBarsShown (false, true); vista.setScrollBarThickness (10); addAndMakeVisible (vista); startTimerHz (30);
    }
    ~PanelMixer() override { stopTimer(); vista.setViewedComponent (nullptr, false); }
    void refrescar() { master->poner(); for (auto* t : tiras) t->poner(); cuerpo.repaint(); }
    void mostrar (int canal) { if (canal > 0) vista.setViewPosition (juce::jlimit (0, juce::jmax (0, cuerpo.getWidth() - vista.getViewWidth()), (canal - 1) * kAncho - 2 * kAncho), 0); elegido = canal; refrescar(); }
    void resized() override { auto r = getLocalBounds(); master->setBounds (r.removeFromLeft (kAncho + 14).withTrimmedBottom (10)); vista.setBounds (r); const int h = r.getHeight() - 10; cuerpo.setSize (kCanales * kAncho, h); for (auto* t : tiras) t->setBounds ((t->n - 1) * kAncho, 0, kAncho, h - kCables); }
    void paint (juce::Graphics& g) override { g.fillAll (col::fondo); }

    class Tira : public juce::Component, public juce::DragAndDropTarget
    {
    public:
        Tira (PanelMixer& m, int i) : mix (m), e (m.e), n (i)
        {
            auto pon = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (t); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); }; pon (mas, "+", n == 0 ? "Añade un efecto a toda la canción" : "Añade un efecto a este canal", [this] { menuNuevo(); });
            if (n > 0) { pon (mudo, "M", "Silenciar", [this] { auto& k = mandos().mudo; k = ! k; }); pon (solo, "S", "Escuchar solo este canal", [this] { auto& k = mandos().solo; k = ! k; }); pan.poner (0, "Paneo del canal. Doble clic: centro"); pan.onValueChange = [this] { mandos().pan = (float) pan.getValue(); }; addAndMakeVisible (pan); }
            fader.setSliderStyle (juce::Slider::LinearVertical); fader.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); fader.setRange (0, 1, 0.001); fader.setDoubleClickReturnValue (true, faderDeDb (0)); fader.setColour (juce::Slider::trackColourId, col::tenue); fader.setColour (juce::Slider::backgroundColourId, col::fondo); fader.setColour (juce::Slider::thumbColourId, col::crema); fader.setTooltip ("Volumen. Doble clic: 0 dB"); fader.onValueChange = [this] { const float d = dbDeFader ((float) fader.getValue()); if (n == 0) e.motor.volumen = d; else mandos().vol = d; repaint(); }; addAndMakeVisible (fader); poner();
        }
        Mandos& mandos() { return *e.c.canal (n)->mandos; } std::vector<UnidadPtr>& efectos() { return n == 0 ? e.c.master : e.c.canal (n)->efectos; }
        void poner() { nombre = e.nombreCanal (n); color = n == 0 ? juce::Colour (0xffc9861c) : e.colorCanal (n); usado = n == 0 || ! efectos().empty(); pistas.clear(); for (auto& p : e.c.pistas) if (! p->automatica && p->canal == n && n > 0) { usado = true; for (auto& u : p->efectos) pistas.push_back (u); } for (int i = 1; i <= kCanales && ! usado; ++i) usado = e.c.canal (i)->salida == n; latir(); repaint(); }
        void latir()
        {
            const float d = n == 0 ? e.motor.volumen.load() : mandos().vol.load(); if (! fader.isMouseButtonDown()) fader.setValue (faderDeDb (d), juce::dontSendNotification); if (n > 0) { mudo.setToggleState (mandos().mudo, juce::dontSendNotification); solo.setToggleState (mandos().solo, juce::dontSendNotification); if (! pan.isMouseButtonDown()) pan.setValue (mandos().pan.load(), juce::dontSendNotification); }
            const float a = n == 0 ? mix.nivelMaster : juce::jmax (mandos().picoI.exchange (0), mandos().picoD.exchange (0)), antes = nivel; nivel = juce::jmax (nivel * 0.88f, a); if (nivel < 1e-4f) nivel = 0; if (nivel != antes) repaint (medidor()); if (d != visto) { visto = d; repaint(); }
        }
        juce::Rectangle<int> ranuras() const { const int abajo = 24 + (n > 0 ? 23 : 0) + 22; return getLocalBounds().withTrimmedTop (38).withTrimmedBottom (abajo + juce::jlimit (30, 220, getHeight() - 38 - abajo - 54)).reduced (4, 0); } // tres efectos a la vista y el resto para el volumen; si hay sitio, mas efectos
        juce::Rectangle<int> medidor() const { return { getWidth() - 20, fader.getY() + 4, 8, fader.getHeight() - 8 }; }
        int total() const { return (int) pistas.size() + (int) (n == 0 ? e.c.master : e.c.canal (n)->efectos).size(); }
        UnidadPtr unidadEn (int i) { if (i < 0) return nullptr; if (i < (int) pistas.size()) return pistas[(size_t) i]; i -= (int) pistas.size(); return i < (int) efectos().size() ? efectos()[(size_t) i] : nullptr; }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().reduced (2, 2); g.setColour (mix.elegido == n ? col::panel.brighter (0.16f) : usado ? col::panel.brighter (0.05f) : col::panel.withAlpha (0.55f)); g.fillRoundedRectangle (r.toFloat(), 5.f); g.setColour (usado ? color : col::tenue.withAlpha (0.3f)); g.fillRoundedRectangle (r.withHeight (5).toFloat(), 2.f);
            rotulo (g, n == 0 ? String ("Master") : nombre, { 6, 8, getWidth() - 12, 17 }, 13.f, usado ? col::crema : col::tenue, true, juce::Justification::centred); if (n > 0) rotulo (g, String (n), { 6, 24, getWidth() - 12, 12 }, 10.5f, col::tenue, false, juce::Justification::centred);
            const auto z = ranuras(); const int caben = z.getHeight() / 18, t = total(); for (int i = 0; i < juce::jmin (caben, t); ++i) { const auto f = juce::Rectangle<int> (z.getX(), z.getY() + i * 18, z.getWidth(), 17); if (i == caben - 1 && t > caben) { rotulo (g, "y " + String (t - i) + tx (" más"), f, 11.f, col::tenue, false, juce::Justification::centred); break; } const bool pista = i < (int) pistas.size(); auto u = unidadEn (i); g.setColour (pista ? color.withMultipliedBrightness (0.45f) : col::fondo); g.fillRoundedRectangle (f.toFloat(), 3.f); rotulo (g, u->nombre, f.withTrimmedLeft (5).withTrimmedRight (16), 11.f, u->activa ? col::crema : col::tenue); rotulo (g, "x", f.withTrimmedLeft (f.getWidth() - 15), 11.5f, col::cremaOscura, true, juce::Justification::centred); }
            if (encima) { g.setColour (col::luz); g.drawRoundedRectangle (r.toFloat(), 5.f, 2.f); }
            const auto m = medidor().toFloat(); g.setColour (col::fondo); g.fillRoundedRectangle (m, 2.f); const float v = juce::jlimit (0.f, 1.f, faderDeDb (juce::Decibels::gainToDecibels (nivel, -60.f))); g.setColour (nivel > 1.f ? juce::Colour (0xffb23a3a) : nivel > 0.7f ? juce::Colour (0xffc9861c) : juce::Colour (0xff3f9c86)); g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * v), 2.f); const float d = n == 0 ? e.motor.volumen.load() : mandos().vol.load(); rotulo (g, d <= -59.f ? String ("Mudo") : String (d, 1), { 4, getHeight() - 20, getWidth() - 8, 15 }, 11.f, col::cremaOscura, false, juce::Justification::centred);
        }
        void resized() override { const auto z = ranuras(); mas.setBounds (z.getX(), z.getBottom() + 2, z.getWidth(), 18); int y = z.getBottom() + 24; if (n > 0) { pan.setBounds (4, y, 42, 19); mudo.setBounds (47, y, 18, 19); solo.setBounds (66, y, 18, 19); y += 23; } fader.setBounds (getWidth() / 2 - 24, y, 34, juce::jmax (30, getHeight() - 22 - y)); }
        int ranura (juce::Point<int> p) const { const auto z = ranuras(); if (! z.contains (p)) return -1; const int i = (p.y - z.getY()) / 18, caben = z.getHeight() / 18; return i < juce::jmin (total(), total() > caben ? caben - 1 : caben) ? i : total() > caben && i == caben - 1 ? -2 : -1; }
        void mouseDown (const juce::MouseEvent& m) override
        {
            mix.elegido = n; mix.refrescar(); if (n > 0) for (auto& p : e.c.pistas) if (! p->automatica && p->canal == n && p != mix.sel.pista) { mix.sel.pista = p; mix.sel.clip = p->clips.empty() ? -1 : 0; mix.sel.cambio(); break; }
            const int i = ranura (m.getPosition()); if (i == -2) { juce::PopupMenu t; for (int q = 0; q < total(); ++q) if (auto u = unidadEn (q)) t.addItem (u->nombre, [this, u] { mix.sel.abrir (u); }); t.showMenuAsync ({}); return; } if (i < 0) { if (m.mods.isPopupMenu()) menu(); return; } auto u = unidadEn (i); if (! m.mods.isPopupMenu()) { if (m.x > ranuras().getRight() - 16) { auto& x = e; juce::MessageManager::callAsync ([&x, u, v = e.vivoSiempre()] { if (*v) x.quitarUnidad (u); }); } else mix.sel.abrir (u); return; }
            juce::PopupMenu t; t.addSectionHeader (u->nombre + (i < (int) pistas.size() ? " (de la pista)" : "")); t.addItem ("Abrir", ! u->falta(), false, [this, u] { mix.sel.abrir (u); }); t.addItem ("Encendido", true, u->activa.load(), [this, u] { u->activa = ! u->activa.load(); repaint(); }); if (i >= (int) pistas.size()) { const int q = i - (int) pistas.size(); t.addItem ("Subir", q > 0, false, [this, q] { e.cambiar ([&] { std::swap (efectos()[(size_t) q], efectos()[(size_t) q - 1]); }, false); }); } t.addItem ("Quitar", [this, u] { e.quitarUnidad (u); }); t.showMenuAsync ({});
        }
        void mouseDoubleClick (const juce::MouseEvent& m) override { if (n > 0 && m.y < 38) renombrar(); }
        void menu()
        {
            juce::PopupMenu m; if (n > 0) { m.addItem ("Cambiar nombre", [this] { renombrar(); }); m.addSubMenu ("Salida", mix.menuSalida (n)); m.addSeparator(); } auto autom = [this] (int que) { Destino d; d.que = que; d.canal = n; mix.sel.pista = e.nuevaAutomatizacion (d); mix.sel.clip = 0; mix.sel.cambio(); }; m.addItem ("Automatizar el volumen", [this, autom] { autom (n == 0 ? Destino::volMaster : Destino::volCanal); }); if (n > 0) m.addItem ("Automatizar el paneo", [autom] { autom (Destino::panCanal); }); m.showMenuAsync ({});
        }
        void renombrar()
        {
            auto* t = new juce::TextEditor(); editor.reset (t); addAndMakeVisible (t); t->setBounds (4, 6, getWidth() - 8, 20); t->setText (e.c.canal (n)->nombre, false); t->grabKeyboardFocus(); SafePointer<Tira> yo (this); auto listo = [this, yo] { if (editor == nullptr) return; const auto s = editor->getText().trim(); if (s != e.c.canal (n)->nombre) e.cambiar ([&] { e.c.canal (n)->nombre = s; }, false); juce::MessageManager::callAsync ([yo] { if (yo != nullptr) yo->editor.reset(); }); }; t->onReturnKey = listo; t->onFocusLost = listo;
        }
        void menuNuevo() { juce::PopupMenu m; llenarPlugins (m, e, true, [this] (String id) { nuevo (id); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (mas)); }
        void nuevo (const String& id) { if (e.sumarUnidad (efectos(), id)) mix.sel.abrir (efectos().back()); }
        bool isInterestedInDragSource (const SourceDetails& d) override { const auto s = d.description.toString(); return s.startsWith ("fx:") || s.startsWith ("salida:"); }
        void itemDragEnter (const SourceDetails&) override { encima = true; repaint(); } void itemDragExit (const SourceDetails&) override { encima = false; repaint(); }
        void itemDropped (const SourceDetails& d) override { encima = false; repaint(); const auto s = d.description.toString(); if (s.startsWith ("fx:")) nuevo (s.substring (3)); }
        PanelMixer& mix; Estudio& e; const int n; bool usado = false;
    private:
        Boton mudo, solo, mas; BarraPan pan; juce::Slider fader; String nombre; juce::Colour color; std::vector<UnidadPtr> pistas; float nivel = 0, visto = 1000; bool encima = false; std::unique_ptr<juce::TextEditor> editor;
    };

    juce::PopupMenu menuSalida (int n) { juce::PopupMenu m; const int s = e.c.canal (n)->salida; m.addItem ("Master", true, s == 0, [this, n] { e.ponerSalida (n, 0); }); m.addSeparator(); for (int i = 1; i <= kCanales; ++i) if (i != n) m.addItem (String (i) + "  " + e.nombreCanal (i), ! e.c.llega (i, n), s == i, [this, n, i] { e.ponerSalida (n, i); }); return m; }
    Tira* tira (int i) { return i == 0 ? master.get() : tiras[i - 1]; }
    int elegido = 0; float nivelMaster = 0;
private:
    // Los puntos de salida y sus cables, debajo de los canales
    struct Cuerpo : juce::Component, juce::SettableTooltipClient
    {
        explicit Cuerpo (PanelMixer& m) : mix (m) { setTooltip (tx ("Salida del canal. Arrastra el punto hasta otro canal para mandarlo ahí")); }
        juce::Point<float> punto (int n) const { return { (float) ((n - 1) * kAncho + kAncho / 2), (float) (getHeight() - kCables + 9) }; }
        int canalEn (juce::Point<int> p) const { return p.x >= 0 && p.x < getWidth() ? p.x / kAncho + 1 : p.x < 0 ? 0 : -1; }
        void paint (juce::Graphics& g) override
        {
            for (int n = 1; n <= kCanales; ++n)
            {
                auto& e = mix.e; const auto* k = e.c.canal (n); const bool usado = mix.tiras[n - 1]->usado, el = mix.elegido == n; const auto p = punto (n); const auto c = usado ? e.colorCanal (n) : col::tenue.withAlpha (0.35f);
                if (tirando != n && k->salida > 0) cable (g, p, punto (k->salida), el ? col::luz : c, el ? 3.f : 2.2f); g.setColour (c); g.fillEllipse (p.x - 5, p.y - 5, 10, 10); g.setColour (col::crema); g.drawEllipse (p.x - 5, p.y - 5, 10, 10, el ? 2.f : 1.f);
                if (usado) rotulo (g, k->salida == 0 ? String ("a Master") : "a " + String (k->salida) + " " + e.nombreCanal (k->salida), { (int) p.x - kAncho / 2 + 2, (int) p.y + 21, kAncho - 4, 13 }, 10.5f, el ? col::luz : col::tenue, false, juce::Justification::centred);
            }
            if (tirando > 0) cable (g, punto (tirando), hasta, col::luz, 3.f);
        }
        static void cable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float ancho) { juce::Path p; p.startNewSubPath (a); const float y = juce::jmax (a.y, b.y) + 18.f; p.cubicTo (a.x, y, b.x, y, b.x, b.y); g.setColour (c); g.strokePath (p, juce::PathStrokeType (ancho, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        void mouseDown (const juce::MouseEvent& m) override { const int n = canalEn (m.getPosition()); if (n < 1) return; mix.elegido = n; mix.refrescar(); if (m.mods.isPopupMenu()) { mix.menuSalida (n).showMenuAsync ({}); return; } if (m.position.getDistanceFrom (punto (n)) < 16.f) { tirando = n; hasta = m.position; } repaint(); }
        void mouseDrag (const juce::MouseEvent& m) override { if (tirando < 1) return; hasta = m.position; mix.vista.autoScroll (mix.vista.getLocalPoint (this, m.getPosition()).x, 40, 30, 12); repaint(); }
        void mouseUp (const juce::MouseEvent& m) override { if (tirando < 1) return; const int de = tirando; tirando = 0; repaint(); if (m.getDistanceFromDragStart() < 8) { mix.menuSalida (de).showMenuAsync ({}); return; } const bool alMaster = mix.master->getScreenBounds().contains (m.getScreenPosition()); const int a = alMaster ? 0 : canalEn (m.getPosition()); if (a >= 0 && a != de) mix.e.ponerSalida (de, a); }
        PanelMixer& mix; int tirando = 0; juce::Point<float> hasta;
    };
    void timerCallback() override { if (! isShowing()) return; master->latir(); const auto v = vista.getViewArea(); for (auto* t : tiras) if (t->getRight() > v.getX() && t->getX() < v.getRight()) t->latir(); }
    Estudio& e; Seleccion& sel; juce::Viewport vista; std::unique_ptr<Tira> master; juce::OwnedArray<Tira> tiras; Cuerpo cuerpo; // cuerpo se borra antes que sus tiras
};

// Un boton con el dibujo de la forma que pone
struct BotonForma : juce::Button
{
    explicit BotonForma (int q) : Button (tx (nombreForma (q))), f (q) { setTooltip (getName()); setWantsKeyboardFocus (false); }
    void paintButton (juce::Graphics& g, bool encima, bool) override { const auto r = getLocalBounds().toFloat(); g.setColour (encima ? col::crema : col::cremaOscura); g.fillRoundedRectangle (r, 4.f); const auto z = r.reduced (5.f, 5.f); juce::Path l; const auto p = puntosDe (f, 4, f == foSube || f == foBaja ? 4 : f == foTriangulo ? 2 : 1); for (int i = 0; i <= 60; ++i) { const float x = (float) i / 60.f, y = z.getBottom() - z.getHeight() * valorEn (p, x * 4.0); if (i == 0) l.startNewSubPath (z.getX(), y); else l.lineTo (z.getX() + x * z.getWidth(), y); } g.setColour (col::tinta); g.strokePath (l, juce::PathStrokeType (1.7f)); }
    int f;
};

// La curva elegida, en grande
class PanelCurva : public juce::Component
{
public:
    PanelCurva (Estudio& x, Seleccion& s) : e (x), sel (s), curva { x, true }
    {
        for (int i = 0; i < (int) divisiones().size(); ++i) paso.addItem (divisiones()[(size_t) i].nombre, i + 1); paso.setSelectedId (divisionDe (0.5) + 1, juce::dontSendNotification); paso.setTooltip (tx ("A qué división se pegan los puntos. Con Alt se mueven libres")); addAndMakeVisible (paso); for (int f = 0; f < kFormas; ++f) { auto* b = formas.add (new BotonForma (f)); b->onClick = [this, f] { if (clip() != nullptr) Curva::ponerForma (e, sel.pista, sel.clip, f); }; addAndMakeVisible (b); }
        destino.onClick = [this] { if (clip() == nullptr) return; automatizar::menu (e, destino, [this, p = sel.pista] (Destino d) { e.sumarDestino (p, d); }); }; destino.setTooltip (tx ("La misma curva puede mover varios mandos")); addAndMakeVisible (destino);
    }
    Clip* clip() const { return sel.pista != nullptr && sel.pista->automatica && sel.clip >= 0 && sel.clip < (int) sel.pista->clips.size() ? &sel.pista->clips[(size_t) sel.clip] : nullptr; }
    juce::Rectangle<float> zona() const { return getLocalBounds().withTrimmedTop (34).reduced (12, 12).withTrimmedLeft (56).toFloat(); } double zoom() const { auto* k = clip(); return k != nullptr ? zona().getWidth() / k->largo : 1; }
    double rejilla() const { return divisiones()[(size_t) juce::jmax (0, paso.getSelectedId() - 1)].negras; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); auto* k = clip(); if (k == nullptr) { rotulo (g, tx ("Elige una automatización en la canción, o crea una con + Pista"), getLocalBounds(), 16.f, col::tenue, true, juce::Justification::centred); return; }
        String mueve; for (auto& d : sel.pista->destinos) mueve << (mueve.isEmpty() ? "" : "   +   ") << e.nombreDestino (d); rotulo (g, mueve.isEmpty() ? tx ("Sin destino: elige qué mueve esta curva") : mueve, { 524, 4, getWidth() - 534, 26 }, 13.f, mueve.isEmpty() ? col::luz : col::crema, true);
        const auto r = zona(); g.setColour (col::panel); g.fillRect (r); const double z = zoom(), cp = e.c.compas.negras(); const double q = rejilla(); if (q * z > 7) for (double b = 0; b < k->largo; b += q) { g.setColour (col::tenue.withAlpha (0.12f)); g.drawVerticalLine ((int) Curva::px (r, z, b), r.getY(), r.getBottom()); } for (double b = std::ceil (k->inicio / cp - 1e-6) * cp; b < k->inicio + k->largo; b += cp) { g.setColour (col::tenue.withAlpha (0.45f)); const float x = Curva::px (r, z, b - k->inicio); g.drawVerticalLine ((int) x, r.getY(), r.getBottom()); rotulo (g, String ((int) (b / cp + 1e-6) + 1), { (int) x + 3, (int) r.getY() - 12, 40, 12 }, 10.5f, col::tenue); }
        for (int i = 0; i <= 4; ++i) { const float v = (float) i / 4.f, y = Curva::py (r, v); g.setColour (col::tenue.withAlpha (0.16f)); g.drawHorizontalLine ((int) y, r.getX(), r.getRight()); rotulo (g, Curva::texto (e, sel.pista, v), { 4, (int) y - 8, 60, 16 }, 10.5f, col::cremaOscura, false, juce::Justification::centredRight); }
        Curva::pintar (g, k->puntos, r, z, sel.pista->color.brighter (0.3f), true, curva.agarrado); const double p = e.motor.posicion.load() - k->inicio; if (p >= 0 && p <= k->largo) { g.setColour (col::luz); g.fillRect (Curva::px (r, z, p) - 0.75f, r.getY(), 1.5f, r.getHeight()); }
    }
    void mouseDown (const juce::MouseEvent& m) override { auto* k = clip(); if (k == nullptr || ! zona().expanded (10).contains (m.position)) return; curva.bajar (*k, zona(), zoom(), m.position, m.mods, m.mods.isAltDown() ? 0 : rejilla()); repaint(); }
    void mouseDrag (const juce::MouseEvent& m) override { if (auto* k = clip()) { curva.mover (*k, zona(), zoom(), m.position, m.mods.isAltDown(), rejilla()); repaint(); } }
    void mouseUp (const juce::MouseEvent&) override { curva.soltar(); repaint(); }
    void resized() override { for (int i = 0; i < formas.size(); ++i) formas[i]->setBounds (12 + i * 38, 5, 34, 24); paso.setBounds (286, 5, 104, 24); destino.setBounds (396, 5, 120, 24); }
private:
    Estudio& e; Seleccion& sel; Curva curva; juce::ComboBox paso; juce::OwnedArray<BotonForma> formas; Boton destino { "+ Otro mando" };
};
}
