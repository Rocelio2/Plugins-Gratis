#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Sound.h"
#include "Presets.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::StringArray optionsOf (const ap::Def& d) { return juce::StringArray::fromTokens (u8 (d.text), "|", ""); }

inline juce::String valueText (const ap::Def& d, float v)
{
    const auto unit = u8 (d.text); const juce::String id (d.id);
    if (id == "where") return v < 0.3f ? "Puente" : v < 0.7f ? "Centro" : u8 ("Mástil");
    if (id == "hand")  return v < 0.5f ? juce::String ("Al aire") : "Traste " + juce::String (juce::roundToInt (v));
    if (id == "glide" && v < 0.0121f) return "No";
    if (id == "blend") return v < 0.02f ? u8 ("Mástil") : v > 0.98f ? juce::String ("Puente") : juce::String (juce::roundToInt (100.f - 100.f * v)) + " / " + juce::String (juce::roundToInt (100.f * v));
    switch (d.kind)
    {
        case 'c': return optionsOf (d)[juce::roundToInt (v)];
        case 'n': return juce::String (v * 10.f, 1);
        case 'i': return juce::String (juce::roundToInt (v)) + (unit.isEmpty() ? "" : " " + unit);
        case 'x': return unit == "s" ? (v < 1.f ? juce::String (juce::roundToInt (v * 1000.f)) + " ms" : juce::String (v, 2) + " s") : (v >= 1000.f ? juce::String (v / 1000.f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz");
        default:  return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " " + unit;
    }
}
inline juce::NormalisableRange<float> rangeOf (const ap::Def& d)
{
    if (d.kind == 'x')
        return { d.lo, d.hi, [] (float lo, float hi, float t) { return lo * std::pow (hi / lo, t); },
                 [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); } };
    return { d.lo, d.hi, d.kind == 'i' ? 1.f : 0.f };
}

class ApoloProcessor : public juce::AudioProcessor
{
public:
    ApoloProcessor() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), state (*this, nullptr, "Apolo", layout())
    {
        for (int i = 0; i < ap::kParams; ++i) raw[i] = state.getRawParameterValue (ap::defs[i].id);
        applyPreset (0);
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (auto& d : ap::defs)
        {
            const juce::ParameterID id { d.id, 1 };
            if (d.kind == 'c') l.add (std::make_unique<juce::AudioParameterChoice> (id, u8 (d.name), optionsOf (d), (int) d.def));
            else l.add (std::make_unique<juce::AudioParameterFloat> (id, u8 (d.name), rangeOf (d), d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([&d] (float v, int) { return valueText (d, v); })));
        }
        return l;
    }

    void prepareToPlay (double rate, int) override { fetch(); engine.prepare (rate); keyboard.reset(); }
    double beat = 0, bpm = 120; bool rolling = false;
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
        rolling = false;
        if (auto* head = getPlayHead()) if (const auto where = head->getPosition())
        {
            if (const auto b = where->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            if (const auto q = where->getPpqPosition()) { beat = *q; rolling = where->getIsPlaying(); }
        }
        auto run = [&] (int until) { while (at < until) { const int m = juce::jmin (until - at, 256); engine.render (l + at, stereo ? audio.getWritePointer (1) + at : spare, m, beat + at * bpm / 60.0 / getSampleRate(), bpm, rolling); at += m; } };
        for (const auto meta : midi)
        {
            run (juce::jlimit (0, n, meta.samplePosition));
            const auto m = meta.getMessage();
            if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
            else if (m.isPitchWheel()) engine.strings.bend ((float) (m.getPitchWheelValue() - 8192) / 8192.f);
            else if (m.isController() && m.getControllerNumber() == 1) engine.strings.modWheel ((float) m.getControllerValue() / 127.f);
            else if (m.isController() && m.getControllerNumber() == 64) engine.hand.sustain (m.getControllerValue() >= 64);
            else if (m.isAllNotesOff()) engine.hand.stopAll();
            else if (m.isAllSoundOff()) engine.panic();
        }
        run (n);
        midi.clear();
        meter = juce::jmax (audio.getMagnitude (0, n), meter.load() * 0.9f);
        for (int i = 0; i < ap::kCourses; ++i) { frets[i] = engine.strings.fretOf (i); shakes[i] = engine.strings.shake (i); }
        playing = engine.strings.sounding(); technique = engine.hand.technique(); pattern = engine.hand.pattern(); step_ = engine.hand.stepNow();
    }

    // --- Presets
    void applyPreset (int i)
    {
        float v[ap::kParams];
        if (! ap::presetValues (i, v)) { jassertfalse; return; }
        for (int k = 0; k < ap::kParams; ++k) set (k, v[k]);
        name = u8 (ap::presets[i].name); chosen = i; forget = true;
    }
    void step (int d) { applyPreset ((chosen + d + ap::kPresets) % ap::kPresets); }
    void set (int k, float v)
    {
        auto* p = state.getParameter (ap::defs[k].id);
        const float x = p->convertTo0to1 (v);
        if (std::abs (x - p->getValue()) > 1e-7f) p->setValueNotifyingHost (x);
    }
    void setTechnique (int t) { set (ap::pTech, (float) t); forget = true; technique = t; }
    // Una electrica sin ampli suena apagada, y una acustica con ampli no parece acustica
    void chooseGuitar (int g)
    {
        const bool was = guitar() >= ap::kElectrics, is = g >= ap::kElectrics;
        if (was != is) { set (ap::pAmpT, is ? 0.f : 1.f); if (is) set (ap::pDriveT, 0.f); }
        set (ap::pGuitar, (float) g);
    }
    void setPattern (int i) { set (ap::pPlay, (float) i); forget = true; pattern = i; }
    float value (int i) const { return raw[i]->load(); }
    int guitar() const { return juce::jlimit (0, ap::kGuitars - 1, juce::roundToInt (value (ap::pGuitar))); }

    static juce::File userFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Apolo");
    }
    bool saveSound (const juce::File& f)
    {
        if (! f.getParentDirectory().createDirectory()) return false;
        juce::XmlElement xml ("ApoloSonido");
        for (int i = 0; i < ap::kParams; ++i) xml.setAttribute (ap::defs[i].id, (double) value (i));
        if (! xml.writeTo (f)) return false;
        name = f.getFileNameWithoutExtension();
        return true;
    }
    bool loadSound (const juce::File& f)
    {
        auto xml = juce::parseXML (f);
        if (! xml || ! xml->hasTagName ("ApoloSonido")) return false;
        for (int i = 0; i < ap::kParams; ++i) { const auto& d = ap::defs[i]; set (i, juce::jlimit (d.lo, d.hi, (float) xml->getDoubleAttribute (d.id, d.def))); }
        name = f.getFileNameWithoutExtension(); forget = true;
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
        name = t.getProperty ("nombre", name); chosen = juce::jlimit (0, ap::kPresets - 1, (int) t.getProperty ("preset", 0)); forget = true;
        state.replaceState (t);
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Apolo"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return ap::kPresets; }
    int getCurrentProgram() override { return chosen; }
    void setCurrentProgram (int i) override { if (i != chosen && i >= 0 && i < ap::kPresets) applyPreset (i); }
    const juce::String getProgramName (int i) override { return i >= 0 && i < ap::kPresets ? u8 (ap::presets[i].name) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboard;
    std::atomic<float> meter { 0 }, shakes[ap::kCourses] {};
    std::atomic<int> playing { 0 }, technique { 0 }, pattern { 0 }, step_ { 0 }, frets[ap::kCourses] {};
    juce::String name;
    int chosen = 0;

private:
    ap::Sound engine;
    std::atomic<float>* raw[ap::kParams] {};
    std::atomic<bool> forget { false };
    float spare[256] {}, lastTech = -1, lastPlay = -1;

    void fetch()
    {
        for (int i = 0; i < ap::kParams; ++i) engine.target[i] = raw[i]->load();
        if (forget.exchange (false) || engine.target[ap::pTech] != lastTech || engine.target[ap::pPlay] != lastPlay) { engine.hand.forgetKeys(); lastTech = engine.target[ap::pTech]; lastPlay = engine.target[ap::pPlay]; }
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ApoloProcessor)
};
