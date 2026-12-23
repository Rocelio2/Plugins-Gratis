#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "MorePresets.h"

inline juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }

inline juce::String valueText (int p, float v)
{
    const juce::String unit (kParams[p].unit);
    if (unit == " Hz" && kParams[p].max > 50.f)
        return v >= 1000.f ? juce::String (v * 0.001f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + unit;
    const int decimals = unit == " s" || unit == " Hz" || unit == " Q" || unit == " x" ? 2 : unit == " dB" || unit == " :1" ? 1 : 0;
    const juce::String number = decimals > 0 ? juce::String (v, decimals) : juce::String (juce::roundToInt (v));
    return ((unit == " st" && v > 0.5f) ? "+" : "") + number + unit;
}

class ReverbProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    static constexpr int kBands = 64;

    ReverbProcessor()
        : AudioProcessor (BusesProperties()
                              .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                              .withInput ("Sidechain", juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "ReverbSuave", createLayout())
    {
        for (int p = 0; p < kNumParams; ++p)
            values[(size_t) p] = state.getRawParameterValue (kParams[p].id);
        Order o {};
        packOrder (kDefaultOrder, o);
        order = o;
        startTimerHz (5);
    }
    ~ReverbProcessor() override { stopTimer(); }

    float value (int p) const { return values[(size_t) p]->load(); }
    bool isOn (int module) const { return value (pOnReverb + module) > 0.5f; }

    //== Fila de efectos: "order" los ordena a todos; "present" dice cuales estan puestos en una casilla
    std::vector<int> chain() const
    {
        std::vector<int> out;
        for (int m : order.load())
            if (isPresent (m))
                out.push_back (m);
        return out;
    }
    bool isPresent (int m) const { return isOn (m) || ((present.load() >> m) & 1u) != 0; }

    void place (int module, int position)
    {
        auto list = chain();
        list.erase (std::remove (list.begin(), list.end(), module), list.end());
        list.insert (list.begin() + juce::jlimit (0, (int) list.size(), position), module);
        const bool wasPresent = isPresent (module);
        setChain (list);
        if (! wasPresent)
            setParam (pOnReverb + module, 1.f);
    }
    void removeFromChain (int module)
    {
        auto list = chain();
        list.erase (std::remove (list.begin(), list.end(), module), list.end());
        setParam (pOnReverb + module, 0.f);
        setChain (list);
    }

    void setParam (int p, float v)
    {
        auto* param = state.getParameter (kParams[p].id);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (v));
        param->endChangeGesture();
    }

    // Cambia la fila de efectos; la pestaña Master se queda como esta
    void applyPreset (int index)
    {
        EffectChain::Values v;
        Order o {};
        if (! readPreset (getPresets()[(size_t) index], v, o))
            return;
        for (int p = 0; p < kNumParams; ++p)
            if (p != pOut && ! (kParams[p].module >= mMRes && kParams[p].module <= mMLim) && p < pOnMRes)
                setParam (p, v[(size_t) p]);
        order = o;
        present = 0;
        state.state.setProperty ("preset", index, nullptr);
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }
    // Solo cambia un efecto. La nota y la escala de tu cancion se respetan.
    void applyModulePreset (int index)
    {
        const auto& preset = getModulePresets()[(size_t) index];
        const int module = moduleFromLetter (preset.module);
        auto v = EffectChain::defaults();
        if (! readValues (preset.values, v)) return;
        for (int p = 0; p < kNumParams; ++p)
            if (kParams[p].module == module && p != pAKey && p != pAScale && p != pTKey && p != pTScale && p != pZGo)
                setParam (p, v[(size_t) p]);
        setParam (pOnReverb + module, 1.f);
    }
    void applyMasterPreset (int index)
    {
        const auto& preset = getMasterPresets()[(size_t) index];
        auto v = EffectChain::defaults();
        if (! readValues (preset.values, v)) return;
        for (int p = 0; p < kNumParams; ++p)
            if (kParams[p].module >= mMRes && kParams[p].module <= mMLim)
                setParam (p, v[(size_t) p]);
        for (int m = mMRes; m <= mMLim; ++m)
            setParam (pOnReverb + m, std::strchr (preset.active, kModules[m].letter) != nullptr ? 1.f : 0.f);
        state.state.setProperty ("masterPreset", index, nullptr);
    }
    int currentMasterPreset() const { return (int) state.state.getProperty ("masterPreset", -1); }
    int currentPreset() const { return (int) state.state.getProperty ("preset", -1); }

    //== Audio
    void prepareToPlay (double sampleRate, int) override
    {
        pushParams();
        chainEngine.prepare (sampleRate);
        setLatencySamples (chainEngine.latency());
        rate = sampleRate;
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        if (auto* head = getPlayHead())
            if (auto position = head->getPosition())
                if (auto b = position->getBpm())
                    bpm = juce::jmax (20.0, *b);
        double beat = 0.0;
        bool moving = false;
        if (auto* head = getPlayHead())
            if (auto position = head->getPosition())
                if (auto ppq = position->getPpqPosition(); ppq.hasValue() && position->getIsPlaying())
                {
                    beat = *ppq;
                    moving = true;
                }
        pushParams();
        chainEngine.setTransport (bpm, moving, beat);

        auto* left = buffer.getWritePointer (0);
        auto* right = getTotalNumOutputChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        const bool stereoIn = right != nullptr && getMainBusNumInputChannels() > 1;
        // Entrada de sidechain: se lee antes de escribir, porque puede compartir canal con la salida
        const float* side[2] = { nullptr, nullptr };
        if (auto* bus = getBus (true, 1); bus != nullptr && bus->isEnabled())
            for (int c = 0; c < juce::jmin (2, bus->getNumberOfChannels()); ++c)
                if (const int ch = getChannelIndexInProcessBlockBuffer (true, 1, c); ch < buffer.getNumChannels())
                    side[c] = buffer.getReadPointer (ch);
        float peak = 0.f, limited = 0.f;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float l = left[i], r = stereoIn ? right[i] : l;
            chainEngine.setSidechain (side[0] != nullptr ? side[0][i] : 0.f, side[1] != nullptr ? side[1][i] : 0.f);
            chainEngine.process (l, r);
            left[i] = right != nullptr ? l : 0.5f * (l + r);
            if (right != nullptr)
                right[i] = r;
            peak = juce::jmax (peak, std::abs (l), std::abs (r));
            limited = juce::jmax (limited, chainEngine.limiterReduction());
        }
        level = juce::jmax (peak, level.load() * 0.85f);
        for (int m = 0; m < kNumModules; ++m) ducks[(size_t) m] = chainEngine.duckDb (m);
        for (int b = 0; b < 3; ++b) bandCuts[(size_t) b] = chainEngine.bandDb (b);
        compMeter = chainEngine.compReduction();
        limitMeter = juce::jmax (limited, limitMeter.load() * 0.9f);
        wantedLatency = chainEngine.latency();
        for (int b = 0; b < kBands; ++b)
            cuts[(size_t) b] = isOn (mMRes) ? chainEngine.cutAt (bandHz ((float) b + 0.5f)) : 0.f;
    }
    // Banda 0..kBands repartida de 40 Hz a 20 kHz
    static float bandHz (float band) { return 40.f * std::pow (500.f, band / (float) kBands); }

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
        const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
        if (layouts.inputBuses.size() > 1)
            if (const auto extra = layouts.getChannelSet (true, 1); ! extra.isDisabled() && extra != mono && extra != stereo)
                return false;
        return (out == stereo && (in == stereo || in == mono)) || (out == mono && in == mono);
    }
    void releaseResources() override {}
    void reset() override { chainEngine.reset(); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Multi Efecto"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return juce::jmax (isOn (mReverb) ? value (pDecay) : 0.f, isOn (mDelay) ? 20.f : 0.f) + 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        auto copy = state.copyState();
        juce::String text;
        for (int m : order.load())
            text << juce::String::charToString ((juce::juce_wchar) kModules[m].letter);
        copy.setProperty ("order", text, nullptr);
        copy.setProperty ("present", (int) present.load(), nullptr);
        if (auto xml = copy.createXml())
            copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int bytes) override
    {
        auto xml = getXmlFromBinary (data, bytes);
        if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
            return;
        const auto tree = juce::ValueTree::fromXml (*xml);
        Order o {};
        if (packOrder (tree.getProperty ("order").toString().toRawUTF8(), o))
            order = o;
        present = (std::uint32_t) (int) tree.getProperty ("present", 0);
        state.replaceState (tree);
    }

    juce::AudioProcessorValueTreeState state;
    std::atomic<float> level { 0.f }, compMeter { 0.f }, limitMeter { 0.f };
    std::array<std::atomic<float>, kBands> cuts {};
    std::array<std::atomic<float>, kNumModules> ducks {};
    static bool hasMeter (int m) { return m == mReverb || m == mDelay || m == mComp || m == mPump || m == mMulti; }
    std::array<std::atomic<float>, 3> bandCuts {};
    double rate = 48000.0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (int p = 0; p < kNumParams; ++p)
        {
            const auto& k = kParams[p];
            const juce::ParameterID id (k.id, 1);
            const juce::String name = (k.module < kAllModules ? utf8 (kModules[k.module].name) + ": " : juce::String()) + utf8 (k.name);
            if (k.kind == kBool)
                layout.add (std::make_unique<juce::AudioParameterBool> (id, name, k.def > 0.5f));
            else if (k.kind == kChoice)
                layout.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (utf8 (k.choices), "|", ""), (int) k.def));
            else
            {
                juce::NormalisableRange<float> range (k.min, k.max, k.kind == kStep ? 1.f : 0.f);
                if (k.kind == kFloat)
                    range.setSkewForCentre (k.centre);
                layout.add (std::make_unique<juce::AudioParameterFloat> (id, name, range, k.def,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction ([p] (float v, int) { return valueText (p, v); })));
            }
        }
        return layout;
    }

    void setChain (const std::vector<int>& list)
    {
        OrderList all {};
        std::uint32_t mask = 0;
        size_t n = 0;
        auto add = [&] (int m) { all[n++] = m; mask |= 1u << m; };
        for (int m : list) add (m);
        const std::uint32_t visible = mask;
        for (int m : order.load())
            if (((mask >> m) & 1u) == 0) add (m);
        order = all;
        present = visible;
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }

    void pushParams()
    {
        static constexpr float beats[] = { 0.f, 2.f, 1.f, 0.75f, 0.5f, 1.f / 3.f, 0.25f };
        EffectChain::Values v;
        for (int p = 0; p < kNumParams; ++p)
            v[(size_t) p] = value (p);
        const int division = juce::jlimit (0, 6, juce::roundToInt (v[pSync]));
        if (division > 0)
            v[pDTime] = (float) (60000.0 / bpm) * beats[division];
        chainEngine.setParams (v);
        if (Order o; order.tryLoad (o)) chainEngine.setOrder (o);
    }

    void timerCallback() override
    {
        if (wantedLatency.load() != getLatencySamples())
            setLatencySamples (wantedLatency.load());
    }

    EffectChain chainEngine;
    double bpm = 120.0;
    std::array<std::atomic<float>*, kNumParams> values {};
    // El orden lo cambia la ventana y lo lee el audio, que nunca espera: si esta ocupado, sigue con el anterior
    struct SharedOrder
    {
        Order load() const { const juce::SpinLock::ScopedLockType lock (guard); return value; }
        SharedOrder& operator= (const Order& o) { const juce::SpinLock::ScopedLockType lock (guard); value = o; return *this; }
        bool tryLoad (Order& o) const { const juce::SpinLock::ScopedTryLockType lock (guard); if (lock.isLocked()) o = value; return lock.isLocked(); }
        juce::SpinLock guard;
        Order value {};
    };
    SharedOrder order;
    std::atomic<std::uint32_t> present { 0 };
    std::atomic<int> wantedLatency { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbProcessor)
};
