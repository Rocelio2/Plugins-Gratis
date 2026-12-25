#pragma once
#include "Processor.h"

namespace hefesto
{
namespace col { const juce::Colour crema (0xffe9dfc6), cremaOscura (0xffcfc3a5), tinta (0xff28231f), fondo (0xff1b1816), panel (0xff262220), tenue (0xff8d8371), luz (0xffffe08a); }
inline juce::Colour colorPad (int p) { static const juce::uint32 c[] { 0xffb23a3a, 0xffc8622e, 0xffc9861c, 0xff6d9440, 0xff3f9c86, 0xff2f7f93, 0xff4a6cae, 0xff80559b }; return juce::Colour (c[p & 7]); }

class Aspecto : public juce::LookAndFeel_V4
{
public:
    Aspecto()
    {
        setColour (juce::ComboBox::backgroundColourId, col::cremaOscura); setColour (juce::ComboBox::textColourId, col::tinta);
        setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack); setColour (juce::ComboBox::arrowColourId, col::tinta);
        setColour (juce::PopupMenu::backgroundColourId, col::crema); setColour (juce::PopupMenu::textColourId, col::tinta); setColour (juce::PopupMenu::headerTextColourId, col::tinta);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::tinta); setColour (juce::PopupMenu::highlightedTextColourId, col::crema);
        setColour (juce::TextButton::buttonColourId, col::cremaOscura); setColour (juce::TextButton::buttonOnColourId, col::tinta);
        setColour (juce::TextButton::textColourOffId, col::tinta); setColour (juce::TextButton::textColourOnId, col::crema);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); setColour (juce::Slider::textBoxTextColourId, col::crema);
        setColour (juce::Label::textColourId, col::crema); setColour (juce::TooltipWindow::backgroundColourId, col::crema); setColour (juce::TooltipWindow::textColourId, col::tinta);
        setColour (juce::TextEditor::backgroundColourId, col::crema); setColour (juce::TextEditor::textColourId, col::tinta); setColour (juce::TextEditor::highlightColourId, col::cremaOscura);
        setColour (juce::TextEditor::highlightedTextColourId, col::tinta); setColour (juce::CaretComponent::caretColourId, col::tinta); setColour (juce::ScrollBar::thumbColourId, col::cremaOscura);
        setColour (juce::AlertWindow::backgroundColourId, col::crema); setColour (juce::AlertWindow::textColourId, col::tinta);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float desde, float hasta, juce::Slider& s) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat(); const auto c = area.getCentre();
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.f, ang = desde + pos * (hasta - desde);
        juce::Path fondo, arco; fondo.addCentredArc (c.x, c.y, r, r, 0, desde, hasta, true); arco.addCentredArc (c.x, c.y, r, r, 0, desde, ang, true);
        g.setColour (col::tenue.withAlpha (0.4f)); g.strokePath (fondo, juce::PathStrokeType (3.f));
        g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId)); g.strokePath (arco, juce::PathStrokeType (3.f));
        const float k = r - 5.f; g.setGradientFill ({ juce::Colour (0xff55504a), c.x, c.y - k, col::tinta, c.x, c.y + k, false }); g.fillEllipse (c.x - k, c.y - k, 2 * k, 2 * k);
        g.setColour (col::crema); g.drawLine ({ c.getPointOnCircumference (k * 0.35f, ang), c.getPointOnCircumference (k * 0.85f, ang) }, 2.4f);
    }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return juce::FontOptions (juce::jmin (13.f, (float) h * 0.6f)); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (13.f); }
};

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

class Contenido : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit Contenido (Procesador& x) : p (x), rejilla (x)
    {
        setLookAndFeel (&aspecto);
        auto boton = [this] (juce::TextButton& b, const juce::String& t, std::function<void()> f) { b.setButtonText (t); b.onClick = std::move (f); b.setWantsKeyboardFocus (false); addAndMakeVisible (b); };
        boton (tocar, "Tocar", [this] { p.tocando = ! p.tocando; });
        boton (modo, "", [this] { p.poner ("modo", p.gen (gModo) > 0.5f ? 0.f : 1.f); });
        modo.setTooltip (tx ("\"Suena siempre\": el patrón elegido acompaña a la canción. \"Con notas\": cada patrón suena mientras dure su nota (C3 = patrón A)."));
        boton (largo, "", [this] { auto& l = p.largos[(size_t) p.patron.load()]; l = l == 16 ? 32 : 16; });
        boton (vaciar, "Vaciar", [this] { for (auto& f : p.pasos[(size_t) p.patron.load()]) for (auto& s : f) s = 0; });
        boton (copiar, "Copiar al siguiente", [this] { const int q = p.patron, d = (q + 1) % kPatrones; for (int s = 0; s < kPads; ++s) for (int i = 0; i < kPasos; ++i) p.pasos[(size_t) d][(size_t) s][(size_t) i] = p.pasos[(size_t) q][(size_t) s][(size_t) i].load(); p.largos[(size_t) d] = p.largos[(size_t) q].load(); p.patron = d; });
        for (int q = 0; q < kPatrones; ++q) boton (patrones[(size_t) q], juce::String::charToString ((juce::juce_wchar) ('A' + q)), [this, q] { p.patron = q; }), patrones[(size_t) q].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86));
        for (int s = 0; s < kPads; ++s) boton (pads[(size_t) s], "", [this, s] { p.probar (s); elegir (s); });
        boton (cargar, "Cargar sample", [this] { selector = std::make_unique<juce::FileChooser> ("Elige un sample", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) p.cargarSample (elegido, c.getResult()); }); });
        kit.setTextWhenNothingSelected ("Elegir kit y ritmo"); for (int i = 0; i < (int) kits().size(); ++i) kit.addItem (tx (kits()[(size_t) i].nombre), i + 1);
        kit.onChange = [this] { if (kit.getSelectedId() > 0) { p.ponerKit (kit.getSelectedId() - 1); kit.setSelectedId (0, juce::dontSendNotification); elegir (elegido); } }; addAndMakeVisible (kit);
        sonido.onChange = [this] { if (const int i = sonido.getSelectedId(); i > 0) { p.ponerSonido (elegido, sonidos()[(size_t) (i - 1)]); p.probar (elegido); } }; addAndMakeVisible (sonido);
        for (int t = 0; t < kTipos; ++t) { if (t == tSample) continue; sonido.addSectionHeading (nombreTipo (t)); for (int i = 0; i < (int) sonidos().size(); ++i) if (sonidos()[(size_t) i].tipo == t) sonido.addItem (tx (sonidos()[(size_t) i].nombre), i + 1); }
        for (int t = 0; t < kTipos; ++t) tipo.addItem (nombreTipo (t), t + 1);
        tipo.onChange = [this] { p.poner (Procesador::id (elegido, aTipo), (float) tipo.getSelectedId() - 1.f); }; addAndMakeVisible (tipo);
        for (auto& k : perillas) addAndMakeVisible (k);
        for (int g = 0; g < 5; ++g) { static const int cual[5] { gTempo, gSwing, gReverb, gCorte, gVol }; addAndMakeVisible (generales[(size_t) g]); generales[(size_t) g].unir (p.arbol, kGen[cual[g]].id, tx (kGen[cual[g]].nombre), col::crema); }
        addAndMakeVisible (rejilla); elegir (0); setSize (1080, 690); startTimerHz (30); timerCallback();
    }
    ~Contenido() override { setLookAndFeel (nullptr); }

    Rejilla& rejillaParaPruebas() { return rejilla; }
    void elegir (int s)
    {
        elegido = s;
        for (int a = 1; a < kAjustes; ++a) perillas[(size_t) (a - 1)].unir (p.arbol, Procesador::id (s, a), tx (kDefs[a].nombre), colorPad (s));
        refrescar(); repaint();
    }
    void refrescar()
    {
        const int t = (int) p.valor (elegido, aTipo); tipo.setSelectedId (t + 1, juce::dontSendNotification);
        int cual = 0; const auto n = p.nombre (elegido); for (int i = 0; i < (int) sonidos().size(); ++i) if (tx (sonidos()[(size_t) i].nombre) == n) cual = i + 1;
        sonido.setSelectedId (cual, juce::dontSendNotification); if (cual == 0) sonido.setTextWhenNothingSelected (n.isEmpty() ? "Elegir sonido" : n);
        // Solo se ven encendidas las perillas que cambian algo en este tipo de sonido
        const bool sube = esBarrido (t), hat = t == tHat || t == tHatAbierto;
        for (int a = 1; a < kAjustes; ++a)
        {
            bool on = true;
            if (a == aLargo) on = sube; if (a == aCaida) on = ! sube;
            if (a == aGolpe) on = ! hat && t != tSample; if (a == aTiempoGolpe) on = t == tKick || t == tTom || t == tCaja;
            if (a == aRuido || a == aAtaque) on = t != tSample; if (a == aTono) on = t != tClap;
            perillas[(size_t) (a - 1)].setAlpha (on ? 1.f : 0.3f); perillas[(size_t) (a - 1)].setEnabled (on);
        }
    }
    void timerCallback() override
    {
        const int q = p.patron; const bool daw = p.dawTocando;
        tocar.setButtonText (daw ? tx ("Sigue la canción") : p.tocando ? "Parar" : "Tocar"); tocar.setToggleState (p.tocando || daw, juce::dontSendNotification);
        modo.setButtonText (textoGeneral (gModo, p.gen (gModo))); largo.setButtonText (juce::String (p.largos[(size_t) q].load()) + " pasos");
        for (int i = 0; i < kPatrones; ++i) patrones[(size_t) i].setToggleState (i == q, juce::dontSendNotification);
        for (int s = 0; s < kPads; ++s)
        {
            auto& l = p.motor.luz[(size_t) s]; const float v = l.load(); l = v * 0.82f;
            pads[(size_t) s].setButtonText (p.nombre (s)); pads[(size_t) s].setColour (juce::TextButton::buttonColourId, colorPad (s).withMultipliedBrightness (s == elegido ? 1.f : 0.6f).interpolatedWith (col::luz, v * 0.6f));
            pads[(size_t) s].setColour (juce::TextButton::textColourOffId, col::crema);
        }
        if (! sonido.isPopupActive() && ! tipo.isPopupActive()) refrescar();
        rejilla.repaint();
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() == 1; }
    void filesDropped (const juce::StringArray& f, int, int y) override
    {
        const auto r = rejilla.getBounds(); if (y >= r.getY() && y < r.getBottom()) elegir ((y - r.getY()) * kPads / r.getHeight());
        p.cargarSample (elegido, juce::File (f[0]));
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); g.setColour (col::crema); g.fillRect (0, 0, getWidth(), 58);
        for (int i = 0; i < 8; ++i) { g.setColour (colorPad (i)); g.fillRect (i * getWidth() / 8, 58, getWidth() / 8 + 1, 5); }
        g.setColour (col::tinta); g.setFont (juce::FontOptions (22.f, juce::Font::bold)); g.drawText ("HEFESTO", 20, 8, 180, 28, juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (12.f)); g.drawText ("forja de ritmos", 21, 34, 180, 16, juce::Justification::centredLeft);
        g.setColour (col::panel); g.fillRoundedRectangle (juce::Rectangle<int> (14, 444, getWidth() - 28, 234).toFloat(), 8.f);
        g.setColour (colorPad (elegido)); g.fillRoundedRectangle (14.f, 444.f, 6.f, 234.f, 3.f);
    }
    void resized() override
    {
        auto r = getLocalBounds(); auto alto = r.removeFromTop (58).reduced (0, 14);
        alto.removeFromLeft (170); tocar.setBounds (alto.removeFromLeft (130)); alto.removeFromLeft (8); modo.setBounds (alto.removeFromLeft (120)); alto.removeFromLeft (8);
        kit.setBounds (alto.removeFromRight (200).withTrimmedRight (14)); 
        auto fila = getLocalBounds().withTrimmedTop (74).withHeight (26).reduced (14, 0); fila.removeFromLeft (150);
        for (auto& b : patrones) { b.setBounds (fila.removeFromLeft (38)); fila.removeFromLeft (4); }
        fila.removeFromLeft (10); largo.setBounds (fila.removeFromLeft (84)); fila.removeFromLeft (6); copiar.setBounds (fila.removeFromLeft (140)); fila.removeFromLeft (6); vaciar.setBounds (fila.removeFromLeft (76));
        const juce::Rectangle<int> zona (14, 110, getWidth() - 28, 320); auto izquierda = zona; auto nombres = izquierda.removeFromLeft (142); izquierda.removeFromLeft (8); rejilla.setBounds (izquierda);
        for (int s = 0; s < kPads; ++s) pads[(size_t) s].setBounds (nombres.removeFromTop (40).reduced (0, 2));
        auto abajo = juce::Rectangle<int> (30, 454, getWidth() - 56, 216); auto lado = abajo.removeFromLeft (180);
        tipo.setBounds (lado.removeFromTop (28)); lado.removeFromTop (8); sonido.setBounds (lado.removeFromTop (28)); lado.removeFromTop (8); cargar.setBounds (lado.removeFromTop (28));
        abajo.removeFromLeft (12); auto derecha = abajo.removeFromRight (200); auto a = abajo.removeFromTop (106), b = abajo; b.removeFromTop (4);
        for (int i = 0; i < kAjustes - 1; ++i) perillas[(size_t) i].setBounds ((i < 7 ? a : b).removeFromLeft (92));
        int i = 0; for (auto& k : generales) { k.setBounds (derecha.getX() + (i % 2) * 100, derecha.getY() + (i / 2) * 72, 98, 70); ++i; }
    }
private:
    Procesador& p; Aspecto aspecto; Rejilla rejilla; int elegido = 0; juce::TooltipWindow ayuda { this };
    juce::TextButton tocar, modo, largo, vaciar, copiar, cargar; std::array<juce::TextButton, kPatrones> patrones; std::array<juce::TextButton, kPads> pads;
    juce::ComboBox kit, sonido, tipo; std::array<Perilla, kAjustes - 1> perillas; std::array<Perilla, 5> generales; std::unique_ptr<juce::FileChooser> selector;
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
