#pragma once
#include "Widgets.h"

// Pantalla de la consola: el sonido, a que recuerda y la onda que esta sonando, a cuadritos
class ScreenView : public juce::Component
{
public:
    explicit ScreenView (RetroProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (proc.era()); const auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r, 8.f);
        const auto in = r.reduced (9.f); g.setColour (s.screen[0]); g.fillRect (in);
        const float dot = 4.f; const int cols = (int) (in.getWidth() / dot), rows = 20; const float top = in.getBottom() - (float) rows * dot - 6.f;
        g.setColour (s.screen[1]); for (int i = 0; i < cols; i += 2) g.fillRect (in.getX() + (float) i * dot, top + (float) rows * dot * 0.5f, dot - 1.f, dot - 1.f);
        // Empieza en una subida por cero, para que la onda no baile
        const int now = proc.scopeAt.load(); int start = now - 1100; float peak = 0.02f;
        auto at = [&] (int i) { return proc.scope[(size_t) i & 2047].load(); };
        for (int i = 0; i < 1024; ++i) peak = juce::jmax (peak, std::abs (at (now - 1 - i)));
        for (int i = 0; i < 500; ++i) if (at (start + i) <= 0.f && at (start + i + 1) > 0.f) { start += i; break; }
        int before = -1;
        for (int c = 0; c < cols; ++c)
        {
            const int y = juce::jlimit (0, rows - 1, juce::roundToInt ((0.5f - 0.46f * at (start + c * 5) / peak) * (float) rows)); const int from = before < 0 ? y : juce::jmin (y, before), to = before < 0 ? y : juce::jmax (y, before);
            for (int k = from; k <= to; ++k) { g.setColour (k == y ? s.screen[3] : s.screen[2]); g.fillRect (in.getX() + (float) c * dot, top + (float) k * dot, dot - 1.f, dot - 1.f); }
            before = y;
        }
        const auto text = in.reduced (10.f, 6.f).toNearestInt(); const auto mono = juce::Font::getDefaultMonospacedFontName();
        g.setColour (s.screen[3]); g.setFont (juce::FontOptions (mono, 17.f, juce::Font::bold)); g.drawFittedText (proc.name.toUpperCase(), text.withHeight (22), juce::Justification::centredLeft, 1, 0.6f);
        g.setColour (s.screen[2].brighter (0.25f)); g.setFont (juce::FontOptions (mono, 13.f, juce::Font::plain)); g.drawFittedText (u8 (sr::presets[proc.chosen].hint), text.withTrimmedTop (25).withHeight (36), juce::Justification::topLeft, 2, 0.75f);
    }
private:
    RetroProcessor& proc;
};

class RetroContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1320, H = 800;
    struct Item { int code; Control* control; float width; };
    struct Panel
    {
        juce::String title; int row; bool second; std::vector<Item> items; juce::Rectangle<int> area;
        float weight() const { float w = 12.f; for (auto& i : items) w += i.width; return w; }
    };

    explicit RetroContent (RetroProcessor& p) : proc (p), screen (p), keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        const auto eras = optionsOf (sr::defs[sr::pEra]);
        for (int e = 0; e < sr::kEras; ++e) { tabs.push_back (std::make_unique<FlatButton> (eras[e], styleOf (e).accent)); addAndMakeVisible (*tabs.back()); tabs.back()->setTooltip (u8 (sr::eras[e].help)); tabs.back()->onClick = [this, e] { if (e != proc.era()) choose (sr::firstOf (e)); else refresh(); }; }
        for (auto* b : std::initializer_list<juce::Button*> { &prev, &next, &sound, &menu }) addAndMakeVisible (b);
        prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); }; sound.onClick = [this] { presetMenu(); }; menu.onClick = [this] { soundMenu(); };
        keys.setAvailableRange (24, 108); keys.setOctaveForMiddleC (4);
        addAndMakeVisible (screen); addAndMakeVisible (keys);
        setSize (W, H);
        build();
        startTimerHz (30);
    }
    ~RetroContent() override { setLookAndFeel (nullptr); }

    // El panel de la fuente solo ensena los mandos que sirven para ella
    void build()
    {
        using namespace sr;
        shown = proc.era(); source = proc.source();
        look.use (shown); setLookAndFeel (&look);
        panels.clear(); controls.clear();
        std::vector<int> from { pSrc };
        switch (source)
        {
            case srcPulse: from.insert (from.end(), { pDuty, pDutyMove }); break;
            case srcWave:  from.push_back (pWave); break;
            case srcNoise: from.push_back (pNoise); break;
            case srcFm:    for (int i = pAlg; i <= pD4; ++i) from.push_back (i); break;
            case srcInst:  from.push_back (pInst); break;
            default: break;
        }
        add ("FUENTE", 0, false, from);
        if (source != srcDrums) add ("SEGUNDO CANAL", source == srcFm ? 1 : 0, true, { pLayer, pLayerVol, pDetune });
        add ("ARPEGIO Y BARRIDO", 1, false, { pArp, pArpHz, pSweep, pSweepT, pGlide }); add ("VIBRATO", 1, true, { pVib, pVibHz, pVibWait });
        add ("ENVOLVENTE", 1, false, { pA, pD, pS, pR, pSteps }); add ("FILTRO", 1, true, { pCut, pRes, pFenv });
        add ("CONSOLA", 2, false, { pEra, pGrain, pColor, pSpeaker, pWear }); add ("ECO Y SALA", 2, true, { pEcho, pEchoT, pEchoF, pRoom, pWide });
        add ("TECLAS", 2, false, { pKeys, pVel, pBend }); add ("GENERAL", 2, true, { pLev, pVol, pTune });
        for (int e = 0; e < kEras; ++e) tabs[(size_t) e]->setToggleState (e == shown, juce::dontSendNotification);
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, styleOf (shown).accent.withAlpha (0.8f));
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, styleOf (shown).accent.withAlpha (0.25f));
        resized(); refresh();
    }
    void refresh() { sound.setButtonText (proc.name); repaint(); }
    void step (int d) { proc.step (d); proc.updateHostDisplay(); after(); }
    void choose (int i) { proc.applyPreset (i); proc.updateHostDisplay(); after(); }
    void after() { if (proc.era() != shown || proc.source() != source) build(); else refresh(); }

    void resized() override
    {
        prev.setBounds (548, 13, 34, 34); sound.setBounds (586, 13, 340, 34); next.setBounds (930, 13, 34, 34); menu.setBounds (976, 13, 130, 34);
        const float step = (float) (W - 48 + 5) / (float) tabs.size();
        for (size_t i = 0; i < tabs.size(); ++i) tabs[i]->setBounds (juce::Rectangle<float> (24.f + (float) i * step, 68.f, step - 5.f, 34.f).toNearestInt());
        const int high = 189; screen.setBounds (24, 109, source == sr::srcFm ? 330 : 520, high);
        for (int r = 0; r < 3; ++r)
        {
            const int gap = 6, x0 = r == 0 ? screen.getRight() + gap : 24, room = W - 24 - x0, y = 109 + r * (high + 6); float need = 0; int count = 0;
            for (auto& p : panels) if (p.row == r) { need += p.weight(); ++count; }
            if (count == 0) continue;
            const float unit = (float) (room - gap * (count - 1)) / need; float px = (float) x0;
            for (auto& p : panels) if (p.row == r)
            {
                const float w = p.weight() * unit; p.area = juce::Rectangle<float> (px, (float) y, w, (float) high).toNearestInt(); px += w + (float) gap;
                float cx = (float) p.area.getX() + 6.f; const float inner = ((float) p.area.getWidth() - 12.f) / (p.weight() - 12.f);
                for (auto& i : p.items) { const float cw = i.width * inner; i.control->setBounds (juce::Rectangle<float> (cx, (float) y + 24.f, cw, (float) high - 28.f).toNearestInt().reduced (2, 0)); cx += cw; }
            }
        }
        keys.setBounds (24, 698, W - 48, 92); keys.setKeyWidth ((float) (W - 48) / 50.f);
    }
    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (shown);
        g.setGradientFill ({ s.back.brighter (0.08f), 0, 60, s.back.darker (0.12f), 0, (float) H, false }); g.fillAll();
        g.setColour (juce::Colour (0xff1c1c20)); g.fillRect (0, 0, W, 60);
        for (int i = 0; i < 4; ++i) { g.setColour (s.screen[i]); g.fillRect (W * i / 4, 57, W / 4, 4); }
        g.setColour (juce::Colour (0xfff2f0ea)); g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 27.f, juce::Font::bold)); g.drawText ("RETRO LOKI", 22, 6, 240, 30, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xffa6a4a0)); g.setFont (juce::FontOptions (11.5f)); g.drawFittedText (u8 (sr::eras[shown].help), 23, 36, 515, 17, juce::Justification::centredLeft, 1, 0.75f);
        const float db = juce::Decibels::gainToDecibels (proc.meter.load(), -48.f); const int lit = juce::roundToInt (20.f * juce::jlimit (0.f, 1.f, (db + 48.f) / 48.f));
        for (int i = 0; i < 20; ++i) { g.setColour (i >= lit ? juce::Colour (0xff3a3a40) : i > 18 ? juce::Colour (0xffd9483b) : i > 14 ? juce::Colour (0xffe0b04a) : juce::Colour (0xff63b07a)); g.fillRect (1126 + i * 8, 24, 6, 12); }
        for (auto& p : panels)
        {
            const auto r = p.area.toFloat(); const auto c = p.second ? s.second : s.accent;
            g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (r.translated (0, 2.f), 5.f);
            g.setColour (s.plate); g.fillRoundedRectangle (r, 5.f); g.setColour (c); g.fillRect (r.getX() + 8.f, r.getY() + 19.f, r.getWidth() - 16.f, 2.f);
            g.setColour (s.text); g.setFont (juce::FontOptions (12.5f, juce::Font::bold)); g.drawFittedText (p.title, p.area.withHeight (20).reduced (4, 0), juce::Justification::centred, 1, 0.65f);
        }
    }

    RetroProcessor& proc;
    std::vector<std::unique_ptr<FlatButton>> tabs;
    FlatButton prev { "<", juce::Colours::grey }, next { ">", juce::Colours::grey }, sound { "", juce::Colours::grey }, menu { "Mis sonidos", juce::Colours::grey };
    ScreenView screen;
    std::vector<Panel> panels;
    int shown = -1, source = -1;

private:
    RetroLook look;
    std::vector<std::unique_ptr<Control>> controls;
    juce::MidiKeyboardComponent keys;
    std::unique_ptr<juce::FileChooser> chooser;

    void add (const char* title, int row, bool second, std::vector<int> codes)
    {
        const auto& s = styleOf (shown); const auto colour = second ? s.second : s.accent;
        Panel p { u8 (title), row, second, {}, {} };
        for (int code : codes)
        {
            const auto& d = sr::defs[code]; std::unique_ptr<Control> c; float width = 66.f;
            if (d.kind == 'c') { auto k = std::make_unique<Choice> (d, colour, s); width = k->columns() > 1 ? 80.f * (float) k->columns() : 78.f; c = std::move (k); } else c = std::make_unique<Dial> (d, colour, s, true);
            c->connect (proc.state, d.id); addAndMakeVisible (*c);
            p.items.push_back ({ code, c.get(), width }); controls.push_back (std::move (c));
        }
        panels.push_back (std::move (p));
    }
    void timerCallback() override
    {
        if (proc.era() != shown || proc.source() != source) build();
        else if (sound.getButtonText() != proc.name) refresh();
        repaint (1118, 0, W - 1118, 57);
        const bool loud = proc.meter.load() > 1e-4f; if (loud || moving) screen.repaint();
        moving = loud;
    }
    bool moving = true;
    void presetMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&look); const auto eras = optionsOf (sr::defs[sr::pEra]);
        for (int e = 0; e < sr::kEras; ++e)
        {
            juce::PopupMenu sub; juce::String family;
            for (int i = 0; i < sr::kPresets; ++i) if (sr::presets[i].era == e)
            {
                if (u8 (sr::presets[i].family) != family) { family = u8 (sr::presets[i].family); sub.addSectionHeader (family); }
                sub.addItem (i + 1, u8 (sr::presets[i].name), true, i == proc.chosen);
            }
            m.addSubMenu (eras[e], sub, true, nullptr, e == shown);
        }
        juce::Component::SafePointer<RetroContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sound), [self] (int r) { if (self && r > 0) self->choose (r - 1); });
    }
    void soundMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&look);
        m.addItem (1, "Guardar este sonido...");
        auto files = RetroProcessor::userFolder().findChildFiles (juce::File::findFiles, false, "*.superretro"); files.sort();
        if (! files.isEmpty()) m.addSectionHeader ("Guardados");
        for (int i = 0; i < files.size(); ++i) m.addItem (10 + i, files[i].getFileNameWithoutExtension());
        juce::Component::SafePointer<RetroContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menu), [self, files] (int r)
        {
            if (! self || r == 0) return;
            if (r == 1) self->save();
            else if (self->proc.loadSound (files[r - 10])) self->after();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Retro Loki", u8 ("No pude abrir ese sonido: el archivo está dañado."));
        });
    }
    void save()
    {
        RetroProcessor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Guardar este sonido", RetroProcessor::userFolder().getChildFile ("Mi sonido.superretro"), "*.superretro");
        juce::Component::SafePointer<RetroContent> self (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self] (const juce::FileChooser& c)
        {
            const auto f = c.getResult();
            if (! self || f == juce::File()) return;
            if (self->proc.saveSound (f.withFileExtension ("superretro"))) self->refresh();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Retro Loki", u8 ("No pude guardar el sonido en esa carpeta."));
        });
    }
};

class RetroEditor : public juce::AudioProcessorEditor
{
public:
    explicit RetroEditor (RetroProcessor& p) : AudioProcessorEditor (p), content (p)
    {
        addAndMakeVisible (content);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio ((double) RetroContent::W / RetroContent::H);
        setResizeLimits (792, 480, 2640, 1600);
        setSize (1188, 720);
    }
    void resized() override { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) RetroContent::W)); content.setTopLeftPosition (0, 0); }
    RetroContent content;
};
