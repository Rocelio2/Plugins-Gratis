#pragma once
#include "Processor.h"

namespace tone
{
const juce::Colour body (0xff2b2d31), plate (0xff1f2023), line (0xff44474d), text (0xffeceae4), dim (0xff9a9c9f),
    orange (0xffee7430), blue (0xff4f9fd8), green (0xff63b07a), yellow (0xffe6b93c), red (0xffd9483b), cream (0xffe9e4d6);
}

// Deslizador vertical con la tapa de color
class FaderLook : public juce::LookAndFeel_V4
{
public:
    FaderLook()
    {
        setColour (juce::PopupMenu::backgroundColourId, tone::plate);
        setColour (juce::PopupMenu::textColourId, tone::text);
        setColour (juce::PopupMenu::headerTextColourId, tone::orange);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, tone::orange);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cx = (float) x + (float) w * 0.5f, top = (float) y, bottom = (float) (y + h);
        g.setColour (tone::line);
        for (int i = 0; i <= 10; ++i)
        {
            const float yy = bottom - (float) h * (float) i / 10.f, len = i % 5 == 0 ? 7.f : 4.f;
            g.fillRect (cx - 7.f - len, yy - 0.5f, len, 1.f); g.fillRect (cx + 7.f, yy - 0.5f, len, 1.f);
        }
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (cx - 2.5f, top - 4.f, 5.f, (float) h + 8.f, 2.5f);
        const auto colour = s.findColour (juce::Slider::thumbColourId);
        const auto cap = juce::Rectangle<float> (24.f, 13.f).withCentre ({ cx, pos });
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (cap.translated (0, 2.f), 2.f);
        g.setGradientFill ({ juce::Colour (0xff5c5f66), 0, cap.getY(), juce::Colour (0xff2f3135), 0, cap.getBottom(), false });
        g.fillRoundedRectangle (cap, 2.f);
        g.setColour (colour); g.fillRect (cap.withSizeKeepingCentre (24.f, 3.f));
    }
    int getSliderThumbRadius (juce::Slider&) override { return 7; }
};

class Control : public juce::Component
{
public:
    virtual void connect (juce::AudioProcessorValueTreeState&, const juce::String& id) = 0;
};

class Fader : public Control
{
public:
    Fader (const zeus::Def& d, juce::Colour c) : def (d)
    {
        slider.setSliderStyle (juce::Slider::LinearVertical);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour (juce::Slider::thumbColourId, c);
        slider.onValueChange = [this] { repaint(); };
        slider.setTitle (u8 (d.name));
        addAndMakeVisible (slider);
    }
    void connect (juce::AudioProcessorValueTreeState& s, const juce::String& id) override
    {
        link.reset();
        link = std::make_unique<juce::SliderParameterAttachment> (*s.getParameter (id), slider);
        slider.setDoubleClickReturnValue (true, def.def);
        repaint();
    }
    void resized() override { slider.setBounds (getLocalBounds().withTrimmedTop (26).withTrimmedBottom (17)); }
    void paint (juce::Graphics& g) override
    {
        g.setFont (juce::FontOptions (11.5f)); g.setColour (tone::text);
        g.drawFittedText (u8 (def.name), 0, 0, getWidth(), 25, juce::Justification::centred, 2, 0.85f);
        g.setFont (juce::FontOptions (11.f)); g.setColour (slider.findColour (juce::Slider::thumbColourId).brighter (0.2f));
        g.drawFittedText (valueText (def, (float) slider.getValue()), 0, getHeight() - 16, getWidth(), 16, juce::Justification::centred, 1, 0.75f);
    }
    juce::Slider slider;
private:
    const zeus::Def& def;
    std::unique_ptr<juce::SliderParameterAttachment> link;
};

// Lista de opciones con una luz en la elegida
class Choice : public Control
{
public:
    Choice (const zeus::Def& d, juce::Colour c) : def (d), colour (c), options (optionsOf (d)) { setTitle (u8 (d.name)); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void connect (juce::AudioProcessorValueTreeState& s, const juce::String& id) override
    {
        link.reset();
        link = std::make_unique<juce::ParameterAttachment> (*s.getParameter (id), [this] (float v) { value = juce::roundToInt (v); repaint(); });
        link->sendInitialUpdate();
    }
    juce::Rectangle<int> row (int i) const
    {
        const int h = juce::jmin (24, (getHeight() - 28) / options.size());
        return { 2, 28 + i * h, getWidth() - 4, h };
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < options.size(); ++i) if (row (i).contains (e.getPosition())) link->setValueAsCompleteGesture ((float) i);
    }
    void paint (juce::Graphics& g) override
    {
        g.setFont (juce::FontOptions (11.5f)); g.setColour (tone::text);
        g.drawFittedText (u8 (def.name), 0, 0, getWidth(), 25, juce::Justification::centred, 2, 0.85f);
        for (int i = 0; i < options.size(); ++i)
        {
            const auto r = row (i).toFloat().reduced (0, 1.5f);
            const bool on = i == value;
            g.setColour (on ? colour : juce::Colour (0xff36383d)); g.fillRoundedRectangle (r, 3.f);
            g.setColour (on ? juce::Colours::black : tone::dim);
            g.setFont (juce::FontOptions (11.5f, on ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText (options[i], r.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.65f);
        }
    }
    int value = 0;
private:
    const zeus::Def& def;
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
        g.setColour (on ? juce::Colours::black : tone::text); g.setFont (juce::FontOptions (14.f, juce::Font::bold));
        g.drawFittedText (getButtonText(), getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
    }
private:
    juce::Colour colour;
};

class ZeusContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1320, H = 780;

    explicit ZeusContent (ZeusProcessor& p) : proc (p), keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        using namespace zeus;
        panels = {
            { "LFO", 0, tone::green, { lRate, lDelay, lWave } }, { "MODULADOR DE LOS VCO", 0, tone::green, { mLfo, mEnv, mDest, pWidth, pMode } },
            { "VCO-1", 0, tone::orange, { xMod, range1, wave1 } }, { "VCO-2", 0, tone::orange, { sync2, low2, range2, fine2, wave2 } }, { "MEZCLA", 0, tone::orange, { oscMix } },
            { "HPF", 1, tone::blue, { hpCut } }, { "VCF", 1, tone::blue, { cutoff, reso, slope, fEnv, fSel, fLfo, fKey } }, { "VCA", 1, tone::yellow, { level, aLfo } },
            { "ENV-1", 1, tone::red, { att1, dec1, sus1, rel1, key1, pol1 } }, { "ENV-2 (volumen)", 1, tone::red, { att2, dec2, sus2, rel2, key2 } },
            { "TECLAS", 2, tone::yellow, { assign } },
            { "CAPAS", 2, tone::green, { keyMode, splitAt, balance }, true }, { "ARPEGIADOR", 2, tone::orange, { arpOn, arpMode, arpRange, arpRate, arpSync, hold }, true },
            { "PORTAMENTO", 2, tone::blue, { glide, glideMode }, true }, { "PALANCA", 2, tone::green, { bendVco, bend1, bend2, bendVcf }, true },
            { "RUEDA", 2, tone::green, { wheelVco, wheelVcf }, true }, { "GENERAL", 2, tone::cream, { voices, spread, variation, velocity, tune, volume }, true } };
        for (auto& pn : panels)
            for (int i : pn.items)
            {
                const auto& d = pn.global ? globalDefs[i] : layerDefs[i];
                std::unique_ptr<Control> c;
                if (d.kind == 'c') c = std::make_unique<Choice> (d, pn.colour); else c = std::make_unique<Fader> (d, pn.colour);
                addAndMakeVisible (*c);
                pn.controls.push_back (std::move (c));
            }
        for (auto* b : std::initializer_list<juce::Button*> { &upper, &lower, &prev, &next, &sound, &menu }) addAndMakeVisible (b);
        upper.onClick = [this] { showPanel (0); };
        lower.onClick = [this] { showPanel (1); };
        prev.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
        sound.onClick = [this] { presetMenu(); };
        menu.onClick = [this] { soundMenu(); };
        keys.setAvailableRange (24, 108);
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, tone::orange.withAlpha (0.75f));
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, tone::orange.withAlpha (0.2f));
        keys.setOctaveForMiddleC (3);
        addAndMakeVisible (keys);
        setSize (W, H);
        connectAll();
        startTimerHz (24);
    }
    ~ZeusContent() override { setLookAndFeel (nullptr); }

    void showPanel (int part) { proc.panel = part; connectAll(); }
    void connectAll()
    {
        shown = proc.panel;
        for (auto& pn : panels) for (size_t i = 0; i < pn.items.size(); ++i)
            pn.controls[i]->connect (proc.state, pn.global ? juce::String (zeus::globalDefs[pn.items[i]].id) : ZeusProcessor::layerId (proc.panel, pn.items[i]));
        refresh();
    }
    void refresh()
    {
        mode = juce::roundToInt (proc.globalValue (zeus::keyMode));
        upper.setToggleState (proc.panel == 0, juce::dontSendNotification);
        lower.setToggleState (proc.panel == 1, juce::dontSendNotification);
        sound.setButtonText (proc.names[proc.panel]);
        repaint (0, 0, W, 62);
    }
    void step (int d) { proc.applyPreset ((proc.getCurrentProgram() + d + zeus::kPresets) % zeus::kPresets); proc.updateHostDisplay(); connectAll(); }
    void choose (int i) { proc.applyPreset (i); proc.updateHostDisplay(); connectAll(); }

    void resized() override
    {
        int x = 330;
        for (auto* b : { &upper, &lower }) { b->setBounds (x, 13, 128, 34); x += 132; }
        prev.setBounds (640, 13, 34, 34); sound.setBounds (678, 13, 280, 34); next.setBounds (962, 13, 34, 34); menu.setBounds (1010, 13, 130, 34);
        for (int r = 0; r < 3; ++r)
        {
            const int gap = 6, room = W - 20, y = 66 + r * 204;
            float need = 0; int count = 0;
            for (auto& p : panels) if (p.row == r) { need += p.weight(); ++count; }
            const float unit = (float) (room - gap * (count - 1)) / need;
            float px = 10.f;
            for (auto& p : panels) if (p.row == r)
            {
                const float w = p.weight() * unit;
                p.area = juce::Rectangle<float> (px, (float) y, w, 198.f).toNearestInt();
                px += w + (float) gap;
                float cx = (float) p.area.getX() + 6.f; const float inner = ((float) p.area.getWidth() - 12.f) / (p.weight() - 12.f);
                for (size_t i = 0; i < p.items.size(); ++i)
                {
                    const float cw = p.size (i) * inner;
                    p.controls[i]->setBounds (juce::Rectangle<float> (cx, (float) y + 26.f, cw, 168.f).toNearestInt().reduced (1, 0));
                    cx += cw;
                }
            }
        }
        keys.setBounds (10, 680, W - 20, 92);
        keys.setKeyWidth ((float) (W - 20) / 50.f);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (tone::body);
        g.setGradientFill ({ juce::Colour (0xff3b3e44), 0, 0, tone::body, 0, 60, false }); g.fillRect (0, 0, W, 60);
        g.setColour (tone::text); g.setFont (juce::FontOptions (30.f, juce::Font::bold)); g.drawText ("ZEUS 8", 16, 6, 150, 34, juce::Justification::centredLeft);
        g.setColour (tone::dim); g.setFont (juce::FontOptions (12.f)); g.drawText (u8 ("sintetizador polifónico"), 17, 37, 160, 16, juce::Justification::centredLeft);
        const juce::Colour stripe[] = { tone::orange, tone::yellow, tone::green, tone::blue, tone::red };
        for (int i = 0; i < 5; ++i) { g.setColour (stripe[i]); g.fillRect (168 + i * 9, 14, 7, 32); }
        g.setColour (tone::dim); g.setFont (juce::FontOptions (12.f)); g.drawFittedText ("Capa que editas", 222, 13, 100, 34, juce::Justification::centredRight, 2);

        // Voces sonando y nivel
        const int on = proc.playing.load(), total = proc.globalValue (zeus::voices) > 0.5f ? 16 : 8;
        for (int i = 0; i < total; ++i) { g.setColour (i < on ? tone::red : juce::Colour (0xff4a2b28)); g.fillEllipse (1156.f + (float) (i % 8) * 18.f, total == 8 ? 18.f : 12.f + (float) (i / 8) * 13.f, 9.f, 9.f); }
        const float db = juce::Decibels::gainToDecibels (proc.meter.load(), -48.f);
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (1156.f, 40.f, 146.f, 7.f, 3.f);
        g.setColour (db > -1.5f ? tone::red : tone::green); g.fillRoundedRectangle (1156.f, 40.f, 146.f * juce::jlimit (0.f, 1.f, (db + 48.f) / 48.f), 7.f, 3.f);

        for (auto& p : panels)
        {
            const auto r = p.area.toFloat();
            g.setColour (tone::plate); g.fillRoundedRectangle (r, 5.f);
            g.setColour (p.colour); g.fillRoundedRectangle (r.withHeight (20.f), 4.f);
            g.setColour (juce::Colours::black); g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
            g.drawFittedText (u8 (p.title), p.area.withHeight (20).reduced (4, 0), juce::Justification::centred, 1, 0.7f);
        }
    }

    ZeusProcessor& proc;
    FlatButton upper { "Superior", tone::orange }, lower { "Inferior", tone::orange }, prev { "<", tone::orange }, next { ">", tone::orange }, sound { "", tone::cream }, menu { "Mis sonidos", tone::cream };

    struct Panel
    {
        Panel (const char* t, int r, juce::Colour c, std::vector<int> i, bool gl = false) : title (t), row (r), colour (c), items (std::move (i)), global (gl) {}
        const char* title; int row; juce::Colour colour; std::vector<int> items; bool global;
        std::vector<std::unique_ptr<Control>> controls;
        juce::Rectangle<int> area;
        float size (size_t i) const { return (global ? zeus::globalDefs[items[i]] : zeus::layerDefs[items[i]]).kind == 'c' ? 62.f : 50.f; }
        float weight() const { float w = 12.f; for (size_t i = 0; i < items.size(); ++i) w += size (i); return w; }
    };
    std::vector<Panel> panels;

private:
    FaderLook look;
    juce::MidiKeyboardComponent keys;
    std::unique_ptr<juce::FileChooser> chooser;
    int shown = 0, mode = 0;

    void timerCallback() override
    {
        if (shown != proc.panel || sound.getButtonText() != proc.names[proc.panel] || mode != juce::roundToInt (proc.globalValue (zeus::keyMode))) connectAll();
        repaint (1150, 0, W - 1150, 60);
    }
    void presetMenu()
    {
        juce::PopupMenu m, sub;
        m.setLookAndFeel (&look);
        juce::String family;
        for (int i = 0; i < zeus::kPresets; ++i)
        {
            const auto f = u8 (zeus::presets[i].family);
            if (f != family && family.isNotEmpty()) { m.addSubMenu (family, sub); sub = {}; }
            family = f;
            sub.addItem (i + 1, u8 (zeus::presets[i].name), true, i == proc.getCurrentProgram());
        }
        m.addSubMenu (family, sub);
        juce::Component::SafePointer<ZeusContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sound), [self] (int r) { if (self && r > 0) self->choose (r - 1); });
    }
    void soundMenu()
    {
        juce::PopupMenu m;
        m.setLookAndFeel (&look);
        m.addItem (1, "Guardar este sonido...");
        m.addItem (2, proc.panel == 0 ? "Copiar Superior a Inferior" : "Copiar Inferior a Superior");
        auto files = ZeusProcessor::userFolder().findChildFiles (juce::File::findFiles, false, "*.zeus8");
        files.sort();
        if (! files.isEmpty()) m.addSectionHeader ("Guardados");
        for (int i = 0; i < files.size(); ++i) m.addItem (10 + i, files[i].getFileNameWithoutExtension());
        juce::Component::SafePointer<ZeusContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menu), [self, files] (int r)
        {
            if (! self || r == 0) return;
            if (r == 1) self->save();
            else if (r == 2) { self->proc.copyLayer (self->proc.panel); self->refresh(); }
            else if (self->proc.loadSound (files[r - 10])) self->connectAll();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Zeus 8", u8 ("No pude abrir ese sonido: el archivo está dañado."));
        });
    }
    void save()
    {
        ZeusProcessor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Guardar este sonido", ZeusProcessor::userFolder().getChildFile ("Mi sonido.zeus8"), "*.zeus8");
        juce::Component::SafePointer<ZeusContent> self (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self] (const juce::FileChooser& c)
        {
            const auto f = c.getResult();
            if (! self || f == juce::File()) return;
            if (self->proc.saveSound (f.withFileExtension ("zeus8"))) self->refresh();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Zeus 8", u8 ("No pude guardar el sonido en esa carpeta."));
        });
    }
};

class ZeusEditor : public juce::AudioProcessorEditor
{
public:
    explicit ZeusEditor (ZeusProcessor& p) : AudioProcessorEditor (p), content (p)
    {
        setLookAndFeel (&look);
        addAndMakeVisible (content);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio ((double) ZeusContent::W / ZeusContent::H);
        setResizeLimits (792, 468, 2640, 1560);
        setSize (1188, 702);
    }
    ~ZeusEditor() override { setLookAndFeel (nullptr); }
    void resized() override { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ZeusContent::W)); content.setTopLeftPosition (0, 0); }
    FaderLook look;
    ZeusContent content;
};
