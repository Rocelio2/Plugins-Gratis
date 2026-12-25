#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Presets.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::StringArray optionsOf (const sr::Def& d) { return juce::StringArray::fromTokens (u8 (d.text), "|", ""); }

inline juce::String valueText (const sr::Def& d, float v)
{
    const auto unit = u8 (d.text); const juce::String id (d.id);
    if (id == "cut" && v > 17900.f) return "Abierto";
    if (id == "glide" && v < 0.0121f) return "No";
    if (id == "duty") return juce::String (100.f * v, 1) + " %";
    if (id.startsWithChar ('r') && id.length() == 2 && v < 0.5f) return "0.5";
    switch (d.kind)
    {
        case 'c': return optionsOf (d)[juce::roundToInt (v)];
        case 'n': return juce::String (v * 10.f, 1);
        case 'i': return juce::String (juce::roundToInt (v)) + (unit.isEmpty() ? "" : " " + unit);
        case 'x': return unit == "s" ? (v < 1.f ? juce::String (juce::roundToInt (v * 1000.f)) + " ms" : juce::String (v, 2) + " s") : (v >= 1000.f ? juce::String (v / 1000.f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz");
        default:  return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " " + unit;
    }
}
inline juce::NormalisableRange<float> rangeOf (const sr::Def& d)
{
    if (d.kind == 'x')
        return { d.lo, d.hi, [] (float lo, float hi, float t) { return lo * std::pow (hi / lo, t); },
                 [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); } };
    return { d.lo, d.hi, d.kind == 'i' ? 1.f : 0.f };
}

class RetroProcessor : public juce::AudioProcessor
{
public:
    RetroProcessor() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), state (*this, nullptr, "SuperRetro", layout())
    {
        for (int i = 0; i < sr::kParams; ++i) raw[i] = state.getRawParameterValue (sr::defs[i].id);
        applyPreset (0);
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (auto& d : sr::defs)
        {
            const juce::ParameterID id { d.id, 1 };
            if (d.kind == 'c') l.add (std::make_unique<juce::AudioParameterChoice> (id, u8 (d.name), optionsOf (d), (int) d.def));
            else l.add (std::make_unique<juce::AudioParameterFloat> (id, u8 (d.name), rangeOf (d), d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([&d] (float v, int) { return valueText (d, v); })));
        }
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
        audio.clear();
        const bool stereo = audio.getNumChannels() > 1;
        auto* l = audio.getWritePointer (0);
        int at = 0;
        auto run = [&] (int until) { while (at < until) { const int m = juce::jmin (until - at, 256); engine.render (l + at, stereo ? audio.getWritePointer (1) + at : spare, m); at += m; } };
        for (const auto meta : midi)
        {
            run (juce::jlimit (0, n, meta.samplePosition));
            const auto m = meta.getMessage();
            if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
            else if (m.isPitchWheel()) engine.bend ((float) (m.getPitchWheelValue() - 8192) / 8192.f);
            else if (m.isController() && m.getControllerNumber() == 1) engine.modWheel ((float) m.getControllerValue() / 127.f);
            else if (m.isController() && m.getControllerNumber() == 64) engine.setSustain (m.getControllerValue() >= 64);
            else if (m.isAllNotesOff()) engine.releaseAll();
            else if (m.isAllSoundOff()) engine.panic();
        }
        run (n);
        midi.clear();
        meter = juce::jmax (audio.getMagnitude (0, n), meter.load() * 0.9f);
        for (int i = 0; i < n; ++i) scope[(size_t) (scopeAt.load() + i) & 2047] = l[i];
        scopeAt = (scopeAt.load() + n) & 2047;
        playing = engine.sounding();
    }

    // --- Presets
    void applyPreset (int i)
    {
        float v[sr::kParams];
        if (! sr::presetValues (i, v)) { jassertfalse; return; }
        for (int k = 0; k < sr::kParams; ++k) set (k, v[k]);
        name = u8 (sr::presets[i].name); chosen = i;
    }
    void step (int d) { applyPreset ((chosen + d + sr::kPresets) % sr::kPresets); }
    void set (int k, float v)
    {
        auto* p = state.getParameter (sr::defs[k].id);
        const float x = p->convertTo0to1 (v);
        if (std::abs (x - p->getValue()) > 1e-7f) p->setValueNotifyingHost (x);
    }
    float value (int i) const { return raw[i]->load(); }
    int era() const { return juce::jlimit (0, sr::kEras - 1, juce::roundToInt (value (sr::pEra))); }
    int source() const { return juce::roundToInt (value (sr::pSrc)); }

    // Los sonidos guardados con el nombre anterior del plugin se copian una vez; los originales no se tocan
    static juce::File userFolder()
    {
        const auto documents = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), folder = documents.getChildFile ("Retro Loki"), before = documents.getChildFile ("Super Retro");
        if (! folder.exists() && before.isDirectory()) before.copyDirectoryTo (folder);
        return folder;
    }
    bool saveSound (const juce::File& f)
    {
        if (! f.getParentDirectory().createDirectory()) return false;
        juce::XmlElement xml ("SuperRetroSonido");
        for (int i = 0; i < sr::kParams; ++i) xml.setAttribute (sr::defs[i].id, (double) value (i));
        xml.setAttribute ("origen", chosen);
        if (! xml.writeTo (f)) return false;
        name = f.getFileNameWithoutExtension();
        return true;
    }
    bool loadSound (const juce::File& f)
    {
        auto xml = juce::parseXML (f);
        if (! xml || ! xml->hasTagName ("SuperRetroSonido")) return false;
        for (int i = 0; i < sr::kParams; ++i) { const auto& d = sr::defs[i]; set (i, juce::jlimit (d.lo, d.hi, (float) xml->getDoubleAttribute (d.id, d.def))); }
        name = f.getFileNameWithoutExtension(); chosen = juce::jlimit (0, sr::kPresets - 1, xml->getIntAttribute ("origen", chosen));
        return true;
    }
    void getStateInformation (juce::MemoryBlock& out) override
    {
        auto t = state.copyState();
        t.setProperty ("nombre", name, nullptr); t.setProperty ("preset", chosen, nullptr);
        if (auto xml = t.createXml()) copyXmlToBinary (*xml, out);
    }
    void setStateInformation (const void* data, int size) override
    {
        auto xml = getXmlFromBinary (data, size);
        if (! xml) return;
        auto t = juce::ValueTree::fromXml (*xml);
        if (! t.isValid() || t.getType() != state.state.getType()) return;
        name = t.getProperty ("nombre", name); chosen = juce::jlimit (0, sr::kPresets - 1, (int) t.getProperty ("preset", 0));
        state.replaceState (t);
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Retro Loki"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return sr::kPresets; }
    int getCurrentProgram() override { return chosen; }
    void setCurrentProgram (int i) override { if (i != chosen && i >= 0 && i < sr::kPresets) applyPreset (i); }
    const juce::String getProgramName (int i) override { return i >= 0 && i < sr::kPresets ? u8 (sr::presets[i].name) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboard;
    std::atomic<float> meter { 0 };
    std::array<std::atomic<float>, 2048> scope {};   // lo ultimo que sono, para dibujarlo
    std::atomic<int> playing { 0 }, scopeAt { 0 };
    juce::String name;
    int chosen = 0;

private:
    sr::Engine engine;
    std::atomic<float>* raw[sr::kParams] {};
    float spare[256] {};

    void fetch()
    {
        for (int i = 0; i < sr::kParams; ++i) engine.target[i] = raw[i]->load();
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroProcessor)
};
