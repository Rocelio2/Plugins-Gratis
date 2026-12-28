#pragma once
#include "Base.h"

// Los colores y mandos de Hefesto y Olimpo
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

}

namespace olimpo
{
namespace col = hefesto::col;
inline void rotulo (juce::Graphics& g, const String& s, juce::Rectangle<int> r, float alto, juce::Colour c, bool negrita = false, juce::Justification j = juce::Justification::centredLeft)
{ g.setColour (c); g.setFont (juce::FontOptions (alto, negrita ? juce::Font::bold : juce::Font::plain)); g.drawFittedText (s, r, j, 1, 0.75f); }

struct Boton : juce::TextButton { Boton (const String& t = {}, std::function<void()> f = {}) : TextButton (t) { onClick = std::move (f); setWantsKeyboardFocus (false); } };

struct BarraTempo : public juce::Slider // La rueda y el arrastre mueven lo que hay debajo del raton: los enteros de uno en uno o los decimales de decima en decima
{
    BarraTempo()
    {
        setSliderStyle (juce::Slider::LinearBar); setRange (40, 240, 0.1); setSliderSnapsToMousePosition (false); setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack); textFromValueFunction = [] (double v) { return String (v, 1) + " BPM"; };
        setTooltip (tx ("Tempo. Pon el ratón sobre los enteros o sobre los decimales y usa la rueda o arrastra. Doble clic para escribirlo"));
    }
    double pasoEn (float px) const
    {
        const auto t = getTextFromValue (getValue()); juce::Font f { juce::FontOptions (13.f) }; for (auto* c : getChildren()) if (auto* l = dynamic_cast<juce::Label*> (c)) f = l->getFont();
        const float todo = juce::GlyphArrangement::getStringWidth (f, t), entero = juce::GlyphArrangement::getStringWidth (f, t.upToFirstOccurrenceOf (".", false, false)); return px < ((float) getWidth() - todo) * 0.5f + entero ? 1.0 : 0.1;
    }
    void mouseWheelMove (const juce::MouseEvent& m, const juce::MouseWheelDetails& w) override
    {
        if (! isEnabled() || m.eventTime == ultimo) return; ultimo = m.eventTime; /* JUCE avisa dos veces de cada giro: por el rotulo y por aqui */ giro += (w.isReversed ? -1.f : 1.f) * (std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : -w.deltaX); if (std::abs (giro) < 0.1f) return; // los paneles tactiles mandan trocitos
        setValue (getValue() + (giro > 0 ? 1 : -1) * pasoEn (m.getEventRelativeTo (this).position.x), juce::sendNotificationSync); giro = 0;
    }
    void mouseDown (const juce::MouseEvent& m) override { partida = getValue(); paso = pasoEn (m.getEventRelativeTo (this).position.x); }
    void mouseDrag (const juce::MouseEvent& m) override { if (isEnabled()) setValue (partida + paso * ((m.getDistanceFromDragStartX() - m.getDistanceFromDragStartY()) / 4), juce::sendNotificationSync); }
    void mouseUp (const juce::MouseEvent&) override {}
private:
    juce::Time ultimo; float giro = 0; double partida = 120, paso = 1;
};

struct BarraPan : public juce::Slider // La raya va del centro hacia el lado al que suena
{
    void poner (double v, const char* ayuda)
    {
        setSliderStyle (juce::Slider::LinearBar); setRange (-1, 1, 0.01); textFromValueFunction = [] (double x) { const int n = juce::roundToInt (std::abs (x) * 100); return n == 0 ? String ("Centro") : (x < 0 ? "Izq " : "Der ") + String (n); };
        setValue (v, juce::dontSendNotification); setDoubleClickReturnValue (true, 0); setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack); setTooltip (tx (ayuda)); updateText();
    }
    void paintOverChildren (juce::Graphics& g) override { const float m = (float) getWidth() * 0.5f, x = m + (float) getValue() * (m - 2.f), y = (float) getHeight() - 4.f; g.setColour (col::tenue); g.fillRect (m - 0.5f, y - 1.f, 1.f, 4.f); g.setColour (col::luz); g.fillRect (juce::jmin (m, x), y, std::abs (x - m), 2.f); }
};
}
