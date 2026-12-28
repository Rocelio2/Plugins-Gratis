#pragma once
#include "Processor.h"

// Colores de cada guitarra: el acento y la madera de su cuerpo
struct Style { juce::Colour back, plate, line, text, dim, accent, body, edge; };
inline const Style& styleOf (int b)
{
    using C = juce::Colour;
    static const auto make = [] (juce::uint32 accent, juce::uint32 body, juce::uint32 edge) { return Style { C (0xff1c1a19), C (0xff121110), C (0xff57504a), C (0xfff3ece1), C (0xffa79d91), C (accent), C (body), C (edge) }; };
    static const Style s[] = { make (0xffe9a13b, 0xffd99a3c, 0xff6b3a12), make (0xff6fc3e8, 0xff3f8fb5, 0xff123547), make (0xffe8a33a, 0xffc9681f, 0xff4a1408), make (0xffe0563f, 0xffa82a20, 0xff3c0a08), make (0xffd8b06a, 0xff9c5f2a, 0xff3a1c0b), make (0xff7fd1b9, 0xff4f9c88, 0xff173d34), make (0xffe06a50, 0xffb03a22, 0xff3a0f08), make (0xffb7a5ff, 0xff3a3550, 0xff12101c), make (0xffe6b56a, 0xffd9a559, 0xff7a4a1c), make (0xffd99a63, 0xffb87840, 0xff55300f), make (0xffeccb85, 0xffd0a867, 0xff6d4a1e), make (0xffe58f4a, 0xffc47a3a, 0xff5a2a0e), make (0xfff0c24a, 0xffdfae58, 0xff80501c), make (0xffc9d3de, 0xff8c97a3, 0xff2b3138) };
    return s[juce::jlimit (0, ap::kGuitars - 1, b)];
}

class ApoloLook : public juce::LookAndFeel_V4
{
public:
    ApoloLook() { use (0); }
    void use (int m)
    {
        const auto& s = styleOf (m);
        setColour (juce::PopupMenu::backgroundColourId, s.plate); setColour (juce::PopupMenu::textColourId, s.text); setColour (juce::PopupMenu::headerTextColourId, s.accent);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, s.accent); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
        line = s.line; text = s.text;
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cx = (float) x + (float) w * 0.5f, top = (float) y, bottom = (float) (y + h);
        g.setColour (line);
        for (int i = 0; i <= 10; ++i)
        {
            const float yy = bottom - (float) h * (float) i / 10.f, len = i % 5 == 0 ? 7.f : 4.f;
            g.fillRect (cx - 7.f - len, yy - 0.5f, len, 1.f); g.fillRect (cx + 7.f, yy - 0.5f, len, 1.f);
        }
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (cx - 2.5f, top - 4.f, 5.f, (float) h + 8.f, 2.5f);
        const auto cap = juce::Rectangle<float> (24.f, 13.f).withCentre ({ cx, pos });
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (cap.translated (0, 2.f), 2.f);
        g.setGradientFill ({ juce::Colour (0xff6a6d74), 0, cap.getY(), juce::Colour (0xff2f3135), 0, cap.getBottom(), false }); g.fillRoundedRectangle (cap, 2.f);
        g.setColour (s.findColour (juce::Slider::thumbColourId)); g.fillRect (cap.withSizeKeepingCentre (24.f, 3.f));
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre();
        const float r = (float) juce::jmin (w, h) * 0.5f - 7.f, angle = a0 + pos * (a1 - a0);
        const auto colour = s.findColour (juce::Slider::thumbColourId);
        for (int i = 0; i <= 10; ++i)
        {
            const float t = a0 + (float) i / 10.f * (a1 - a0);
            g.setColour (t <= angle + 0.01f ? colour : line);
            g.drawLine ({ c.getPointOnCircumference (r + 2.5f, t), c.getPointOnCircumference (r + (i % 5 == 0 ? 7.f : 5.5f), t) }, i % 5 == 0 ? 2.f : 1.3f);
        }
        const auto body = juce::Rectangle<float> (2.f * r, 2.f * r).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (body.translated (0, 2.5f));
        g.setGradientFill ({ juce::Colour (0xff4a4a4e), body.getX(), body.getY(), juce::Colour (0xff151517), body.getRight(), body.getBottom(), false }); g.fillEllipse (body);
        const auto cap = body.reduced (r * 0.34f);
        g.setGradientFill ({ juce::Colour (0xffc9c9cc), cap.getX(), cap.getY(), juce::Colour (0xff77777c), cap.getRight(), cap.getBottom(), false }); g.fillEllipse (cap);
        g.setColour (text); g.drawLine ({ c.getPointOnCircumference (r * 0.68f, angle), c.getPointOnCircumference (r - 1.f, angle) }, 3.f);
    }
private:
    juce::Colour line, text;
};

class Control : public juce::Component
{
public:
    virtual void connect (juce::AudioProcessorValueTreeState&, const juce::String&) = 0;
};

// Perilla o deslizador, segun el estilo
class Dial : public Control
{
public:
    Dial (const ap::Def& d, juce::Colour c, const Style& s, bool knob, juce::String label = {}) : name (label.isEmpty() ? u8 (d.name) : label), def (d), style (s), round (knob)
    {
        slider.setSliderStyle (knob ? juce::Slider::RotaryHorizontalVerticalDrag : juce::Slider::LinearVertical);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour (juce::Slider::thumbColourId, c);
        slider.setSliderSnapsToMousePosition (false);
        slider.setPopupMenuEnabled (true);
        slider.setTitle (name);
        slider.onValueChange = [this] { repaint(); if (onChange) onChange(); };
        addAndMakeVisible (slider);
    }
    void connect (juce::AudioProcessorValueTreeState& s, const juce::String& id) override
    {
        link.reset();
        link = std::make_unique<juce::SliderParameterAttachment> (*s.getParameter (id), slider);
        slider.setDoubleClickReturnValue (true, def.def);
        repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds().withTrimmedTop (26).withTrimmedBottom (17);
        slider.setBounds (round ? r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 92), juce::jmin (r.getHeight(), juce::jmin (r.getWidth(), 92))) : r);
    }
    void paint (juce::Graphics& g) override
    {
        g.setFont (juce::FontOptions (11.5f)); g.setColour (style.text);
        g.drawFittedText (name, 0, 0, getWidth(), 25, juce::Justification::centred, 2, 0.8f);
        g.setFont (juce::FontOptions (11.f)); g.setColour (slider.findColour (juce::Slider::thumbColourId).brighter (0.35f));
        const int y = round ? juce::jmin (getHeight() - 16, slider.getBottom() + 1) : getHeight() - 16;
        g.drawFittedText (valueText (def, (float) slider.getValue()), 0, y, getWidth(), 16, juce::Justification::centred, 1, 0.7f);
    }
    juce::Slider slider;
    std::function<void()> onChange;
    const juce::String name;
private:
    const ap::Def& def; const Style& style; const bool round;
    std::unique_ptr<juce::SliderParameterAttachment> link;
};

// Lista de opciones con una luz en la elegida
class Choice : public Control
{
public:
    Choice (const ap::Def& d, juce::Colour c, const Style& s) : def (d), style (s), colour (c), options (optionsOf (d)) { setTitle (u8 (d.name)); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void connect (juce::AudioProcessorValueTreeState& s, const juce::String& id) override
    {
        link.reset();
        link = std::make_unique<juce::ParameterAttachment> (*s.getParameter (id), [this] (float v) { value = juce::roundToInt (v); repaint(); });
        link->sendInitialUpdate();
    }
    juce::Rectangle<int> row (int i) const { const int h = juce::jmin (24, (getHeight() - 28) / options.size()); return { 2, 28 + i * h, getWidth() - 4, h }; }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < options.size(); ++i) if (row (i).contains (e.getPosition())) link->setValueAsCompleteGesture ((float) i); }
    void paint (juce::Graphics& g) override
    {
        g.setFont (juce::FontOptions (11.5f)); g.setColour (style.text);
        g.drawFittedText (u8 (def.name), 0, 0, getWidth(), 25, juce::Justification::centred, 2, 0.8f);
        for (int i = 0; i < options.size(); ++i)
        {
            const auto r = row (i).toFloat().reduced (0, 1.5f); const bool on = i == value;
            g.setColour (on ? colour : style.back.brighter (0.16f)); g.fillRoundedRectangle (r, 3.f);
            g.setColour (on ? juce::Colours::black : style.dim); g.setFont (juce::FontOptions (11.5f, on ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText (options[i], r.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.65f);
        }
    }
    int value = 0;
private:
    const ap::Def& def; const Style& style;
    juce::Colour colour;
    juce::StringArray options;
    std::unique_ptr<juce::ParameterAttachment> link;
};

class FlatButton : public juce::Button
{
public:
    FlatButton (const juce::String& n, juce::Colour c) : Button (n), colour (c) { setButtonText (n); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const bool on = getToggleState();
        g.setColour ((on ? colour : juce::Colour (0xff3a3d42)).brighter (over ? 0.12f : 0.f).darker (down ? 0.2f : 0.f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.f), 4.f);
        g.setColour (on ? juce::Colours::black : juce::Colour (0xffeceae4)); g.setFont (juce::FontOptions (14.f, juce::Font::bold));
        g.drawFittedText (getButtonText(), getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
    }
    juce::Colour colour;
};
