#pragma once
#include "Widgets.h"

// El bajo a escala: trastes, pastillas y mano en su sitio. Se arrastra la mano para elegir donde se toca.
class NeckView : public juce::Component
{
public:
    explicit NeckView (BajoProcessor& p) : proc (p) { setTitle (u8 ("Dónde tocas")); setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
    static constexpr float left = 60.f, right = 60.f, top = 30.f, bottom = 40.f;
    // Posicion en la ventana de un punto a tantos centimetros del puente
    float at (float cm) const { return (float) getWidth() - right - cm / sb::bodies[proc.bass()].scale * ((float) getWidth() - left - right); }
    float fret (int f) const { return at (sb::bodies[proc.bass()].scale * std::pow (2.f, -(float) f / 12.f)); }
    int lowest() const { return proc.value (sb::pStrings) > 0.5f || proc.bass() == 5 ? 0 : 1; }
    float stringY (int i) const { const int n = sb::kMaxStrings - lowest(); return top + ((float) (sb::kMaxStrings - 1 - i) + 0.5f) * ((float) getHeight() - top - bottom) / (float) n; }
    // Mismas cuentas que el motor
    float handCm() const
    {
        const int t = proc.technique.load(); const float w = proc.value (sb::pWhere);
        return sb::bodies[proc.bass()].scale * (t == sb::slap ? 0.29f + 0.05f * (w - 0.5f) : t == sb::mute ? 0.10f + 0.12f * w : 0.07f + 0.23f * w);
    }
    void paint (juce::Graphics& g) override
    {
        const int b = proc.bass(); const auto& s = styleOf (b); const auto& body = sb::bodies[b];
        const float h = (float) getHeight(), w = (float) getWidth(), neckTop = top - 8.f, neckBottom = h - bottom + 8.f;
        juce::Path clip; clip.addRoundedRectangle (getLocalBounds().toFloat(), 8.f); g.reduceClipRegion (clip);
        g.setColour (s.plate); g.fillAll();
        // Cuerpo
        const float bodyX = fret (17);
        g.setGradientFill ({ s.body, w - 150.f, h * 0.5f, s.edge, bodyX - 60.f, 0, true }); g.fillRoundedRectangle (bodyX, -20.f, w, h + 40.f, 46.f);
        // Mastil y trastes
        const juce::Colour wood = b == 1 || b == 2 ? juce::Colour (0xffc79a5e) : juce::Colour (0xff3b2519);
        const float neckEnd = fret (21);
        g.setGradientFill ({ wood.brighter (0.12f), 0, neckTop, wood.darker (0.25f), 0, neckBottom, false }); g.fillRect (left, neckTop, neckEnd - left, neckBottom - neckTop);
        g.setColour (juce::Colour (0xffe9e2d2)); g.fillRect (left - 5.f, neckTop, 6.f, neckBottom - neckTop);
        for (int f = 1; f <= 20; ++f)
        {
            g.setColour (body.fretless ? wood.contrasting (0.18f) : juce::Colour (0xffb9b6ae)); g.fillRect (fret (f) - 1.f, neckTop, body.fretless ? 1.f : 2.4f, neckBottom - neckTop);
            if (f == 3 || f == 5 || f == 7 || f == 9 || f == 12 || f == 15 || f == 17 || f == 19)
            {
                const float x = 0.5f * (fret (f) + fret (f - 1)), y = 0.5f * (neckTop + neckBottom), d = 8.f; g.setColour (wood.contrasting (0.55f).withAlpha (0.8f));
                for (float o : f == 12 ? std::vector<float> { -34.f, 34.f } : std::vector<float> { 0.f }) g.fillEllipse (x - d * 0.5f, y + o - d * 0.5f, d, d);
                g.setColour (s.dim); g.setFont (juce::FontOptions (11.f)); g.drawText (juce::String (f), juce::Rectangle<float> (x - 15.f, h - 25.f, 30.f, 16.f), juce::Justification::centred);
            }
        }
        // Pastillas: mas iluminada la que mas suena
        const float mix = proc.value (sb::pBlend); const bool single = body.near.lowStrings == body.far.lowStrings;
        for (int k = single ? 1 : 0; k < 2; ++k)
        {
            const auto& p = k == 0 ? body.near : body.far; const float heard = single ? 1.f : k == 0 ? std::cos (1.5708f * mix) : std::sin (1.5708f * mix);
            const float mid = 0.5f * (neckTop + neckBottom), wide = juce::jmax (13.f, at (0) - at (p.coilGap + p.width));
            auto cover = [&] (float cm, float y0, float y1) { const juce::Rectangle<float> r (at (cm) - wide * 0.5f, y0, wide, y1 - y0); g.setColour (juce::Colour (0xff101010)); g.fillRoundedRectangle (r, 4.f); g.setColour (s.accent.withAlpha (0.15f + 0.85f * heard)); g.drawRoundedRectangle (r.reduced (1.f), 4.f, 1.8f); };
            if (p.lowStrings != p.highStrings) { cover (p.lowStrings, mid + 2.f, neckBottom); cover (p.highStrings, neckTop, mid - 2.f); } else cover (p.lowStrings, neckTop, neckBottom);
        }
        // Puente
        g.setGradientFill ({ juce::Colour (0xffc9c6bd), at (0), 0, juce::Colour (0xff6f6c66), at (0) + 26.f, 0, false }); g.fillRoundedRectangle (at (0) - 2.f, neckTop, 26.f, neckBottom - neckTop, 3.f);
        // Cuerdas, dedos y mano
        for (int i = lowest(); i < sb::kMaxStrings; ++i)
        {
            const float y = stringY (i), shake = juce::jmin (1.f, 1.6f * proc.shakes[i].load()), size = 4.6f - 0.7f * (float) i; const int f = proc.frets[i].load();
            const float x0 = f > 0 ? fret (f) : left, x1 = at (0), wave = 9.f * std::sqrt (shake);
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (0.f, y + 2.f, x1, size);
            g.setColour (juce::Colour (0xffcfcac0)); g.fillRect (0.f, y - size * 0.5f, x0, size);
            if (wave > 0.25f)
            {
                juce::Path p; p.startNewSubPath (x0, y); p.quadraticTo (0.5f * (x0 + x1), y - 2.f * wave, x1, y); p.quadraticTo (0.5f * (x0 + x1), y + 2.f * wave, x0, y); p.closeSubPath();
                g.setColour (s.accent.withAlpha (0.35f)); g.fillPath (p); g.setColour (juce::Colour (0xffe8e2d4)); g.strokePath (p, juce::PathStrokeType (juce::jmax (1.f, size * 0.45f)));
            }
            else g.fillRect (x0, y - size * 0.5f, x1 - x0, size);
            if (f >= 0) { const float x = f == 0 ? left - 16.f : juce::jmax (fret (f) - 13.f, 0.5f * (fret (f) + fret (f - 1))); g.setColour (s.accent); g.fillEllipse (x - 9.f, y - 9.f, 18.f, 18.f); g.setColour (juce::Colours::black); g.setFont (juce::FontOptions (11.f, juce::Font::bold)); g.drawText (juce::String (f), juce::Rectangle<float> (x - 9.f, y - 9.f, 18.f, 18.f), juce::Justification::centred); }
        }
        const float hx = at (handCm()); static const char* what[] = { "DEDOS", "PULGAR Y PALMA", "SLAP" };
        g.setColour (s.accent.withAlpha (0.16f)); g.fillRoundedRectangle (hx - 14.f, neckTop, 28.f, neckBottom - neckTop, 12.f);
        g.setColour (s.accent); g.drawRoundedRectangle (hx - 14.f, neckTop, 28.f, neckBottom - neckTop, 12.f, 1.8f);
        g.setFont (juce::FontOptions (12.f, juce::Font::bold)); g.setColour (s.text); g.drawText (what[juce::jlimit (0, 2, proc.technique.load())], juce::Rectangle<float> (hx - 70.f, 3.f, 140.f, 16.f), juce::Justification::centred);
        g.setFont (juce::FontOptions (13.f)); g.drawText (u8 (body.help), juce::Rectangle<float> (left + 4.f, 2.f, 640.f, 18.f), juce::Justification::centredLeft);
    }
    void mouseDown (const juce::MouseEvent& e) override { proc.state.getParameter ("where")->beginChangeGesture(); mouseDrag (e); }
    void mouseUp (const juce::MouseEvent&) override { proc.state.getParameter ("where")->endChangeGesture(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float part = ((float) getWidth() - right - e.position.x) / ((float) getWidth() - left - right); const int t = proc.technique.load();
        proc.set (sb::pWhere, juce::jlimit (0.f, 1.f, t == sb::slap ? (part - 0.29f) / 0.05f + 0.5f : t == sb::mute ? (part - 0.10f) / 0.12f : (part - 0.07f) / 0.23f));
        repaint();
    }
private:
    BajoProcessor& proc;
};

// Teclado con las teclas que cambian la forma de tocar marcadas
class BassKeys : public juce::MidiKeyboardComponent
{
public:
    explicit BassKeys (juce::MidiKeyboardState& s) : MidiKeyboardComponent (s, horizontalKeyboard) { setAvailableRange (12, 84); setOctaveForMiddleC (4); }
    juce::String getWhiteNoteText (int n) override { return n == 12 ? "Dedos" : n == 14 ? "Mute" : n == 16 ? "Slap" : n == 17 ? u8 ("Tirón") : n == 19 ? "Fant." : n == 21 ? u8 ("Arm.") : MidiKeyboardComponent::getWhiteNoteText (n); }
    void drawWhiteNote (int n, juce::Graphics& g, juce::Rectangle<float> r, bool down, bool over, juce::Colour line, juce::Colour text) override
    {
        const bool key = n < 23;
        g.setColour (key ? juce::Colour (0xffe2c48f) : n < 28 ? juce::Colour (0xffc9c5bd) : juce::Colour (0xfff5f2ea)); g.fillRect (r);
        if (down || over) { g.setColour (findColour (down ? keyDownOverlayColourId : mouseOverKeyOverlayColourId)); g.fillRect (r); }
        g.setColour (line); g.fillRect (r.withWidth (1.f));
        const auto t = getWhiteNoteText (n);
        if (t.isNotEmpty()) { g.setColour (text); g.setFont (juce::FontOptions (key ? 9.5f : 10.5f, key ? juce::Font::bold : juce::Font::plain)); g.drawFittedText (t, r.toNearestInt().withTrimmedTop (juce::roundToInt (r.getHeight()) - 18), juce::Justification::centred, 1, 0.6f); }
    }
};

class BajoContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1320, H = 800;
    struct Item { int code; Control* control; float width; };
    struct Panel
    {
        juce::String title; int row; std::vector<Item> items; juce::Rectangle<int> area;
        float weight() const { float w = 12.f; for (auto& i : items) w += i.width; return w; }
    };

    explicit BajoContent (BajoProcessor& p) : proc (p), neck (p), keys (p.keyboard)
    {
        const auto basses = optionsOf (sb::defs[sb::pBass]), ways = optionsOf (sb::defs[sb::pTech]);
        for (int b = 0; b < sb::kBasses; ++b) { tabs.push_back (std::make_unique<FlatButton> (basses[b], styleOf (b).accent)); addAndMakeVisible (*tabs.back()); tabs.back()->setTooltip (u8 (sb::bodies[b].help)); tabs.back()->onClick = [this, b] { proc.set (sb::pBass, (float) b); build(); }; }
        for (int t = 0; t < sb::kTechniques; ++t) { ways_.push_back (std::make_unique<FlatButton> (ways[t].toUpperCase(), styleOf (0).accent)); addAndMakeVisible (*ways_.back()); ways_.back()->onClick = [this, t] { proc.setTechnique (t); refresh(); }; }
        for (auto* b : std::initializer_list<juce::Button*> { &prev, &next, &sound, &menu }) addAndMakeVisible (b);
        prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); }; sound.onClick = [this] { presetMenu(); }; menu.onClick = [this] { soundMenu(); };
        addAndMakeVisible (neck); addAndMakeVisible (keys);
        setSize (W, H);
        build();
        startTimerHz (30);
    }
    ~BajoContent() override { setLookAndFeel (nullptr); }

    void build()
    {
        using namespace sb;
        shown = proc.bass();
        look.use (shown); setLookAndFeel (&look);
        panels.clear(); controls.clear();
        add ("CÓMO SE TOCA", 0, { pWhere, pForce, pNail, pBuzz, pMute, pGhost, pPop, pHuman, pNoise });
        add ("MANO IZQUIERDA", 0, { pStrings, pHand, pLegato, pGlide, pRelease, pBend });
        add ("CUERDAS", 1, { pBright, pSustain, pFoam }); add ("PASTILLAS", 1, { pBlend, pTone }); add ("PREAMPLIFICADOR", 1, { pLow, pMid, pMidF, pHigh });
        add ("UAU", 1, { pWah, pWahSens, pWahRes }); add ("PEDALES", 1, { pComp, pDrive, pAmp }); add ("GENERAL", 1, { pLev, pVol, pTune });
        for (int b = 0; b < kBasses; ++b) tabs[(size_t) b]->setToggleState (b == shown, juce::dontSendNotification);
        for (auto& t : ways_) t->colour = styleOf (shown).accent;
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, styleOf (shown).accent.withAlpha (0.75f));
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, styleOf (shown).accent.withAlpha (0.25f));
        resized(); refresh();
    }
    void refresh()
    {
        way = proc.technique.load();
        for (int t = 0; t < sb::kTechniques; ++t) ways_[(size_t) t]->setToggleState (t == way, juce::dontSendNotification);
        sound.setButtonText (proc.name); repaint();
    }
    void step (int d) { proc.step (d); proc.updateHostDisplay(); after(); }
    void choose (int i) { proc.applyPreset (i); proc.updateHostDisplay(); after(); }
    void after() { proc.technique = juce::roundToInt (proc.value (sb::pTech)); if (proc.bass() != shown) build(); else refresh(); }

    void resized() override
    {
        int x = 190;
        for (auto& t : ways_) { t->setBounds (x, 11, 108, 38); x += 112; }
        prev.setBounds (548, 13, 34, 34); sound.setBounds (586, 13, 340, 34); next.setBounds (930, 13, 34, 34); menu.setBounds (976, 13, 130, 34);
        const float step = (float) (W - 48 + 5) / (float) tabs.size();
        for (size_t i = 0; i < tabs.size(); ++i) tabs[i]->setBounds (juce::Rectangle<float> (24.f + (float) i * step, 70.f, step - 5.f, 34.f).toNearestInt());
        neck.setBounds (24, 111, W - 48, 216);
        for (int r = 0; r < 2; ++r)
        {
            const int gap = 6, room = W - 48, y = 334 + r * 178; float need = 0; int count = 0;
            for (auto& p : panels) if (p.row == r) { need += p.weight(); ++count; }
            const float unit = (float) (room - gap * (count - 1)) / need; float px = 24.f;
            for (auto& p : panels) if (p.row == r)
            {
                const float w = p.weight() * unit; p.area = juce::Rectangle<float> (px, (float) y, w, 172.f).toNearestInt(); px += w + (float) gap;
                float cx = (float) p.area.getX() + 6.f; const float inner = ((float) p.area.getWidth() - 12.f) / (p.weight() - 12.f);
                for (auto& i : p.items) { const float cw = i.width * inner; i.control->setBounds (juce::Rectangle<float> (cx, (float) y + 28.f, cw, 140.f).toNearestInt().reduced (2, 0)); cx += cw; }
            }
        }
        keys.setBounds (24, 694, W - 48, 96); keys.setKeyWidth ((float) (W - 48) / 43.f);
    }
    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (shown);
        g.fillAll (s.back);
        g.setGradientFill ({ juce::Colour (0xff37312c), 0, 0, juce::Colour (0xff1d1a18), 0, 60, false }); g.fillRect (0, 0, W, 60);
        g.setColour (s.accent); g.fillRect (0, 58, W, 3);
        g.setColour (s.text); g.setFont (juce::FontOptions (24.f, juce::Font::bold)); g.drawText ("SUPER BAJO", 22, 7, 164, 28, juce::Justification::centredLeft);
        g.setColour (s.dim); g.setFont (juce::FontOptions (11.f)); g.drawText ("cuerdas simuladas, sin grabaciones", 23, 35, 166, 16, juce::Justification::centredLeft);
        const float db = juce::Decibels::gainToDecibels (proc.meter.load(), -48.f);
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (1124.f, 26.f, 172.f, 8.f, 3.f);
        g.setColour (db > -1.5f ? juce::Colour (0xffd9483b) : juce::Colour (0xff63b07a)); g.fillRoundedRectangle (1124.f, 26.f, 172.f * juce::jlimit (0.f, 1.f, (db + 48.f) / 48.f), 8.f, 3.f);
        for (auto& p : panels)
        {
            const auto r = p.area.toFloat();
            g.setColour (s.plate); g.fillRoundedRectangle (r, 6.f); g.setColour (s.line); g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
            g.setColour (s.accent); g.fillRect (r.getX() + 8.f, r.getY() + 22.f, r.getWidth() - 16.f, 2.f);
            g.setColour (s.text); g.setFont (juce::FontOptions (12.5f, juce::Font::bold)); g.drawFittedText (p.title, p.area.withHeight (22).reduced (4, 0), juce::Justification::centred, 1, 0.65f);
        }
    }

    BajoProcessor& proc;
    std::vector<std::unique_ptr<FlatButton>> tabs, ways_;
    FlatButton prev { "<", juce::Colours::grey }, next { ">", juce::Colours::grey }, sound { "", juce::Colours::grey }, menu { "Mis sonidos", juce::Colours::grey };
    NeckView neck;
    std::vector<Panel> panels;
    int shown = -1, way = -1;

private:
    BajoLook look;
    std::vector<std::unique_ptr<Control>> controls;
    BassKeys keys;
    std::unique_ptr<juce::FileChooser> chooser;
    bool quiet = false;
    float seen = -1;

    void add (const char* title, int row, std::vector<int> codes)
    {
        const auto& s = styleOf (shown);
        Panel p { u8 (title), row, {}, {} };
        for (int code : codes)
        {
            const auto& d = sb::defs[code];
            std::unique_ptr<Control> c;
            if (d.kind == 'c') c = std::make_unique<Choice> (d, s.accent, s); else c = std::make_unique<Dial> (d, s.accent, s, true);
            c->connect (proc.state, d.id); addAndMakeVisible (*c);
            p.items.push_back ({ code, c.get(), code == sb::pPop ? 92.f : 74.f });
            controls.push_back (std::move (c));
        }
        panels.push_back (std::move (p));
    }
    void timerCallback() override
    {
        if (proc.bass() != shown) build();
        else if (sound.getButtonText() != proc.name || proc.technique.load() != way) refresh();
        repaint (1118, 0, W - 1118, 57);
        // El mastil solo se redibuja si algo se mueve
        const bool still = proc.playing.load() == 0; const float now = proc.value (sb::pWhere) + 10.f * proc.value (sb::pBlend) + 100.f * proc.value (sb::pStrings);
        if (! still || ! quiet || now != seen) neck.repaint();
        quiet = still; seen = now;
    }
    void presetMenu()
    {
        juce::PopupMenu m, sub; m.setLookAndFeel (&look); juce::String family;
        for (int i = 0; i < sb::kPresets; ++i)
        {
            const auto f = u8 (sb::presets[i].family);
            if (f != family && family.isNotEmpty()) { m.addSubMenu (family, sub); sub = {}; }
            family = f; sub.addItem (i + 1, u8 (sb::presets[i].name), true, i == proc.chosen);
        }
        m.addSubMenu (family, sub);
        juce::Component::SafePointer<BajoContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sound), [self] (int r) { if (self && r > 0) self->choose (r - 1); });
    }
    void soundMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&look);
        m.addItem (1, "Guardar este sonido...");
        auto files = BajoProcessor::userFolder().findChildFiles (juce::File::findFiles, false, "*.superbajo"); files.sort();
        if (! files.isEmpty()) m.addSectionHeader ("Guardados");
        for (int i = 0; i < files.size(); ++i) m.addItem (10 + i, files[i].getFileNameWithoutExtension());
        juce::Component::SafePointer<BajoContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menu), [self, files] (int r)
        {
            if (! self || r == 0) return;
            if (r == 1) self->save();
            else if (self->proc.loadSound (files[r - 10])) self->after();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Super Bajo", u8 ("No pude abrir ese sonido: el archivo está dañado."));
        });
    }
    void save()
    {
        BajoProcessor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Guardar este sonido", BajoProcessor::userFolder().getChildFile ("Mi sonido.superbajo"), "*.superbajo");
        juce::Component::SafePointer<BajoContent> self (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self] (const juce::FileChooser& c)
        {
            const auto f = c.getResult();
            if (! self || f == juce::File()) return;
            if (self->proc.saveSound (f.withFileExtension ("superbajo"))) self->refresh();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Super Bajo", u8 ("No pude guardar el sonido en esa carpeta."));
        });
    }
};

class BajoEditor : public juce::AudioProcessorEditor
{
public:
    explicit BajoEditor (BajoProcessor& p) : AudioProcessorEditor (p), content (p)
    {
        addAndMakeVisible (content);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio ((double) BajoContent::W / BajoContent::H);
        setResizeLimits (792, 480, 2640, 1600);
        setSize (1188, 720);
    }
    void resized() override { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) BajoContent::W)); content.setTopLeftPosition (0, 0); }
    BajoContent content;
};
