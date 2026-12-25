#pragma once
#include "Look.h"

// Una banda de EQ: que parametros la mueven. type: 0 paso alto, 1 graves, 2 campana, 3 agudos, 4 paso bajo. -1 = no tiene.
// En los pasos, "q" es la pendiente.
struct EqBand { int type, freq, gain, q; };

inline std::vector<EqBand> eqBandsOf (int module)
{
    switch (module)
    {
        case mReverb: return { { 0, pRHp, -1, pRHpS }, { 1, pRLowF, pRLowG, -1 }, { 2, pRMidF, pRMidG, -1 }, { 3, pRHighF, pRHighG, -1 }, { 4, pRLp, -1, pRLpS } };
        case mDelay:  return { { 0, pDHp, -1, pDHpS }, { 1, pDLowF, pDLowG, -1 }, { 2, pDMidF, pDMidG, -1 }, { 3, pDHighF, pDHighG, -1 }, { 4, pDLp, -1, pDLpS } };
        case mEq:     return { { 0, pEqHp, -1, pEqHpS }, { 1, pLowF, pLow, -1 }, { 2, pEqM2F, pEqM2, pEqM2Q }, { 2, pMidF, pMid, pMidQ }, { 3, pHighF, pHigh, -1 }, { 4, pEqLp, -1, pEqLpS } };
        case mMEq:    return { { 0, pQCut, -1, pQHpS }, { 1, pQLowF, pQLow, -1 }, { 2, pQM1F, pQM1, pQM1Q }, { 2, pQM2F, pQM2, pQM2Q }, { 3, pQHighF, pQHigh, -1 }, { 4, pQLp, -1, pQLpS } };
        default:      return {};
    }
}

// Curva real de la EQ con un punto por banda: se arrastran, la rueda cambia el ancho y doble clic los pone en cero
class EqGraph : public juce::Component, private juce::Timer
{
public:
    EqGraph (ReverbProcessor& p, int m, bool small = false) : processor (p), module (m), compact (small), bands (eqBandsOf (m)), sound (small ? 60 : 240)
    {
        setInterceptsMouseClicks (! compact, false);
        startTimerHz (30);
    }

    // Lee el sonido que pasa ahora por esta EQ
    bool listen() { return sound.update (processor.soundOf (module), (float) processor.rate); }
    float loudestHz() const { return SpectrumView::hzAt ((float) std::distance (sound.after.begin(), std::max_element (sound.after.begin(), sound.after.end())) / (float) (sound.after.size() - 1)); }

    int bandAt (juce::Point<float> pos) const
    {
        int best = -1;
        float nearest = 26.f;
        for (int b = 0; b < (int) bands.size(); ++b)
            if (const float d = ! hasBand (b) ? 1000.f : pointOf (b).getDistanceFrom (pos); d < nearest) { nearest = d; best = b; }
        return best;
    }
    juce::Point<float> pointOf (int b) const
    {
        const auto& k = bands[(size_t) b];
        const float edge = compact ? 0.f : 10.f;
        return { juce::jlimit (area().getX() + edge, area().getRight() - edge, xFor (snapped (processor, k.freq, processor.value (k.freq)))), yFor (k.gain >= 0 ? snapped (processor, k.gain, processor.value (k.gain)) : 0.f) };
    }
    bool hasBand (int b) const { const auto& k = bands[(size_t) b]; return showsNow (processor, k.gain >= 0 ? k.gain : k.freq); }
    void moveBand (int b, juce::Point<float> pos)
    {
        const auto& k = bands[(size_t) b];
        const auto r = area();
        set (k.freq, snapped (processor, k.freq, hzFor (pos.x)));
        if (k.gain >= 0) set (k.gain, snapped (processor, k.gain, (r.getCentreY() - pos.y) * 2.f * kRange / r.getHeight()));
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const bool on = processor.isOn (module);
        const auto bright = on ? juce::Colour (0xffffe08a) : col::faint;
        g.setColour (col::ink.withAlpha (compact ? 0.6f : 1.f));
        g.fillRoundedRectangle (r, 5.f);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (getLocalBounds());
        const auto a = area();
        if (! compact)
        {
            g.setFont (juce::FontOptions (11.f));
            for (float db : { -12.f, 0.f, 12.f })
            {
                g.setColour (col::faint.withAlpha (db == 0.f ? 0.55f : 0.25f));
                g.drawHorizontalLine ((int) yFor (db), a.getX(), a.getRight());
            }
            for (float hz : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
            {
                g.setColour (col::faint.withAlpha (0.25f));
                g.drawVerticalLine ((int) xFor (hz), r.getY(), r.getBottom());
                g.setColour (col::faint);
                g.drawText (hz < 1000.f ? juce::String ((int) hz) : juce::String ((int) (hz / 1000.f)) + "k", (int) xFor (hz) + 3, getHeight() - 14, 32, 12, juce::Justification::centredLeft);
            }
        }
        drawSound (g, sound.after, juce::Colour (0xff5fc4b0), true);
        if (! compact)
        {
            drawSound (g, sound.before, col::cream.withAlpha (0.45f), false);
            g.setColour (col::faint);
            g.setFont (juce::FontOptions (11.f));
            g.drawText (utf8 ("Color: despu\xc3\xa9s de la EQ.  L\xc3\xadnea: antes"), getLocalBounds().reduced (8, 4), juce::Justification::topLeft);
            if (cursor >= 0.f && hover < 0 && held < 0) { g.setColour (col::cream.withAlpha (0.5f)); g.drawVerticalLine ((int) cursor, r.getY(), r.getBottom()); }
        }
        const float fs = (float) processor.rate;
        EqSet filters;
        filters.build (eqStateOf (module, [this] (int p) { return processor.value (p); }), fs);
        juce::Path curve, fill;
        const int steps = compact ? 60 : 220;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps, hz = juce::jmin (20.f * std::pow (1000.f, t), 0.49f * fs);
            const float db = filters.magnitudeDb (hz, fs);
            const juce::Point<float> pt (a.getX() + t * a.getWidth(), yFor (juce::jlimit (-40.f, 40.f, db)));
            if (i == 0) { curve.startNewSubPath (pt); fill.startNewSubPath (pt.x, yFor (0.f)); } else curve.lineTo (pt);
            fill.lineTo (pt);
        }
        fill.lineTo (a.getRight(), yFor (0.f));
        fill.closeSubPath();
        g.setColour (bright.withAlpha (0.18f));
        g.fillPath (fill);
        g.setColour (bright);
        g.strokePath (curve, juce::PathStrokeType (compact ? 1.6f : 2.2f));
        if (compact) return;

        for (int b = 0; b < (int) bands.size(); ++b)
        {
            if (! hasBand (b)) continue;
            const bool active = b == held || (held < 0 && b == hover);
            const auto dot = juce::Rectangle<float> (18.f, 18.f).withCentre (pointOf (b)).expanded (active ? 2.f : 0.f);
            g.setColour (juce::Colour (kModules[kDots[bands.size() > 5 ? b : b < 2 ? b : b + 1]].colour).withMultipliedSaturation (on ? 1.f : 0.3f));
            g.fillEllipse (dot);
            g.setColour (col::cream);
            g.drawEllipse (dot, active ? 2.4f : 1.4f);
            g.setFont (juce::FontOptions (11.f, juce::Font::bold));
            g.drawText (juce::String (b + 1), dot, juce::Justification::centred);
        }
        const int shown = held >= 0 ? held : hover;
        g.setColour (shown >= 0 || cursor >= 0.f ? bright : col::faint);
        g.setFont (juce::FontOptions (12.5f));
        juce::String text = utf8 ("Arrastra los puntos");
        if (shown >= 0)
        {
            const auto& k = bands[(size_t) shown];
            text = shownText (processor, k.freq, processor.value (k.freq));
            if (k.gain >= 0) text << "   " << shownText (processor, k.gain, processor.value (k.gain));
            if (k.type == 0 || k.type == 4)
                text = utf8 (k.type == 0 ? "Paso alto   " : "Paso bajo   ") + text + "   " + (processor.value (k.q) < 0.5f ? utf8 ("pendiente normal") : processor.state.getParameter (kParams[k.q].id)->getCurrentValueAsText() + "/oct");
            else if (k.q >= 0 && showsNow (processor, k.q)) text << "   " << valueText (k.q, processor.value (k.q));
        }
        else if (cursor >= 0.f) text = valueText (bands[0].freq, juce::jlimit (20.f, 20000.f, hzFor (cursor)));
        g.drawText (text, getLocalBounds().reduced (8, 4), juce::Justification::topRight);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        cursor = e.position.x;
        const int b = bandAt (e.position);
        setMouseCursor (b >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
        hover = b;
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; cursor = -1.f; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        held = bandAt (e.position);
        if (held < 0) return;
        grab = pointOf (held) - e.position;
        gesture (true);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (held >= 0 && e.getDistanceFromDragStart() > 1) moveBand (held, e.position + grab); }
    void mouseUp (const juce::MouseEvent&) override { if (held >= 0) gesture (false); held = -1; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int b = bandAt (e.position);
        if (b < 0) return;
        const auto& k = bands[(size_t) b];
        processor.setParam (k.gain >= 0 ? k.gain : k.freq, k.gain >= 0 ? 0.f : kParams[k.freq].def);
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const int b = bandAt (e.position);
        if (b < 0 || bands[(size_t) b].q < 0) return;
        const int q = bands[(size_t) b].q;
        // En los pasos la rueda cambia la pendiente; en las campanas, el ancho
        if (kParams[q].kind == kChoice) { if (std::abs (w.deltaY) > 0.01f) processor.setParam (q, juce::jlimit (0.f, kParams[q].max, processor.value (q) + (w.deltaY > 0.f ? 1.f : -1.f))); return; }
        processor.setParam (q, juce::jlimit (kParams[q].min, kParams[q].max, processor.value (q) * std::pow (2.f, 1.5f * w.deltaY)));
    }

private:
    static int modelParam (int m) { return m == mReverb ? pREqModel : m == mDelay ? pDEqModel : m == mEq ? pEqModel : pQModel; }
    static constexpr float kRange = 18.f;
    static constexpr int kDots[] = { mMagnet, mDist, mSat, mEq, mDelay, mPhaser };
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (compact ? 0.f : 6.f, 0.f); }
    float hzFor (float x) const { return SpectrumView::hzAt ((x - area().getX()) / area().getWidth()); }
    float xFor (float hz) const { return area().getX() + area().getWidth() * std::log (hz / 20.f) / std::log (1000.f); }
    float yFor (float db) const { return area().getCentreY() - db * area().getHeight() / (2.f * kRange); }
    // La musica tiene menos energia arriba: se inclina 3 dB por octava para que los agudos tambien se vean
    void drawSound (juce::Graphics& g, const std::vector<float>& levels, juce::Colour colour, bool filled) const
    {
        const auto a = area();
        const int n = (int) levels.size();
        juce::Path line;
        bool any = false;
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i / (float) (n - 1), raw = levels[(size_t) i];
            const float db = raw <= SpectrumView::kFloor + 0.5f ? -84.f : raw + 3.f * std::log2 (SpectrumView::hzAt (t) / 1000.f);
            any |= db > -83.f;
            const juce::Point<float> pt (a.getX() + t * a.getWidth(), a.getBottom() + 1.f - a.getHeight() * juce::jlimit (0.f, 1.f, (db + 84.f) / 84.f));
            if (i == 0) line.startNewSubPath (pt); else line.lineTo (pt);
        }
        if (! any) return;
        g.setColour (colour);
        if (! filled) { g.strokePath (line, juce::PathStrokeType (1.f)); return; }
        g.strokePath (line, juce::PathStrokeType (1.2f));
        line.lineTo (a.getRight(), a.getBottom() + 2.f);
        line.lineTo (a.getX(), a.getBottom() + 2.f);
        line.closeSubPath();
        g.setColour (colour.withAlpha (0.3f));
        g.fillPath (line);
    }
    juce::RangedAudioParameter* param (int p) const { return processor.state.getParameter (kParams[p].id); }
    void set (int p, float v) { param (p)->setValueNotifyingHost (param (p)->convertTo0to1 (juce::jlimit (kParams[p].min, kParams[p].max, v))); }
    void gesture (bool begin)
    {
        for (int p : { bands[(size_t) held].freq, bands[(size_t) held].gain })
            if (p >= 0) { if (begin) param (p)->beginChangeGesture(); else param (p)->endChangeGesture(); }
    }
    void timerCallback() override
    {
        if (! isShowing()) return;
        const bool moving = listen();
        float sum = (processor.isOn (module) ? 1.f : 0.f) + 0.31f * processor.value (modelParam (module));
        for (int p = 0; p < kNumParams; ++p) if (kParams[p].module == module) sum += (1.f + 0.013f * (float) p) * processor.value (p);
        if (moving || sum != last) { last = sum; repaint(); }
    }

    ReverbProcessor& processor;
    const int module;
    const bool compact;
    const std::vector<EqBand> bands;
    juce::Point<float> grab;
    SpectrumView sound;
    float cursor = -1.f;
    int hover = -1, held = -1;
    float last = -1.f;
};
