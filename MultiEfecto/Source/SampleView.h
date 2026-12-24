#pragma once
#include "EqGraph.h"

// Onda del sample: suelta aqui un audio, o arrastra las marcas de inicio, fin y bucle
class SampleView : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    SampleView (ReverbProcessor& p, bool small) : processor (p), compact (small)
    {
        if (! compact)
        {
            load.setButtonText ("Cargar audio");
            load.onClick = [this] { choose(); };
            addAndMakeVisible (load);
        }
        startTimerHz (20);
    }
    void resized() override { load.setBounds (getWidth() - 134, 6, 128, 24); }

    void choose()
    {
        chooser = std::make_unique<juce::FileChooser> ("Elige un audio", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        const juce::Component::SafePointer<SampleView> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult().existsAsFile()) safe->open (c.getResult()); });
    }
    void open (const juce::File& file) { failed = ! processor.loadSample (file); repaint(); }

    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() == 1; }
    void fileDragEnter (const juce::StringArray&, int, int) override { over = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { over = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override { over = false; open (juce::File (files[0])); }

    // 0 inicio, 1 fin, 2 bucle
    float markerX (int i) const
    {
        const float a = processor.value (pYStart), b = processor.value (pYEnd), loop = juce::jlimit (juce::jmin (a, b), juce::jmax (a, b), processor.value (pYLStart));
        const float at = i == 0 ? a : i == 1 ? b : processor.value (pYRev) > 0.5f ? a + b - loop : loop;
        return 0.01f * at * (float) getWidth();
    }
    bool loops() const { return processor.value (pYMode) > 1.5f; }
    void mouseDown (const juce::MouseEvent& e) override
    {
        dragging = -1;
        if (compact || processor.sample() == nullptr) return;
        float best = 12.f;
        for (int i = 0; i < (loops() ? 3 : 2); ++i)
            if (const float d = std::abs (e.position.x - markerX (i)); d < best) { best = d; dragging = i; }
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (dragging >= 0) moveMarker (dragging, e.position.x); }
    void moveMarker (int i, float x)
    {
        float v = juce::jlimit (0.f, 100.f, 100.f * x / (float) getWidth());
        const float a = processor.value (pYStart), b = processor.value (pYEnd);
        if (i == 0) v = juce::jmin (v, b - 0.1f);
        if (i == 1) v = juce::jmax (v, a + 0.1f);
        if (i == 2 && processor.value (pYRev) > 0.5f) v = a + b - v;
        processor.setParam (i == 0 ? pYStart : i == 1 ? pYEnd : pYLStart, juce::jlimit (0.f, 100.f, v));
        repaint();
    }
    void mouseUp (const juce::MouseEvent& e) override
    { if (dragging < 0 && ! e.mouseWasDraggedSinceMouseDown() && (compact || processor.sample() == nullptr)) choose(); dragging = -1; }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (col::ink.withAlpha (0.85f));
        g.fillRoundedRectangle (r, 5.f);
        const auto yellow = juce::Colour (0xffffe08a);
        const auto* data = processor.sample();
        if (data == nullptr)
        {
            g.setColour (col::cream);
            g.setFont (juce::FontOptions (compact ? 12.f : 15.f));
            g.drawFittedText (failed ? utf8 ("No pude abrir ese archivo") : compact ? juce::String ("Cargar audio") : utf8 ("Suelta aqu\xc3\xad un audio o pulsa Cargar audio"),
                              getLocalBounds().reduced (6).withTrimmedRight (compact ? 0 : 130), juce::Justification::centred, 2);
        }
        else
        {
            const int w = getWidth(), size = data->size();
            const float mid = r.getCentreY(), half = 0.46f * r.getHeight(), a = markerX (0), b = markerX (1);
            for (int x = 0; x < w; ++x)
            {
                const int from = (int) ((juce::int64) x * size / w), to = juce::jmax (from + 1, (int) ((juce::int64) (x + 1) * size / w));
                float top = 0.f;
                // Con audios largos basta con mirar una parte de las muestras
                for (int i = from, jump = juce::jmax (1, (to - from) / 64); i < to && i < size; i += jump)
                    top = juce::jmax (top, std::abs (data->ch[0][(size_t) i]), std::abs (data->ch[1][(size_t) i]));
                g.setColour ((float) x >= a && (float) x <= b ? yellow : col::faint.withAlpha (0.6f));
                g.fillRect ((float) x, mid - half * juce::jmin (1.f, top), 1.f, juce::jmax (1.f, 2.f * half * juce::jmin (1.f, top)));
            }
            if (! compact)
            {
                if (const int parts = Sampler::kParts[juce::roundToInt (processor.value (pYChop))]; parts > 0)
                {
                    g.setColour (col::cream.withAlpha (0.5f));
                    for (int i = 1; i < parts; ++i) g.fillRect (a + (b - a) * (float) i / (float) parts, 0.f, 1.f, r.getHeight());
                }
                const char* names[] = { "Inicio", "Fin", "Bucle" };
                g.setFont (juce::FontOptions (12.f, juce::Font::bold));
                for (int i = 0; i < (loops() ? 3 : 2); ++i)
                {
                    const float x = juce::jlimit (0.f, r.getWidth() - 2.f, markerX (i));
                    g.setColour (i == 2 ? juce::Colour (0xff7fd1c0) : col::cream);
                    g.fillRect (x, 0.f, 2.f, r.getHeight());
                    g.drawText (names[i], juce::Rectangle<float> (i == 1 ? x - 54.f : x + 5.f, r.getBottom() - 17.f, 50.f, 15.f), i == 1 ? juce::Justification::centredRight : juce::Justification::centredLeft);
                }
                g.setColour (col::cream);
                g.drawText ((failed ? utf8 ("No pude abrir ese archivo. Sigue: ") : juce::String()) + processor.sampleName(), 8, 5, getWidth() - 150, 16, juce::Justification::centredLeft);
            }
            if (const float at = processor.samplePosition.load(); at >= 0.f) { g.setColour (juce::Colours::white); g.fillRect (at * r.getWidth(), 0.f, 1.5f, r.getHeight()); }
        }
        if (over) { g.setColour (yellow); g.drawRoundedRectangle (r.reduced (1.f), 5.f, 2.f); }
    }

private:
    void timerCallback() override
    {
        double now = (double) (juce::pointer_sized_int) processor.sample() + processor.samplePosition.load();
        for (int p : { pYStart, pYEnd, pYLStart, pYMode, pYRev, pYChop }) now = now * 1.37 + processor.value (p);
        if (now != seen) { seen = now; repaint(); }
    }
    ReverbProcessor& processor;
    const bool compact;
    juce::TextButton load;
    std::unique_ptr<juce::FileChooser> chooser;
    bool over = false, failed = false;
    int dragging = -1;
    double seen = -1.0;
};
