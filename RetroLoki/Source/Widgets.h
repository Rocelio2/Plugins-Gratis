#pragma once
#include "Processor.h"

// Colores de cada epoca y de su pantalla (de oscuro a claro)
struct Style { juce::Colour back, plate, line, text, dim, accent, second; juce::Colour screen[4]; };
inline const Style& styleOf (int e)
{
    using C = juce::Colour;
    static const Style s[] = {
        { C (0xffb9a98c), C (0xff4a4034), C (0xff6d6150), C (0xfff3ead8), C (0xffb9ab94), C (0xffe0a43c), C (0xff8fb7d8), { C (0xff3b3aa0), C (0xff5a59c4), C (0xff8f8ee8), C (0xffd4d3ff) } },
        { C (0xffd3cfc8), C (0xff2b2a2c), C (0xff5a585c), C (0xfff4f1ec), C (0xffa9a6a2), C (0xffe04a3f), C (0xffc9c4bb), { C (0xff0c1022), C (0xff24407a), C (0xffe86a4a), C (0xfffce0a8) } },
        { C (0xffc4c1b6), C (0xff43424c), C (0xff6b6976), C (0xfff1efe6), C (0xffb3b0ba), C (0xffd9578c), C (0xff9fb35a), { C (0xff16351c), C (0xff31602f), C (0xff8aa82a), C (0xffa9c232) } },
        { C (0xff1b1b1e), C (0xff0e0e10), C (0xff4b4b52), C (0xffeeeeee), C (0xff9b9ba3), C (0xffe2483f), C (0xff5a8fe0), { C (0xff0a0a18), C (0xff20306e), C (0xff4a86e8), C (0xffffe14a) } },
        { C (0xffcfccd6), C (0xff3a3748), C (0xff625e74), C (0xfff3f1f8), C (0xffb2aec2), C (0xff9a86e0), C (0xff6fc1a0), { C (0xff17122e), C (0xff43347c), C (0xff9a86e0), C (0xffe8dcff) } },
        { C (0xffa9abae), C (0xff303236), C (0xff5a5d63), C (0xfff0f1f2), C (0xffa8abb0), C (0xff52b4d8), C (0xffe0b04a), { C (0xff060a10), C (0xff14405a), C (0xff3fa7cf), C (0xffd8f4ff) } },
        { C (0xff6b5fa8), C (0xff2a2450), C (0xff5b5192), C (0xfff2eeff), C (0xffb3a9da), C (0xffff9f4a), C (0xff7fd0e8), { C (0xff101830), C (0xff2f5f7a), C (0xff66c08a), C (0xfff4f4c0) } },
        { C (0xffe2e4e8), C (0xff3b4048), C (0xff69707c), C (0xfff6f8fa), C (0xffb4bbc6), C (0xff4ac0b0), C (0xfff08a9a), { C (0xff10202a), C (0xff1f5a68), C (0xff4ac0b0), C (0xffe6fffa) } } };
    return s[juce::jlimit (0, sr::kEras - 1, e)];
}

class RetroLook : public juce::LookAndFeel_V4
{
public:
    RetroLook() { use (0); }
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
    Dial (const sr::Def& d, juce::Colour c, const Style& s, bool knob, juce::String label = {}) : name (label.isEmpty() ? u8 (d.name) : label), def (d), style (s), round (knob)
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
    const sr::Def& def; const Style& style; const bool round;
    std::unique_ptr<juce::SliderParameterAttachment> link;
};

// Lista de opciones con una luz en la elegida
class Choice : public Control
{
public:
    Choice (const sr::Def& d, juce::Colour c, const Style& s) : def (d), style (s), colour (c), options (optionsOf (d)) { setTitle (u8 (d.name)); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void connect (juce::AudioProcessorValueTreeState& s, const juce::String& id) override
    {
        link.reset();
        link = std::make_unique<juce::ParameterAttachment> (*s.getParameter (id), [this] (float v) { value = juce::roundToInt (v); repaint(); });
        link->sendInitialUpdate();
    }
    int columns() const { return (options.size() + 5) / 6; }
    juce::Rectangle<int> row (int i) const { const int c = columns(), h = juce::jmin (24, (getHeight() - 28) / 6), w = (getWidth() - 4) / c; return { 2 + (i / 6) * w, 28 + (i % 6) * h, w - (c > 1 ? 3 : 0), h }; }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < options.size(); ++i) if (row (i).contains (e.getPosition())) link->setValueAsCompleteGesture ((float) i); }
    void paint (juce::Graphics& g) override
    {
        g.setFont (juce::FontOptions (11.5f)); g.setColour (style.text);
        g.drawFittedText (u8 (def.name), 0, 0, getWidth(), 25, juce::Justification::centred, 2, 0.8f);
        for (int i = 0; i < options.size(); ++i)
        {
            const auto r = row (i).toFloat().reduced (0, 1.5f); const bool on = i == value;
            g.setColour (on ? colour : style.plate.brighter (0.22f)); g.fillRoundedRectangle (r, 3.f);
            g.setColour (on ? juce::Colours::black : style.text.withAlpha (0.8f)); g.setFont (juce::FontOptions (11.5f, on ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText (options[i], r.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.65f);
        }
    }
    int value = 0;
private:
    const sr::Def& def; const Style& style;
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
