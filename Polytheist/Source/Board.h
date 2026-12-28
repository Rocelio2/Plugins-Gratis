#pragma once
// La pagina Pedalera y la cuadricula de 3 x 3 con barra que usan el buscador de efectos y la lista de pedales.
#include "Look.h"

// Fichas en tres columnas: se ven tres filas y el resto se alcanza con la barra
class TileGrid : public juce::Component
{
public:
    struct Tile { int id = 0; juce::String name, help; juce::Colour colour; int icon = -1; };
    std::function<void (int, const juce::MouseEvent&)> onPick, onDrag, onRelease;
    static constexpr int kColumns = 3, kRows = 3, kRow = 84, kWide = 738;
    juce::String empty;

    TileGrid()
    {
        cells.owner = this;
        view.setViewedComponent (&cells, false);
        view.setScrollBarsShown (true, false);
        view.setScrollBarThickness (14);
        view.setScrollOnDragMode (juce::Viewport::ScrollOnDragMode::never);
        view.setColour (juce::ScrollBar::thumbColourId, col::faint);
        addAndMakeVisible (view);
    }
    void setTiles (std::vector<Tile> t) { tiles = std::move (t); hover = picked = -1; view.setViewPosition (0, 0); resized(); repaint(); }
    const std::vector<Tile>& getTiles() const { return tiles; }
    static int heightFor (int n) { return juce::jlimit (1, kRows, (n + kColumns - 1) / kColumns) * kRow + 12; }
    bool scrolls() const { return cells.getHeight() > view.getHeight(); }

    void paint (juce::Graphics& g) override
    {
        g.setColour (col::cream);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.f);
        if (! tiles.empty()) return;
        g.setColour (col::ink);
        g.setFont (juce::FontOptions (14.f));
        g.drawText (empty, getLocalBounds(), juce::Justification::centred);
    }
    void resized() override
    {
        view.setBounds (getLocalBounds().reduced (6));
        const int rows = ((int) tiles.size() + kColumns - 1) / kColumns, h = rows * kRow;
        cells.setSize (view.getWidth() - (h > view.getHeight() ? view.getScrollBarThickness() + 4 : 0), juce::jmax (1, h));
    }

private:
    struct Cells : public juce::Component
    {
        TileGrid* owner = nullptr;
        juce::Rectangle<int> cell (int i) const { const int w = getWidth() / kColumns; return { (i % kColumns) * w, (i / kColumns) * kRow, w, kRow }; }
        int at (juce::Point<int> p) const { for (int i = 0; i < (int) owner->tiles.size(); ++i) if (cell (i).contains (p)) return i; return -1; }
        void paint (juce::Graphics& g) override
        {
            const auto clip = g.getClipBounds();
            for (int i = 0; i < (int) owner->tiles.size(); ++i)
            {
                if (! cell (i).intersects (clip)) continue;
                const auto& t = owner->tiles[(size_t) i];
                auto r = cell (i).reduced (4);
                g.setGradientFill ({ t.colour.brighter (i == owner->hover ? 0.3f : 0.06f), 0.f, (float) r.getY(), t.colour.darker (i == owner->hover ? 0.1f : 0.35f), 0.f, (float) r.getBottom(), false });
                g.fillRoundedRectangle (r.toFloat(), 6.f);
                const auto text = t.colour.getPerceivedBrightness() > 0.72f ? col::ink : col::cream;
                r = r.reduced (9, 6);
                auto top = r.removeFromTop (22);
                if (t.icon >= 0) drawIcon (g, t.icon, top.removeFromLeft (28).toFloat().withTrimmedRight (8.f), text);
                g.setColour (text);
                g.setFont (juce::FontOptions (15.f, juce::Font::bold));
                g.drawFittedText (t.name, top, juce::Justification::centredLeft, 1, 0.7f);
                g.setFont (juce::FontOptions (11.5f));
                g.setColour (text.withAlpha (0.92f));
                g.drawFittedText (t.help, r.withTrimmedTop (2), juce::Justification::topLeft, 3, 0.8f);
            }
        }
        void mouseMove (const juce::MouseEvent& e) override { if (const int i = at (e.getPosition()); i != owner->hover) { owner->hover = i; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { owner->hover = -1; repaint(); }
        void mouseDown (const juce::MouseEvent& e) override { const int i = at (e.getPosition()); owner->picked = i < 0 ? -1 : owner->tiles[(size_t) i].id; if (owner->picked >= 0 && owner->onPick) owner->onPick (owner->picked, e); }
        void mouseDrag (const juce::MouseEvent& e) override { if (owner->picked >= 0 && owner->onDrag) owner->onDrag (owner->picked, e); }
        void mouseUp (const juce::MouseEvent& e) override { const int p = owner->picked; owner->picked = -1; if (p >= 0 && owner->onRelease) owner->onRelease (p, e); }
    };
    std::vector<Tile> tiles;
    Cells cells;
    juce::Viewport view;
    int hover = -1, picked = -1;
};

// Lo que se lee debajo de cada perilla de un pedal
inline juce::String pedalText (int type, int knob, float value)
{
    static const char* const notes[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    static const char* const vowels[] = { "A", "E", "I", "O", "U" };
    const float k = 0.01f * value;
    auto steps = [] (int n) { return (n > 0 ? "+" : "") + juce::String (n) + " st"; };
    if ((type == pdDigital || type == pdSlicer) && knob == 0) return utf8 (kPedalBeatNames[pedalPick (k, 7)]);
    if (type == pdSlicer && knob == 1) return juce::String (pedalPick (k, 8) + 1);
    if (type == pdHarmony && knob == 0) return steps (kPedalSteps[pedalPick (k, 14)]);
    if (type == pdWhammy && knob == 1) return steps (kPedalBends[pedalPick (k, 10)]);
    if (type == pdSitar && knob == 2) return notes[juce::jlimit (0, 11, (int) (12.f * juce::jmin (0.999f, k) + 0.0001f))];
    if (type == pdTalk && knob == 0) return vowels[juce::jlimit (0, 4, juce::roundToInt (4.f * k))];
    if (type == pdFeedback && knob == 1) { static const char* const times[] = { "1", "2", "3", "4", "6" }; return times[pedalPick (k, 5)]; }
    return juce::String (juce::roundToInt (value));
}

// Un pedal de suelo: cuatro perillas, luz, lo que hace y el pisotón para encenderlo
class PedalBox : public juce::Component
{
    using State = juce::AudioProcessorValueTreeState;

public:
    std::function<void (int)> onChoose, onRemove;
    std::function<void (int, juce::Point<int>)> onMove, onDrop;

    PedalBox (ReverbProcessor& p, int s) : slot (s), processor (p)
    {
        for (int k = 0; k < kPedalKnobs; ++k)
        {
            auto& knob = knobs[k];
            knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 16); knob.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addChildComponent (knob);
            links[k] = std::make_unique<State::SliderAttachment> (p.state, kParams[ReverbProcessor::slotParam (slot) + 2 + k].id, knob);
            knob.textFromValueFunction = [this, k] (double v) { return pedalText (type, k, (float) v); };
        }
        foot.setClickingTogglesState (true);
        foot.setTooltip ("Pisa para encender o apagar");
        addChildComponent (foot);
        power = std::make_unique<State::ButtonAttachment> (p.state, kParams[ReverbProcessor::slotParam (slot) + 1].id, foot);
        cross.setTooltip ("Quitar este pedal");
        cross.onClick = [this] { if (onRemove) onRemove (slot); };
        addChildComponent (cross);
        change.setButtonText ("Cambiar");
        change.onClick = [this] { if (onChoose) onChoose (slot); };
        addChildComponent (change);
        refresh();
    }
    void refresh()
    {
        const int now = processor.pedalAt (slot);
        const bool on = processor.value (ReverbProcessor::slotParam (slot) + 1) > 0.5f && processor.value (pBoardOn) > 0.5f;
        if (now == type && on == lit) return;
        type = now; lit = on;
        const auto& info = kPedals[type];
        const bool dark = juce::Colour (info.colour).getPerceivedBrightness() > 0.62f;
        ink = dark ? col::ink : col::cream;
        for (int k = 0; k < kPedalKnobs; ++k)
        {
            knobs[k].setVisible (type > 0);
            knobs[k].setDoubleClickReturnValue (true, info.def[k]);
            knobs[k].setColour (juce::Slider::textBoxTextColourId, ink);
            knobs[k].updateText();
            knobs[k].setAlpha (lit ? 1.f : 0.55f);
        }
        foot.setVisible (type > 0); cross.setVisible (type > 0); change.setVisible (type > 0);
        setMouseCursor (type > 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::PointingHandCursor);
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (3.f);
        if (type == 0)
        {
            juce::Path outline, dashed;
            outline.addRoundedRectangle (r, 10.f);
            const float dash[] = { 6.f, 6.f };
            juce::PathStrokeType (1.4f).createDashedStroke (dashed, outline, dash, 2);
            g.setColour (col::faint.withAlpha (isMouseOver() ? 0.9f : 0.5f));
            g.fillPath (dashed);
            g.setFont (juce::FontOptions (34.f));
            g.drawText ("+", r.withTrimmedBottom (30.f), juce::Justification::centred);
            g.setFont (juce::FontOptions (14.f));
            g.drawText (utf8 ("A\xc3\xb1" "adir pedal"), r.withTrimmedTop (56.f), juce::Justification::centred);
        }
        else
        {
            const auto& info = kPedals[type];
            auto c = juce::Colour (info.colour);
            if (! lit) c = c.withMultipliedSaturation (0.4f).withMultipliedBrightness (0.55f);
            g.setGradientFill ({ c.brighter (0.18f), 0.f, r.getY(), c.darker (0.55f), 0.f, r.getBottom(), false });
            g.fillRoundedRectangle (r, 10.f);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.drawRoundedRectangle (r.reduced (1.f), 10.f, 2.f);
            for (auto x : { r.getX() + 9.f, r.getRight() - 9.f }) for (auto y : { r.getY() + 9.f, r.getBottom() - 9.f }) { g.setColour (col::creamDark.withAlpha (0.6f)); g.fillEllipse (x - 3.f, y - 3.f, 6.f, 6.f); }
            g.setColour (ink);
            g.setFont (juce::FontOptions (17.f, juce::Font::bold));
            g.drawFittedText (utf8 (info.name), 18, 8, getWidth() - 118, 24, juce::Justification::centredLeft, 1, 0.7f);
            g.setFont (juce::FontOptions (12.f));
            for (int k = 0; k < kPedalKnobs; ++k)
                g.drawFittedText (utf8 (info.knob[k]), knobs[k].getBounds().withHeight (15).translated (0, -15), juce::Justification::centred, 1, 0.65f);
            g.setColour (ink.withAlpha (0.92f));
            g.setFont (juce::FontOptions (12.5f));
            g.drawFittedText (utf8 (info.help), helpArea(), juce::Justification::centred, 3, 0.8f);
            // La luz
            const auto led = juce::Rectangle<float> (12.f, 12.f).withCentre ({ (float) getWidth() * 0.5f - 44.f, (float) getHeight() - 32.f });
            if (lit) { g.setColour (juce::Colour (0xffff5038).withAlpha (0.35f)); g.fillEllipse (led.expanded (6.f)); }
            g.setColour (lit ? juce::Colour (0xffff5038) : juce::Colour (0xff3a1612));
            g.fillEllipse (led);
        }
        if (marked) { g.setColour (juce::Colour (0xffffe08a)); g.drawRoundedRectangle (r, 10.f, 3.f); }
    }
    void resized() override
    {
        const int w = (getWidth() - 20) / kPedalKnobs;
        for (int k = 0; k < kPedalKnobs; ++k) knobs[k].setBounds (10 + k * w, 52, w, 82);
        foot.setBounds (juce::Rectangle<int> (54, 54).withCentre ({ getWidth() / 2, getHeight() - 34 }));
        cross.setBounds (getWidth() - 34, 8, 24, 24);
        change.setBounds (getWidth() - 100, 9, 64, 22);
    }
    void mark (bool m) { if (m != marked) { marked = m; repaint(); } }
    void mouseEnter (const juce::MouseEvent&) override { if (type == 0) repaint(); }
    void mouseExit (const juce::MouseEvent&) override { if (type == 0) repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override { if (type > 0 && e.getDistanceFromDragStart() > 6) { dragging = true; if (onMove) onMove (slot, e.getEventRelativeTo (getParentComponent()).getPosition()); } }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (dragging) { dragging = false; if (onDrop) onDrop (slot, e.getEventRelativeTo (getParentComponent()).getPosition()); }
        else if (type == 0 && onChoose) onChoose (slot);
    }
    const int slot;

private:
    struct Foot : public juce::Button
    {
        Foot() : Button ("pedal") {}
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            const auto r = getLocalBounds().toFloat().reduced (5.f);
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (r.expanded (3.f));
            g.setGradientFill ({ juce::Colour (0xfff2f2ee), r.getCentreX(), r.getY(), juce::Colour (0xff77777a), r.getCentreX(), r.getBottom(), false });
            g.fillEllipse (r);
            g.setGradientFill ({ juce::Colour (down ? 0xff9a9a9c : 0xffc8c8c6), r.getCentreX(), r.getY(), juce::Colour (0xfff7f7f3), r.getCentreX(), r.getBottom(), false });
            g.fillEllipse (r.reduced (7.f));
            if (over) { g.setColour (col::cream); g.drawEllipse (r, 1.5f); }
        }
    };
    juce::Rectangle<int> helpArea() const { return { 14, 138, getWidth() - 28, juce::jmax (10, getHeight() - 138 - 62) }; }
    ReverbProcessor& processor;
    juce::Slider knobs[kPedalKnobs];
    std::unique_ptr<State::SliderAttachment> links[kPedalKnobs];
    std::unique_ptr<State::ButtonAttachment> power;
    Foot foot;
    CrossButton cross;
    juce::TextButton change;
    juce::Colour ink;
    int type = -1;
    bool lit = false, marked = false, dragging = false;
};

// Elegir un pedal: grupos arriba, y debajo las fichas de 3 x 3 con lo que hace cada uno
class PedalPicker : public juce::Component
{
public:
    std::function<void (int)> onChosen;
    TileGrid grid;
    PedalPicker()
    {
        grid.onRelease = [this] (int id, const juce::MouseEvent&) { setVisible (false); if (onChosen) onChosen (id); };
        addAndMakeVisible (grid);
        std::vector<juce::String> groups { "Todos" };
        for (int t = 1; t < kPedalTypes; ++t) if (const auto n = utf8 (kPedals[t].group); std::find (groups.begin(), groups.end(), n) == groups.end()) groups.push_back (n);
        for (const auto& n : groups)
        {
            auto* b = tabs.add (new juce::TextButton (n));
            b->setClickingTogglesState (true);
            b->setRadioGroupId (71);
            b->onClick = [this, n] { fill (n); };
            addAndMakeVisible (b);
        }
        close.setButtonText ("X");
        close.onClick = [this] { setVisible (false); };
        addAndMakeVisible (close);
    }
    void open()
    {
        tabs[0]->setToggleState (true, juce::dontSendNotification);
        fill ("Todos");
        setVisible (true);
        toFront (false);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::back.withAlpha (0.82f));
        g.setColour (col::panel);
        g.fillRoundedRectangle (box().toFloat(), 10.f);
        g.setColour (col::cream.withAlpha (0.35f));
        g.drawRoundedRectangle (box().toFloat(), 10.f, 1.5f);
        g.setColour (col::cream);
        g.setFont (juce::FontOptions (19.f, juce::Font::bold));
        g.drawText ("Elegir un pedal", box().reduced (20, 14).withHeight (26), juce::Justification::centredLeft);
    }
    void resized() override
    {
        auto r = box().reduced (18, 14);
        close.setBounds (r.removeFromTop (28).removeFromRight (30));
        r.removeFromTop (8);
        auto line = r.removeFromTop (28);
        const int w = line.getWidth() / juce::jmax (1, tabs.size());
        for (auto* b : tabs) b->setBounds (line.removeFromLeft (w).reduced (2, 0));
        r.removeFromTop (10);
        grid.setBounds (r);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! box().contains (e.getPosition())) setVisible (false); }

private:
    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (900, 28 + 28 + 8 + 28 + 10 + TileGrid::heightFor (9)); }
    void fill (const juce::String& group)
    {
        std::vector<TileGrid::Tile> list;
        for (int t = 1; t < kPedalTypes; ++t)
            if (group == "Todos" || utf8 (kPedals[t].group) == group) list.push_back ({ t, utf8 (kPedals[t].name), utf8 (kPedals[t].help), juce::Colour (kPedals[t].colour), -1 });
        grid.setTiles (std::move (list));
    }
    juce::OwnedArray<juce::TextButton> tabs;
    juce::TextButton close;
};

// Dos filas de cuatro pedales. El sonido entra por el primero y sale por el ultimo
class BoardPage : public juce::Component
{
public:
    explicit BoardPage (ReverbProcessor& p) : processor (p)
    {
        power.setButtonText ("Pedalera");
        addAndMakeVisible (power);
        powerLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state, kParams[pBoardOn].id, power);
        place.addItemList (juce::StringArray::fromTokens (utf8 (kParams[pBoardAfter].choices), "|", ""), 1);
        addAndMakeVisible (place);
        placeLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.state, kParams[pBoardAfter].id, place);
        clear.setButtonText ("Quitar todos");
        clear.onClick = [this] { processor.putBoard ({}); refresh(); };
        addAndMakeVisible (clear);
        for (int i = 0; i < kPedalSlots; ++i)
        {
            auto* b = boxes.add (new PedalBox (p, i));
            b->onChoose = [this] (int s) { choosing = s; picker.open(); };
            b->onRemove = [this] (int s) { processor.putPedal (s, 0); refresh(); };
            b->onMove = [this] (int, juce::Point<int> at) { const int to = slotAt (at); for (auto* o : boxes) o->mark (o->slot == to); };
            b->onDrop = [this] (int s, juce::Point<int> at) { const int to = slotAt (at); for (auto* o : boxes) o->mark (false); if (to >= 0 && to != s) processor.movePedal (s, to); refresh(); };
            addAndMakeVisible (b);
        }
        picker.onChosen = [this] (int type) { if (choosing >= 0) processor.putPedal (choosing, type); choosing = -1; refresh(); };
        addChildComponent (picker);
    }
    void refresh() { for (auto* b : boxes) b->refresh(); }
    void openPicker (int slot) { choosing = slot; picker.open(); }
    void closePicker() { choosing = -1; picker.setVisible (false); }
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xff15110f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().withTrimmedTop (40.f), 10.f);
        g.setColour (col::faint);
        g.setFont (juce::FontOptions (13.f));
        g.drawText (utf8 ("El sonido va de izquierda a derecha. Arrastra un pedal para cambiarlo de sitio; puedes repetirlos."), 470, 4, getWidth() - 480, 28, juce::Justification::centredRight);
        // El cable entre pedales
        g.setColour (col::creamDark.withAlpha (0.45f));
        for (int i = 0; i < kPedalSlots; ++i)
        {
            const auto r = boxes[i]->getBounds().toFloat();
            if (i % 4 < 3) g.fillRect (r.getRight() - 4.f, r.getY() + 40.f, 16.f, 5.f);
        }
    }
    void resized() override
    {
        auto top = getLocalBounds().withHeight (34);
        power.setBounds (top.removeFromLeft (140).reduced (6, 3));
        place.setBounds (top.removeFromLeft (180).reduced (4, 4));
        clear.setBounds (top.removeFromLeft (120).reduced (4, 4));
        const auto area = getLocalBounds().withTrimmedTop (46).reduced (6, 0).withTrimmedBottom (6);
        const int w = area.getWidth() / 4, h = area.getHeight() / 2;
        for (int i = 0; i < kPedalSlots; ++i) boxes[i]->setBounds (juce::Rectangle<int> (area.getX() + (i % 4) * w, area.getY() + (i / 4) * h, w, h).reduced (4, 3));
        picker.setBounds (getLocalBounds());
    }
    juce::OwnedArray<PedalBox> boxes;
    PedalPicker picker;
    int choosing = -1;

private:
    int slotAt (juce::Point<int> p) const { for (auto* b : boxes) if (b->getBounds().contains (p)) return b->slot; return -1; }
    ReverbProcessor& processor;
    juce::ToggleButton power;
    juce::ComboBox place;
    juce::TextButton clear;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerLink;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> placeLink;
};
