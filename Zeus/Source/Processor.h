#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Synth.h"
#include "Presets.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::StringArray optionsOf (const zeus::Def& d) { return juce::StringArray::fromTokens (u8 (d.text), "|", ""); }

inline juce::String valueText (const zeus::Def& d, float v)
{
    auto hz = [] (float f) { return f >= 1000.f ? juce::String (f / 1000.f, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; };
    switch (d.kind)
    {
        case 'c': return optionsOf (d)[juce::roundToInt (v)];
        case 'n': return juce::String (v * 10.f, 1);
        case 'h': return hz (zeus::cutoffHz (v));
        case 'l': return v < 0.005f ? juce::String ("0") : hz (zeus::hpHz (v));
        case 'i': return u8 (d.text) == "nota" ? juce::MidiMessage::getMidiNoteName (juce::roundToInt (v), true, true, 3) : (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " " + u8 (d.text);
        case 'x': if (u8 (d.text) == "s") return v < 1.f ? juce::String (v * 1000.f, v < 0.01f ? 1 : 0) + " ms" : juce::String (v, 2) + " s"; return juce::String (v, v < 1.f ? 2 : 1) + " " + u8 (d.text);
        default:  return juce::String (v, u8 (d.text) == "%" ? 0 : 1) + " " + u8 (d.text);
    }
}
inline juce::NormalisableRange<float> rangeOf (const zeus::Def& d)
{
    if (d.kind == 'x')
        return { d.lo, d.hi, [] (float lo, float hi, float t) { return lo * std::pow (hi / lo, t); },
                 [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); } };
    return { d.lo, d.hi, d.kind == 'i' ? 1.f : 0.f };
}

class ZeusProcessor : public juce::AudioProcessor
{
public:
    ZeusProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "Zeus8", layout())
    {
        for (int i = 0; i < zeus::kLayer; ++i) for (int p = 0; p < 2; ++p) layerRaw[p][i] = state.getRawParameterValue (layerId (p, i));
        for (int i = 0; i < zeus::kGlobal; ++i) globalRaw[i] = state.getRawParameterValue (zeus::globalDefs[i].id);
        applyPreset (0);
    }

    static juce::String layerId (int part, int i) { return juce::String (part == 0 ? "u_" : "l_") + zeus::layerDefs[i].id; }

    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        auto add = [&] (juce::AudioProcessorParameterGroup& g, const juce::String& id, const juce::String& name, const zeus::Def& d)
        {
            if (d.kind == 'c') g.addChild (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, optionsOf (d), (int) d.def));
            else g.addChild (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, rangeOf (d), d.def,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction ([&d] (float v, int) { return valueText (d, v); })));
        };
        static const char* groups[] = { "LFO", "LFO", "LFO", "Mod", "Mod", "Mod", "Mod", "Mod", "VCO-1", "VCO-1", "VCO-1", "VCO-2", "VCO-2", "VCO-2", "VCO-2", "VCO-2", "Mezcla", "HPF",
            "VCF", "VCF", "VCF", "VCF", "VCF", "VCF", "VCF", "VCA", "VCA", "ENV-1", "ENV-1", "ENV-1", "ENV-1", "ENV-1", "ENV-1", "ENV-2", "ENV-2", "ENV-2", "ENV-2", "ENV-2", "Teclas" };
        static_assert (sizeof (groups) / sizeof (groups[0]) == zeus::kLayer, "un grupo por control");
        for (int p = 0; p < 2; ++p)
        {
            auto g = std::make_unique<juce::AudioProcessorParameterGroup> (p == 0 ? "sup" : "inf", p == 0 ? "Capa superior" : "Capa inferior", "|");
            for (int i = 0; i < zeus::kLayer; ++i) add (*g, layerId (p, i), juce::String (p == 0 ? "S " : "I ") + groups[i] + " " + u8 (zeus::layerDefs[i].name), zeus::layerDefs[i]);
            l.add (std::move (g));
        }
        static const char* extra[zeus::kGlobal] = { "", "", "", "", "", "Portamento ", "", "Palanca ", "Palanca ", "Palanca ", "Palanca ", "Rueda ", "Rueda ", "", "Arpegio ", "Arpegio ", "Arpegio ", "Arpegio ", "", "", "", "", "" };
        auto g = std::make_unique<juce::AudioProcessorParameterGroup> ("gen", "General", "|");
        for (int i = 0; i < zeus::kGlobal; ++i) add (*g, zeus::globalDefs[i].id, juce::String (extra[i]) + u8 (zeus::globalDefs[i].name), zeus::globalDefs[i]);
        l.add (std::move (g));
        return l;
    }

    void prepareToPlay (double rate, int) override { fetch(); engine.prepare (rate); keyboard.reset(); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || b.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); }

    void processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals guard;
        fetch();
        const int n = audio.getNumSamples();
        keyboard.processNextMidiBuffer (midi, 0, n, true);
        clockFromHost();
        audio.clear();
        auto* l = audio.getWritePointer (0);
        auto* r = audio.getNumChannels() > 1 ? audio.getWritePointer (1) : nullptr;
        int at = 0;
        float top = 0;
        auto run = [&] (int until)
        {
            for (; at < until; ++at)
            {
                float a, b;
                engine.process (a, b);
                top = juce::jmax (top, std::abs (a), std::abs (b));
                if (r) { l[at] = a; r[at] = b; } else l[at] = 0.5f * (a + b);
            }
        };
        for (const auto meta : midi)
        {
            run (juce::jlimit (0, n, meta.samplePosition));
            const auto m = meta.getMessage();
            if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
            else if (m.isPitchWheel()) engine.bend ((float) (m.getPitchWheelValue() - 8192) / 8192.f);
            else if (m.isController() && m.getControllerNumber() == 1) engine.modWheel ((float) m.getControllerValue() / 127.f);
            else if (m.isController() && m.getControllerNumber() == 64) engine.sustain (m.getControllerValue() >= 64);
            else if (m.isAllNotesOff()) engine.releaseAll();
            else if (m.isAllSoundOff()) engine.panic();
        }
        run (n);
        midi.clear();
        meter = juce::jmax (top, meter.load() * 0.9f);
        playing = engine.sounding();
    }

    // --- Presets ---
    static const zeus::Preset& preset (int i) { return zeus::presets[i]; }
    void applyPreset (int i)
    {
        const auto& p = zeus::presets[i];
        float v[zeus::kLayer];
        const int part = p.global ? 0 : panel;
        if (zeus::readValues (zeus::layerDefs, p.upper, v)) setLayer (part, v);
        if (p.lower && zeus::readValues (zeus::layerDefs, p.lower, v)) setLayer (1, v);
        if (p.global)
        {
            float g[zeus::kGlobal];
            if (zeus::readValues (zeus::globalDefs, p.global, g))
                for (int k = 0; k < zeus::kGlobal; ++k)
                    if (k != zeus::volume && k != zeus::tune && k != zeus::variation && k != zeus::velocity) set (zeus::globalDefs[k].id, g[k]);
            panel = 0;
        }
        names[part] = u8 (p.name);
        current = i;
    }
    void copyLayer (int from) { float v[zeus::kLayer]; for (int i = 0; i < zeus::kLayer; ++i) v[i] = layerRaw[from][i]->load(); setLayer (1 - from, v); names[1 - from] = names[from]; }
    void set (const juce::String& id, float v)
    {
        auto* p = state.getParameter (id);
        const float x = p->convertTo0to1 (v);
        if (std::abs (x - p->getValue()) > 1e-7f) p->setValueNotifyingHost (x);
    }
    float layerValue (int part, int i) const { return layerRaw[part][i]->load(); }
    float globalValue (int i) const { return globalRaw[i]->load(); }

    // --- Sonidos del usuario ---
    // Los sonidos guardados con el nombre anterior del plugin se copian una vez; los originales no se tocan
    static juce::File userFolder()
    {
        const auto documents = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), folder = documents.getChildFile ("Zeus"), before = documents.getChildFile ("Zeus 8");
        if (! folder.exists() && before.isDirectory()) before.copyDirectoryTo (folder);
        return folder;
    }
    bool saveSound (const juce::File& f)
    {
        if (! f.getParentDirectory().createDirectory()) return false;
        names[panel] = f.getFileNameWithoutExtension();
        auto xml = snapshot().createXml();
        return xml && xml->writeTo (f);
    }
    bool loadSound (const juce::File& f)
    {
        auto xml = juce::parseXML (f);
        return xml && restore (juce::ValueTree::fromXml (*xml));
    }

    void getStateInformation (juce::MemoryBlock& out) override { if (auto xml = snapshot().createXml()) copyXmlToBinary (*xml, out); }
    void setStateInformation (const void* data, int size) override { if (auto xml = getXmlFromBinary (data, size)) restore (juce::ValueTree::fromXml (*xml)); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Zeus"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return zeus::kPresets; }
    int getCurrentProgram() override { return current; }
    void setCurrentProgram (int i) override { if (i >= 0 && i < zeus::kPresets && i != current) applyPreset (i); }
    const juce::String getProgramName (int i) override { return i >= 0 && i < zeus::kPresets ? u8 (zeus::presets[i].name) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboard;
    std::atomic<float> meter { 0 };
    std::atomic<int> playing { 0 };
    int panel = 0;                       // capa que se edita: 0 superior, 1 inferior
    juce::String names[2] { "Inicial", "Inicial" };

private:
    zeus::Engine engine;
    std::atomic<float>* layerRaw[2][zeus::kLayer] {};
    std::atomic<float>* globalRaw[zeus::kGlobal] {};
    int current = 0;

    void fetch()
    {
        for (int p = 0; p < 2; ++p) for (int i = 0; i < zeus::kLayer; ++i) engine.target[p][i] = layerRaw[p][i]->load();
        for (int i = 0; i < zeus::kGlobal; ++i) engine.global[i] = globalRaw[i]->load();
        engine.changed();
    }
    void clockFromHost()
    {
        static const double beats[] = { 0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0 };
        const int s = juce::roundToInt (globalValue (zeus::arpSync));
        if (s == 0) { engine.arpClock (globalValue (zeus::arpRate), -1.0); return; }
        double bpm = 120, where = -1;
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition())
            {
                bpm = pos->getBpm().orFallback (120.0);
                if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) where = juce::jmax (0.0, *q) / beats[s];
            }
        engine.arpClock ((float) (bpm / 60.0 / beats[s]), where);
    }
    void setLayer (int part, const float* v) { for (int i = 0; i < zeus::kLayer; ++i) set (layerId (part, i), v[i]); }
    juce::ValueTree snapshot()
    {
        auto t = state.copyState();
        t.setProperty ("nombreS", names[0], nullptr); t.setProperty ("nombreI", names[1], nullptr); t.setProperty ("capa", panel, nullptr);
        return t;
    }
    bool restore (juce::ValueTree t)
    {
        if (! t.isValid() || t.getType() != state.state.getType()) return false;
        names[0] = t.getProperty ("nombreS", "Inicial"); names[1] = t.getProperty ("nombreI", "Inicial"); panel = juce::jlimit (0, 1, (int) t.getProperty ("capa", 0));
        state.replaceState (t);
        return true;
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZeusProcessor)
};
