#pragma once
#include "Widgets.h"

// La guitarra a escala: trastes, pastillas, boca y mano en su sitio. Se arrastra la mano para elegir donde se toca.
class NeckView : public juce::Component
{
public:
    explicit NeckView (ApoloProcessor& p) : proc (p) { setTitle (u8 ("Dónde tocas")); setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); }
    static constexpr float left = 60.f, right = 60.f, top = 30.f, bottom = 32.f;
    const ap::Body& body() const { return ap::bodies[proc.guitar()]; }
    // Posicion en la ventana de un punto a tantos centimetros del puente
    float at (float cm) const { return (float) getWidth() - right - cm / body().scale * ((float) getWidth() - left - right); }
    float fret (int f) const { return at (body().scale * std::pow (2.f, -(float) f / 12.f)); }
    float stringY (int i) const { return top + ((float) (ap::kCourses - 1 - i) + 0.5f) * ((float) getHeight() - top - bottom) / (float) ap::kCourses; }
    // Mismas cuentas que el motor
    float handCm() const { const float w = proc.value (ap::pWhere); return body().scale * (proc.technique.load() == ap::mute ? 0.06f + 0.12f * w : 0.05f + 0.25f * w); }
    void paint (juce::Graphics& g) override
    {
        const int b = proc.guitar(); const auto& s = styleOf (b); const auto& shape = body(); const bool acoustic = shape.pickups == 0, nylon = b == 11 || b == 12;
        const float h = (float) getHeight(), w = (float) getWidth(), neckTop = top - 5.f, neckBottom = h - bottom + 5.f, middle = 0.5f * (neckTop + neckBottom);
        juce::Path clip; clip.addRoundedRectangle (getLocalBounds().toFloat(), 8.f); g.reduceClipRegion (clip);
        g.setColour (s.plate); g.fillAll();
        const float bodyX = fret (acoustic ? 14 : 18);
        g.setGradientFill ({ s.body, w - 170.f, h * 0.5f, s.edge, bodyX - 60.f, 0, true }); g.fillRoundedRectangle (bodyX, -20.f, w, h + 40.f, 46.f);
        if (acoustic)
        {
            // La boca, o el plato de metal de la resonadora
            const float x = at (shape.scale * 0.235f), r = 0.62f * h; const auto ring = juce::Rectangle<float> (2.f * r, 2.f * r).withCentre ({ x, middle });
            if (b == 13) { g.setGradientFill ({ juce::Colour (0xffe4e9ee), x - r, middle - r, juce::Colour (0xff66707a), x + r, middle + r, false }); g.fillEllipse (ring.translated (60.f, 0)); g.setColour (juce::Colour (0x55000000)); for (float k : { 0.86f, 0.6f, 0.3f }) g.drawEllipse (ring.translated (60.f, 0).withSizeKeepingCentre (2.f * r * k, 2.f * r * k), 2.f); }
            else { g.setColour (s.edge); g.fillEllipse (ring); g.setColour (s.accent.withAlpha (0.8f)); g.drawEllipse (ring.reduced (4.f), 2.f); g.setColour (juce::Colour (0xff0d0806)); g.fillEllipse (ring.reduced (13.f)); }
        }
        // Mastil y trastes
        const juce::Colour wood = b == 0 || b == 1 ? juce::Colour (0xffcfa366) : juce::Colour (0xff3b2519);
        const float neckEnd = fret (acoustic ? 19 : 22);
        g.setGradientFill ({ wood.brighter (0.12f), 0, neckTop, wood.darker (0.25f), 0, neckBottom, false }); g.fillRect (left, neckTop, neckEnd - left, neckBottom - neckTop);
        g.setColour (juce::Colour (0xffe9e2d2)); g.fillRect (left - 5.f, neckTop, 6.f, neckBottom - neckTop);
        for (int f = 1; f <= (acoustic ? 19 : 21); ++f)
        {
            g.setColour (juce::Colour (0xffb9b6ae)); g.fillRect (fret (f) - 1.f, neckTop, 2.2f, neckBottom - neckTop);
            if (f == 3 || f == 5 || f == 7 || f == 9 || f == 12 || f == 15 || f == 17 || f == 19)
            {
                const float x = 0.5f * (fret (f) + fret (f - 1)), d = 8.f; g.setColour (wood.contrasting (0.55f).withAlpha (0.8f));
                if (! nylon) for (float o : f == 12 ? std::vector<float> { -28.f, 28.f } : std::vector<float> { 0.f }) g.fillEllipse (x - d * 0.5f, middle + o - d * 0.5f, d, d);
                g.setColour (s.dim); g.setFont (juce::FontOptions (11.f)); g.drawText (juce::String (f), juce::Rectangle<float> (x - 15.f, h - 21.f, 30.f, 16.f), juce::Justification::centred);
            }
        }
        // Pastillas: mas iluminada la que mas suena
        const float place = proc.value (ap::pBlend) * (float) (shape.pickups - 1);
        for (int k = 0; k < shape.pickups; ++k)
        {
            const auto& c = shape.coil[k]; const float far = std::abs (place - (float) k), heard = shape.pickups == 1 ? 1.f : far < 1.f ? std::cos (1.5708f * far) : 0.f;
            const float wide = juce::jmax (15.f, at (0) - at (c.gap * 2.f + c.width)), slant = 0.5f * (at (c.high) - at (c.low)), x = at (0.5f * (c.low + c.high));
            juce::Path q; q.addRoundedRectangle (x - wide * 0.5f, neckTop - 3.f, wide, neckBottom - neckTop + 6.f, 5.f); q.applyTransform (juce::AffineTransform::shear (-2.f * slant / (neckBottom - neckTop), 0.f).translated (2.f * slant / (neckBottom - neckTop) * middle, 0.f));
            g.setColour (juce::Colour (0xff101010)); g.fillPath (q); g.setColour (s.accent.withAlpha (0.15f + 0.85f * heard)); g.strokePath (q, juce::PathStrokeType (1.8f));
        }
        // Puente
        g.setGradientFill (acoustic ? juce::ColourGradient { juce::Colour (0xff4a2c1c), at (0), 0, juce::Colour (0xff1e110a), at (0) + 30.f, 0, false } : juce::ColourGradient { juce::Colour (0xffc9c6bd), at (0), 0, juce::Colour (0xff6f6c66), at (0) + 26.f, 0, false }); g.fillRoundedRectangle (at (0) - 2.f, neckTop - 4.f, 28.f, neckBottom - neckTop + 8.f, 3.f);
        // Cuerdas, dedos y mano
        for (int i = 0; i < ap::kCourses; ++i)
        {
            const float y = stringY (i), shake = juce::jmin (1.f, 1.6f * proc.shakes[i].load()), size = nylon && i > 2 ? 2.4f : 3.6f - 0.5f * (float) i; const int f = proc.frets[i].load();
            const float x0 = f > 0 ? fret (f) : left, x1 = at (0), wave = 7.f * std::sqrt (shake); const auto metal = nylon && i > 2 ? juce::Colour (0xffe9dfc6) : juce::Colour (0xffcfcac0);
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (0.f, y + 2.f, x1, size);
            g.setColour (metal); g.fillRect (0.f, y - size * 0.5f, x0, size);
            if (shape.twelve) g.fillRect (0.f, y + 5.f, x1, 1.3f);
            if (wave > 0.25f)
            {
                juce::Path q; q.startNewSubPath (x0, y); q.quadraticTo (0.5f * (x0 + x1), y - 2.f * wave, x1, y); q.quadraticTo (0.5f * (x0 + x1), y + 2.f * wave, x0, y); q.closeSubPath();
                g.setColour (s.accent.withAlpha (0.35f)); g.fillPath (q); g.setColour (juce::Colour (0xffe8e2d4)); g.strokePath (q, juce::PathStrokeType (juce::jmax (1.f, size * 0.45f)));
            }
            else g.fillRect (x0, y - size * 0.5f, x1 - x0, size);
            if (f >= 0) { const float x = f == 0 ? left - 16.f : juce::jmax (fret (f) - 12.f, 0.5f * (fret (f) + fret (f - 1))); g.setColour (s.accent); g.fillEllipse (x - 9.f, y - 9.f, 18.f, 18.f); g.setColour (juce::Colours::black); g.setFont (juce::FontOptions (11.f, juce::Font::bold)); g.drawText (juce::String (f), juce::Rectangle<float> (x - 9.f, y - 9.f, 18.f, 18.f), juce::Justification::centred); }
        }
        const float hx = at (handCm()); static const char* what[] = { "PÚA", "DEDOS", "PALM MUTE", "ARMÓNICOS", "SLIDE" };
        g.setColour (s.accent.withAlpha (0.18f)); g.fillRoundedRectangle (hx - 14.f, neckTop, 28.f, neckBottom - neckTop, 12.f);
        g.setColour (s.accent); g.drawRoundedRectangle (hx - 14.f, neckTop, 28.f, neckBottom - neckTop, 12.f, 1.8f);
        g.setFont (juce::FontOptions (12.f, juce::Font::bold)); g.setColour (s.text); g.drawText (u8 (what[juce::jlimit (0, 4, proc.technique.load())]), juce::Rectangle<float> (hx - 70.f, 4.f, 140.f, 16.f), juce::Justification::centred);
        g.setFont (juce::FontOptions (13.f)); g.drawText (u8 (shape.help), juce::Rectangle<float> (left + 4.f, 3.f, 760.f, 18.f), juce::Justification::centredLeft);
    }
    void mouseDown (const juce::MouseEvent& e) override { proc.state.getParameter ("where")->beginChangeGesture(); mouseDrag (e); }
    void mouseUp (const juce::MouseEvent&) override { proc.state.getParameter ("where")->endChangeGesture(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float part = ((float) getWidth() - right - e.position.x) / ((float) getWidth() - left - right);
        proc.set (ap::pWhere, juce::jlimit (0.f, 1.f, proc.technique.load() == ap::mute ? (part - 0.06f) / 0.12f : (part - 0.05f) / 0.25f));
        repaint();
    }
private:
    ApoloProcessor& proc;
};

// El ritmo elegido, con sus golpes dibujados y una luz en el que suena. Al pulsarlo sale la lista.
class RhythmView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit RhythmView (ApoloProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip (u8 ("Elige el ritmo. Mantén un acorde y la mano lo toca al tempo de tu programa")); }
    std::function<void()> onClick;
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (proc.guitar()); const int i = juce::jlimit (0, ap::kPatterns - 1, proc.pattern.load()); const auto& p = ap::patterns[i]; const auto name = optionsOf (ap::defs[ap::pPlay])[i];
        g.setColour (juce::Colour (0xff2b2724)); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.f), 4.f);
        g.setColour (s.text); g.setFont (juce::FontOptions (13.f, juce::Font::bold)); g.drawFittedText (name, 10, 0, 172, getHeight(), juce::Justification::centredLeft, 2, 0.7f);
        juce::Path tip; const float tx = (float) getWidth() - 14.f, ty = (float) getHeight() * 0.5f; tip.addTriangle (tx - 5.f, ty - 3.f, tx + 5.f, ty - 3.f, tx, ty + 4.f); g.setColour (s.dim); g.fillPath (tip);
        const int n = p.perBeat == 0 ? 0 : (int) std::strlen (p.steps); if (n == 0) return;
        const float x0 = 186.f, w = ((float) getWidth() - 28.f - x0) / (float) n, mid = (float) getHeight() * 0.5f; const bool live = proc.playing.load() > 0;
        for (int k = 0; k < n; ++k)
        {
            const char c = p.steps[k]; const float x = x0 + ((float) k + 0.5f) * w; const bool here = live && k == proc.step_.load();
            if (here) { g.setColour (s.accent.withAlpha (0.35f)); g.fillRoundedRectangle (x - w * 0.5f, 4.f, w, (float) getHeight() - 8.f, 2.f); }
            g.setColour (here ? juce::Colours::white : s.accent); const float strong = std::isupper ((unsigned char) c) != 0 ? 9.f : 6.f;
            auto arrow = [&] (bool up) { juce::Path a; const float d = up ? -1.f : 1.f; a.addArrow ({ x, mid - d * strong, x, mid + d * strong }, 1.8f, 7.f, 6.f); g.fillPath (a); };
            auto dot = [&] (float y, float r) { g.fillEllipse (x - r, y - r, 2.f * r, 2.f * r); };
            if (c == 'D' || c == 'd' || c == 'R') arrow (false); else if (c == 'U' || c == 'u') arrow (true);
            else if (c == 'x' || c == 'y') { g.drawLine (x - 3.f, mid - 3.f, x + 3.f, mid + 3.f, 1.6f); g.drawLine (x - 3.f, mid + 3.f, x + 3.f, mid - 3.f, 1.6f); }
            else if (c == 'm') g.fillRect (x - 2.f, mid - 4.f, 4.f, 8.f);
            else if (c == 'b') dot (mid + 9.f, 2.6f); else if (c == 'a') dot (mid + 5.f, 2.6f); else if (c >= '1' && c <= '4') dot (mid - 12.f + 4.f * (float) (c - '0'), 2.6f);
            else if (c == 'P') { dot (mid + 9.f, 2.6f); dot (mid - 8.f, 2.6f); } else if (c == 'Q' || c == 'Z') { if (c == 'Q') dot (mid + 9.f, 2.6f); for (int q = 0; q < 3; ++q) dot (mid - 8.f + 4.5f * (float) q, 2.f); }
            else { g.setColour (s.line); dot (mid, 1.2f); }
        }
    }
private:
    ApoloProcessor& proc;
};

// Teclado con las teclas que cambian la forma de tocar marcadas
class GuitarKeys : public juce::MidiKeyboardComponent
{
public:
    explicit GuitarKeys (juce::MidiKeyboardState& s) : MidiKeyboardComponent (s, horizontalKeyboard) { setAvailableRange (12, 96); setOctaveForMiddleC (4); }
    juce::String getWhiteNoteText (int n) override { return n == 12 ? u8 ("Púa") : n == 14 ? "Dedos" : n == 16 ? "Palm" : n == 17 ? u8 ("Arm.") : n == 19 ? "Slide" : n == 24 ? "Notas" : n == 26 ? "Rasg." : n == 28 ? "Arp." : n == 29 ? "Funk" : n == 31 ? "Quint." : MidiKeyboardComponent::getWhiteNoteText (n); }
    void drawWhiteNote (int n, juce::Graphics& g, juce::Rectangle<float> r, bool down, bool over, juce::Colour line, juce::Colour text) override
    {
        const bool key = n < 20 || (n >= 24 && n < 32);
        g.setColour (key ? juce::Colour (0xffe2c48f) : n < 40 ? juce::Colour (0xffc9c5bd) : juce::Colour (0xfff5f2ea)); g.fillRect (r);
        if (down || over) { g.setColour (findColour (down ? keyDownOverlayColourId : mouseOverKeyOverlayColourId)); g.fillRect (r); }
        g.setColour (line); g.fillRect (r.withWidth (1.f));
        const auto t = getWhiteNoteText (n);
        if (t.isNotEmpty()) { g.setColour (text); g.setFont (juce::FontOptions (key ? 9.5f : 10.5f, key ? juce::Font::bold : juce::Font::plain)); g.drawFittedText (t, r.toNearestInt().withTrimmedTop (juce::roundToInt (r.getHeight()) - 18), juce::Justification::centred, 1, 0.6f); }
    }
};

class ApoloContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1320, H = 736;
    struct Item { int code; Control* control; float width; };
    struct Panel
    {
        juce::String title; int row; std::vector<Item> items; juce::Rectangle<int> area;
        float weight() const { float w = 12.f; for (auto& i : items) w += i.width; return w; }
    };

    explicit ApoloContent (ApoloProcessor& p) : proc (p), neck (p), rhythm (p), keys (p.keyboard)
    {
        const auto guitars = optionsOf (ap::defs[ap::pGuitar]), ways = optionsOf (ap::defs[ap::pTech]);
        for (int b = 0; b < ap::kGuitars; ++b) { tabs.push_back (std::make_unique<FlatButton> (guitars[b], styleOf (b).accent)); addAndMakeVisible (*tabs.back()); tabs.back()->setTooltip (u8 (ap::bodies[b].help)); tabs.back()->onClick = [this, b] { proc.set (ap::pGuitar, (float) b); build(); }; }
        for (int t = 0; t < ap::kTechniques; ++t) { ways_.push_back (std::make_unique<FlatButton> (ways[t].toUpperCase(), styleOf (0).accent)); addAndMakeVisible (*ways_.back()); ways_.back()->onClick = [this, t] { proc.setTechnique (t); refresh(); }; }
        static const char* modes[] = { "NOTAS", "RASGUEO", "ARPEGIO", "FUNK", "QUINTAS" }; static const char* helps[] = { "Cada tecla es una nota", "Mantén un acorde y la mano lo rasguea", "Mantén un acorde y toca sus cuerdas una a una", "Golpes cortos y cuerdas apagadas en las cuatro finas", "Acordes de dos notas para distorsión: basta una tecla" };
        for (int m = 0; m < 5; ++m) { modes_.push_back (std::make_unique<FlatButton> (modes[m], styleOf (0).accent)); addAndMakeVisible (*modes_.back()); modes_.back()->setTooltip (u8 (helps[m])); modes_.back()->onClick = [this, m] { if (ap::patterns[proc.pattern.load()].mode != m) proc.setPattern (ap::Player::patternFor (m)); refresh(); }; }
        static const char* pages[] = { "MANOS", "SONIDO", "PEDALES Y AMPLI" };
        for (int m = 0; m < 3; ++m) { pages_.push_back (std::make_unique<FlatButton> (pages[m], styleOf (0).accent)); addAndMakeVisible (*pages_.back()); pages_.back()->onClick = [this, m] { page = m; build(); }; }
        rhythm.onClick = [this] { rhythmMenu(); }; addAndMakeVisible (rhythm);
        for (auto* b : std::initializer_list<juce::Button*> { &prev, &next, &sound, &menu }) addAndMakeVisible (b);
        prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); }; sound.onClick = [this] { presetMenu(); }; menu.onClick = [this] { soundMenu(); };
        addAndMakeVisible (neck); addAndMakeVisible (keys);
        setSize (W, H);
        build();
        startTimerHz (30);
    }
    ~ApoloContent() override { setLookAndFeel (nullptr); }

    void build()
    {
        shown = proc.guitar();
        look.use (shown); setLookAndFeel (&look);
        panels.clear(); controls.clear();
        if (page == 0) { add ("LA MANO QUE TOCA", 0, { ap::pWhere, ap::pForce, ap::pPick, ap::pBuzz, ap::pMute, ap::pHuman, ap::pNoise }); add ("MANO IZQUIERDA", 0, { ap::pTuning, ap::pHand, ap::pLegato, ap::pGlide, ap::pRelease, ap::pBend }); add ("RITMO", 0, { ap::pChord, ap::pStrum, ap::pGate, ap::pSwing }); }
        else if (page == 1)
        {
            const auto& body = ap::bodies[shown]; std::vector<int> own { ap::pBright, ap::pSustain };
            if (body.pickups > 1) own.push_back (ap::pBlend); if (body.pickups > 0) own.push_back (ap::pTone); if (body.wood[0][0] > 0.f) own.push_back (ap::pBody);
            add ("GUITARRA", 0, own); add ("ECUALIZADOR", 0, { ap::pLow, ap::pMid, ap::pMidF, ap::pHigh }); add ("GENERAL", 0, { ap::pLev, ap::pVol, ap::pTune });
        }
        else { add ("PEDALES", 0, { ap::pComp, ap::pWah, ap::pDriveT, ap::pDrive }); add ("AMPLIFICADOR", 0, { ap::pAmpT, ap::pAmp }); add ("MOVIMIENTO", 0, { ap::pModT, ap::pMod }); add ("ECO", 0, { ap::pEchoT, ap::pEcho }); add ("ESPACIO", 0, { ap::pRoomT, ap::pRoom }); }
        for (int m = 0; m < 3; ++m) { pages_[(size_t) m]->setToggleState (m == page, juce::dontSendNotification); pages_[(size_t) m]->colour = styleOf (shown).accent; }
        for (auto& t : modes_) t->colour = styleOf (shown).accent;
        for (int b = 0; b < ap::kGuitars; ++b) tabs[(size_t) b]->setToggleState (b == shown, juce::dontSendNotification);
        for (auto& t : ways_) t->colour = styleOf (shown).accent;
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, styleOf (shown).accent.withAlpha (0.75f));
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, styleOf (shown).accent.withAlpha (0.25f));
        resized(); refresh();
    }
    void refresh()
    {
        way = proc.technique.load(); way2 = proc.pattern.load();
        for (int m = 0; m < 5; ++m) modes_[(size_t) m]->setToggleState (m == ap::patterns[way2].mode, juce::dontSendNotification);
        for (int t = 0; t < ap::kTechniques; ++t) ways_[(size_t) t]->setToggleState (t == way, juce::dontSendNotification);
        sound.setButtonText (proc.name); repaint();
    }
    void step (int d) { proc.step (d); proc.updateHostDisplay(); after(); }
    void choose (int i) { proc.applyPreset (i); proc.updateHostDisplay(); after(); }
    void after() { proc.technique = juce::roundToInt (proc.value (ap::pTech)); proc.pattern = juce::roundToInt (proc.value (ap::pPlay)); if (proc.guitar() != shown) build(); else refresh(); }

    void resized() override
    {
        prev.setBounds (420, 13, 34, 34); sound.setBounds (458, 13, 400, 34); next.setBounds (862, 13, 34, 34); menu.setBounds (908, 13, 150, 34);
        const float step = (float) (W - 48 + 5) / 7.f;
        for (size_t i = 0; i < tabs.size(); ++i) tabs[i]->setBounds (juce::Rectangle<float> (24.f + (float) (i % 7) * step, i < 7 ? 69.f : 102.f, step - 5.f, 30.f).toNearestInt());
        neck.setBounds (24, 139, W - 48, 208);
        int x = 24; for (auto& t : ways_) { t->setBounds (x, 354, 92, 36); x += 95; }
        x += 16; for (auto& t : modes_) { t->setBounds (x, 354, 82, 36); x += 85; }
        rhythm.setBounds (x + 3, 354, W - 24 - x - 3, 36);
        for (int m = 0; m < 3; ++m) pages_[(size_t) m]->setBounds (24 + m * 174, 401, 170, 28);
        const int gap = 6, room = W - 48, y = 433; float need = 0; int count = 0;
        for (auto& p : panels) { need += p.weight(); ++count; }
        const float unit = (float) (room - gap * (count - 1)) / need; float px = 24.f;
        for (auto& p : panels)
        {
            const float w = p.weight() * unit; p.area = juce::Rectangle<float> (px, (float) y, w, 190.f).toNearestInt(); px += w + (float) gap;
            float cx = (float) p.area.getX() + 6.f; const float inner = ((float) p.area.getWidth() - 12.f) / (p.weight() - 12.f);
            for (auto& i : p.items) { const float cw = i.width * inner; i.control->setBounds (juce::Rectangle<float> (cx, (float) y + 28.f, cw, 158.f).toNearestInt().reduced (2, 0)); cx += cw; }
        }
        keys.setBounds (24, 632, W - 48, 94); keys.setKeyWidth ((float) (W - 48) / 50.f);
    }
    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (shown);
        g.fillAll (s.back);
        g.setGradientFill ({ juce::Colour (0xff37312c), 0, 0, juce::Colour (0xff1d1a18), 0, 60, false }); g.fillRect (0, 0, W, 60);
        g.setColour (s.accent); g.fillRect (0, 58, W, 3);
        g.setColour (s.text); g.setFont (juce::FontOptions (24.f, juce::Font::bold)); g.drawText ("APOLO", 22, 7, 164, 28, juce::Justification::centredLeft);
        g.setColour (s.dim); g.setFont (juce::FontOptions (11.f)); g.drawText ("guitarras calculadas, sin grabaciones", 23, 35, 260, 16, juce::Justification::centredLeft);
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

    ApoloProcessor& proc;
    std::vector<std::unique_ptr<FlatButton>> tabs, ways_, modes_, pages_;
    FlatButton prev { "<", juce::Colours::grey }, next { ">", juce::Colours::grey }, sound { "", juce::Colours::grey }, menu { "Mis sonidos", juce::Colours::grey };
    NeckView neck;
    RhythmView rhythm;
    std::vector<Panel> panels;
    int shown = -1, way = -1, way2 = -1, page = 0;

private:
    ApoloLook look;
    std::vector<std::unique_ptr<Control>> controls;
    GuitarKeys keys;
    std::unique_ptr<juce::FileChooser> chooser;
    bool quiet = false;
    float seen = -1;

    void add (const char* title, int row, std::vector<int> codes)
    {
        const auto& s = styleOf (shown);
        Panel p { u8 (title), row, {}, {} };
        for (int code : codes)
        {
            const auto& d = ap::defs[code];
            std::unique_ptr<Control> c;
            if (d.kind == 'c') c = std::make_unique<Choice> (d, s.accent, s); else c = std::make_unique<Dial> (d, s.accent, s, true);
            c->connect (proc.state, d.id); addAndMakeVisible (*c);
            p.items.push_back ({ code, c.get(), code == ap::pTuning || code == ap::pChord ? 112.f : d.kind == 'c' && code != ap::pLegato ? 104.f : 74.f });
            controls.push_back (std::move (c));
        }
        panels.push_back (std::move (p));
    }
    void timerCallback() override
    {
        if (proc.guitar() != shown) build();
        else if (sound.getButtonText() != proc.name || proc.technique.load() != way || proc.pattern.load() != way2) refresh();
        repaint (1118, 0, W - 1118, 57);
        // El mastil solo se redibuja si algo se mueve
        const bool still = proc.playing.load() == 0; const float now = proc.value (ap::pWhere) + 10.f * proc.value (ap::pBlend) ;
        if (! still || ! quiet || now != seen) { neck.repaint(); rhythm.repaint(); }
        quiet = still; seen = now;
    }
    void presetMenu()
    {
        juce::PopupMenu m, sub; m.setLookAndFeel (&look); juce::String family;
        for (int i = 0; i < ap::kPresets; ++i)
        {
            const auto f = u8 (ap::presets[i].family);
            if (f != family && family.isNotEmpty()) { m.addSubMenu (family, sub); sub = {}; }
            family = f; sub.addItem (i + 1, u8 (ap::presets[i].name), true, i == proc.chosen);
        }
        m.addSubMenu (family, sub);
        juce::Component::SafePointer<ApoloContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sound), [self] (int r) { if (self && r > 0) self->choose (r - 1); });
    }
    void rhythmMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&look); const auto all = optionsOf (ap::defs[ap::pPlay]); static const char* heads[] = { "", "Rasgueo", "Arpegio", "Funk", "Quintas" }; const int mode = ap::patterns[proc.pattern.load()].mode;
        for (int part = 0; part < 5; ++part)
        {
            if (part == 0) { m.addItem (1, all[0], true, proc.pattern.load() == 0); continue; }
            if (mode != 0 && part != mode) continue;
            m.addSectionHeader (heads[part]);
            for (int i = 1; i < ap::kPatterns; ++i) if (ap::patterns[i].mode == part) m.addItem (i + 1, all[i], true, i == proc.pattern.load());
        }
        juce::Component::SafePointer<ApoloContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rhythm), [self] (int r) { if (self && r > 0) { self->proc.setPattern (r - 1); self->refresh(); } });
    }
    void soundMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&look);
        m.addItem (1, "Guardar este sonido...");
        auto files = ApoloProcessor::userFolder().findChildFiles (juce::File::findFiles, false, "*.apolo"); files.sort();
        if (! files.isEmpty()) m.addSectionHeader ("Guardados");
        for (int i = 0; i < files.size(); ++i) m.addItem (10 + i, files[i].getFileNameWithoutExtension());
        juce::Component::SafePointer<ApoloContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menu), [self, files] (int r)
        {
            if (! self || r == 0) return;
            if (r == 1) self->save();
            else if (self->proc.loadSound (files[r - 10])) self->after();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Apolo", u8 ("No pude abrir ese sonido: el archivo está dañado."));
        });
    }
    void save()
    {
        ApoloProcessor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Guardar este sonido", ApoloProcessor::userFolder().getChildFile ("Mi sonido.apolo"), "*.apolo");
        juce::Component::SafePointer<ApoloContent> self (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self] (const juce::FileChooser& c)
        {
            const auto f = c.getResult();
            if (! self || f == juce::File()) return;
            if (self->proc.saveSound (f.withFileExtension ("apolo"))) self->refresh();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Apolo", u8 ("No pude guardar el sonido en esa carpeta."));
        });
    }
};

class ApoloEditor : public juce::AudioProcessorEditor
{
public:
    explicit ApoloEditor (ApoloProcessor& p) : AudioProcessorEditor (p), content (p)
    {
        addAndMakeVisible (content);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio ((double) ApoloContent::W / ApoloContent::H);
        setResizeLimits (792, 442, 2640, 1472);
        setSize (1188, 662);
    }
    void resized() override { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ApoloContent::W)); content.setTopLeftPosition (0, 0); }
    ApoloContent content;
};
