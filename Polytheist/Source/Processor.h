#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "UserPresets.h"

inline juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }

inline juce::String valueText (int p, float v)
{
    const juce::String unit (kParams[p].unit);
    if (unit == " nota")
    {
        static const char* const notes[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
        const int n = juce::roundToInt (v);
        return juce::String (notes[n % 12]) + " " + juce::String (n / 12 - 2);
    }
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
    bool isPresent (int m) const { return isOn (m) || (present.load() & bitOf (m)) != 0; }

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
    void applyPreset (int index) { usePreset (getPresets()[(size_t) index], index, {}); }
    bool usePreset (const Preset& preset, int index, const juce::String& name)
    {
        EffectChain::Values v;
        Order o {};
        if (! readPreset (preset, v, o))
            return false;
        for (int p = 0; p < kNumParams; ++p)
            if (p != pOut && kParams[p].module != mSampler && p != pOnSampler && ! (kParams[p].module >= mMRes && kParams[p].module <= mMLim) && p < pOnMRes && kParams[p].module != mBoard)
                setParam (p, v[(size_t) p]);
        // El Sampler es tu instrumento: sigue puesto, delante de los efectos del preset
        std::stable_partition (o.begin(), o.end(), [] (int m) { return m == mSampler; });
        order = o;
        present = present.load() & bitOf (mSampler);
        nameIt (UserPresets::chain, index, name);
        return true;
    }
    // Solo cambia un efecto. La nota y la escala de tu cancion se respetan.
    void applyModulePreset (int index)
    {
        const auto& preset = getModulePresets()[(size_t) index];
        const int module = moduleFromLetter (preset.module);
        auto v = EffectChain::defaults();
        if (! readValues (preset.values, v)) return;
        for (int p = 0; p < kNumParams; ++p)
            if (kParams[p].module == module && p != pAKey && p != pAScale && p != pTKey && p != pTScale && p != pZGo
                && p != pYRoot && p != pYStart && p != pYEnd && p != pYLStart) // la nota y los puntos son de tu audio
                setParam (p, v[(size_t) p]);
        setParam (pOnReverb + module, 1.f);
    }
    void applyMasterPreset (int index)
    {
        const auto& preset = getMasterPresets()[(size_t) index];
        auto v = EffectChain::defaults();
        if (! readValues (preset.values, v)) return;
        useMaster (v, preset.active, index, {});
    }
    static juce::String genreName (int genre, int character) { return utf8 (getGenres()[(size_t) genre].name) + utf8 (" · ") + utf8 (kCharacterInfo[character].name); }
    // Masterizacion por genero. Con el volumen medido de la cancion, el umbral y el empuje se ajustan a ella.
    void applyGenre (int genre, int character, float lufs = 0.f)
    {
        EffectChain::Values v;
        const char* active = buildMaster (genre, character, v, lufs);
        useMaster (v, active, -1, genreName (genre, character));
    }

    //== Presets del usuario
    bool saveUserPreset (UserPresets::Kind kind, int module, const juce::String& name)
    {
        EffectChain::Values v;
        for (int p = 0; p < kNumParams; ++p) v[(size_t) p] = value (p);
        const auto file = UserPresets::fileFor (kind, module, name);
        std::uint64_t mask = 0;
        for (int m : chain()) mask |= bitOf (m);
        if (UserPresets::cleanName (name).isEmpty() || ! UserPresets::write (file, kind, module, v, orderText(), mask)) return false;
        if (kind != UserPresets::effect) nameIt (kind, -1, file.getFileNameWithoutExtension());
        return true;
    }
    bool loadUserPreset (UserPresets::Kind kind, int module, const juce::File& file)
    {
        EffectChain::Values v;
        juce::String text;
        std::uint64_t mask = 0;
        if (! UserPresets::read (file, kind, module, v, text, mask)) return false;
        Order o {};
        if (kind == UserPresets::chain && ! packOrder (text.toRawUTF8(), o)) return false;
        for (int p = 0; p < kNumParams; ++p)
            if (UserPresets::holds (kind, module, p)) setParam (p, v[(size_t) p]);
        if (kind == UserPresets::effect) { setParam (pOnReverb + module, 1.f); return true; }
        if (kind == UserPresets::chain)
        {
            const std::uint64_t sampler = bitOf (mSampler);
            // El Sampler es tu instrumento: si estaba puesto se queda, delante cuando el preset no lo tenia
            if ((mask & sampler) == 0) std::stable_partition (o.begin(), o.end(), [] (int m) { return m == mSampler; });
            order = o;
            present = (mask & ~sampler) | (present.load() & sampler);
        }
        nameIt (kind, -1, file.getFileNameWithoutExtension());
        return true;
    }

    //== Pedalera
    static int slotParam (int slot) { return pPd1T + 6 * slot; }
    int pedalAt (int slot) const { return juce::jlimit (0, kPedalTypes - 1, juce::roundToInt (value (slotParam (slot)))); }
    void putPedal (int slot, int type)
    {
        const int first = slotParam (slot);
        if (type != pedalAt (slot)) for (int k = 0; k < kPedalKnobs; ++k) setParam (first + 2 + k, kPedals[type].def[k]);
        setParam (first, (float) type);
        setParam (first + 1, 1.f);
    }
    PedalBoard::Slots boardNow() const
    {
        PedalBoard::Slots s;
        for (int i = 0; i < kPedalSlots; ++i)
        {
            s[(size_t) i].type = pedalAt (i); s[(size_t) i].on = value (slotParam (i) + 1) > 0.5f;
            for (int k = 0; k < kPedalKnobs; ++k) s[(size_t) i].knob[(size_t) k] = value (slotParam (i) + 2 + k);
        }
        return s;
    }
    void putBoard (const PedalBoard::Slots& s)
    {
        for (int i = 0; i < kPedalSlots; ++i)
        {
            const auto& one = s[(size_t) i];
            for (int k = 0; k < kPedalKnobs; ++k) setParam (slotParam (i) + 2 + k, one.type > 0 ? one.knob[(size_t) k] : 50.f);
            setParam (slotParam (i), (float) one.type);
            setParam (slotParam (i) + 1, one.on ? 1.f : 0.f);
        }
    }
    // Lleva un pedal a otro hueco y corre los demas
    void movePedal (int from, int to)
    {
        auto s = boardNow();
        const auto one = s[(size_t) from];
        if (from < to) for (int i = from; i < to; ++i) s[(size_t) i] = s[(size_t) i + 1];
        else for (int i = from; i > to; --i) s[(size_t) i] = s[(size_t) i - 1];
        s[(size_t) to] = one;
        putBoard (s);
    }
    void applyBoardPreset (int index)
    {
        PedalBoard::Slots s;
        if (! readBoard (getBoardPresets()[(size_t) index].pedals, s)) return;
        putBoard (s);
        setParam (pBoardOn, 1.f);
        nameIt (UserPresets::board, index, {});
    }
    int currentBoardPreset() const { return (int) state.state.getProperty ("boardPreset", -1); }
    juce::String boardName() const { return nameOf ("boardName", currentBoardPreset(), getBoardPresets()); }
    int currentMasterPreset() const { return (int) state.state.getProperty ("masterPreset", -1); }
    int currentPreset() const { return (int) state.state.getProperty ("preset", -1); }
    // Nombre de lo ultimo que se cargo, sea de fabrica o tuyo
    juce::String chainName() const { return nameOf ("presetName", currentPreset(), getPresets()); }
    juce::String masterName() const { return nameOf ("masterName", currentMasterPreset(), getMasterPresets()); }

    //== Audio
    void prepareToPlay (double sampleRate, int) override
    {
        pushParams();
        chainEngine.prepare (sampleRate);
        setLatencySamples (chainEngine.latency());
        rate = sampleRate;
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        keyboard.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
        const auto* playing = current.load();
        chainEngine.setSample (playing);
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
        auto event = midi.cbegin();
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            for (; event != midi.cend() && (*event).samplePosition <= i; ++event) handleMidi ((*event).getMessage());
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
        for (; event != midi.cend(); ++event) handleMidi ((*event).getMessage());
        samplePosition = chainEngine.samplePosition();
        throatNow = chainEngine.throatNow();
        inUse = playing;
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
    const juce::String getName() const override { return "Polytheist"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return juce::jmax (isOn (mReverb) ? value (pDecay) : 0.f, isOn (mDelay) ? 20.f : 0.f, isOn (mSampler) ? 0.001f * value (pYRel) : 0.f) + 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        auto copy = state.copyState();
        copy.setProperty ("order", orderText(), nullptr);
        copy.setProperty ("present", (juce::int64) present.load(), nullptr);
        {
            const juce::ScopedLock lock (sampleLock);
            if (encoded.isNotEmpty())
            {
                copy.setProperty ("sample", encoded, nullptr);
                copy.setProperty ("sampleName", nameOfSample, nullptr);
            }
        }
        if (auto xml = copy.createXml())
            copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int bytes) override
    {
        auto xml = getXmlFromBinary (data, bytes);
        if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
            return;
        auto tree = juce::ValueTree::fromXml (*xml);
        restoreSample (tree.getProperty ("sample").toString(), tree.getProperty ("sampleName").toString());
        // El audio se guarda aparte para no copiarlo en cada cambio
        tree.removeProperty ("sample", nullptr);
        tree.removeProperty ("sampleName", nullptr);
        Order o {};
        if (packOrder (tree.getProperty ("order").toString().toRawUTF8(), o))
            order = o;
        present = (std::uint64_t) (juce::int64) tree.getProperty ("present", 0);
        addMissingDry (tree);
        state.replaceState (tree);
    }

    const SoundTap& soundOf (int eqModule) const { return chainEngine.soundOf (eqModule); }
    SongListener& listener() { return chainEngine.listener(); }

    //== Audio del Sampler
    static constexpr double kMaxSampleSeconds = 60.0;
    const SampleData* sample() const { return current.load(); }
    juce::String sampleName() const { const juce::ScopedLock lock (sampleLock); return nameOfSample; }
    bool loadSample (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        juce::AudioBuffer<float> audio;
        if (reader == nullptr || ! readAudio (*reader, audio)) return false;
        const float peak = audio.getMagnitude (0, audio.getNumSamples());
        if (peak > 1.f) audio.applyGain (1.f / peak);
        // Copia sin perdida, dentro del proyecto: sigue sonando aunque muevas o borres el archivo
        juce::MemoryBlock bytes;
        juce::FlacAudioFormat flac;
        juce::WavAudioFormat wav;
        if (! writeAudio (flac, bytes, audio, reader->sampleRate) && ! writeAudio (wav, bytes, audio, reader->sampleRate)) return false;
        useSample (audio, reader->sampleRate, juce::Base64::toBase64 (bytes.getData(), bytes.getSize()),
                   file.getFileName() + (reader->lengthInSamples > audio.getNumSamples() ? " (primeros 60 s)" : ""));
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
        return true;
    }
    std::atomic<float> samplePosition { -1.f }, throatNow { 0.f };
    juce::MidiKeyboardState keyboard;

    juce::AudioProcessorValueTreeState state;
    std::atomic<float> level { 0.f }, compMeter { 0.f }, limitMeter { 0.f };
    std::array<std::atomic<float>, kBands> cuts {};
    std::array<std::atomic<float>, kNumModules> ducks {};
    static bool hasMeter (int m) { return m == mReverb || m == mDelay || m == mComp || m == mPump || m == mMulti || m == mDeEss || m == mCrush; }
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

    void useMaster (const EffectChain::Values& v, const char* active, int index, const juce::String& name)
    {
        for (int p = 0; p < kNumParams; ++p)
            if (kParams[p].module >= mMRes && kParams[p].module <= mMLim && p < pOnReverb)
                setParam (p, v[(size_t) p]);
        for (int m = mMRes; m <= mMLim; ++m)
            setParam (pOnReverb + m, std::strchr (active, kModules[m].letter) != nullptr ? 1.f : 0.f);
        nameIt (UserPresets::master, index, name);
    }
    void nameIt (UserPresets::Kind kind, int index, const juce::String& name)
    {
        const bool isMaster = kind == UserPresets::master, isBoard = kind == UserPresets::board;
        state.state.setProperty (isMaster ? "masterPreset" : isBoard ? "boardPreset" : "preset", index, nullptr);
        const juce::Identifier id (isMaster ? "masterName" : isBoard ? "boardName" : "presetName");
        if (name.isEmpty()) state.state.removeProperty (id, nullptr); else state.state.setProperty (id, name, nullptr);
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }
    template <typename List>
    juce::String nameOf (const char* id, int index, const List& list) const
    {
        const auto own = state.state.getProperty (id).toString();
        return own.isNotEmpty() ? own : index >= 0 && index < (int) list.size() ? utf8 (list[(size_t) index].name) : juce::String();
    }
    juce::String orderText() const
    {
        juce::String text;
        for (int m : order.load()) text << juce::String::charToString ((juce::juce_wchar) kModules[m].letter);
        return text;
    }
    // Proyectos guardados antes de la perilla Seco: se pone donde suenan igual que siempre
    static void addMissingDry (juce::ValueTree& tree)
    {
        auto v = EffectChain::defaults();
        const auto child = [&tree] (int p) { return tree.getChildWithProperty ("id", kParams[p].id); };
        const auto read = [&] (int p) { if (const auto c = child (p); c.isValid()) v[(size_t) p] = (float) c.getProperty ("value", v[(size_t) p]); };
        read (pCMode); read (pHType);
        // Antes, estos modelos no tenian estos filtros: si quedo un valor guardado, no debe empezar a sonar
        const auto quiet = [&] (int slope, int filter, int model, std::initializer_list<int> without)
        {
            if (child (slope).isValid()) return;
            read (model);
            if (auto c = child (filter); c.isValid() && std::find (without.begin(), without.end(), juce::roundToInt (v[(size_t) model])) != without.end()) c.setProperty ("value", kParams[filter].def, nullptr);
        };
        quiet (pEqHpS, pEqHp, pEqModel, { eqPassive, eqAmerican });
        quiet (pEqLpS, pEqLp, pEqModel, { eqPassive, eqBritish, eqAmerican });
        quiet (pQLpS, pQLp, pQModel, { eqPassive, eqBritish, eqAmerican });
        for (const auto& pair : EffectChain::kMixPairs)
        {
            if (child (pair.dry).isValid()) continue;
            read (pair.wet);
            EffectChain::fillDry (v, pair);
            juce::ValueTree c ("PARAM");
            c.setProperty ("id", kParams[pair.dry].id, nullptr);
            c.setProperty ("value", v[(size_t) pair.dry], nullptr);
            tree.appendChild (c, nullptr);
        }
    }

    void setChain (const std::vector<int>& list)
    {
        OrderList all {};
        std::uint64_t mask = 0;
        size_t n = 0;
        auto add = [&] (int m) { all[n++] = m; mask |= bitOf (m); };
        for (int m : list) add (m);
        const std::uint64_t visible = mask;
        for (int m : order.load())
            if ((mask & bitOf (m)) == 0) add (m);
        order = all;
        present = visible;
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }

    void handleMidi (const juce::MidiMessage& m)
    {
        if (m.isNoteOn()) chainEngine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) chainEngine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) chainEngine.allNotesOff();
        else if (m.isController() && m.getControllerNumber() == 64) chainEngine.pedal (m.getControllerValue() >= 64);
        else if (m.isPitchWheel()) chainEngine.pitchBend (2.f * (float) (m.getPitchWheelValue() - 8192) / 8192.f);
    }

    static bool readAudio (juce::AudioFormatReader& reader, juce::AudioBuffer<float>& audio)
    {
        if (reader.sampleRate < 1000.0 || reader.numChannels < 1) return false;
        const int length = (int) juce::jmin ((double) reader.lengthInSamples, kMaxSampleSeconds * reader.sampleRate);
        if (length < 64) return false;
        audio.setSize (2, length);
        audio.clear();
        return reader.read (&audio, 0, length, 0, true, true);
    }
    static bool writeAudio (juce::AudioFormat& format, juce::MemoryBlock& bytes, const juce::AudioBuffer<float>& audio, double sampleRate)
    {
        bytes.reset();
        auto stream = std::make_unique<juce::MemoryOutputStream> (bytes, false);
        std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (stream.get(), sampleRate, 2, 24, {}, 5));
        if (writer == nullptr) return false;
        stream.release(); // ahora es del escritor
        return writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
    }
    void restoreSample (const juce::String& text, const juce::String& name)
    {
        {
            const juce::ScopedLock lock (sampleLock);
            if (text == encoded) return;
        }
        juce::MemoryOutputStream bytes;
        if (text.isNotEmpty() && juce::Base64::convertFromBase64 (bytes, text))
        {
            juce::AudioFormatManager formats;
            formats.registerFormat (new juce::FlacAudioFormat(), true);
            formats.registerFormat (new juce::WavAudioFormat(), false);
            const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (bytes.getData(), bytes.getDataSize(), false)));
            juce::AudioBuffer<float> audio;
            if (reader != nullptr && readAudio (*reader, audio)) { useSample (audio, reader->sampleRate, text, name); return; }
        }
        const juce::ScopedLock lock (sampleLock);
        encoded.clear();
        nameOfSample.clear();
        current = nullptr;
    }
    void useSample (const juce::AudioBuffer<float>& audio, double sampleRate, const juce::String& text, const juce::String& name)
    {
        auto data = std::make_unique<SampleData>();
        data->rate = (float) sampleRate;
        for (int c = 0; c < 2; ++c) data->ch[c].assign (audio.getReadPointer (c), audio.getReadPointer (c) + audio.getNumSamples());
        const juce::ScopedLock lock (sampleLock);
        encoded = text;
        nameOfSample = name;
        current = data.get();
        samples.push_back (std::move (data));
    }
    // Borra los audios anteriores solo cuando el hilo de audio ya usa el nuevo
    void freeOldSamples()
    {
        const juce::ScopedLock lock (sampleLock);
        const auto* now = current.load();
        if (samples.empty() || inUse.load() != now) return;
        samples.erase (std::remove_if (samples.begin(), samples.end(), [now] (const auto& s) { return s.get() != now; }), samples.end());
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
        freeOldSamples();
        if (wantedLatency.load() != getLatencySamples())
            setLatencySamples (wantedLatency.load());
    }

    juce::CriticalSection sampleLock; // nunca lo toma el hilo de audio
    std::vector<std::unique_ptr<SampleData>> samples;
    std::atomic<const SampleData*> current { nullptr }, inUse { nullptr };
    juce::String encoded, nameOfSample;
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
    std::atomic<std::uint64_t> present { 0 };
    std::atomic<int> wantedLatency { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbProcessor)
};
