#pragma once
#include "Processor.h"

// Aspecto de cada sinte: colores y tipo de mando
struct Style
{
    juce::Colour back, plate, line, text, dim, accent, second, third;
    bool knobs;
    const char* title; const char* subtitle;
};
inline const Style& styleOf (int m)
{
    using C = juce::Colour;
    static const Style s[] = {
        { C (0xff17171a), C (0xff0d0d0f), C (0xff5a5a5e), C (0xfff2efe6), C (0xff9d9a92), C (0xffe8792b), C (0xff4f8fd0), C (0xffd8d2c0), true,  "MINI 70", "una voz, tres osciladores y escalera" },
        { C (0xff232427), C (0xff18191b), C (0xff4a4c52), C (0xffeceae4), C (0xff9a9c9f), C (0xffd9443a), C (0xff4a90c4), C (0xffe9e4d6), false, "JU-60", "seis voces y chorus de cubetas" },
        { C (0xff1d1a18), C (0xff100f0e), C (0xff6b5a48), C (0xfff4ede0), C (0xffa79a88), C (0xffe0453a), C (0xffd9a441), C (0xffc9b79a), true,  "PRO-5", "cinco voces con poly-mod" },
        { C (0xff2a2320), C (0xff1b1614), C (0xff5b4a43), C (0xfff0eae2), C (0xffaa9c92), C (0xff35b5a6), C (0xffc77f58), C (0xffa9c9a4), false, "FM-7", "seis operadores y 32 algoritmos" } };
    return s[juce::jlimit (0, ss::kModels - 1, m)];
}

class SuperLook : public juce::LookAndFeel_V4
{
public:
    SuperLook() { use (0); }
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

// Perilla o deslizador, segun el sinte
class Dial : public Control
{
public:
    Dial (const ss::Def& d, juce::Colour c, const Style& s, bool knob, juce::String label = {}) : name (label.isEmpty() ? u8 (d.name) : label), def (d), style (s), round (knob)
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
    const ss::Def& def; const Style& style; const bool round;
    std::unique_ptr<juce::SliderParameterAttachment> link;
};

// Lista de opciones con una luz en la elegida
class Choice : public Control
{
public:
    Choice (const ss::Def& d, juce::Colour c, const Style& s) : def (d), style (s), colour (c), options (optionsOf (d)) { setTitle (u8 (d.name)); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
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
    const ss::Def& def; const Style& style;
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

// Dibujo del algoritmo: abajo los operadores que suenan, encima los que modulan. Un clic elige operador.
class AlgorithmView : public juce::Component
{
public:
    explicit AlgorithmView (SuperProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTitle ("Algoritmo"); }
    struct Node { float x = 0; int depth = 0; std::vector<int> into; bool loop = false; };
    static std::array<Node, 6> build (int alg)
    {
        std::array<Node, 6> n;
        std::vector<int> bus[3];
        for (int k = 0; k < 6; ++k)
        {
            const int op = 5 - k, f = ss::kAlgorithms[alg][k], in = (f >> 4) & 3, out = f & 3;
            if (in > 0) for (int m : bus[in]) n[(size_t) m].into.push_back (op);
            if ((f & 4) == 0) bus[out].clear();
            if (out > 0) bus[out].push_back (op);
            n[(size_t) op].loop = (f & 64) != 0;
        }
        float at = 0;
        for (int op = 0; op < 6; ++op) if (n[(size_t) op].into.empty()) n[(size_t) op].x = at++;
        for (int op = 0; op < 6; ++op) if (! n[(size_t) op].into.empty())
        {
            auto& a = n[(size_t) op]; float sum = 0;
            for (int t : a.into) { sum += n[(size_t) t].x; a.depth = juce::jmax (a.depth, n[(size_t) t].depth + 1); }
            a.x = sum / (float) a.into.size();
        }
        for (int d = 1; d < 6; ++d) // los que caen en el mismo sitio se separan
        {
            std::vector<Node*> row; for (auto& a : n) if (a.depth == d) row.push_back (&a);
            std::stable_sort (row.begin(), row.end(), [] (Node* a, Node* b) { return a->x < b->x; });
            for (size_t i = 1; i < row.size(); ++i) if (row[i]->x < row[i - 1]->x + 1.f)
            {
                size_t from = i; while (from > 0 && row[from]->x - row[from - 1]->x < 1.f) { --from; break; }
                const float push = row[i - 1]->x + 1.f - row[i]->x; row[i]->x += push;
                for (size_t j = from; j <= i; ++j) row[j]->x -= 0.5f * push;
            }
        }
        return n;
    }
    juce::Rectangle<float> box (const std::array<Node, 6>& n, int op) const
    {
        float lo = 99, hi = -99; int deep = 0; for (auto& a : n) { lo = juce::jmin (lo, a.x); hi = juce::jmax (hi, a.x); deep = juce::jmax (deep, a.depth); }
        const float stepX = juce::jmin (44.f, ((float) getWidth() - 20.f) / (hi - lo + 1.f)), stepY = juce::jmin (36.f, ((float) getHeight() - 22.f) / (float) (deep + 1));
        const float cx = (float) getWidth() * 0.5f + (n[(size_t) op].x - 0.5f * (lo + hi)) * stepX, cy = (float) getHeight() - 14.f - stepY * ((float) n[(size_t) op].depth + 0.5f);
        return juce::Rectangle<float> (juce::jmin (28.f, stepX - 6.f), juce::jmin (22.f, stepY - 9.f)).withCentre ({ cx, cy });
    }
    int algorithm() const { return juce::jlimit (0, 31, juce::roundToInt (proc.value (ss::fm, ss::dAlg)) - 1); }
    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (ss::fm); const auto n = build (algorithm());
        g.setColour (juce::Colour (0xff0f1a14)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.f);
        g.setColour (s.dim);
        for (int i = 0; i < 6; ++i)
        {
            const auto a = box (n, i);
            for (int t : n[(size_t) i].into) g.drawLine ({ a.getCentreX(), a.getBottom(), box (n, t).getCentreX(), box (n, t).getY() }, 1.6f);
            if (n[(size_t) i].into.empty()) g.drawLine ({ a.getCentreX(), a.getBottom(), a.getCentreX(), (float) getHeight() - 9.f }, 1.6f);
            if (n[(size_t) i].loop) { juce::Path p; p.startNewSubPath (a.getCentreX(), a.getY()); p.lineTo (a.getCentreX(), a.getY() - 5.f); p.lineTo (a.getRight() + 5.f, a.getY() - 5.f); p.lineTo (a.getRight() + 5.f, a.getCentreY()); p.lineTo (a.getRight(), a.getCentreY()); g.strokePath (p, juce::PathStrokeType (1.4f)); }
        }
        g.fillRect (12.f, (float) getHeight() - 9.f, (float) getWidth() - 24.f, 1.6f);
        for (int i = 0; i < 6; ++i)
        {
            const auto a = box (n, i); const bool on = i == proc.shownOp, carrier = n[(size_t) i].into.empty();
            g.setColour (carrier ? s.accent : s.second); g.fillRoundedRectangle (a, 3.f);
            if (on) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (a.expanded (1.5f), 4.f, 2.f); }
            g.setColour (juce::Colours::black); g.setFont (juce::FontOptions (13.f, juce::Font::bold)); g.drawText (juce::String (i + 1), a, juce::Justification::centred);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { const auto n = build (algorithm()); for (int i = 0; i < 6; ++i) if (box (n, i).expanded (4.f).contains (e.position) && onPick) onPick (i); }
    std::function<void (int)> onPick;
private:
    SuperProcessor& proc;
};

// Forma de la envolvente del operador elegido
class CurveView : public juce::Component
{
public:
    explicit CurveView (SuperProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (ss::fm); const auto r = getLocalBounds().toFloat().reduced (8.f, 10.f);
        g.setColour (juce::Colour (0xff0f1a14)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.f);
        auto v = [&] (int k) { return proc.value (ss::fm, ss::opIndex (proc.shownOp, k)); };
        float level = v (ss::oL4), spans[5], total = 0, levels[5] = { v (ss::oL1), v (ss::oL2), v (ss::oL3), v (ss::oL3), v (ss::oL4) };
        for (int i = 0; i < 5; ++i)
        {
            const float rate = i == 3 ? 0.f : v (ss::oR1 + (i == 4 ? 3 : i));
            spans[i] = i == 3 ? 0.5f : 0.05f + std::pow (juce::jlimit (0.f, 1.f, std::abs (levels[i] - level) / 99.f), 0.7f) * std::pow (2.f, (60.f - rate) / 24.f) * 0.5f;
            spans[i] = juce::jmin (3.f, spans[i]); level = levels[i]; total += spans[i];
        }
        juce::Path p; float x = r.getX(); auto y = [&] (float l) { return r.getBottom() - l / 99.f * r.getHeight(); };
        p.startNewSubPath (x, y (v (ss::oL4)));
        g.setColour (s.line);
        for (int i = 0; i < 5; ++i) { x += spans[i] / total * r.getWidth(); p.lineTo (x, y (levels[i])); if (i < 4) g.drawVerticalLine (juce::roundToInt (x), r.getY(), r.getBottom()); }
        g.setColour (s.accent); g.strokePath (p, juce::PathStrokeType (2.2f));
        p.lineTo (x, r.getBottom()); p.lineTo (r.getX(), r.getBottom()); p.closeSubPath(); g.setColour (s.accent.withAlpha (0.18f)); g.fillPath (p);
    }
private:
    SuperProcessor& proc;
};

class SuperContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1320, H = 800;
    // Que hay en cada hueco: un control del sinte, uno general, uno del operador elegido, el nivel de un operador o un dibujo
    enum Code { kGeneral = 1000, kOperator = 2000, kOpLevel = 3000, kDiagram = 4000, kCurve = 4001 };
    struct Item { int code; Control* control = nullptr; juce::Component* part = nullptr; float width = 50.f; };
    struct Panel
    {
        juce::String title; int row; juce::Colour colour; std::vector<Item> items; juce::Rectangle<int> area;
        float weight() const { float w = 12.f; for (auto& i : items) w += i.width; return w; }
    };

    explicit SuperContent (SuperProcessor& p) : proc (p), keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        for (int m = 0; m < ss::kModels; ++m)
        {
            tabs.push_back (std::make_unique<FlatButton> (u8 (styleOf (m).title), styleOf (m).accent));
            addAndMakeVisible (*tabs.back());
            tabs.back()->onClick = [this, m] { proc.setModel (m); build(); };
            tabs.back()->setTooltip (u8 (styleOf (m).subtitle));
        }
        for (auto* b : std::initializer_list<juce::Button*> { &prev, &next, &sound, &menu }) addAndMakeVisible (b);
        prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); };
        sound.onClick = [this] { presetMenu(); }; menu.onClick = [this] { soundMenu(); };
        keys.setAvailableRange (24, 108); keys.setOctaveForMiddleC (3);
        addAndMakeVisible (keys);
        setSize (W, H);
        build();
        startTimerHz (24);
    }
    ~SuperContent() override { setLookAndFeel (nullptr); }

    // Monta la ventana del sinte elegido
    void build()
    {
        using namespace ss;
        shown = proc.model();
        const auto& s = styleOf (shown);
        look.use (shown); setLookAndFeel (&look);
        panels.clear(); controls.clear(); extras.clear();
        auto range = [] (int from, int to) { std::vector<int> v; for (int i = from; i <= to; ++i) v.push_back (i); return v; };
        auto gen = [&] (int lev) { return std::vector<int> { lev, kGeneral + gVol, kGeneral + gTune, kGeneral + gBend, kGeneral + gVar, kGeneral + gSpread, kGeneral + gVel }; };
        const auto a = s.accent, b = s.second, c = s.third;
        switch (shown)
        {
            case mini:
                add ("CONTROLES", 0, c, { mGlideOn, mGlide, mWheel, mMix, mOscMod, mFiltMod });
                add ("OSCILADOR 1", 0, b, { mR1, mW1 }); add ("OSCILADOR 2", 0, b, { mR2, mF2, mW2 }); add ("OSCILADOR 3", 0, b, { mR3, mF3, mW3, mK3 });
                add ("MEZCLA", 1, a, { mV1, mV2, mV3, mNoise, mPink, mFeed }); add ("FILTRO", 1, b, { mCut, mRes, mCon, mKey }); add ("CONTORNO DEL FILTRO", 1, b, { mA1, mD1, mS1 });
                add ("CONTORNO DEL VOLUMEN", 2, a, { mA2, mD2, mS2 }); add ("TECLAS", 2, c, { mRelease, mPrio, mRetrig }); add ("GENERAL", 2, c, gen (mLev));
                break;
            case juno:
                add ("LFO", 0, b, { jRate, jDelay }); add ("DCO", 0, a, { jRange, jLfo, jPwm, jPwmSrc, jPulse, jSaw, jSub, jNoise }); add ("HPF", 0, b, { jHpf });
                add ("VCF", 1, a, { jCut, jRes, jPol, jEnv, jLfoF, jKey }); add ("VCA", 1, b, { jVca }); add ("ENV", 1, a, { jA, jD, jS, jR }); add ("CHORUS", 1, c, { jChorus });
                add ("TECLAS", 2, c, { jModel, jVoices, jKeys }); add ("PORTAMENTO", 2, b, { jGlideOn, jGlide }); add ("RUEDA", 2, b, { jWheel }); add ("GENERAL", 2, c, gen (jLev));
                break;
            case prophet:
                add ("POLY-MOD", 0, a, range (pxEnv, pxCut)); add ("LFO", 0, b, { pRate, pWave }); add ("RUEDA", 0, b, { pWheel, pMix, pwA, pwB, pwPw, pwCut }); add ("TECLAS", 0, c, { pKeys, pVoices, pGlideOn, pGlide });
                add ("OSCILADOR A", 1, b, range (pTuneA, pSync)); add ("OSCILADOR B", 1, b, range (pTuneB, pKeyB)); add ("MEZCLA", 1, a, { pVa, pVb, pNoise });
                add ("FILTRO", 2, a, range (pCut, pRev)); add ("ENV. FILTRO", 2, b, range (pA1, pR1)); add ("ENV. VOLUMEN", 2, b, range (pA2, pR2)); add ("GENERAL", 2, c, gen (pLev));
                break;
            default:
                add ("ALGORITMO", 0, a, { kDiagram, dAlg, dFb, dSync, dTrans }); add ("NIVEL DE LOS OPERADORES", 0, b, range (kOpLevel, kOpLevel + 5)); add ("LFO", 0, c, range (dRate, dPms));
                add ("OPERADOR", 1, a, { kOperator + oMode, kOperator + oCoarse, kOperator + oFine, kOperator + oDet, kOperator + oVel, kOperator + oRs, kOperator + oAms });
                add ("ENVOLVENTE", 1, a, { kCurve, kOperator + oR1, kOperator + oR2, kOperator + oR3, kOperator + oR4, kOperator + oL1, kOperator + oL2, kOperator + oL3, kOperator + oL4 });
                add ("NIVEL SEGÚN LA TECLA", 2, a, range (kOperator + oBp, kOperator + oRc)); add ("ENVOLVENTE DE TONO", 2, c, range (dPR1, dPL4)); add ("TECLAS", 2, b, { dKeys, dGlideOn, dGlide, dWheel }); add ("GENERAL", 2, c, gen (dLev));
        }
        for (int m = 0; m < kModels; ++m) tabs[(size_t) m]->setToggleState (m == shown, juce::dontSendNotification);
        for (auto* k : { &sound, &menu }) k->colour = s.third;
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, s.accent.withAlpha (0.75f));
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, s.accent.withAlpha (0.2f));
        connectAll(); resized(); refresh();
    }
    juce::String idOf (const Item& i) const
    {
        if (i.code >= kDiagram) return {};
        if (i.code >= kOpLevel) return SuperProcessor::idOf (ss::fm, ss::opIndex (i.code - kOpLevel, ss::oLvl));
        if (i.code >= kOperator) return SuperProcessor::idOf (ss::fm, ss::opIndex (proc.shownOp, i.code - kOperator));
        if (i.code >= kGeneral) return ss::globalDefs[i.code - kGeneral].id;
        return SuperProcessor::idOf (shown, i.code);
    }
    void connectAll() { for (auto& p : panels) for (auto& i : p.items) if (i.control) i.control->connect (proc.state, idOf (i)); titleOp(); }
    void pickOp (int op) { proc.shownOp = juce::jlimit (0, 5, op); connectAll(); repaint(); }
    void refresh() { sound.setButtonText (proc.names[shown]); repaint(); }
    void step (int d) { proc.step (d); proc.updateHostDisplay(); after(); }
    void choose (int i) { proc.applyPreset (proc.model(), i); proc.updateHostDisplay(); after(); }
    void after() { if (proc.model() != shown) build(); else refresh(); }

    void resized() override
    {
        int x = 196;
        for (auto& t : tabs) { t->setBounds (x, 12, 92, 36); x += 95; }
        prev.setBounds (594, 13, 34, 34); sound.setBounds (632, 13, 330, 34); next.setBounds (966, 13, 34, 34); menu.setBounds (1012, 13, 130, 34);
        for (int r = 0; r < 3; ++r)
        {
            const int gap = 6, room = W - 48, y = 68 + r * 206;
            float need = 0; int count = 0;
            for (auto& p : panels) if (p.row == r) { need += p.weight(); ++count; }
            if (count == 0) continue;
            const float unit = (float) (room - gap * (count - 1)) / need; float px = 24.f;
            for (auto& p : panels) if (p.row == r)
            {
                const float w = p.weight() * unit;
                p.area = juce::Rectangle<float> (px, (float) y, w, 200.f).toNearestInt(); px += w + (float) gap;
                float cx = (float) p.area.getX() + 6.f; const float inner = ((float) p.area.getWidth() - 12.f) / (p.weight() - 12.f);
                for (auto& i : p.items)
                {
                    const float cw = i.width * inner; const auto b = juce::Rectangle<float> (cx, (float) y + 26.f, cw, 170.f).toNearestInt().reduced (1, 0); cx += cw;
                    if (i.control) i.control->setBounds (b); else if (i.part) i.part->setBounds (b.reduced (3, 4));
                }
            }
        }
        keys.setBounds (24, 694, W - 48, 96); keys.setKeyWidth ((float) (W - 48) / 50.f);
    }

    void paint (juce::Graphics& g) override
    {
        const auto& s = styleOf (shown);
        g.fillAll (s.back);
        // Costados: madera en los analogicos americanos, metal en los japoneses
        for (int side = 0; side < 2; ++side)
        {
            const juce::Rectangle<float> r (side == 0 ? 0.f : (float) W - 18.f, 60.f, 18.f, (float) H - 60.f);
            const bool wood = s.knobs; const juce::Colour c1 = wood ? juce::Colour (0xff7a4a26) : s.back.brighter (0.25f), c2 = wood ? juce::Colour (0xff4a2a14) : s.back.darker (0.3f);
            g.setGradientFill ({ c1, r.getX(), 0, c2, r.getRight(), 0, false }); g.fillRect (r);
            if (wood) { g.setColour (juce::Colours::black.withAlpha (0.16f)); for (int i = 0; i < 6; ++i) g.fillRect (r.getX() + 2.f + (float) i * 2.9f, r.getY(), i % 2 ? 0.8f : 1.4f, r.getHeight()); }
        }
        g.setGradientFill ({ juce::Colour (0xff34363b), 0, 0, juce::Colour (0xff1c1d20), 0, 60, false }); g.fillRect (0, 0, W, 60);
        g.setColour (juce::Colour (0xffeceae4)); g.setFont (juce::FontOptions (23.f, juce::Font::bold)); g.drawText ("SUPER SYNTH", 16, 7, 172, 28, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff9a9c9f)); g.setFont (juce::FontOptions (11.f)); g.drawFittedText (u8 (s.subtitle), 17, 35, 172, 16, juce::Justification::centredLeft, 1, 0.75f);
        for (int m = 0; m < ss::kModels; ++m) { g.setColour (styleOf (m).accent.withAlpha (m == shown ? 1.f : 0.45f)); g.fillRect (W * m / ss::kModels, 58, W / ss::kModels, 3); }

        const int total = shown == ss::mini ? 1 : shown == ss::juno ? (proc.value (ss::juno, ss::jVoices) > 0.5f ? 12 : 6) : shown == ss::prophet ? (proc.value (ss::prophet, ss::pVoices) > 0.5f ? 10 : 5) : proc.value (ss::fm, ss::dKeys) > 0.5f ? 1 : 16;
        const int on = proc.playing.load();
        for (int i = 0; i < total; ++i) { g.setColour (i < on ? s.accent : juce::Colour (0xff45403c)); g.fillEllipse (1158.f + (float) (i % 8) * 18.f, total <= 8 ? 18.f : 12.f + (float) (i / 8) * 13.f, 9.f, 9.f); }
        const float db = juce::Decibels::gainToDecibels (proc.meter.load(), -48.f);
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (1158.f, 41.f, 146.f, 7.f, 3.f);
        g.setColour (db > -1.5f ? juce::Colour (0xffd9483b) : juce::Colour (0xff63b07a)); g.fillRoundedRectangle (1158.f, 41.f, 146.f * juce::jlimit (0.f, 1.f, (db + 48.f) / 48.f), 7.f, 3.f);

        for (auto& p : panels)
        {
            const auto r = p.area.toFloat();
            g.setColour (s.plate); g.fillRoundedRectangle (r, 5.f);
            if (s.knobs) // titulo impreso sobre el panel, con su linea
            {
                g.setColour (s.line); g.drawRoundedRectangle (r.reduced (0.5f), 5.f, 1.f);
                g.setColour (p.colour); g.fillRect (r.getX() + 8.f, r.getY() + 21.f, r.getWidth() - 16.f, 2.f);
                g.setColour (s.text);
            }
            else { g.setColour (p.colour); g.fillRoundedRectangle (r.withHeight (20.f), 4.f); g.setColour (juce::Colours::black); }
            g.setFont (juce::FontOptions (12.5f, juce::Font::bold)); g.drawFittedText (p.title, p.area.withHeight (20).reduced (4, 0), juce::Justification::centred, 1, 0.65f);
        }
    }

    SuperProcessor& proc;
    std::vector<std::unique_ptr<FlatButton>> tabs;
    FlatButton prev { "<", juce::Colours::grey }, next { ">", juce::Colours::grey }, sound { "", juce::Colours::grey }, menu { "Mis sonidos", juce::Colours::grey };
    std::vector<Panel> panels;
    int shown = -1;

private:
    SuperLook look;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<std::unique_ptr<juce::Component>> extras;
    juce::MidiKeyboardComponent keys;
    std::unique_ptr<juce::FileChooser> chooser;
    double drawn = 0;

    void add (const char* title, int row, juce::Colour colour, std::vector<int> codes)
    {
        using namespace ss;
        const auto& s = styleOf (shown);
        Panel p { u8 (title), row, colour, {}, {} };
        for (int code : codes)
        {
            Item it { code };
            if (code == kDiagram) { auto v = std::make_unique<AlgorithmView> (proc); v->onPick = [this] (int op) { pickOp (op); }; it.part = v.get(); it.width = 190.f; addAndMakeVisible (*v); extras.push_back (std::move (v)); }
            else if (code == kCurve) { auto v = std::make_unique<CurveView> (proc); it.part = v.get(); it.width = 200.f; addAndMakeVisible (*v); extras.push_back (std::move (v)); }
            else
            {
                const auto& d = code >= kOpLevel ? opDefs[oLvl] : code >= kOperator ? opDefs[code - kOperator] : code >= kGeneral ? globalDefs[code - kGeneral] : defOf (shown, code);
                std::unique_ptr<Control> c;
                if (d.kind == 'c') { c = std::make_unique<Choice> (d, colour, s); it.width = 62.f; }
                else c = std::make_unique<Dial> (d, colour, s, s.knobs, code >= kOpLevel ? "Op " + juce::String (code - kOpLevel + 1) : juce::String());
                it.control = c.get(); addAndMakeVisible (*c); controls.push_back (std::move (c));
            }
            p.items.push_back (it);
        }
        panels.push_back (std::move (p));
    }
    void titleOp()
    {
        if (shown != ss::fm) return;
        for (auto& p : panels)
        {
            if (p.title.startsWith ("OPERADOR")) p.title = "OPERADOR " + juce::String (proc.shownOp + 1) + u8 (" (elígelo en el dibujo)");
            if (p.title.startsWith ("ENVOLVENTE") && p.row == 1) p.title = "ENVOLVENTE DEL OPERADOR " + juce::String (proc.shownOp + 1);
        }
    }
    void timerCallback() override
    {
        if (proc.model() != shown) build();
        else if (sound.getButtonText() != proc.names[shown]) refresh();
        repaint (1150, 0, W - 1150, 57);
        if (shown == ss::fm)
        {
            double now = proc.value (ss::fm, ss::dAlg); for (int k = ss::oR1; k <= ss::oL4; ++k) now = now * 101.0 + proc.value (ss::fm, ss::opIndex (proc.shownOp, k)), now -= std::floor (now / 1e12) * 1e12;
            if (std::abs (now - drawn) > 0.5) { drawn = now; for (auto& e : extras) e->repaint(); }
        }
    }
    void presetMenu()
    {
        juce::PopupMenu m, sub; m.setLookAndFeel (&look);
        const int model = proc.model(); juce::String family;
        for (int i = 0; i < ss::kPresetCount[model]; ++i)
        {
            const auto f = u8 (ss::presetFamily (model, i));
            if (f != family && family.isNotEmpty()) { m.addSubMenu (family, sub); sub = {}; }
            family = f; sub.addItem (i + 1, u8 (ss::presetName (model, i)), true, i == proc.chosen[model]);
        }
        m.addSubMenu (family, sub);
        juce::Component::SafePointer<SuperContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sound), [self] (int r) { if (self && r > 0) self->choose (r - 1); });
    }
    void soundMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&look);
        m.addItem (1, "Guardar este sonido...");
        auto files = SuperProcessor::userFolder().findChildFiles (juce::File::findFiles, false, "*.supersynth"); files.sort();
        if (! files.isEmpty()) m.addSectionHeader ("Guardados");
        for (int i = 0; i < files.size(); ++i) m.addItem (10 + i, files[i].getFileNameWithoutExtension());
        juce::Component::SafePointer<SuperContent> self (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menu), [self, files] (int r)
        {
            if (! self || r == 0) return;
            if (r == 1) self->save();
            else if (self->proc.loadSound (files[r - 10])) self->after();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Super Synth", u8 ("No pude abrir ese sonido: el archivo está dañado."));
        });
    }
    void save()
    {
        SuperProcessor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Guardar este sonido", SuperProcessor::userFolder().getChildFile ("Mi sonido.supersynth"), "*.supersynth");
        juce::Component::SafePointer<SuperContent> self (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [self] (const juce::FileChooser& c)
        {
            const auto f = c.getResult();
            if (! self || f == juce::File()) return;
            if (self->proc.saveSound (f.withFileExtension ("supersynth"))) self->refresh();
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Super Synth", u8 ("No pude guardar el sonido en esa carpeta."));
        });
    }
};

class SuperEditor : public juce::AudioProcessorEditor
{
public:
    explicit SuperEditor (SuperProcessor& p) : AudioProcessorEditor (p), content (p)
    {
        addAndMakeVisible (content);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio ((double) SuperContent::W / SuperContent::H);
        setResizeLimits (792, 480, 2640, 1600);
        setSize (1188, 720);
    }
    void resized() override { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) SuperContent::W)); content.setTopLeftPosition (0, 0); }
    SuperContent content;
};
