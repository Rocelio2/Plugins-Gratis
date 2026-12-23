#include <juce_audio_utils/juce_audio_utils.h>
#include "EffectChain.h"
#include "Presets.h"

namespace
{
struct Knob { const char* id; const char* name; float min, max, def, centre; const char* unit; };

const Knob knobs[] = {
    // Reverb (0-7)
    { "mix",    "Mezcla",             0.f,   100.f,  30.f,  50.f,  " %"  },
    { "decay",  "Duraci\xc3\xb3n",    0.3f,  15.f,   2.5f,  3.f,   " s"  },
    { "size",   "Tama\xc3\xb1o",      0.f,   100.f,  55.f,  50.f,  " %"  },
    { "pre",    "Retraso",            0.f,   200.f,  15.f,  50.f,  " ms" },
    { "width",  "Est\xc3\xa9reo",     0.f,   100.f,  100.f, 50.f,  " %"  },
    { "warmth", "Calidez",            0.f,   100.f,  50.f,  50.f,  " %"  },
    { "motion", "Movimiento",         0.f,   100.f,  50.f,  50.f,  " %"  },
    { "lowcut", "Corte graves",       20.f,  500.f,  120.f, 120.f, " Hz" },
    // 80s (8-9)
    { "gate",   "Corte",              50.f,  600.f,  250.f, 250.f, " ms" },
    { "sens",   "Umbral",             -60.f, 0.f,    -30.f, -30.f, " dB" },
    // Delay (10-13)
    { "dtime",  "Tiempo",             20.f,  1500.f, 375.f, 375.f, " ms" },
    { "dfb",    "Repeticiones",       0.f,   90.f,   35.f,  45.f,  " %"  },
    { "dtone",  "Tono",               0.f,   100.f,  50.f,  50.f,  " %"  },
    { "dlevel", "Nivel",              0.f,   100.f,  0.f,   50.f,  " %"  },
    // Compresion (14-15)
    { "comp",   "Cantidad",           0.f,   100.f,  0.f,   50.f,  " %"  },
    { "duck",   "Bajar con voz",      0.f,   100.f,  0.f,   50.f,  " %"  },
    // EQ (16-18)
    { "low",    "Graves",             -12.f, 12.f,   0.f,   0.f,   " dB" },
    { "mid",    "Medios",             -12.f, 12.f,   0.f,   0.f,   " dB" },
    { "high",   "Agudos",             -12.f, 12.f,   0.f,   0.f,   " dB" },
    // Saturacion (19-21)
    { "sdrive", "Fuerza",             0.f,   100.f,  30.f,  50.f,  " %"  },
    { "stone",  "Brillo",             0.f,   100.f,  60.f,  50.f,  " %"  },
    { "smix",   "Mezcla sat.",        0.f,   100.f,  0.f,   50.f,  " %"  },
    // Shimmer (22-23)
    { "shimmer", "Cantidad brillo",   0.f,   100.f,  0.f,   50.f,  " %"  },
    { "shtone", "Tono brillo",        0.f,   100.f,  50.f,  50.f,  " %"  },
    // Chorus (24-26)
    { "crate",  "Velocidad",          0.05f, 5.f,    0.6f,  0.8f,  " Hz" },
    { "cdepth", "Profundidad",        0.f,   100.f,  50.f,  50.f,  " %"  },
    { "cmix",   "Mezcla chorus",      0.f,   100.f,  0.f,   50.f,  " %"  },
    // Lo-fi (27-29)
    { "lbits",  "Bits",               4.f,   16.f,   8.f,   10.f,  " bits" },
    { "lwobble", "Vaiv\xc3\xa9n",     0.f,   100.f,  40.f,  50.f,  " %"  },
    { "lmix",   "Mezcla lo-fi",       0.f,   100.f,  0.f,   50.f,  " %"  },
};

struct Section { const char* title; int first, count, row; };
const Section sections[] = {
    { "Reverb", 0, 8, 0 },
    { "Bater\xc3\xad" "a 80s", 8, 2, 1 },
    { "Delay", 10, 4, 1 },
    { "Compresi\xc3\xb3n (solo reverb)", 14, 2, 1 },
    { "EQ (solo reverb)", 16, 3, 2 },
    { "Saturaci\xc3\xb3n", 19, 3, 2 },
    { "Shimmer", 22, 2, 2 },
    { "Chorus", 24, 3, 3 },
    { "Lo-fi", 27, 3, 3 },
};

juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }

juce::StringArray syncNames() { return { "Libre", "1/2", "1/4", "1/8 con puntillo", "1/8", "1/8 tresillo", "1/16" }; }
const float syncBeats[] = { 0.f, 2.f, 1.f, 0.75f, 0.5f, 1.f / 3.f, 0.25f };
juce::StringArray intervalNames() { return { "Octava +", "Quinta", "Octava -" }; }
const float intervalRatios[] = { 2.f, 1.4983f, 0.5f };
juce::StringArray orderNames() { return { "Antes de la reverb", utf8 ("Despu\xc3\xa9s de la reverb") }; }

const juce::Colour kBack (0xff16181d), kPanel (0xff20242c), kAccent (0xffe8a45c), kText (0xffe9e4db);
}

class ReverbProcessor : public juce::AudioProcessor
{
public:
    ReverbProcessor()
        : AudioProcessor (BusesProperties()
                              .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "ReverbSuave", createLayout())
    {
        for (size_t i = 0; i < std::size (knobs); ++i)
            knobValues[i] = state.getRawParameterValue (knobs[i].id);
        eighties = state.getRawParameterValue ("eighties");
        sync = state.getRawParameterValue ("sync");
        delayOrder = state.getRawParameterValue ("dorder");
        chorusOrder = state.getRawParameterValue ("corder");
        lofiOrder = state.getRawParameterValue ("lorder");
        interval = state.getRawParameterValue ("interval");
        freeze = state.getRawParameterValue ("freeze");
        satOrder = state.getRawParameterValue ("sorder");
    }

    void prepareToPlay (double sampleRate, int) override
    {
        chain.setParams (readParams());
        chain.prepare (sampleRate);
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        if (auto* head = getPlayHead())
            if (auto position = head->getPosition())
                if (auto b = position->getBpm())
                    bpm = juce::jmax (20.0, *b);
        chain.setParams (readParams());

        auto* left = buffer.getWritePointer (0);
        auto* right = getTotalNumOutputChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        const bool stereoIn = right != nullptr && getTotalNumInputChannels() > 1;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float l = left[i], r = stereoIn ? right[i] : l;
            chain.process (l, r);
            left[i] = right != nullptr ? l : 0.5f * (l + r);
            if (right != nullptr)
                right[i] = r;
        }
    }

    void applyPreset (int index)
    {
        const auto& preset = getPresets()[(size_t) index];
        for (auto* p : getParameters())
        {
            auto* param = dynamic_cast<juce::RangedAudioParameter*> (p);
            if (param == nullptr)
                continue;
            float v = param->getDefaultValue();
            for (auto& pv : preset.values)
                if (param->paramID == pv.id)
                    v = param->convertTo0to1 (pv.value);
            param->beginChangeGesture();
            param->setValueNotifyingHost (v);
            param->endChangeGesture();
        }
        state.state.setProperty ("preset", index, nullptr);
    }

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
        const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
        return (out == stereo && (in == stereo || in == mono)) || (out == mono && in == mono);
    }

    void releaseResources() override {}
    void reset() override { chain.reset(); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Reverb Suave"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return juce::jmax (get ("decay"), get ("dlevel") > 0.f ? 20.f : 0.f) + 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        if (auto xml = state.copyState().createXml())
            copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int bytes) override
    {
        if (auto xml = getXmlFromBinary (data, bytes))
            if (xml->hasTagName (state.state.getType()))
                state.replaceState (juce::ValueTree::fromXml (*xml));
    }

    juce::AudioProcessorValueTreeState state;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (auto& k : knobs)
        {
            juce::NormalisableRange<float> range (k.min, k.max);
            range.setSkewForCentre (k.centre);
            const juce::String unit (k.unit);
            const int decimals = (unit == " s" || std::strcmp (k.id, "crate") == 0) ? 2 : (unit == " dB" ? 1 : 0);
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID (k.id, 1), utf8 (k.name), range, k.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                    [unit, decimals] (float v, int)
                    { return (decimals > 0 ? juce::String (v, decimals) : juce::String (juce::roundToInt (v))) + unit; })));
        }
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID ("eighties", 1), "Modo 80s", false));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID ("sync", 1), "Delay al tempo", syncNames(), 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID ("dorder", 1), "Orden del delay", orderNames(), 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID ("sorder", 1), utf8 ("Orden de la saturaci\xc3\xb3n"), orderNames(), 1));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID ("corder", 1), "Orden del chorus", orderNames(), 1));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID ("lorder", 1), "Orden del lo-fi", orderNames(), 1));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID ("interval", 1), "Intervalo del shimmer", intervalNames(), 0));
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID ("freeze", 1), "Congelar", false));
        return layout;
    }

    float get (const char* id) const
    {
        for (size_t i = 0; i < std::size (knobs); ++i)
            if (std::strcmp (knobs[i].id, id) == 0)
                return knobValues[i]->load();
        jassertfalse;
        return 0.f;
    }

    ChainParams readParams() const
    {
        ChainParams p;
        p.mix = get ("mix") * 0.01f;
        p.reverb.decay = get ("decay");
        p.reverb.size = get ("size") * 0.01f;
        p.reverb.preDelayMs = get ("pre");
        p.reverb.width = get ("width") * 0.01f;
        p.reverb.warmth = get ("warmth") * 0.01f;
        p.reverb.motion = get ("motion") * 0.01f;
        p.reverb.lowCutHz = get ("lowcut");
        p.eighties = eighties->load() > 0.5f;
        p.gateMs = get ("gate");
        p.gateThreshDb = get ("sens");
        const int division = juce::roundToInt (sync->load());
        p.delayMs = division == 0 ? get ("dtime") : (float) (60000.0 / bpm) * syncBeats[division];
        p.delayFeedback = get ("dfb") * 0.01f;
        p.delayTone = get ("dtone") * 0.01f;
        p.delayLevel = get ("dlevel") * 0.01f;
        p.delayAfter = delayOrder->load() > 0.5f;
        p.comp = get ("comp") * 0.01f;
        p.duck = get ("duck") * 0.01f;
        p.lowDb = get ("low");
        p.midDb = get ("mid");
        p.highDb = get ("high");
        p.satDrive = get ("sdrive") * 0.01f;
        p.satTone = get ("stone") * 0.01f;
        p.satMix = get ("smix") * 0.01f;
        p.satAfter = satOrder->load() > 0.5f;
        p.reverb.freeze = freeze->load() > 0.5f;
        p.shimmer = get ("shimmer") * 0.01f;
        p.shimmerTone = get ("shtone") * 0.01f;
        p.shimmerRatio = intervalRatios[juce::roundToInt (interval->load())];
        p.chorusHz = get ("crate");
        p.chorusDepth = get ("cdepth") * 0.01f;
        p.chorusMix = get ("cmix") * 0.01f;
        p.chorusAfter = chorusOrder->load() > 0.5f;
        p.lofiBits = get ("lbits");
        p.lofiWobble = get ("lwobble") * 0.01f;
        p.lofiMix = get ("lmix") * 0.01f;
        p.lofiAfter = lofiOrder->load() > 0.5f;
        return p;
    }

    EffectChain chain;
    double bpm = 120.0;
    std::array<std::atomic<float>*, std::size (knobs)> knobValues {};
    std::atomic<float> *eighties = nullptr, *sync = nullptr, *delayOrder = nullptr, *satOrder = nullptr,
                       *chorusOrder = nullptr, *lofiOrder = nullptr, *interval = nullptr, *freeze = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbProcessor)
};

class SoftLook : public juce::LookAndFeel_V4
{
public:
    SoftLook()
    {
        setColour (juce::Slider::textBoxTextColourId, kText);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, kText);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (8.f);
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto c = area.getCentre();
        const float angle = start + pos * (end - start);
        const juce::PathStrokeType stroke (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        juce::Path track, value;
        track.addCentredArc (c.x, c.y, r, r, 0.f, start, end, true);
        value.addCentredArc (c.x, c.y, r, r, 0.f, start, angle, true);
        g.setColour (kBack);
        g.strokePath (track, stroke);
        g.setColour (kAccent);
        g.strokePath (value, stroke);

        g.setColour (kPanel.brighter (0.18f));
        g.fillEllipse (juce::Rectangle<float> (2.f * r - 14.f, 2.f * r - 14.f).withCentre (c));
        g.setColour (kText);
        g.drawLine ({ c.getPointOnCircumference (r * 0.35f, angle), c.getPointOnCircumference (r * 0.68f, angle) }, 3.f);
    }
};

class ReverbEditor : public juce::AudioProcessorEditor
{
    using State = juce::AudioProcessorValueTreeState;

public:
    explicit ReverbEditor (ReverbProcessor& p) : AudioProcessorEditor (p)
    {
        setLookAndFeel (&look);
        for (auto& k : knobs)
        {
            auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
            s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
            addAndMakeVisible (s);
            sliderLinks.add (new State::SliderAttachment (p.state, k.id, *s));
            auto* l = labels.add (new juce::Label ({}, utf8 (k.name)));
            l->setJustificationType (juce::Justification::centred);
            addAndMakeVisible (l);
        }

        addAndMakeVisible (eighties);
        eightiesLink = std::make_unique<State::ButtonAttachment> (p.state, "eighties", eighties);
        setUpCombo (p, syncBox, syncLink, "sync", syncNames());
        setUpCombo (p, delayOrder, delayOrderLink, "dorder", orderNames());
        addAndMakeVisible (freeze);
        freezeLink = std::make_unique<State::ButtonAttachment> (p.state, "freeze", freeze);
        setUpCombo (p, chorusOrder, chorusOrderLink, "corder", orderNames());
        setUpCombo (p, lofiOrder, lofiOrderLink, "lorder", orderNames());
        setUpCombo (p, interval, intervalLink, "interval", intervalNames());
        setUpCombo (p, satOrder, satOrderLink, "sorder", orderNames());

        for (int i = 0; i < (int) getPresets().size(); ++i)
            presets.addItem (utf8 (getPresets()[(size_t) i].name), i + 1);
        presets.setTextWhenNothingSelected ("Elegir preset...");
        presets.setSelectedId ((int) p.state.state.getProperty ("preset", -1) + 1, juce::dontSendNotification);
        presets.onChange = [this, &p]
        {
            if (presets.getSelectedId() > 0)
                p.applyPreset (presets.getSelectedId() - 1);
        };
        addAndMakeVisible (presets);
        setSize (880, 760);
    }
    ~ReverbEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (kBack);
        g.setColour (kAccent);
        g.setFont (juce::FontOptions (24.f));
        g.drawText ("Reverb Suave", 20, 10, 300, 32, juce::Justification::centredLeft);
        for (auto& s : sections)
        {
            const auto box = boxFor (s);
            g.setColour (kPanel);
            g.fillRoundedRectangle (box.toFloat(), 8.f);
            g.setColour (kAccent);
            g.setFont (juce::FontOptions (15.f));
            g.drawText (utf8 (s.title), box.reduced (12, 6).removeFromTop (22), juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        presets.setBounds (getWidth() - 272, 12, 260, 28);
        for (auto& s : sections)
        {
            auto area = boxFor (s).reduced (6).withTrimmedTop (26);
            const int cw = area.getWidth() / s.count;
            for (int i = 0; i < s.count; ++i)
            {
                auto cell = area.removeFromLeft (cw);
                labels[s.first + i]->setBounds (cell.removeFromTop (22));
                sliders[s.first + i]->setBounds (cell);
            }
        }
        auto header = [this] (int i) { return boxFor (sections[i]).reduced (8, 5).removeFromTop (24); };
        eighties.setBounds (header (1).removeFromRight (90));
        auto delay = header (2);
        delayOrder.setBounds (delay.removeFromRight (170));
        delay.removeFromRight (6);
        syncBox.setBounds (delay.removeFromRight (140));
        freeze.setBounds (header (0).removeFromRight (100));
        interval.setBounds (header (6).removeFromRight (105));
        chorusOrder.setBounds (header (7).removeFromRight (170));
        lofiOrder.setBounds (header (8).removeFromRight (170));
        satOrder.setBounds (header (5).removeFromRight (170));
    }

private:
    // Cada fila reparte su ancho segun cuantas perillas tiene cada seccion
    juce::Rectangle<int> boxFor (const Section& section) const
    {
        auto area = getLocalBounds().withTrimmedTop (50).reduced (8, 0);
        const int rowHeight = area.getHeight() / 4;
        auto row = area.withTrimmedTop (section.row * rowHeight).withHeight (rowHeight);
        int total = 0, before = 0;
        for (auto& s : sections)
            if (s.row == section.row)
            {
                if (s.first < section.first) before += s.count;
                total += s.count;
            }
        const int x0 = row.getWidth() * before / total, x1 = row.getWidth() * (before + section.count) / total;
        return row.withTrimmedLeft (x0).withWidth (x1 - x0).reduced (4);
    }

    void setUpCombo (ReverbProcessor& p, juce::ComboBox& box, std::unique_ptr<State::ComboBoxAttachment>& link,
                     const char* id, const juce::StringArray& items)
    {
        box.addItemList (items, 1);
        addAndMakeVisible (box);
        link = std::make_unique<State::ComboBoxAttachment> (p.state, id, box);
    }

    SoftLook look;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels;
    juce::ToggleButton eighties { "Activar" }, freeze { "Congelar" };
    juce::ComboBox presets, syncBox, delayOrder, satOrder, chorusOrder, lofiOrder, interval;
    // Los enlaces van al final para destruirse antes que los controles
    juce::OwnedArray<State::SliderAttachment> sliderLinks;
    std::unique_ptr<State::ButtonAttachment> eightiesLink, freezeLink;
    std::unique_ptr<State::ComboBoxAttachment> syncLink, delayOrderLink, satOrderLink, chorusOrderLink, lofiOrderLink, intervalLink;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbEditor)
};

juce::AudioProcessorEditor* ReverbProcessor::createEditor() { return new ReverbEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverbProcessor(); }
