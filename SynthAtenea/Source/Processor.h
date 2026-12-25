#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Synth.h"
#include "Presets.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::StringArray optionsOf (const ss::Def& d) { return juce::StringArray::fromTokens (u8 (d.text), "|", ""); }

inline juce::String valueText (const ss::Def& d, float v)
{
    auto hz = [] (float f) { return f >= 1000.f ? juce::String (f / 1000.f, 1) + " kHz" : (f < 20.f ? juce::String (f, 1) : juce::String (juce::roundToInt (f))) + " Hz"; };
    auto sec = [] (float s) { return s < 1.f ? (s < 0.01f ? juce::String (s * 1000.f, 1) : juce::String (juce::roundToInt (s * 1000.f))) + " ms" : juce::String (s, 2) + " s"; };
    const auto unit = u8 (d.text);
    switch (d.kind)
    {
        case 'c': return optionsOf (d)[juce::roundToInt (v)];
        case 'n': return juce::String (v * 10.f, 1);
        case 'h': return hz (ss::cutoffHz (v));
        case 'A': return sec (ss::polyAttack (v));
        case 'D': return sec (ss::polyDecay (v));
        case 'w': return hz (ss::fmLfoHz (v));
        case 'i': return (v > 0 && d.lo < 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + (unit.isEmpty() ? "" : " " + unit);
        case 'x': return unit == "s" ? sec (v) : hz (v);
        default:  return juce::String (v, unit == "st" ? 2 : 1) + " " + unit;
    }
}
inline juce::NormalisableRange<float> rangeOf (const ss::Def& d)
{
    if (d.kind == 'x')
        return { d.lo, d.hi, [] (float lo, float hi, float t) { return lo * std::pow (hi / lo, t); },
                 [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); } };
    return { d.lo, d.hi, d.kind == 'i' || d.kind == 'w' ? 1.f : 0.f };
}

class SuperProcessor : public juce::AudioProcessor
{
public:
    SuperProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "SuperSynth", layout())
    {
        for (int m = 0; m < ss::kModels; ++m) for (int i = 0; i < ss::kCount[m]; ++i) raw[m][i] = state.getRawParameterValue (idOf (m, i));
        for (int i = 0; i < ss::kGlobal; ++i) globalRaw[i] = state.getRawParameterValue (ss::globalDefs[i].id);
        for (int m = ss::kModels; --m >= 0;) applyPreset (m, 0);
    }

    static juce::String idOf (int model, int i)
    {
        static const char* prefix[] = { "m_", "j_", "p_", "f_" };
        if (model == ss::fm && i >= ss::kFmCommon) return "f" + juce::String ((i - ss::kFmCommon) / ss::kOp + 1) + "_" + ss::defOf (model, i).id;
        return juce::String (prefix[model]) + ss::defOf (model, i).id;
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        auto make = [] (const juce::String& id, const juce::String& name, const ss::Def& d) -> std::unique_ptr<juce::RangedAudioParameter>
        {
            if (d.kind == 'c') return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, optionsOf (d), (int) d.def);
            return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, rangeOf (d), d.def,
                       juce::AudioParameterFloatAttributes().withStringFromValueFunction ([&d] (float v, int) { return valueText (d, v); }));
        };
        for (int i = 0; i < ss::kGlobal; ++i) l.add (make (ss::globalDefs[i].id, u8 (ss::globalDefs[i].name), ss::globalDefs[i]));
        const auto models = optionsOf (ss::globalDefs[ss::gModel]);
        for (int m = 0; m < ss::kModels; ++m)
        {
            auto g = std::make_unique<juce::AudioProcessorParameterGroup> ("g" + juce::String (m), models[m], "|");
            for (int i = 0; i < ss::kCount[m]; ++i)
            {
                const auto& d = ss::defOf (m, i);
                const bool op = m == ss::fm && i >= ss::kFmCommon;
                g->addChild (make (idOf (m, i), models[m] + (op ? " Op" + juce::String ((i - ss::kFmCommon) / ss::kOp + 1) + " " : juce::String (" ")) + sectionOf (m, i) + u8 (d.name), d));
            }
            l.add (std::move (g));
        }
        return l;
    }
    // Los controles que se llaman igual llevan delante su seccion, para distinguirlos al automatizar
    static juce::String sectionOf (int m, int i)
    {
        using namespace ss;
        if (m == mini) return i >= mA1 && i <= mS1 ? "Filtro " : i >= mA2 && i <= mS2 ? "Volumen " : i <= mGlideOn ? "Glide " : "";
        if (m == poly) return i == jLfo ? "DCO " : i == jLfoF || i == jKey || i == jPol ? "VCF " : i == jRate || i == jDelay ? "LFO " : i == jHpf ? "HPF " : i == jVca ? "VCA " : i == jChorus ? "Chorus " : i == jGlide ? "Portamento " : "";
        if (m == five) return i <= pxCut ? "Poly-mod " : i <= pWave ? "LFO " : i <= pwCut ? "Rueda " : i >= pTuneA && i <= pSync ? "A " : i >= pTuneB && i <= pKeyB ? "B " : i >= pA1 && i <= pR1 ? "Filtro " : i >= pA2 && i <= pR2 ? "Volumen " : i == pGlide || i == pGlideOn ? "Glide " : "";
        return i >= dRate && i <= dPms ? "LFO " : i == dGlide ? "Portamento " : "";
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
        auto run = [&] (int until)
        {
            while (at < until)
            {
                const int m = juce::jmin (until - at, 256);
                if (stereo) engine.render (l + at, audio.getWritePointer (1) + at, m);
                else { engine.render (l + at, spare, m); for (int i = 0; i < m; ++i) l[at + i] = 0.5f * (l[at + i] + spare[i]); }
                at += m;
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
        meter = juce::jmax (audio.getMagnitude (0, n), meter.load() * 0.9f);
        playing = engine.sounding();
    }

    // --- Presets
    int model() const { return juce::jlimit (0, ss::kModels - 1, juce::roundToInt (globalRaw[ss::gModel]->load())); }
    void setModel (int m) { set (ss::globalDefs[ss::gModel].id, (float) m); }
    void applyPreset (int m, int i)
    {
        float v[ss::kMost];
        if (! ss::presetValues (m, i, v)) { jassertfalse; return; }
        for (int k = 0; k < ss::kCount[m]; ++k) set (idOf (m, k), v[k]);
        names[m] = u8 (ss::presetName (m, i)); chosen[m] = i;
        setModel (m);
    }
    void step (int d) { const int m = model(), n = ss::kPresetCount[m]; applyPreset (m, (chosen[m] + d + n) % n); }
    void set (const juce::String& id, float v)
    {
        auto* p = state.getParameter (id);
        const float x = p->convertTo0to1 (v);
        if (std::abs (x - p->getValue()) > 1e-7f) p->setValueNotifyingHost (x);
    }
    float value (int m, int i) const { return raw[m][i]->load(); }
    float globalValue (int i) const { return globalRaw[i]->load(); }

    // --- Sonidos del usuario: guardan solo el sinte que suena
    // Los sonidos guardados con el nombre anterior del plugin se copian una vez; los originales no se tocan
    static juce::File userFolder()
    {
        const auto documents = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), folder = documents.getChildFile ("Synth Atenea"), before = documents.getChildFile ("Super Synth");
        if (! folder.exists() && before.isDirectory()) before.copyDirectoryTo (folder);
        return folder;
    }
    bool saveSound (const juce::File& f)
    {
        if (! f.getParentDirectory().createDirectory()) return false;
        const int m = model();
        juce::XmlElement xml ("SuperSonido");
        xml.setAttribute ("sinte", m);
        for (int i = 0; i < ss::kCount[m]; ++i) xml.setAttribute (idOf (m, i), (double) value (m, i));
        if (! xml.writeTo (f)) return false;
        names[m] = f.getFileNameWithoutExtension();
        return true;
    }
    bool loadSound (const juce::File& f)
    {
        auto xml = juce::parseXML (f);
        if (! xml || ! xml->hasTagName ("SuperSonido")) return false;
        const int m = xml->getIntAttribute ("sinte", -1);
        if (m < 0 || m >= ss::kModels) return false;
        for (int i = 0; i < ss::kCount[m]; ++i) { const auto& d = ss::defOf (m, i); set (idOf (m, i), juce::jlimit (d.lo, d.hi, (float) xml->getDoubleAttribute (idOf (m, i), d.def))); }
        names[m] = f.getFileNameWithoutExtension();
        setModel (m);
        return true;
    }

    void getStateInformation (juce::MemoryBlock& out) override
    {
        auto t = state.copyState();
        for (int m = 0; m < ss::kModels; ++m) { t.setProperty ("nombre" + juce::String (m), names[m], nullptr); t.setProperty ("preset" + juce::String (m), chosen[m], nullptr); }
        if (auto xml = t.createXml()) copyXmlToBinary (*xml, out);
    }
    void setStateInformation (const void* data, int size) override
    {
        auto xml = getXmlFromBinary (data, size);
        if (! xml) return;
        auto t = juce::ValueTree::fromXml (*xml);
        if (! t.isValid() || t.getType() != state.state.getType()) return;
        for (int m = 0; m < ss::kModels; ++m) { names[m] = t.getProperty ("nombre" + juce::String (m), names[m]); chosen[m] = juce::jlimit (0, ss::kPresetCount[m] - 1, (int) t.getProperty ("preset" + juce::String (m), 0)); }
        state.replaceState (t);
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Synth Atenea"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    // Para el programa anfitrion todos los presets van en una sola lista
    int getNumPrograms() override { return ss::kPresets; }
    int getCurrentProgram() override { int at = 0; const int m = model(); for (int i = 0; i < m; ++i) at += ss::kPresetCount[i]; return at + chosen[m]; }
    void setCurrentProgram (int i) override { int m, k; if (i != getCurrentProgram() && locate (i, m, k)) applyPreset (m, k); }
    const juce::String getProgramName (int i) override { int m, k; return locate (i, m, k) ? optionsOf (ss::globalDefs[ss::gModel])[m] + ": " + u8 (ss::presetName (m, k)) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboard;
    std::atomic<float> meter { 0 };
    std::atomic<int> playing { 0 };
    juce::String names[ss::kModels];
    int chosen[ss::kModels] {}, shownOp = 0;

private:
    ss::Engine engine;
    std::atomic<float>* raw[ss::kModels][ss::kMost] {};
    std::atomic<float>* globalRaw[ss::kGlobal] {};
    float spare[256] {};

    static bool locate (int i, int& m, int& k) { if (i < 0) return false; for (m = 0; m < ss::kModels; ++m) { if (i < ss::kPresetCount[m]) { k = i; return true; } i -= ss::kPresetCount[m]; } return false; }
    // Solo se leen los controles del sinte que suena (y del que entra)
    void fetch()
    {
        for (int i = 0; i < ss::kGlobal; ++i) engine.global[i] = globalRaw[i]->load();
        const int a = engine.current(), b = model();
        for (int m : { a, b }) { for (int i = 0; i < ss::kCount[m]; ++i) engine.target[m][i] = raw[m][i]->load(); if (a == b) break; }
        engine.changed();
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SuperProcessor)
};
