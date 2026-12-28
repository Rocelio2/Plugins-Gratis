#pragma once
#include "Board.h"
#include "Panels.h"
#include "SampleView.h"
#include "../../Comun/idioma/BotonIdioma.h"

// Menu con los presets de un solo efecto
inline void openModulePresets (ReverbProcessor&, int module, juce::Component& button);

// Cuanto esta bajando un efecto en este momento
inline void drawDuckMeter (juce::Graphics& g, juce::Rectangle<float> r, float db, const char* prefix = "")
{
    g.setColour (col::ink.withAlpha (0.75f));
    g.fillRoundedRectangle (r, 4.f);
    g.setColour (juce::Colour (0xffe0a030));
    g.fillRoundedRectangle (r.reduced (2.f).withWidth ((r.getWidth() - 4.f) * juce::jlimit (0.f, 1.f, db / 24.f)), 3.f);
    const auto text = prefix + (db < 0.05f ? juce::String ("0 dB") : "-" + juce::String (db, 1) + " dB");
    const auto fill = r.getX() + 2.f + (r.getWidth() - 4.f) * juce::jlimit (0.f, 1.f, db / 24.f);
    g.setFont (juce::FontOptions (12.f, juce::Font::bold));
    // Oscuro sobre la barra y claro fuera de ella, para que siempre se lea
    for (bool onBar : { true, false })
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion ((onBar ? r.withRight (fill) : r.withLeft (fill)).toNearestInt());
        g.setColour (onBar ? col::ink : col::cream);
        g.drawFittedText (text, r.toNearestInt(), juce::Justification::centred, 1);
    }
}
// Medidor de un efecto; el compresor por bandas lleva tres
inline void drawModuleMeter (juce::Graphics& g, juce::Rectangle<float> r, const ReverbProcessor& p, int module, bool stacked)
{
    if (module != mMulti) { drawDuckMeter (g, r, p.ducks[(size_t) module].load()); return; }
    const char* names[] = { "G  ", "M  ", "A  " };
    for (int b = 0; b < 3; ++b)
        drawDuckMeter (g, (stacked ? r.withHeight (r.getHeight() / 3.f).translated (0.f, (float) b * r.getHeight() / 3.f)
                                   : r.withWidth (r.getWidth() / 3.f).translated ((float) b * r.getWidth() / 3.f, 0.f)).reduced (1.f), p.bandCuts[(size_t) b].load(), names[b]);
}
inline void drawPumpShape (juce::Graphics& g, juce::Rectangle<float> r, int shape, float length, float depth)
{
    g.setColour (col::ink.withAlpha (0.75f));
    g.fillRoundedRectangle (r, 4.f);
    r = r.reduced (4.f);
    juce::Path p;
    for (int i = 0; i <= 80; ++i)
    {
        const float t = (float) i / 80.f, v = 1.f - depth * (1.f - Pump::shapeAt (shape, juce::jmin (t, 0.9999f), length));
        const juce::Point<float> pt (r.getX() + t * r.getWidth(), r.getBottom() - v * r.getHeight());
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    g.setColour (juce::Colour (0xffffe08a));
    g.strokePath (p, juce::PathStrokeType (2.f));
}

// Una casilla de la fila con su efecto: lo basico y nada mas
class Strip : public juce::Component
{
public:
    std::function<void (Strip&, const juce::MouseEvent&)> onDragStart, onDragMove, onDragEnd;
    std::function<void (int)> onEdit, onRemove;

    Strip (ReverbProcessor& p, int m) : module (m), processor (p), power (p, m)
    {
        for (int i = 0; i < kNumParams; ++i)
            if (kParams[i].module == m && kParams[i].basic > 0)
            {
                // Seco va en la banda clara junto a Efecto cuando esa es la perilla grande
                const auto* pair = pairOf (m);
                const bool dryBelow = pair != nullptr && i == pair->dry && kParams[pair->wet].basic == 2;
                auto* c = new ParamControl (p, i, colour(), kParams[i].basic == 2 || dryBelow);
                addAndMakeVisible (c);
                if (dryBelow) dry.reset (c); else if (kParams[i].basic == 2) main.reset (c); else minor.add (c);
            }
        if (m == mEq) { eq = std::make_unique<EqGraph> (p, m, true); addAndMakeVisible (*eq); }
        if (m == mSampler) { wave = std::make_unique<SampleView> (p, true); addAndMakeVisible (*wave); }
        addAndMakeVisible (power);
        addAndMakeVisible (cross);
        addAndMakeVisible (presets);
        presets.setTooltip (utf8 ("Presets de este efecto"));
        presets.onClick = [this] { openModulePresets (processor, module, presets); };
        cross.onClick = [this] { if (onRemove) onRemove (module); };
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        refresh();
    }

    juce::Colour colour() const { return juce::Colour (kModules[module].colour); }
    void refresh()
    {
        if (! meter.isEmpty()) repaint (meter.getUnion (shape));
        if (module == mAuto) for (auto* c : minor) c->setVisible (showsNow (processor, c->param));
        const bool on = processor.isOn (module);
        if (on == lit) return;
        lit = on;
        for (auto* c : minor) c->setAlpha (on ? 1.f : 0.4f);
        for (auto* c : { main.get(), dry.get() }) if (c != nullptr) c->setAlpha (on ? 1.f : 0.45f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (2.f);
        juce::Path clip;
        clip.addRoundedRectangle (r, 7.f);
        g.reduceClipRegion (clip);
        const auto c = lit ? colour() : colour().withMultipliedSaturation (0.25f).withMultipliedBrightness (0.6f);
        g.setGradientFill ({ c.brighter (0.12f), 0.f, 0.f, c.darker (0.75f), 0.f, r.getBottom() - kBand, false });
        g.fillRect (r);
        g.setColour (lit ? col::cream : col::creamDark.withMultipliedBrightness (0.7f));
        g.fillRect (r.withTop (r.getBottom() - kBand));
        g.setColour (c);
        g.fillRect (r.withTop (r.getBottom() - 5.f));
        drawIcon (g, module, { r.getX(), 32.f, r.getWidth(), juce::jmin (54.f, r.getWidth() * 0.55f) }, col::cream.withAlpha (lit ? 0.95f : 0.5f));
        g.setColour (col::cream);
        g.setFont (juce::FontOptions (15.f, juce::Font::bold));
        g.drawFittedText (utf8 (kModules[module].name), getLocalBounds().withY (92).withHeight (22).reduced (6, 0), juce::Justification::centred, 1, 0.6f);
        if (! meter.isEmpty()) drawModuleMeter (g, meter.toFloat(), processor, module, true);
        if (! shape.isEmpty()) drawPumpShape (g, shape.toFloat(), juce::roundToInt (processor.value (pPShape)), 0.01f * processor.value (pPCurve), 0.01f * processor.value (pPDepth));
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (4);
        auto top = r.removeFromTop (24);
        power.setBounds (top.removeFromLeft (26));
        cross.setBounds (top.removeFromRight (26));
        presets.setButtonText (top.getWidth() > 50 ? "Presets" : "...");
        presets.setBounds (top.withSizeKeepingCentre (juce::jmin (78, top.getWidth()), 19));
        auto band = r.removeFromBottom ((int) kBand - 6);
        if (dry != nullptr)
        {
            // Dos perillas iguales: al lado si caben, y si no una encima de la otra
            band = band.reduced (2, 6);
            dry->setBounds (band.getWidth() >= 150 ? band.removeFromLeft (band.getWidth() / 2) : band.removeFromTop (band.getHeight() / 2));
        }
        if (main) main->setBounds (dry != nullptr ? band : band.reduced (2, 8));
        r.removeFromTop (92);
        if (ReverbProcessor::hasMeter (module)) meter = r.removeFromBottom (module == mMulti ? 78 : 24).reduced (5, 3);
        if (eq) eq->setBounds (r.removeFromBottom (72).reduced (5, 3));
        if (wave) wave->setBounds (r.removeFromBottom (72).reduced (5, 3));
        if (module == mPump) shape = r.removeFromBottom (56).reduced (5, 3);
        // Seco y Efecto comparten linea
        const auto* pair = dry == nullptr ? pairOf (module) : nullptr;
        const bool together = pair != nullptr && kParams[pair->wet].basic == 1;
        const int rows = minor.size() - (together || module == mAuto ? 1 : 0), h = rows < 1 ? 0 : juce::jmin (92, r.getHeight() / rows);
        juce::Rectangle<int> shared;
        for (auto* c : minor)
        {
            if (c->param == pANSpeed) { c->setBounds (shared); continue; } // la Velocidad de cada modo ocupa el mismo sitio
            if (together && c->param == pair->wet) { c->setBounds (shared); continue; }
            auto line = r.removeFromTop (h).reduced (together && c->param == pair->dry ? 0 : 2, 3);
            if (together && c->param == pair->dry) { c->setBounds (line.removeFromLeft (line.getWidth() / 2)); shared = line; }
            else c->setBounds (line);
            if (c->param == pASpeed) shared = line;
        }
    }

    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging && e.getDistanceFromDragStart() > 5) { dragging = true; onDragStart (*this, e); }
        if (dragging) onDragMove (*this, e);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (dragging) { dragging = false; onDragEnd (*this, e); } }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (onEdit) onEdit (module); }

    static constexpr float kBand = 158.f;
    const int module;

private:
    ReverbProcessor& processor;
    PowerButton power;
    CrossButton cross;
    juce::TextButton presets;
    juce::OwnedArray<ParamControl> minor;
    static const EffectChain::MixPair* pairOf (int m) { for (const auto& p : EffectChain::kMixPairs) if (p.module == m) return &p; return nullptr; }
    std::unique_ptr<ParamControl> main, dry;
    std::unique_ptr<EqGraph> eq;
    std::unique_ptr<SampleView> wave;
    juce::Rectangle<int> meter, shape;
    bool lit = true, dragging = false;
};

// La fila completa, con casillas libres al final
class ChainRow : public juce::Component
{
public:
    std::function<void()> onEmptyClick;
    int insertAt = -1; // casilla marcada mientras se arrastra algo

    static constexpr int kMinSlot = 84;
    int slots() const { return juce::jlimit (6, (int) kNumModules, (int) shown.size() + 1); }
    juce::Rectangle<int> slotBounds (int i) const
    {
        const int n = slots();
        const int x0 = getWidth() * i / n, x1 = getWidth() * (i + 1) / n;
        return { x0, 0, x1 - x0, getHeight() };
    }
    int slotAt (int x) const { return juce::jlimit (0, slots() - 1, x * slots() / juce::jmax (1, getWidth())); }

    std::function<std::unique_ptr<Strip> (int)> makeStrip;
    void update (const std::vector<int>& modules)
    {
        if (modules != shown)
        {
            shown = modules;
            for (int m = 0; m < kNumModules; ++m)
                if (std::find (shown.begin(), shown.end(), m) == shown.end())
                    strips[(size_t) m].reset();
            for (int m : shown)
                if (strips[(size_t) m] == nullptr)
                {
                    strips[(size_t) m] = makeStrip (m);
                    addAndMakeVisible (*strips[(size_t) m]);
                }
            resized();
            repaint();
        }
        for (int m : shown) strips[(size_t) m]->refresh();
    }
    void setCarried (int module)
    {
        for (int m : shown) strips[(size_t) m]->setAlpha (m == module ? 0.35f : 1.f);
        repaint();
    }

    void resized() override
    {
        for (size_t i = 0; i < shown.size(); ++i)
            strips[(size_t) shown[i]]->setBounds (slotBounds ((int) i));
    }
    void paint (juce::Graphics& g) override
    {
        for (int i = (int) shown.size(); i < slots(); ++i)
        {
            const auto r = slotBounds (i).toFloat().reduced (3.f);
            juce::Path outline, dashed;
            outline.addRoundedRectangle (r, 7.f);
            const float dash[] = { 6.f, 6.f };
            juce::PathStrokeType (1.4f).createDashedStroke (dashed, outline, dash, 2);
            g.setColour (col::faint.withAlpha (0.5f));
            g.fillPath (dashed);
            g.setFont (juce::FontOptions (34.f));
            g.drawText ("+", r, juce::Justification::centred);
        }
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (insertAt < 0) return;
        const auto r = slotBounds (insertAt).toFloat().reduced (2.f);
        g.setColour (juce::Colour (0xffffe08a));
        g.drawRoundedRectangle (r, 7.f, 3.f);
    }
    void mouseUp (const juce::MouseEvent&) override { if (onEmptyClick) onEmptyClick(); }

private:
    std::vector<int> shown;
    std::array<std::unique_ptr<Strip>, kNumModules> strips;
};

// Los controles que se ven ahora, en el orden en que se leen en el equipo
inline std::vector<ParamControl*> visibleControls (const ReverbProcessor& p, juce::OwnedArray<ParamControl>& controls)
{
    static constexpr int eq[] = { pEqModel, pEqHp, pEqHpS, pLowF, pLow, pEqAttLow, pEqLowBell, pEqM2F, pEqM2, pEqM2Q, pMidF, pMid, pMidQ, pHighF, pHigh, pEqHighQ, pEqAttHighF, pEqAttHigh, pEqHighBell, pEqLp, pEqLpS, pEqBand, pEqDrive,
                                  pQModel, pQCut, pQHpS, pQLowF, pQLow, pQAttLow, pQLowBell, pQM1F, pQM1, pQM1Q, pQM2F, pQM2, pQM2Q, pQHighF, pQHigh, pQHighQ, pQAttHighF, pQAttHigh, pQHighBell, pQLp, pQLpS, pQBand, pQDyn1, pQDyn2, pQAna };
    std::vector<ParamControl*> list;
    for (auto* c : controls)
    {
        c->followModel (p);
        c->setVisible (showsNow (p, c->param));
        if (c->isVisible()) list.push_back (c);
    }
    auto place = [] (const ParamControl* c) { return std::distance (std::begin (eq), std::find (std::begin (eq), std::end (eq), c->param)); };
    std::stable_sort (list.begin(), list.end(), [&] (auto* a, auto* b) { return place (a) < place (b); });
    return list;
}

// Una fila de controles. Las listas con nombres largos se llevan mas ancho.
inline void placeRow (const std::vector<ParamControl*>& list, int first, int last, int columns, juce::Rectangle<int> box, int gap)
{
    auto share = [] (int p) { return p == pRVMode ? 1.9f : p == pQModel || p == pKModel ? 1.7f : 1.f; };
    float total = (float) (columns - (last - first)), x = 0.f;
    for (int i = first; i < last; ++i) total += share (list[(size_t) i]->param);
    for (int i = first; i < last; ++i)
    {
        const float w = share (list[(size_t) i]->param) * (float) box.getWidth() / total;
        list[(size_t) i]->setBounds (box.withX (box.getX() + (int) x).withWidth ((int) w).reduced (gap));
        x += w;
    }
}

// Pagina Editar: todos los parametros del efecto elegido
class DetailPanel : public juce::Component
{
public:
    explicit DetailPanel (ReverbProcessor& p) : processor (p)
    {
        presets.setButtonText ("Presets del efecto");
        presets.onClick = [this] { if (module >= 0) openModulePresets (processor, module, presets); };
        addChildComponent (presets);
    }
    void show (int m)
    {
        if (m == module) return;
        module = m;
        key = m >= 0 ? layoutKey (processor, m) : 0;
        controls.clear();
        presets.setVisible (m >= 0);
        power.reset();
        eq.reset();
        wave.reset();
        keys.reset();
        if (m >= 0)
        {
            power = std::make_unique<PowerButton> (processor, m);
            addAndMakeVisible (*power);
            for (int i = 0; i < kNumParams; ++i)
                if (kParams[i].module == m)
                    addAndMakeVisible (controls.add (new ParamControl (processor, i, juce::Colour (kModules[m].colour), false)));
        }
        if (m == mSampler)
        {
            wave = std::make_unique<SampleView> (processor, false);
            keys = std::make_unique<juce::MidiKeyboardComponent> (processor.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard);
            keys->setAvailableRange (24, 107);
            keys->setWantsKeyboardFocus (false);
            keys->setScrollButtonsVisible (false);
            addAndMakeVisible (*wave);
            addAndMakeVisible (*keys);
        }
        if (! eqBandsOf (m).empty()) { eq = std::make_unique<EqGraph> (processor, m); addAndMakeVisible (*eq); }
        resized();
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        if (module < 0)
        {
            g.setColour (col::faint);
            g.setFont (juce::FontOptions (17.f));
            g.drawText (utf8 ("Pon un efecto en la fila de Principal para editarlo aqu\xc3\xad"), r, juce::Justification::centred);
            return;
        }
        const auto c = panelColour (processor, module);
        g.setGradientFill ({ c, 0.f, 0.f, c.darker (0.8f), 0.f, r.getBottom(), false });
        g.fillRoundedRectangle (r, 9.f);
        if (! ownBand.isEmpty())
        {
            g.setColour (col::ink.withAlpha (0.35f));
            g.fillRoundedRectangle (ownBand.toFloat(), 8.f);
            g.setColour (col::cream);
            g.setFont (juce::FontOptions (14.f, juce::Font::bold));
            g.drawText (utf8 (module == mReverb ? "EQ, compresor y ducking solo de la reverb" : module == mDelay ? "EQ, compresor y ducking solo del delay" : "Por bandas: elige cu\xc3\xa1nto se aplica a graves, medios y agudos"), ownBand.withHeight (26).withTrimmedLeft (14), juce::Justification::centredLeft);
        }
        drawIcon (g, module, { 24.f, 18.f, 52.f, 52.f }, col::cream);
        g.setColour (col::cream);
        g.setFont (juce::FontOptions (26.f, juce::Font::bold));
        g.drawText (utf8 (kModules[module].name), 96, 14, 500, 32, juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (15.f));
        const int model = module == mEq ? juce::roundToInt (processor.value (pEqModel)) : module == mComp ? juce::roundToInt (processor.value (pCompModel)) : 0;
        g.drawFittedText (utf8 (model == 0 ? helpNow (processor, module) : module == mEq ? eqModelHelp (model) : compModelHelp (model)), 96, 46, getWidth() - (ReverbProcessor::hasMeter (module) ? 420 : 160), 22, juce::Justification::centredLeft, 1, 0.75f);
        if (ReverbProcessor::hasMeter (module)) drawModuleMeter (g, meterArea().toFloat(), processor, module, false);
        if (module == mPump) drawPumpShape (g, meterArea().translated (0, 28).withHeight (44).toFloat(), juce::roundToInt (processor.value (pPShape)), 0.01f * processor.value (pPCurve), 0.01f * processor.value (pPDepth));
    }
    void resized() override
    {
        presets.setBounds (330, 16, 190, 28);
        if (power) power->setBounds (getWidth() - 50, 24, 34, 34);
        if (controls.isEmpty()) return;
        auto r = getLocalBounds().reduced (24).withTrimmedTop (66);
        const auto list = visibleControls (processor, controls);
        const int n = (int) list.size();
        auto place = [&list] (int first, int last, juce::Rectangle<int> box, int columns)
        {
            const int rows = juce::jmax (1, (last - first + columns - 1) / columns), h = juce::jmin (165, box.getHeight() / rows);
            box = box.withSizeKeepingCentre (box.getWidth(), h * rows);
            for (int i = first; i < last; i += columns)
                placeRow (list, i, juce::jmin (last, i + columns), columns, box.removeFromTop (h), 4);
        };
        ownBand = {};
        if (module == mReverb || module == mDelay)
        {
            // Abajo, una franja con la EQ, el compresor y el ducking propios
            int own = 0;
            while (own < n && list[(size_t) own]->param != pRHp && list[(size_t) own]->param != pDHp) ++own;
            int second = own;
            while (second < n && list[(size_t) second]->param != pREqModel && list[(size_t) second]->param != pDEqModel) ++second;
            ownBand = r.removeFromBottom (206).expanded (10, 6);
            auto band = ownBand.withTrimmedTop (26).reduced (10, 6);
            place (0, own, r.withTrimmedBottom (8), module == mReverb ? (own + 1) / 2 : own);
            if (eq) eq->setBounds (band.removeFromLeft (band.getWidth() * 36 / 100));
            band.removeFromLeft (8);
            place (own, second, band.removeFromTop (band.getHeight() / 2), second - own);
            place (second, n, band, n - second);
        }
        else if (module == mSat || module == mDist)
        {
            int own = 0;
            while (own < n && list[(size_t) own]->param != pSBand && list[(size_t) own]->param != pXBand) ++own;
            ownBand = r.removeFromBottom (190).expanded (10, 6);
            place (0, own, r.withTrimmedBottom (8), own);
            place (own, n, ownBand.withTrimmedTop (26).reduced (10, 6), n - own);
        }
        else if (module == mSampler)
        {
            wave->setBounds (r.removeFromTop (100));
            keys->setBounds (r.removeFromBottom (54));
            keys->setKeyWidth ((float) keys->getWidth() / 49.f); // siete octavas
            place (0, n, r.reduced (0, 4), 9);
        }
        else if (module == mMulti)
            place (0, n, r, 5);
        else if (module == mEq)
        {
            if (eq) eq->setBounds (r.removeFromTop (r.getHeight() - 236));
            place (0, n, r.withTrimmedTop (6), (n + 1) / 2);
        }
        else
            place (0, n, r, n > 10 ? 6 : n > 8 ? 5 : n > 6 ? 4 : juce::jmin (n, 4));
    }
    int current() const { return module; }
    void refreshMeter()
    {
        // Otro modelo, tipo o epoca: cambian los controles
        if (module >= 0 && key != layoutKey (processor, module)) { key = layoutKey (processor, module); resized(); repaint(); }
        if (module >= 0 && ReverbProcessor::hasMeter (module)) repaint (meterArea().withHeight (74));
    }
    juce::Rectangle<int> meterArea() const { return { getWidth() - 300, 28, 236, 24 }; }

private:
    ReverbProcessor& processor;
    int module = -1, key = 0;
    juce::TextButton presets;
    std::unique_ptr<EqGraph> eq;
    std::unique_ptr<SampleView> wave;
    std::unique_ptr<juce::MidiKeyboardComponent> keys;
    juce::Rectangle<int> ownBand;
    juce::OwnedArray<ParamControl> controls;
    std::unique_ptr<PowerButton> power;
};

class EditPage : public juce::Component
{
public:
    explicit EditPage (ReverbProcessor& p) : detail (p) { addAndMakeVisible (detail); }
    void update (const std::vector<int>& modules)
    {
        if (modules != shown) { shown = modules; repaint(); }
        const bool known = std::find (shown.begin(), shown.end(), detail.current()) != shown.end();
        if (! known) select (shown.empty() ? -1 : shown.front());
        detail.refreshMeter();
    }
    void select (int m) { detail.show (m); repaint(); }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < (int) shown.size(); ++i)
        {
            const int m = shown[(size_t) i];
            const auto r = tab (i).toFloat().reduced (3.f, 2.f);
            const bool chosen = m == detail.current();
            g.setColour (juce::Colour (kModules[m].colour).withMultipliedBrightness (chosen ? 1.f : 0.5f));
            g.fillRoundedRectangle (r, 6.f);
            if (chosen) { g.setColour (col::cream); g.drawRoundedRectangle (r, 6.f, 2.f); }
            g.setColour (col::cream);
            g.setFont (juce::FontOptions (14.f, juce::Font::bold));
            g.drawFittedText (utf8 (kModules[m].name), tab (i).reduced (6, 2), juce::Justification::centred, 1, 0.6f);
        }
    }
    void resized() override { detail.setBounds (getLocalBounds().withTrimmedTop (50)); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < (int) shown.size(); ++i)
            if (tab (i).contains (e.getPosition())) select (shown[(size_t) i]);
    }

private:
    juce::Rectangle<int> tab (int i) const 
    {
        // Con muchos efectos se reparten en dos lineas
        const int n = juce::jmax (1, (int) shown.size()), lines = n > 12 ? 2 : 1, columns = (n + lines - 1) / lines;
        const int w = juce::jmin (160, getWidth() / columns), h = 46 / lines;
        return { (i % columns) * w, (i / columns) * h, w, h };
    }
    std::vector<int> shown;
    DetailPanel detail;
};

// Pagina Master: cuatro modulos fijos con su dibujo en vivo
class MasterPanel : public juce::Component
{
public:
    MasterPanel (ReverbProcessor& p, int m) : processor (p), module (m), power (p, m)
    {
        addAndMakeVisible (power);
        if (m == mMEq) { eq = std::make_unique<EqGraph> (p, m); addAndMakeVisible (*eq); }
        for (int i = 0; i < kNumParams; ++i)
            if (kParams[i].module == m)
                addAndMakeVisible (controls.add (new ParamControl (p, i, juce::Colour (kModules[m].colour), false)));
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const bool on = processor.isOn (module);
        const auto c = panelColour (processor, module).withMultipliedSaturation (on ? 1.f : 0.3f).withMultipliedBrightness (on ? 1.f : 0.6f);
        g.setGradientFill ({ c, 0.f, 0.f, c.darker (0.85f), 0.f, r.getBottom(), false });
        g.fillRoundedRectangle (r, 9.f);
        g.setColour (col::cream);
        g.setFont (juce::FontOptions (17.f, juce::Font::bold));
        g.drawText (utf8 (kModules[module].name), 40, 8, getWidth() - 50, 22, juce::Justification::centredLeft);

        if (eq) return;
        const auto screen = graph().toFloat();
        g.setColour (col::ink);
        g.fillRoundedRectangle (screen, 5.f);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (graph());
        const auto bright = on ? juce::Colour (0xffffe08a) : col::faint;
        if (module == mMRes)
        {
            g.setColour (bright);
            for (int b = 0; b < ReverbProcessor::kBands; ++b)
            {
                const float w = screen.getWidth() / (float) ReverbProcessor::kBands;
                g.fillRect (screen.getX() + (float) b * w + 1.f, screen.getY(), w - 2.f, juce::jmax (2.f, screen.getHeight() * processor.cuts[(size_t) b].load() / 24.f));
            }
        }
        else
        {
            const float db = (module == mMComp ? processor.compMeter : processor.limitMeter).load();
            g.setColour (bright);
            g.fillRect (screen.reduced (8.f, 0.f).withSizeKeepingCentre (screen.getWidth() - 16.f, 12.f).withWidth (juce::jlimit (0.f, 1.f, db / 20.f) * (screen.getWidth() - 16.f)));
            g.setFont (juce::FontOptions (13.f));
            g.drawText (utf8 ("Reducci\xc3\xb3n ") + juce::String (db, 1) + " dB", graph().reduced (10, 5), juce::Justification::topLeft);
        }
    }
    void resized() override
    {
        power.setBounds (8, 6, 26, 26);
        if (eq) eq->setBounds (graph());
        auto r = getLocalBounds().reduced (10);
        r.removeFromTop (30 + graphHeight());
        const auto list = visibleControls (processor, controls);
        const int n = (int) list.size(), columns = module == mMRes ? 4 : module == mMEq ? (n + 1) / 2 : n, rows = (n + columns - 1) / columns;
        const int h = r.getHeight() / rows;
        for (int i = 0; i < n; i += columns)
            placeRow (list, i, juce::jmin (n, i + columns), columns, r.removeFromTop (h), 3);
    }
    void refresh() { if (key != layoutKey (processor, module)) { key = layoutKey (processor, module); resized(); } repaint(); }
    juce::Rectangle<int> graph() const { return getLocalBounds().reduced (10).withTrimmedTop (26).withHeight (graphHeight()); }

private:
    int graphHeight() const { return module == mMEq ? 124 : module == mMRes ? 90 : 52; }
    std::unique_ptr<EqGraph> eq;
    ReverbProcessor& processor;
    const int module;
    PowerButton power;
    int key = -1;
    juce::OwnedArray<ParamControl> controls;
};

class MasterPage : public juce::Component
{
public:
    explicit MasterPage (ReverbProcessor& p) { for (int m = mMRes; m <= mMLim; ++m) addAndMakeVisible (panels.add (new MasterPanel (p, m))); }
    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (r.getHeight() * 61 / 100);
        panels[0]->setBounds (top.removeFromLeft (top.getWidth() * 42 / 100).reduced (4));
        panels[1]->setBounds (top.reduced (4));
        panels[2]->setBounds (r.removeFromLeft (r.getWidth() * 62 / 100).reduced (4));
        panels[3]->setBounds (r.reduced (4));
    }

    void refresh() { for (auto* p : panels) p->refresh(); }

private:
    juce::OwnedArray<MasterPanel> panels;
};

// Todo el contenido, a tamaño fijo; el editor lo escala
class Content : public juce::Component, private juce::Timer
{
public:
    static constexpr int kWidth = 1200, kHeight = 740;

    explicit Content (ReverbProcessor& p) : song (p), processor (p), edit (p), master (p), board (p),
        mix (p, pMix, col::ink, true), out (p, pOut, col::ink, true)
    {
        const char* names[] = { "Principal", "Editar", "M\xc3\xa1ster", "Pedalera" };
        for (int i = 0; i < 4; ++i)
        {
            tabs[i].setButtonText (utf8 (names[i]));
            tabs[i].setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0) | (i != 2 ? juce::Button::ConnectedOnRight : 0));
            tabs[i].onClick = [this, i] { showPage (i); };
            addAndMakeVisible (tabs[i]);
        }
        previous.setButtonText ("<");
        next.setButtonText (">");
        previous.onClick = [this] { stepPreset (-1); };
        next.onClick = [this] { stepPreset (1); };
        presetButton.onClick = [this] { if (page == 3) openBoardPresets(); else openPresets(); };
        masterPresets.onClick = [this] { openMasterPresets(); };
        for (auto* b : { &previous, &next, &presetButton }) addAndMakeVisible (b);
        addChildComponent (masterPresets);
        saveChain.setButtonText ("Guardar");
        saveMaster.setButtonText ("Guardar");
        analyse.setButtonText (utf8 ("Analizar canción"));
        saveChain.setTooltip (utf8 ("Guarda la fila de efectos completa como preset tuyo"));
        saveMaster.setTooltip (utf8 ("Guarda el máster como preset tuyo"));
        analyse.setTooltip (utf8 ("Escucha la canción y propone una masterización"));
        saveChain.onClick = [this] { askToSave (page == 3 ? UserPresets::board : UserPresets::chain, -1); };
        saveMaster.onClick = [this] { askToSave (UserPresets::master, -1); };
        analyse.onClick = [this] { song.open(); };
        song.onApply = [this] { refresh(); };
        addAndMakeVisible (saveChain);
        addAndMakeVisible (idioma);
        for (auto* b : { &saveMaster, &analyse }) addChildComponent (b);

        row.makeStrip = [this] (int m)
        {
            auto s = std::make_unique<Strip> (processor, m);
            s->onDragStart = [this] (Strip& t, const juce::MouseEvent& e) { startCarry (t.module, e.getEventRelativeTo (this).getPosition(), false); };
            s->onDragMove = [this] (Strip&, const juce::MouseEvent& e) { moveCarry (e.getEventRelativeTo (this).getPosition()); };
            s->onDragEnd = [this] (Strip&, const juce::MouseEvent& e) { drop (e.getEventRelativeTo (this).getPosition()); };
            s->onEdit = [this] (int module) { editModule (module); };
            // Se aplaza porque la casilla que lo pide se destruye al quitarla
            const juce::Component::SafePointer<Content> safe (this);
            s->onRemove = [safe] (int module)
            { juce::MessageManager::callAsync ([safe, module] { if (safe != nullptr) { safe->processor.removeFromChain (module); safe->refresh(); } }); };
            return s;
        };
        rowView.setViewedComponent (&row, false);
        rowView.setScrollBarsShown (false, true);
        rowView.setScrollBarThickness (12);
        row.onEmptyClick = [this] { search.grabKeyboardFocus(); openList(); };

        search.setTextToShowWhenEmpty ("Buscar efecto...", col::faint);
        search.setFont (juce::FontOptions (16.f));
        search.setIndents (12, 7);
        search.onTextChange = [this] { openList(); };
        search.onReturnKey = [this] { if (list.isVisible() && ! list.getTiles().empty()) { const int m = list.getTiles().front().id; closeList(); startCarry (m, getMouseXYRelative(), true); } };
        search.onEscapeKey = [this] { closeList(); };
        search.addMouseListener (this, true);

        list.onPick = [this] (int m, const juce::MouseEvent& e) { startCarry (m, e.getEventRelativeTo (this).getPosition(), false); };
        list.onDrag = [this] (int, const juce::MouseEvent& e) { moveCarry (e.getEventRelativeTo (this).getPosition()); };
        list.onRelease = [this] (int m, const juce::MouseEvent& e)
        {
            const auto pos = e.getEventRelativeTo (this).getPosition();
            // Un clic lo deja pegado al mouse; arrastrar y soltar tambien vale
            if (e.getDistanceFromDragStart() > 8) drop (pos); else startCarry (m, pos, true);
            closeList();
        };
        ghost.setInterceptsMouseClicks (false, false);
        catcher.owner = this;

        for (auto* c : std::initializer_list<juce::Component*> { &rowView, &edit, &master, &board, &search, &mix, &out }) addAndMakeVisible (c);
        for (auto* c : std::initializer_list<juce::Component*> { &list, &catcher, &ghost, &song, &prompt }) addChildComponent (c);
        setWantsKeyboardFocus (true);
        setSize (kWidth, kHeight);
        showPage (0);
        startTimerHz (20);
    }

    void editModule (int m) { edit.select (m); showPage (1); }
    void showPage (int i)
    {
        page = i;
        for (int t = 0; t < 4; ++t) tabs[t].setToggleState (t == i, juce::dontSendNotification);
        rowView.setVisible (i == 0);
        search.setVisible (i == 0);
        edit.setVisible (i == 1);
        master.setVisible (i == 2);
        board.setVisible (i == 3);
        saveChain.setTooltip (utf8 (i == 3 ? "Guarda la pedalera como preset tuyo" : "Guarda la fila de efectos completa como preset tuyo"));
        for (auto* b : { &masterPresets, &saveMaster, &analyse }) b->setVisible (i == 2);
        if (song.isVisible()) song.dismiss();
        closeList();
        refresh();
        repaint();
    }

    void refresh()
    {
        const auto chain = processor.chain();
        if (carried < 0)
        {
            row.update (chain);
            fitRow();
        }
        edit.update (chain);
        const auto chosen = page == 3 ? processor.boardName() : processor.chainName(), chosenMaster = processor.masterName();
        presetButton.setButtonText (chosen.isNotEmpty() ? chosen : juce::String (page == 3 ? "Elegir pedalera" : "Elegir preset"));
        masterPresets.setButtonText (chosenMaster.isNotEmpty() ? chosenMaster : utf8 ("Presets de máster y mezcla"));
        song.refresh();
        analyse.setButtonText (song.status());
        if (page == 2) master.refresh();
        if (page == 3) board.refresh();
        repaint (kMeter);
    }

    //== Efecto pegado al mouse
    void startCarry (int module, juce::Point<int> pos, bool sticky)
    {
        carried = module;
        ghost.module = module;
        row.setCarried (module);
        ghost.setVisible (true);
        ghost.toFront (false);
        catcher.setVisible (sticky);
        if (sticky) { catcher.toFront (false); ghost.toFront (false); grabKeyboardFocus(); }
        moveCarry (pos);
    }
    void moveCarry (juce::Point<int> pos)
    {
        if (carried < 0) return;
        ghost.setCentrePosition (pos);
        const auto inView = rowView.getLocalPoint (this, pos);
        if (rowView.getLocalBounds().contains (inView)) rowView.autoScroll (inView.x, inView.y, 50, 12);
        row.insertAt = targetSlot (pos);
        row.repaint();
    }
    void drop (juce::Point<int> pos)
    {
        if (carried < 0) return;
        const int slot = targetSlot (pos), module = carried;
        endCarry();
        if (slot >= 0) processor.place (module, slot);
        refresh();
    }
    void endCarry()
    {
        carried = -1;
        row.insertAt = -1;
        row.setCarried (-1);
        ghost.setVisible (false);
        catcher.setVisible (false);
    }
    // Otras palabras con las que se puede buscar
    static juce::String alias (int m)
    {
        return m == mFilter ? " wah vocales palabras talkbox peine" : m == mSampler ? " instrumento muestra adsr teclado zampler" : m == mPitch ? " robot formante garganta tono bajar subir octava transponer" : m == mMulti ? " compresor por bandas" : m == mPump ? " bombeo ducking" : m == mSat ? " saturador saturacion" : m == mReverb ? " plate spring shimmer vintage enorme" : m == mAuto ? " afinacion corregir voz cantar robot natural" : m == mDelay ? " eco" : m == mGate ? " gate" : m == mWobble ? " wow flutter" : m == mEq ? " ecualizador" : m == mOtt ? " compresion arriba multibanda" : m == mWide ? " estereo ancho wider" : m == mAir ? " brillo agudos excitador" : m == mDeEss ? " eses sibilancia deesser voz silbido" : m == mCrush ? " destruir machacar bateria compresor" : m == mCrystal ? " reversa granular eco pitch shimmer" : m == mThroat ? " formante voz boca vocal gigante duende raro" : m == mSpectral ? " congelar freeze susurro robot borroso derretir raro" : m == mFreq ? " anillo ring desplazador fantasma metalico raro" : m == mReson ? " cuerdas campana sitar piano botella raro" : m == mCloud ? " granular granos freeze textura raro" : m == mGlitch ? " stutter repetir cortar reversa raro" : "";
    }
    static juce::String aliasEn (int m) { return m == mFilter ? " wah vowels words comb" : m == mSampler ? " instrument sample keyboard" : m == mPitch ? " throat formant octave transpose" : m == mComp ? " compressor" : m == mThroat ? " formant mouth vowel giant weird" : m == mSpectral ? " freeze whisper blur melt spectral weird" : m == mFreq ? " ring mod shifter weird" : m == mReson ? " strings bell body weird" : m == mCloud ? " granular grains texture weird" : m == mGlitch ? " stutter reverse chop weird" : juce::String(); }
    void openList()
    {
        const auto wanted = plain (search.getText());
        std::vector<TileGrid::Tile> found;
        for (int m = 0; m < kNumModules; ++m)
            if (m != mTune && ! processor.isPresent (m) && (plain (utf8 (kModules[m].name)) + " " + plain (juce::Idioma::enIngles (utf8 (kModules[m].name))) + alias (m) + aliasEn (m)).contains (wanted))
                found.push_back ({ m, utf8 (kModules[m].name), utf8 (kModules[m].help), juce::Colour (kModules[m].colour), m });
        list.empty = utf8 ("Ning\xc3\xban efecto con ese nombre");
        list.setBounds (search.getX(), search.getBottom() + 4, TileGrid::kWide, TileGrid::heightFor ((int) found.size()));
        list.setTiles (std::move (found));
        list.setVisible (true);
        list.toFront (false);
        list.repaint();
    }
    void closeList()
    {
        list.setVisible (false);
        search.setText ({}, false);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::back);
        g.setColour (col::cream);
        g.fillRect (0, 0, kWidth, 58);
        g.fillRect (0, kHeight - 84, kWidth, 84);
        g.setColour (col::ink);
        g.setFont (juce::FontOptions (25.f, juce::Font::bold));
        g.drawText ("POLYTHEIST", 20, 8, 240, 28, juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (13.f));
        g.drawText ("todo en uno", 21, 33, 200, 16, juce::Justification::centredLeft);
        // Franja de colores bajo el titulo
        const int stripes[] = { mDist, mSat, mWobble, mEq, mReverb, mDelay, mChorus };
        for (int i = 0; i < 7; ++i)
        {
            g.setColour (juce::Colour (kModules[stripes[i]].colour));
            g.fillRect (i * kWidth / 7, 58, kWidth / 7 + 1, 5);
        }
        if (page == 0)
        {
            g.setColour (col::faint);
            g.setFont (juce::FontOptions (13.f));
            g.drawText (utf8 ("Elige un efecto y su\xc3\xa9ltalo en una casilla. Arrastra las tiras para cambiar el orden. Doble clic para editar."),
                        360, 72, kWidth - 380, 36, juce::Justification::centredLeft);
        }
        const float db = juce::Decibels::gainToDecibels (processor.level.load(), -60.f);
        g.setColour (col::creamDark);
        g.fillRoundedRectangle (kMeter.toFloat(), 4.f);
        g.setColour (db > -0.1f ? juce::Colour (0xffb23a3a) : juce::Colour (0xff3f9c86));
        g.fillRoundedRectangle (kMeter.toFloat().withWidth ((float) kMeter.getWidth() * juce::jlimit (0.f, 1.f, (db + 60.f) / 60.f)), 4.f);
        g.setColour (col::ink);
        g.setFont (juce::FontOptions (13.f));
        g.drawText (utf8 ("Nivel de salida"), kMeter.getX(), kMeter.getY() - 22, 200, 18, juce::Justification::centredLeft);
    }

    void resized() override
    {
        for (int i = 0, x = 322; i < 4; ++i) { auto& t = tabs[(i == 2 ? 3 : i == 3 ? 2 : i)]; t.setBounds (x, 13, 116, 32); x += 116; } // la Pedalera va antes que el Master
        idioma.setBounds (236, 16, 76, 26);
        previous.setBounds (800, 13, 32, 32);
        presetButton.setBounds (836, 13, 216, 32);
        next.setBounds (1056, 13, 32, 32);
        saveChain.setBounds (1096, 13, 84, 32);
        search.setBounds (16, 74, 330, 34);
        rowView.setBounds (14, 116, kWidth - 28, kHeight - 84 - 116 - 8);
        fitRow();
        edit.setBounds (16, 76, kWidth - 32, kHeight - 84 - 76 - 10);
        master.setBounds (12, 70, kWidth - 24, kHeight - 84 - 70 - 6);
        board.setBounds (14, 72, kWidth - 28, kHeight - 84 - 72 - 6);
        analyse.setBounds (464, kHeight - 60, 144, 36);
        masterPresets.setBounds (616, kHeight - 60, 250, 36);
        saveMaster.setBounds (872, kHeight - 60, 84, 36);
        prompt.setBounds (getLocalBounds());
        song.setBounds (getLocalBounds());
        mix.setBounds (kWidth - 230, kHeight - 82, 100, 80);
        out.setBounds (kWidth - 120, kHeight - 82, 100, 80);
    }

    //== Presets propios
    void askToSave (UserPresets::Kind kind, int module)
    {
        const juce::String heading = kind == UserPresets::chain ? utf8 ("Guardar todos los efectos") : kind == UserPresets::master ? utf8 ("Guardar el máster") : kind == UserPresets::board ? juce::String ("Guardar la pedalera") : "Guardar " + utf8 (kModules[module].name);
        prompt.ask (heading, {}, [kind, module] (const juce::String& n) { return UserPresets::fileFor (kind, module, n).existsAsFile(); },
                    [this, kind, module] (const juce::String& n) { const bool ok = processor.saveUserPreset (kind, module, n); refresh(); return ok; });
    }
    // Lo tuyo va arriba en los tres menus: guardar, cargar y borrar
    void addOwnPresets (juce::PopupMenu& menu, UserPresets::Kind kind, int module)
    {
        const juce::Component::SafePointer<Content> safe (this);
        menu.addItem ("Guardar como preset...", [safe, kind, module] { if (safe != nullptr) safe->askToSave (kind, module); });
        const auto files = UserPresets::list (kind, module);
        juce::PopupMenu own, trash;
        const auto now = kind == UserPresets::chain ? processor.chainName() : kind == UserPresets::master ? processor.masterName() : kind == UserPresets::board ? processor.boardName() : juce::String();
        for (const auto& file : files)
        {
            const auto name = file.getFileNameWithoutExtension();
            own.addItem (name, true, name == now, [safe, kind, module, file] { if (safe != nullptr) { safe->processor.loadUserPreset (kind, module, file); safe->refresh(); } });
            trash.addItem (name, [file] { file.moveToTrash(); });
        }
        if (! files.isEmpty())
        {
            own.addSeparator();
            own.addSubMenu ("Enviar a la papelera", trash);
            own.addItem ("Abrir la carpeta", [kind, module] { UserPresets::folder (kind, module).revealToUser(); });
        }
        menu.addSubMenu ("Mis presets", own, ! files.isEmpty());
        menu.addSeparator();
    }

    NamePrompt prompt;
    SongPanel song;

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey && song.isVisible()) { song.dismiss(); return true; }
        if (k == juce::KeyPress::escapeKey && carried >= 0) { endCarry(); refresh(); return true; }
        return false;
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (search.isParentOf (e.eventComponent) || e.eventComponent == &search) openList();
        else closeList();
    }

private:
    struct Ghost : public juce::Component
    {
        Ghost() { setSize (150, 56); setAlpha (0.92f); }
        void paint (juce::Graphics& g) override
        {
            if (module < 0) return;
            g.setColour (juce::Colour (kModules[module].colour));
            g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.f);
            g.setColour (col::cream);
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.f), 8.f, 2.f);
            drawIcon (g, module, { 8.f, 10.f, 36.f, 36.f }, col::cream);
            g.setFont (juce::FontOptions (15.f, juce::Font::bold));
            g.drawFittedText (utf8 (kModules[module].name), 52, 0, 92, 56, juce::Justification::centredLeft, 1);
        }
        int module = -1;
    };
    // Recibe el mouse mientras hay un efecto pegado a el
    struct Catcher : public juce::Component
    {
        void mouseMove (const juce::MouseEvent& e) override { owner->moveCarry (e.getPosition()); }
        void mouseDrag (const juce::MouseEvent& e) override { owner->moveCarry (e.getPosition()); }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (e.mods.isRightButtonDown()) { owner->endCarry(); owner->refresh(); }
            else owner->drop (e.getPosition());
        }
        Content* owner = nullptr;
    };

    static juce::String plain (const juce::String& s)
    {
        return s.toLowerCase().replaceCharacters (utf8 ("\xc3\xa1\xc3\xa9\xc3\xad\xc3\xb3\xc3\xba"), "aeiou").trim();
    }
    // Las tiras nunca bajan de un ancho comodo: si no caben, la fila se desplaza
    void fitRow()
    {
        const int w = juce::jmax (rowView.getWidth(), row.slots() * ChainRow::kMinSlot);
        row.setSize (w, rowView.getHeight() - (w > rowView.getWidth() ? rowView.getScrollBarThickness() : 0));
    }
    int targetSlot (juce::Point<int> pos) const
    {
        if (! rowView.getBounds().expanded (0, 20).contains (pos)) return -1;
        const int others = (int) processor.chain().size() - (processor.isPresent (carried) ? 1 : 0);
        return juce::jmin (others, row.slotAt (row.getLocalPoint (this, pos).x));
    }
    void stepPreset (int d)
    {
        if (page == 3)
        {
            const int count = (int) getBoardPresets().size(), at = processor.currentBoardPreset();
            processor.applyBoardPreset (at < 0 ? (d > 0 ? 0 : count - 1) : (at + d + count) % count);
            refresh();
            return;
        }
        const int n = (int) getPresets().size(), now = processor.currentPreset();
        processor.applyPreset (now < 0 ? (d > 0 ? 0 : n - 1) : (now + d + n) % n);
        refresh();
    }
    void openPresets()
    {
        juce::PopupMenu menu, sub;
        addOwnPresets (menu, UserPresets::chain, -1);
        const auto& all = getPresets();
        for (size_t i = 0; i < all.size(); ++i)
        {
            sub.addItem ((int) i + 1, utf8 (all[i].name), true, (int) i == processor.currentPreset());
            if (i + 1 == all.size() || std::strcmp (all[i].category, all[i + 1].category) != 0)
            {
                menu.addSubMenu (utf8 (all[i].category), sub);
                sub.clear();
            }
        }
        menu.setLookAndFeel (&getLookAndFeel());
        const juce::Component::SafePointer<Content> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton),
            [safe] (int result)
            { if (safe != nullptr && result > 0) { safe->processor.applyPreset (result - 1); safe->refresh(); } });
    }
    void openBoardPresets()
    {
        juce::PopupMenu menu, sub;
        addOwnPresets (menu, UserPresets::board, -1);
        const auto& all = getBoardPresets();
        for (size_t i = 0; i < all.size(); ++i)
        {
            sub.addItem ((int) i + 1, utf8 (all[i].name), true, (int) i == processor.currentBoardPreset());
            if (i + 1 == all.size() || std::strcmp (all[i].group, all[i + 1].group) != 0) { menu.addSubMenu (utf8 (all[i].group), sub); sub.clear(); }
        }
        menu.setLookAndFeel (&getLookAndFeel());
        const juce::Component::SafePointer<Content> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton),
            [safe] (int result) { if (safe != nullptr && result > 0) { safe->processor.applyBoardPreset (result - 1); safe->refresh(); } });
    }
    void openMasterPresets()
    {
        juce::PopupMenu menu, sub;
        const juce::Component::SafePointer<Content> safe (this);
        addOwnPresets (menu, UserPresets::master, -1);
        const auto now = processor.masterName();
        juce::PopupMenu byGenre;
        for (int g = 0; g < (int) getGenres().size(); ++g)
        {
            sub.clear();
            for (int c = 0; c < kCharacters; ++c)
                sub.addItem (utf8 (kCharacterInfo[c].name), true, now == ReverbProcessor::genreName (g, c),
                             [safe, g, c] { if (safe != nullptr) { safe->processor.applyGenre (g, c); safe->refresh(); } });
            byGenre.addSubMenu (utf8 (getGenres()[(size_t) g].name), sub);
        }
        menu.addSubMenu (utf8 ("Masterización por género"), byGenre);
        const auto& all = getMasterPresets();
        std::vector<const char*> groups;
        for (const auto& p : all)
            if (std::none_of (groups.begin(), groups.end(), [&] (const char* g) { return std::strcmp (g, p.group) == 0; })) groups.push_back (p.group);
        for (auto* group : groups)
        {
            sub.clear();
            for (size_t i = 0; i < all.size(); ++i)
                if (std::strcmp (all[i].group, group) == 0) sub.addItem ((int) i + 1, utf8 (all[i].name), true, (int) i == processor.currentMasterPreset());
            menu.addSubMenu (utf8 (group), sub);
        }
        menu.setLookAndFeel (&getLookAndFeel());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (masterPresets),
            [safe] (int result)
            { if (safe != nullptr && result > 0) { safe->processor.applyMasterPreset (result - 1); safe->refresh(); } });
    }
    void timerCallback() override
    {
        refresh();
        if (carried >= 0) moveCarry (getMouseXYRelative()); // sigue desplazando la fila si el mouse espera en un borde
    }

    const juce::Rectangle<int> kMeter { 24, kHeight - 40, 420, 14 };
    ReverbProcessor& processor;
    juce::BotonIdioma idioma;
    juce::TextButton tabs[4], previous, next, presetButton, masterPresets, saveChain, saveMaster, analyse;
    juce::TextEditor search;
    ChainRow row;
    juce::Viewport rowView; // despues de row: se destruye antes que ella
    EditPage edit;
    MasterPage master;
public:
    BoardPage board;
private:
    ParamControl mix, out;
public:
    TileGrid list;
private:
    Catcher catcher;
    Ghost ghost;
    int page = 0, carried = -1;
};

inline void openModulePresets (ReverbProcessor& p, int module, juce::Component& button)
{
    juce::PopupMenu menu, sub;
    menu.addSectionHeader ("Presets de " + utf8 (kModules[module].name));
    if (auto* content = button.findParentComponentOfClass<Content>()) content->addOwnPresets (menu, UserPresets::effect, module);
    const auto& all = getModulePresets();
    // Los que tienen grupo (por uso o por equipo) van en submenus
    std::vector<const char*> groups;
    for (size_t i = 0; i < all.size(); ++i)
    {
        if (all[i].module != kModules[module].letter) continue;
        if (all[i].group == nullptr) menu.addItem ((int) i + 1, utf8 (all[i].name));
        else if (std::none_of (groups.begin(), groups.end(), [&] (const char* g) { return std::strcmp (g, all[i].group) == 0; })) groups.push_back (all[i].group);
    }
    for (auto* group : groups)
    {
        sub.clear();
        for (size_t i = 0; i < all.size(); ++i)
            if (all[i].module == kModules[module].letter && all[i].group != nullptr && std::strcmp (all[i].group, group) == 0)
                sub.addItem ((int) i + 1, utf8 (all[i].name));
        menu.addSubMenu (utf8 (group), sub);
    }
    menu.setLookAndFeel (&button.getLookAndFeel());
    const juce::Component::SafePointer<juce::Component> safe (&button);
    auto* processor = &p;
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (button),
        [safe, processor] (int result) { if (safe != nullptr && result > 0) processor->applyModulePreset (result - 1); });
}

class ReverbEditor : public juce::AudioProcessorEditor
{
public:
    explicit ReverbEditor (ReverbProcessor& p) : AudioProcessorEditor (p), content (p)
    {
        setLookAndFeel (&look);
        addAndMakeVisible (content);
        setResizable (true, true);
        setResizeLimits (Content::kWidth * 6 / 10, Content::kHeight * 6 / 10, Content::kWidth * 2, Content::kHeight * 2);
        getConstrainer()->setFixedAspectRatio ((double) Content::kWidth / Content::kHeight);
        setSize (Content::kWidth, Content::kHeight);
    }
    ~ReverbEditor() override { setLookAndFeel (nullptr); }
    void resized() override { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) Content::kWidth)); }

private:
    RetroLook look;
    juce::TooltipWindow tooltips { this };

public:
    Content content;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbEditor)
};
