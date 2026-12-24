#pragma once
#include "Processor.h"

namespace col
{
const juce::Colour cream (0xffe9dfc6), creamDark (0xffcfc3a5), ink (0xff28231f), back (0xff1b1816), panel (0xff262220), faint (0xff8d8371);
}

class RetroLook : public juce::LookAndFeel_V4
{
public:
    RetroLook()
    {
        setColour (juce::ComboBox::backgroundColourId, col::ink.withAlpha (0.55f));
        setColour (juce::ComboBox::outlineColourId, col::cream.withAlpha (0.25f));
        setColour (juce::ComboBox::textColourId, col::cream);
        setColour (juce::ComboBox::arrowColourId, col::cream);
        setColour (juce::PopupMenu::backgroundColourId, col::cream);
        setColour (juce::PopupMenu::textColourId, col::ink);
        setColour (juce::PopupMenu::headerTextColourId, col::ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::ink);
        setColour (juce::PopupMenu::highlightedTextColourId, col::cream);
        setColour (juce::TextEditor::backgroundColourId, col::cream);
        setColour (juce::TextEditor::textColourId, col::ink);
        setColour (juce::TextEditor::highlightColourId, col::creamDark);
        setColour (juce::TextEditor::highlightedTextColourId, col::ink);
        setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::CaretComponent::caretColourId, col::ink);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxTextColourId, col::cream);
        setColour (juce::ToggleButton::textColourId, col::cream);
        setColour (juce::Label::textColourId, col::cream);
        setColour (juce::ScrollBar::thumbColourId, col::creamDark);
        setColour (juce::TextButton::buttonColourId, col::creamDark);
        setColour (juce::TextButton::buttonOnColourId, col::ink);
        setColour (juce::TextButton::textColourOffId, col::ink);
        setColour (juce::TextButton::textColourOnId, col::cream);
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (juce::FontOptions (12.f));
        l->setMinimumHorizontalScale (0.7f);
        return l;
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (13.f); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (4, 1, box.getWidth() - 20, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (0.7f);
    }
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 4.f, 1.f);
        juce::Path arrow;
        const float x = (float) w - 11.f, y = (float) h * 0.5f;
        arrow.addTriangle (x - 4.f, y - 2.f, x + 4.f, y - 2.f, x, y + 3.f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s) override
    {
        const bool onCream = s.getProperties()["cream"];
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
        const auto c = area.getCentre();
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.f, angle = start + pos * (end - start);
        const float thick = juce::jmax (2.5f, r * 0.12f);
        const auto main = onCream ? col::ink : col::cream;
        const float zero = s.getMinimum() < 0.0 ? start + (float) s.valueToProportionOfLength (0.0) * (end - start) : start;
        const juce::PathStrokeType stroke (thick, juce::PathStrokeType::curved, juce::PathStrokeType::butt);

        juce::Path track, value;
        track.addCentredArc (c.x, c.y, r, r, 0.f, start, end, true);
        value.addCentredArc (c.x, c.y, r, r, 0.f, juce::jmin (zero, angle), juce::jmax (zero, angle), true);
        g.setColour (main.withAlpha (0.22f));
        g.strokePath (track, stroke);
        g.setColour (onCream ? s.findColour (juce::Slider::rotarySliderFillColourId) : main);
        g.strokePath (value, stroke);

        const float k = r - thick - 2.f;
        const auto cap = juce::Rectangle<float> (2.f * k, 2.f * k).withCentre (c);
        g.setGradientFill ({ juce::Colour (0xff4a433d), c.x, c.y - k, juce::Colour (0xff1f1b19), c.x, c.y + k, false });
        g.fillEllipse (cap);
        if (onCream && k > 18.f)
        {
            g.setGradientFill ({ juce::Colour (0xfff6eedb), c.x, c.y - k, juce::Colour (0xffbfb394), c.x, c.y + k, false });
            g.fillEllipse (cap.reduced (k * 0.3f));
        }
        g.setColour (col::cream);
        g.drawLine ({ c.getPointOnCircumference (k * (onCream && k > 18.f ? 0.72f : 0.3f), angle), c.getPointOnCircumference (k * 0.95f, angle) }, juce::jmax (2.f, r * 0.08f));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        const auto r = b.getLocalBounds().toFloat();
        const float h = juce::jmin (20.f, r.getHeight() - 2.f), w = h * 1.8f;
        const auto sw = juce::Rectangle<float> (r.getX() + 1.f, r.getCentreY() - h * 0.5f, w, h);
        const bool on = b.getToggleState();
        g.setColour (on ? col::cream : col::ink.withAlpha (0.6f));
        g.fillRoundedRectangle (sw, h * 0.5f);
        g.setColour (col::cream.withAlpha (over ? 0.8f : 0.4f));
        g.drawRoundedRectangle (sw, h * 0.5f, 1.f);
        g.setColour (on ? col::ink : col::cream.withAlpha (0.7f));
        g.fillEllipse (sw.withWidth (h).reduced (3.f).translated (on ? w - h : 0.f, 0.f));
        g.setColour (b.findColour (juce::ToggleButton::textColourId));
        g.setFont (juce::FontOptions (13.f));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft ((int) w + 8), juce::Justification::centredLeft, 1);
    }
};

// Dibujo propio de cada efecto, con lineas
inline void drawIcon (juce::Graphics& g, int m, juce::Rectangle<float> r, juce::Colour colour)
{
    r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight()));
    const float s = r.getWidth(), x = r.getX(), y = r.getY(), cx = r.getCentreX(), cy = r.getCentreY();
    juce::Path p;
    auto wave = [&] (float dy, float amp, float cycles, float phase)
    {
        for (int i = 0; i <= 48; ++i)
        {
            const float t = (float) i / 48.f, yy = cy + dy * s + amp * s * std::sin (6.2831853f * (cycles * t + phase));
            if (i == 0) p.startNewSubPath (x + t * s, yy); else p.lineTo (x + t * s, yy);
        }
    };
    g.setColour (colour);
    switch (m)
    {
        case mReverb: for (int i = 1; i <= 4; ++i) p.addCentredArc (cx, y + s, s * 0.24f * (float) i, s * 0.24f * (float) i, 0.f, -0.95f, 0.95f, true); break;
        case mDelay:  for (int i = 0; i < 5; ++i) { const float h = s * 0.45f * std::pow (0.7f, (float) i), xx = x + s * (0.1f + 0.2f * (float) i); p.startNewSubPath (xx, cy - h); p.lineTo (xx, cy + h); } break;
        case mChorus: wave (-0.12f, 0.2f, 1.f, 0.f); wave (0.12f, 0.2f, 1.f, 0.18f); break;
        case mSat:    p.startNewSubPath (x, y + s * 0.85f); p.cubicTo (cx, y + s * 0.85f, cx, y + s * 0.15f, x + s, y + s * 0.15f); p.startNewSubPath (x, cy); p.lineTo (x + s, cy); break;
        case mEq: case mMEq:
            for (int i = 0; i < 3; ++i) { const float xx = x + s * (0.2f + 0.3f * (float) i), k = y + s * (i == 1 ? 0.3f : i == 0 ? 0.6f : 0.45f); p.startNewSubPath (xx, y); p.lineTo (xx, y + s); g.fillEllipse (xx - s * 0.08f, k - s * 0.08f, s * 0.16f, s * 0.16f); } break;
        case mComp: case mMComp:
            for (float d : { -1.f, 1.f }) { p.startNewSubPath (cx, cy + d * s * 0.5f); p.lineTo (cx, cy + d * s * 0.14f); p.startNewSubPath (cx - s * 0.16f, cy + d * s * 0.3f); p.lineTo (cx, cy + d * s * 0.14f); p.lineTo (cx + s * 0.16f, cy + d * s * 0.3f); }
            p.startNewSubPath (x + s * 0.1f, cy); p.lineTo (x + s * 0.9f, cy); break;
        case mGate:   p.startNewSubPath (x, y + s * 0.9f); p.lineTo (x + s * 0.12f, y + s * 0.15f); p.lineTo (x + s * 0.62f, y + s * 0.28f); p.lineTo (x + s * 0.62f, y + s * 0.9f); p.lineTo (x + s, y + s * 0.9f); break;
        case mAuto:   p.startNewSubPath (x, y + s * 0.85f); for (int i = 1; i <= 4; ++i) { p.lineTo (x + s * 0.25f * (float) i, y + s * (1.05f - 0.2f * (float) i)); if (i < 4) p.lineTo (x + s * 0.25f * (float) i, y + s * (0.85f - 0.2f * (float) i)); } break;
        case mTune:   p.startNewSubPath (cx - s * 0.2f, y); p.lineTo (cx - s * 0.2f, y + s * 0.42f); p.quadraticTo (cx - s * 0.2f, y + s * 0.62f, cx, y + s * 0.62f); p.quadraticTo (cx + s * 0.2f, y + s * 0.62f, cx + s * 0.2f, y + s * 0.42f); p.lineTo (cx + s * 0.2f, y); p.startNewSubPath (cx, y + s * 0.62f); p.lineTo (cx, y + s); break;
        case mDist:   p.startNewSubPath (x, cy); for (int i = 1; i < 8; ++i) p.lineTo (x + s * 0.125f * (float) i, cy + ((i & 1) ? -1.f : 1.f) * s * (0.15f + 0.05f * (float) i)); p.lineTo (x + s, cy); break;
        case mNoise:  { juce::Random rnd (5); for (int i = 0; i < 60; ++i) { const float a = rnd.nextFloat() * 6.283f, d = std::sqrt (rnd.nextFloat()) * s * 0.48f, q = s * 0.045f; g.fillEllipse (cx + d * std::cos (a) - q * 0.5f, cy + d * std::sin (a) - q * 0.5f, q, q); } return; }
        case mWobble: wave (0.f, 0.3f, 1.5f, 0.f); p.addEllipse (r.reduced (s * 0.02f)); break;
        case mDigital: p.startNewSubPath (x, cy); { const float st[] = { -0.25f, -0.42f, -0.2f, 0.18f, 0.4f, 0.2f }; for (int i = 0; i < 6; ++i) { p.lineTo (x + s * (float) i / 6.f, cy + st[i] * s); p.lineTo (x + s * (float) (i + 1) / 6.f, cy + st[i] * s); } } break;
        case mMagnet: p.addEllipse (r.reduced (s * 0.03f)); for (int i = 0; i < 3; ++i) { const float a = 2.0944f * (float) i; p.addEllipse (juce::Rectangle<float> (s * 0.22f, s * 0.22f).withCentre ({ cx + s * 0.26f * std::sin (a), cy - s * 0.26f * std::cos (a) })); } break;
        case mTrem:   for (int i = 0; i <= 90; ++i) { const float t = (float) i / 90.f, yy = cy + s * 0.42f * std::sin (3.1415927f * t) * std::sin (6.2831853f * 6.f * t); if (i == 0) p.startNewSubPath (x, yy); else p.lineTo (x + t * s, yy); } break;
        case mFilter: p.startNewSubPath (x, y + s * 0.35f); p.lineTo (x + s * 0.4f, y + s * 0.35f); p.cubicTo (x + s * 0.55f, y + s * 0.35f, x + s * 0.55f, y + s * 0.08f, x + s * 0.65f, y + s * 0.15f); p.lineTo (x + s * 0.95f, y + s * 0.9f); break;
        case mSpeaker: p.addRoundedRectangle (r.reduced (s * 0.08f, 0.f), s * 0.1f); p.addEllipse (juce::Rectangle<float> (s * 0.5f, s * 0.5f).withCentre ({ cx, cy + s * 0.14f })); p.addEllipse (juce::Rectangle<float> (s * 0.16f, s * 0.16f).withCentre ({ cx, cy + s * 0.14f })); p.addEllipse (juce::Rectangle<float> (s * 0.14f, s * 0.14f).withCentre ({ cx, y + s * 0.18f })); break;
        case mPump:   p.startNewSubPath (x, y + s * 0.85f); for (int i = 0; i < 3; ++i) { const float a = x + s * (float) i / 3.f, b = a + s / 3.f; p.quadraticTo (a + s * 0.08f, y + s * 0.2f, b, y + s * 0.18f); p.lineTo (b, y + s * 0.85f); } break;
        case mPhaser: for (int i = 0; i <= 90; ++i) { const float t = (float) i / 90.f, yy = y + s * (0.15f + 0.75f * std::pow (std::abs (std::cos (3.1415927f * 3.f * t)), 6.f)); if (i == 0) p.startNewSubPath (x, yy); else p.lineTo (x + t * s, yy); } break;
        case mBrake:  p.addCentredArc (cx, cy, s * 0.46f, s * 0.46f, 0.f, 0.6f, 5.8f, true); p.addRectangle (juce::Rectangle<float> (s * 0.32f, s * 0.32f).withCentre ({ cx, cy })); break;
        case mSampler: { const float h[] = { 0.2f, 0.55f, 0.95f, 0.6f, 0.8f, 0.4f, 0.65f, 0.25f }; for (int i = 0; i < 8; ++i) { const float xx = x + s * (0.06f + 0.125f * (float) i); p.startNewSubPath (xx, y + s * (0.5f - 0.5f * h[i])); p.lineTo (xx, y + s * (0.5f + 0.5f * h[i])); } break; }
        case mPitch:  for (int i = 0; i < 2; ++i) { const float xx = x + s * (i == 0 ? 0.28f : 0.72f), a = y + s * (i == 0 ? 0.08f : 0.92f), b = y + s * (i == 0 ? 0.92f : 0.08f), d = i == 0 ? -s * 0.2f : s * 0.2f; p.startNewSubPath (xx, a); p.lineTo (xx, b); p.startNewSubPath (xx - s * 0.17f, b + d); p.lineTo (xx, b); p.lineTo (xx + s * 0.17f, b + d); } break;
        case mMulti:  for (int i = 0; i < 3; ++i) { const float xx = x + s * (0.02f + 0.34f * (float) i), top = y + s * (i == 0 ? 0.1f : i == 1 ? 0.35f : 0.22f); p.addRectangle (xx, top, s * 0.27f, y + s * 0.92f - top); } break;
        case mMRes:   p.startNewSubPath (x, y + s * 0.75f); p.lineTo (x + s * 0.4f, y + s * 0.7f); p.lineTo (cx, y + s * 0.1f); p.lineTo (x + s * 0.6f, y + s * 0.7f); p.lineTo (x + s, y + s * 0.8f); p.startNewSubPath (x + s * 0.2f, y + s * 0.4f); p.lineTo (x + s * 0.8f, y + s * 0.4f); break;
        case mMLim:   p.startNewSubPath (x, y + s * 0.2f); p.lineTo (x + s, y + s * 0.2f); p.startNewSubPath (x, y + s * 0.9f); p.lineTo (x + s * 0.3f, y + s * 0.3f); p.lineTo (x + s * 0.7f, y + s * 0.3f); p.lineTo (x + s, y + s * 0.9f); break;
        default: break;
    }
    g.strokePath (p, juce::PathStrokeType (juce::jmax (1.6f, s * 0.045f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// Perilla, lista o interruptor segun el parametro
class ParamControl : public juce::Component
{
    using State = juce::AudioProcessorValueTreeState;

public:
    ParamControl (ReverbProcessor& p, int index, juce::Colour accent, bool onCream) : param (index)
    {
        const auto& k = kParams[index];
        const auto text = onCream ? col::ink : col::cream;
        name.setText (utf8 (k.name), juce::dontSendNotification);
        name.setJustificationType (juce::Justification::centred);
        name.setColour (juce::Label::textColourId, text);
        name.setFont (juce::FontOptions (onCream ? 14.f : 12.5f));
        name.setMinimumHorizontalScale (0.65f);
        name.setInterceptsMouseClicks (false, false);
        if (k.kind == kBool)
        {
            toggle.setButtonText (utf8 (k.name));
            addAndMakeVisible (toggle);
            buttonLink = std::make_unique<State::ButtonAttachment> (p.state, k.id, toggle);
            return;
        }
        addAndMakeVisible (name);
        if (k.kind == kChoice)
        {
            combo.addItemList (juce::StringArray::fromTokens (utf8 (k.choices), "|", ""), 1);
            addAndMakeVisible (combo);
            comboLink = std::make_unique<State::ComboBoxAttachment> (p.state, k.id, combo);
            return;
        }
        slider.getProperties().set ("cream", onCream);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setColour (juce::Slider::textBoxTextColourId, text);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 17);
        addAndMakeVisible (slider);
        sliderLink = std::make_unique<State::SliderAttachment> (p.state, k.id, slider);
        slider.setDoubleClickReturnValue (true, k.def);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        if (kParams[param].kind == kBool) { toggle.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 150), 26)); return; }
        name.setBounds (r.removeFromTop (17));
        if (kParams[param].kind == kChoice) combo.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 6, 150), 26));
        else slider.setBounds (r);
    }

    const int param;

private:
    juce::Label name;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::ComboBox combo;
    juce::ToggleButton toggle;
    std::unique_ptr<State::SliderAttachment> sliderLink;
    std::unique_ptr<State::ComboBoxAttachment> comboLink;
    std::unique_ptr<State::ButtonAttachment> buttonLink;
};

// Interruptor de encendido con luz
class PowerButton : public juce::Button
{
public:
    PowerButton (ReverbProcessor& p, int module) : Button ("encendido")
    {
        setClickingTogglesState (true);
        setTooltip ("Encender o apagar");
        link = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state, kParams[pOnReverb + module].id, *this);
    }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (14.f, 14.f);
        g.setColour (col::ink);
        g.fillEllipse (r);
        g.setColour (getToggleState() ? juce::Colour (0xffffe08a) : col::faint.withAlpha (0.5f));
        g.fillEllipse (r.reduced (3.f));
        g.setColour (col::cream.withAlpha (over ? 1.f : 0.6f));
        g.drawEllipse (r, 1.2f);
    }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> link;
};

class CrossButton : public juce::Button
{
public:
    CrossButton() : Button ("quitar") { setTooltip ("Quitar de la fila"); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (9.f, 9.f);
        g.setColour (col::cream.withAlpha (over ? 1.f : 0.55f));
        g.drawLine ({ r.getTopLeft(), r.getBottomRight() }, 1.8f);
        g.drawLine ({ r.getTopRight(), r.getBottomLeft() }, 1.8f);
    }
};
