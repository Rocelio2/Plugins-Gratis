// Abre la interfaz sin pantalla, comprueba la fila de efectos y guarda capturas.
#include "../Source/Plugin.cpp"
#include <cstdio>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "bien " : "FALLA", what); if (! ok) ++failures; }

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1]));
    folder.createDirectory();
    auto pHeap = std::make_unique<ReverbProcessor>(); auto& p = *pHeap;
    p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto& content = dynamic_cast<ReverbEditor&> (*base).content;
    juce::AudioBuffer<float> audio (2, 512);
    juce::MidiBuffer midi;
    juce::Random random (3);
    // Los presets de prueba van a una carpeta temporal
    UserPresets::root() = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("MultiEfectoPruebas");
    UserPresets::root().deleteRecursively();
    auto play = [&]
    {
        for (int b = 0; b < 200; ++b)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i)
                audio.setSample (c, i, 0.15f * (random.nextFloat() - 0.5f) + 0.3f * std::sin (0.3927f * (float) (i + 512 * b)));
            p.processBlock (audio, midi);
        }
    };
    auto shot = [&] (const char* name)
    {
        content.refresh();
        auto image = base->createComponentSnapshot (base->getLocalBounds());
        auto file = folder.getChildFile (name);
        file.deleteFile();
        juce::FileOutputStream stream (file);
        juce::PNGImageFormat().writeImageToStream (image, stream);
    };

    shot ("1_inicio.png");
    check (p.chain() == std::vector<int> { mReverb }, "empieza solo con la reverb");
    p.place (mDist, 0); p.place (mChorus, 1); p.place (mDelay, 9);
    check (p.chain() == std::vector<int> { mDist, mChorus, mReverb, mDelay }, "colocar en casillas");
    p.place (mDelay, 0);
    check (p.chain() == std::vector<int> { mDelay, mDist, mChorus, mReverb }, "mover a otra casilla");
    p.setParam (pOnDist, 0.f);
    check (p.chain().size() == 4, "apagar no lo quita de la fila");
    p.setParam (pDecay, 7.5f);
    juce::MemoryBlock saved;
    p.getStateInformation (saved);
    p.removeFromChain (mChorus);
    check (p.chain() == std::vector<int> { mDelay, mDist, mReverb }, "quitar de la fila");
    p.applyPreset (0);
    p.setStateInformation (saved.getData(), (int) saved.getSize());
    check (p.chain() == std::vector<int> { mDelay, mDist, mChorus, mReverb } && ! p.isOn (mDist) && std::abs (p.value (pDecay) - 7.5f) < 0.05f, "guardar y recuperar el proyecto");
    p.place (mAuto, 0); p.place (mWobble, 9); p.place (mNoise, 2);
    play(); shot ("2_fila.png");
    content.openList(); content.startCarry (mAir, { 520, 330 }, true); shot ("3_buscar_y_soltar.png");
    content.drop ({ 520, 330 }); content.closeList();
    check (p.chain()[2] == mAir || p.chain()[3] == mAir, "soltar desde el buscador");
    content.showPage (1); shot ("4_editar.png");
    for (int m = 0; m < kNumModules; ++m) p.place (m, m);
    content.showPage (0); play(); shot ("5_todos.png");
    for (int m = mGate; m <= mSpeaker; ++m) p.removeFromChain (m);
    p.setParam (pRType, 1.f); p.setParam (pRDuck, 80.f); p.setParam (pDDuck, 60.f); play(); shot ("7_ducking_y_sidechain.png");
    content.showPage (1);
    p.removeFromChain (mReverb); shot ("9_editar_delay.png"); p.place (mReverb, 0); play();
    check (p.ducks[mReverb].load() > 3.f && p.ducks[mDelay].load() > 3.f, "medidores de ducking");
    { // Con la entrada de sidechain conectada: canales 3 y 4
      auto qHeap = std::make_unique<ReverbProcessor>(); auto& q = *qHeap; auto layout = q.getBusesLayout(); check (layout.inputBuses.size() == 2 && layout.inputBuses[1].size() == 2, "entrada de sidechain");
      q.setParam (pOnReverb, 0.f); q.setParam (pOnComp, 1.f); q.setParam (pCompSrc, 1.f); q.prepareToPlay (48000, 512);
      juce::AudioBuffer<float> four (4, 512); float quiet = 0.f, loud = 0.f;
      for (int b = 0; b < 200; ++b) { for (int c = 0; c < 4; ++c) for (int i = 0; i < 512; ++i) four.setSample (c, i, c < 2 ? 0.2f : b < 100 ? 0.f : 0.8f); q.processBlock (four, midi); (b < 100 ? quiet : loud) = four.getSample (0, 511); }
      check (std::abs (quiet - 0.2f) < 0.01f && loud < 0.12f, "otra pista baja el sonido"); }
    { // Mover un punto de la EQ con el mouse
      EqGraph graph (p, mReverb); graph.setSize (500, 160);
      p.setParam (pRMidG, 0.f); const auto from = graph.pointOf (2); const int b = graph.bandAt (from.translated (4.f, 3.f));
      check (b == 2, "encontrar el punto bajo el mouse"); graph.moveBand (2, from.translated (60.f, -40.f));
      check (p.value (pRMidG) > 6.f && p.value (pRMidF) > 1500.f && graph.pointOf (2).getDistanceFrom (from.translated (60.f, -40.f)) < 1.5f, "arrastrar un punto de la EQ");
      for (int m : { mReverb, mDelay, mEq, mMEq })
      { EqGraph e (p, m); e.setSize (500, 160); const auto all = eqBandsOf (m); const int last = (int) all.size() - 1; const auto a = e.pointOf (0), z = e.pointOf (last);
        e.moveBand (0, a.translated (120.f, 0.f)); e.moveBand (last, z.translated (-120.f, 0.f)); check (p.value (all[0].freq) > 60.f && p.value (all[(size_t) last].freq) < 9000.f && e.pointOf (0).x < e.pointOf (last).x, "arrastrar paso alto y paso bajo"); if (m != mReverb) for (const auto& k : { all[0], all[(size_t) last] }) p.setParam (k.freq, kParams[k.freq].def); }
      p.setParam (pRHpS, 3.f); p.setParam (pRLpS, 4.f);
      p.setParam (pRLowG, -8.f); p.setParam (pLow, 5.f); p.setParam (pMid, -6.f); }
    // Sin pantalla no corren los relojes de la ventana: se lee el sonido a mano
    auto listen = [&] { std::function<void (juce::Component&)> visit = [&] (juce::Component& c) { if (auto* e = dynamic_cast<EqGraph*> (&c)) for (int i = 0; i < 4; ++i) e->listen(); for (auto* child : c.getChildren()) visit (*child); }; visit (content); };
    p.place (mEq, 0); content.showPage (0); play(); content.editModule (mReverb); listen(); content.editModule (mReverb); shot ("8_editar_reverb.png");
    p.removeFromChain (mReverb); p.removeFromChain (mDelay); content.refresh(); play(); content.editModule (mEq); listen(); shot ("10_editar_eq.png"); p.place (mReverb, 1); p.place (mDelay, 2);
    content.showPage (0); play(); listen(); shot ("7_ducking_y_sidechain.png");
    for (int m : { mMRes, mMEq, mMComp, mMLim }) p.setParam (pOnReverb + m, 1.f);
    p.setParam (pQLow, 4.f); p.setParam (pQM2, -5.f); p.setParam (pQHigh, 3.f); p.setParam (pQCut, 40.f); p.setParam (pLGain, 8.f); p.setParam (pQAna, 50.f); p.setParam (pKAna, 50.f); p.setParam (pRDepth, 90.f);
    content.showPage (2); play(); listen(); shot ("6_master.png");
    // Sin lo que cambia o quita el tono de prueba: Pitch lo mueve y el supresor lo baja
    p.setParam (pOnPitch, 0.f); p.setParam (pOnMRes, 0.f); for (int m = mThroat; m <= mGlitch; ++m) p.setParam (pOnReverb + m, 0.f); play();
    for (int m : { mReverb, mDelay, mEq, mMEq }) { EqGraph g (p, m); for (int i = 0; i < 5; ++i) g.listen(); std::printf ("EQ %s: lo mas fuerte en %.0f Hz (suena 3000)\n", kModules[m].name, g.loudestHz()); check (std::abs (g.loudestHz() / 3000.f - 1.f) < 0.03f, "la EQ muestra el sonido"); }
    { p.setParam (pOnMEq, 0.f); play(); EqGraph g (p, mMEq); for (int i = 0; i < 5; ++i) g.listen(); check (std::abs (g.loudestHz() / 3000.f - 1.f) < 0.03f, "se ve el sonido con la EQ de Master apagada"); p.setParam (pOnMEq, 1.f); }
    p.setParam (pOnPitch, 1.f); p.setParam (pOnMRes, 1.f); play();
    { const float before = p.value (pDTime), bass = p.value (pQLow); p.setParam (pAKey, 5.f);
      int last = 0; for (int i = 0; i < (int) getModulePresets().size(); ++i) if (getModulePresets()[(size_t) i].module == 'R') last = i;
      p.applyModulePreset (last); check (p.value (pDecay) > 11.f && p.value (pDTime) == before && p.value (pQLow) == bass, "un preset de efecto no toca los demas");
      for (int i = 0; i < (int) getModulePresets().size(); ++i) p.applyModulePreset (i); check (p.value (pAKey) == 5.f, "los presets respetan la nota");
      const float decay = p.value (pDecay); p.applyMasterPreset (0); check (p.isOn (mMLim) && p.value (pDecay) == decay && p.currentMasterPreset() == 0, "preset de master"); play(); shot ("11_master_con_preset.png"); }
    for (int m = 0; m < kNumModules; ++m) if (m != mMulti && m != mDist && m != mSat && m != mEq && m != mComp) p.removeFromChain (m);
    p.place (mMulti, 0); p.setParam (pOnMulti, 1.f); content.showPage (0); play(); shot ("12_bandas_fila.png");
    check (p.bandCuts[0].load() + p.bandCuts[1].load() + p.bandCuts[2].load() > 1.f, "medidores por bandas");
    p.removeFromChain (mDist); p.removeFromChain (mSat); p.removeFromChain (mEq); p.removeFromChain (mComp); content.showPage (1); shot ("13_editar_multibanda.png");
    p.place (mDist, 0); p.removeFromChain (mMulti); content.refresh(); shot ("14_editar_distorsion.png");
    { // Sampler: cargar un archivo, tocarlo con MIDI, guardarlo en el proyecto y conservarlo al cambiar de preset
      const auto file = juce::File::createTempFile (".wav"); juce::AudioBuffer<float> tone (1, 44100);
      for (int i = 0; i < 44100; ++i) tone.setSample (0, i, 0.6f * std::exp (-2.5f * (float) i / 44100.f) * std::sin (6.2831853f * 220.f * (float) i / 44100.f) * (0.7f + 0.3f * std::sin ((float) i * 0.0011f)));
      { juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (file), 44100, 1, 16, {}, 0)); w->writeFromAudioSampleBuffer (tone, 0, 44100); }
      auto level = [&] (ReverbProcessor& q) { juce::AudioBuffer<float> quiet (2, 512); quiet.clear(); juce::MidiBuffer notes; notes.addEvent (juce::MidiMessage::noteOn (1, 60, 1.f), 100); q.processBlock (quiet, notes); const float before = quiet.getMagnitude (0, 0, 100); q.processBlock (quiet, midi); return before > 0.0001f ? -1.f : quiet.getMagnitude (0, 512); };
      check (p.acceptsMidi() && p.loadSample (file) && p.sample() != nullptr && p.sample()->size() == 44100, "cargar un audio en el Sampler");
      auto aHeap = std::make_unique<ReverbProcessor>(); auto& a = *aHeap; a.setParam (pOnReverb, 0.f); a.setParam (pOnSampler, 1.f); a.loadSample (file); a.prepareToPlay (48000, 512); const float direct = level (a); file.deleteFile(); check (direct > 0.2f, "tocar el Sampler con MIDI");
      juce::MemoryBlock project; a.getStateInformation (project); auto bHeap = std::make_unique<ReverbProcessor>(); auto& b = *bHeap; b.setStateInformation (project.getData(), (int) project.getSize()); b.prepareToPlay (48000, 512);
      check (b.sampleName() == a.sampleName() && std::abs (level (b) - direct) < 0.001f, "el audio se guarda dentro del proyecto"); a.applyPreset (3); check (a.chain().front() == mSampler && a.sample() != nullptr, "un preset no quita el Sampler");
      juce::File broken = juce::File::createTempFile (".wav"); broken.replaceWithText ("no es audio"); check (! b.loadSample (broken) && b.sample() != nullptr, "un archivo malo no borra el audio"); broken.deleteFile();
      p.place (mSampler, 0); p.setParam (pYMode, 2.f); p.setParam (pYStart, 5.f); p.setParam (pYEnd, 90.f); p.setParam (pYLStart, 35.f); p.keyboard.noteOn (1, 60, 1.f); audio.clear(); p.processBlock (audio, midi); midi.clear(); p.processBlock (audio, midi);
      content.showPage (0); shot ("15_sampler_fila.png"); content.editModule (mSampler); shot ("16_editar_sampler.png");
      SampleView view (p, false); view.setSize (1000, 100); view.moveMarker (0, 200.f); check (std::abs (p.value (pYStart) - 20.f) < 0.1f, "mover el inicio con el mouse");
      p.keyboard.noteOff (1, 60, 0.f); midi.clear(); p.removeFromChain (mSampler); }
    p.place (mFilter, 0); p.setParam (pFType, 7.f); content.editModule (mFilter); shot ("17_editar_filtro.png"); p.removeFromChain (mFilter);
    { // Cada modelo ensena sus controles y se para en sus posiciones
      p.place (mEq, 0); content.showPage (1); content.editModule (mEq);
      const char* eqs[] = { "18_eq_limpia.png", "19_eq_pasiva.png", "20_eq_inglesa.png", "21_eq_americana.png", "22_eq_consola.png" };
      for (int m = 0; m < kEqModels; ++m) { p.setParam (pEqModel, (float) m); p.setParam (pLow, 5.f); p.setParam (pEqAttLow, 5.f); p.setParam (pMid, 4.f); p.setParam (pHigh, 4.f); content.refresh(); content.editModule (mReverb); content.editModule (mEq); play(); listen(); shot (eqs[m]); }
      p.setParam (pEqModel, (float) eqAmerican); p.setParam (pMid, 4.8f); check (shownText (p, pMid, p.value (pMid)).contains ("4") && ! shownText (p, pMid, p.value (pMid)).contains ("4.8"), "la americana va por pasos");
      check (! showsNow (p, pEqAttLow) && showsNow (p, pEqBand) && showsNow (p, pEqHp) && showsNow (p, pEqLp), "cada EQ tiene sus controles");
      p.place (mComp, 0); const char* comps[] = { "", "23_comp_fet.png", "", "24_comp_consola.png", "", "25_comp_golpe.png", "", "", "26_comp_multi.png", "" };
      for (int m = 0; m < kCompKinds; ++m) { p.setParam (pCompModel, (float) m); if (*comps[m] != 0) { content.editModule (mComp); play(); shot (comps[m]); } }
      p.setParam (pCompModel, (float) cmConsole); check (shownText (p, pCRel, 2000.f) == "Auto", "soltar automatico");
      p.place (mReverb, 0); p.setParam (pRType, 7.f); for (int e = 0; e < 3; ++e) { p.setParam (pRVEra, (float) e); content.editModule (mReverb); play(); listen(); shot (e == 0 ? "27_vintage_70.png" : e == 1 ? "28_vintage_80.png" : "29_vintage_actual.png"); }
      p.setParam (pRType, 0.f);
      for (int m = 0; m < kNumModules; ++m) p.removeFromChain (m);
      int slot = 0; for (int m : { mOtt, mWide, mAir, mDeEss, mCrush, mCrystal }) p.place (m, slot++);
      content.showPage (0); play(); shot ("30_nuevos_fila.png"); content.editModule (mCrystal); shot ("31_editar_cristales.png"); content.editModule (mDeEss); shot ("32_editar_deesser.png");
      p.place (mDelay, 0); content.editModule (mDelay); play(); listen(); shot ("33_editar_delay.png");
      for (int m : { mMEq, mMComp }) p.setParam (pOnReverb + m, 1.f); p.setParam (pQModel, (float) eqPassive); p.setParam (pQLow, 4.f); p.setParam (pQAttLow, 4.f); p.setParam (pKModel, (float) cmBus); content.showPage (2); play(); listen(); shot ("34_master_modelos.png");
      p.setParam (pQModel, 0.f); p.setParam (pKModel, 0.f); }
    { std::vector<float> before; auto master = [&] { std::vector<float> v; for (int i = 0; i < kNumParams; ++i) if ((kParams[i].module >= mMRes && kParams[i].module <= mMLim) || i >= pOnMRes) v.push_back (p.value (i)); return v; };
      auto effects = [&] { std::vector<float> v; for (int i = 0; i < pOnMRes; ++i) if (kParams[i].module < mMRes || kParams[i].module == mGlobal) v.push_back (p.value (i)); return v; };
      before = master(); for (int i = 0; i < (int) getPresets().size(); ++i) p.applyPreset (i); check (master() == before, "los presets de efectos no tocan Master");
      before = effects(); const auto row = p.chain(); for (int i = 0; i < (int) getMasterPresets().size(); ++i) p.applyMasterPreset (i); check (effects() == before && p.chain() == row, "los presets de Master no tocan los efectos"); }
    { // Presets propios: de un efecto, de la fila y del master
      using U = UserPresets; for (int m = 0; m < kNumModules; ++m) p.removeFromChain (m);
      p.place (mReverb, 0); p.place (mDist, 1); p.place (mDelay, 0); p.setParam (pDecay, 6.f); p.setParam (pRDry, 90.f); p.setParam (pXDrive, 33.f); p.setParam (pDTime, 410.f); p.setParam (pOnDist, 0.f);
      const auto row = p.chain(); p.applyMasterPreset (0); p.setParam (pLGain, 7.f);
      check (p.saveUserPreset (U::effect, mReverb, utf8 ("Sala mía")) && p.saveUserPreset (U::chain, -1, "Mi/fila: 1?") && p.saveUserPreset (U::master, -1, "Mi master"), "guardar presets propios");
      check (! p.saveUserPreset (U::chain, -1, " ../ ") || U::list (U::chain, -1).size() >= 1, "nombres raros"); check (! p.saveUserPreset (U::chain, -1, "  ") , "sin nombre no guarda");
      check (U::list (U::effect, mReverb).size() == 1 && U::list (U::effect, mDelay).isEmpty() && U::list (U::master, -1).size() == 1, "cada preset en su lista");
      p.applyPreset (4); p.applyMasterPreset (3); p.setParam (pLGain, 1.f); const float delay = p.value (pDTime), gain = p.value (pLGain);
      check (p.loadUserPreset (U::effect, mReverb, U::fileFor (U::effect, mReverb, utf8 ("Sala mía"))) && std::abs (p.value (pDecay) - 6.f) < 0.05f && std::abs (p.value (pRDry) - 90.f) < 0.1f && p.value (pDTime) == delay && p.value (pLGain) == gain, "cargar el de un efecto no toca lo demas");
      check (p.loadUserPreset (U::chain, -1, U::fileFor (U::chain, -1, "Mi/fila: 1?")) && p.chain() == row && ! p.isOn (mDist) && std::abs (p.value (pXDrive) - 33.f) < 0.1f && std::abs (p.value (pDTime) - 410.f) < 1.f && p.value (pLGain) == gain, "cargar la fila completa sin tocar el master");
      check (p.chainName().isNotEmpty() && p.currentPreset() == -1, "se ve el nombre");
      check (p.loadUserPreset (U::master, -1, U::fileFor (U::master, -1, "Mi master")) && std::abs (p.value (pLGain) - 7.f) < 0.05f && p.masterName() == "Mi master" && p.chain() == row, "cargar el master sin tocar la fila");
      check (! p.loadUserPreset (U::chain, -1, U::fileFor (U::master, -1, "Mi master")), "un preset de otra clase no entra");
      const auto bad = U::root().getChildFile ("malo.mepreset"); bad.replaceWithText ("<MultiEfectoPreset clase=\"master\"><valor id=\"lgain\" v=\"nan\"/><valor id=\"nada\" v=\"3\"/><valor id=\"kthr\" v=\"-900\"/></MultiEfectoPreset>");
      check (p.loadUserPreset (U::master, -1, bad) && std::isfinite (p.value (pLGain)) && p.value (pKThr) >= -48.f, "valores imposibles"); bad.replaceWithText ("hola"); check (! p.loadUserPreset (U::master, -1, bad), "archivo roto");
      juce::MemoryBlock project; p.loadUserPreset (U::master, -1, U::fileFor (U::master, -1, "Mi master")); p.getStateInformation (project); auto qHeap = std::make_unique<ReverbProcessor>(); auto& q = *qHeap; q.setStateInformation (project.getData(), (int) project.getSize()); check (q.masterName() == "Mi master" && std::abs (q.value (pRDry) - p.value (pRDry)) < 0.1f, "el proyecto recuerda el nombre");
      content.showPage (2); content.askToSave (U::master, -1); content.prompt.name.setText ("Mi master", false); content.prompt.name.onTextChange(); check (content.prompt.save.getButtonText() == "Reemplazar", "avisa si ya existe"); shot ("35_guardar_preset.png"); content.prompt.accept(); check (! content.prompt.isVisible(), "guardar cierra el cuadro"); }
    { // Un proyecto de antes de la perilla Seco suena igual
      auto aHeap = std::make_unique<ReverbProcessor>(); auto& a = *aHeap; a.setParam (pRMix, 70.f); a.setParam (pXMix, 35.f); juce::MemoryBlock project; a.getStateInformation (project); auto xml = juce::AudioProcessor::getXmlFromBinary (project.getData(), (int) project.getSize());
      for (const auto& pair : EffectChain::kMixPairs) if (auto* e = xml->getChildByAttribute ("id", kParams[pair.dry].id)) xml->removeChildElement (e, true);
      juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old); auto bHeap = std::make_unique<ReverbProcessor>(); auto& b = *bHeap; b.setParam (pRDry, 3.f); b.setStateInformation (old.getData(), (int) old.getSize());
      std::printf ("proyecto antiguo: seco de la reverb %.1f, de la distorsion %.1f\n", b.value (pRDry), b.value (pXDry)); check (std::abs (b.value (pRDry) - 45.4f) < 0.2f && std::abs (b.value (pXDry) - 65.f) < 0.2f, "los proyectos antiguos suenan igual"); }
    { // Un filtro guardado en un modelo que antes no lo tenia no empieza a sonar
      auto a = std::make_unique<ReverbProcessor>(); a->setParam (pEqModel, (float) eqAmerican); a->setParam (pEqHp, 300.f); a->setParam (pQLp, 5000.f); juce::MemoryBlock now, old; a->getStateInformation (now); auto b = std::make_unique<ReverbProcessor>(); b->setStateInformation (now.getData(), (int) now.getSize()); check (std::abs (b->value (pEqHp) - 300.f) < 1.f, "los filtros se guardan");
      auto xml = juce::AudioProcessor::getXmlFromBinary (now.getData(), (int) now.getSize()); for (int s : { pEqHpS, pEqLpS, pQHpS, pQLpS }) if (auto* e = xml->getChildByAttribute ("id", kParams[s].id)) xml->removeChildElement (e, true);
      juce::AudioProcessor::copyXmlToBinary (*xml, old); b->setStateInformation (old.getData(), (int) old.getSize()); check (b->value (pEqHp) < 10.5f && std::abs (b->value (pQLp) - 5000.f) < 5.f, "proyectos antiguos: filtros que no existian siguen apagados"); }
    { // Afinador unido: cada modo con sus controles, y los presets del nombre anterior se conservan
      for (int m = 0; m < kNumModules; ++m) p.removeFromChain (m); p.place (mAuto, 0); p.place (mOtt, 1); p.setParam (pAMode, 0.f); content.showPage (0); play(); shot ("43_afinador_fila.png"); content.editModule (mAuto); play(); shot ("44_afinador_natural.png"); p.setParam (pAMode, 1.f); play(); shot ("45_afinador_con_efecto.png");
      p.setParam (pAMode, 0.f); check (showsNow (p, pANSpeed) && showsNow (p, pATol) && ! showsNow (p, pASpeed) && ! showsNow (p, pATrans), "modo natural"); p.setParam (pAMode, 1.f); check (! showsNow (p, pANSpeed) && showsNow (p, pASpeed) && showsNow (p, pAForm), "modo con efecto");
      const auto docs = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PolytheistDocs"); docs.deleteRecursively(); const auto old = docs.getChildFile ("Multi Efecto/Efectos");
      old.getChildFile ("Uno").createDirectory(); old.getChildFile ("Uno/a.mepreset").replaceWithText ("<MultiEfectoPreset clase=\"efecto\" efecto=\"A\"/>"); old.getChildFile ("Afinador").createDirectory(); old.getChildFile ("Afinador/b.mepreset").replaceWithText ("<MultiEfectoPreset clase=\"efecto\" efecto=\"T\"/>");
      const auto now = UserPresets::bringOld (docs); check (now.getChildFile ("Efectos/Afinador/a.mepreset").existsAsFile() && now.getChildFile ("Efectos/Afinador antiguo/b.mepreset").existsAsFile() && old.getChildFile ("Uno/a.mepreset").existsAsFile(), "copiar los presets del nombre anterior"); docs.deleteRecursively(); }
    { // Buscador de 3x3, efectos raros y pedalera
      for (int m = 0; m < kNumModules; ++m) p.removeFromChain (m);
      content.showPage (0); content.openList(); check (content.list.getTiles().size() == (size_t) kNumModules || content.list.getTiles().size() + 1 == (size_t) kNumModules, "el buscador ensena todos"); check (content.list.scrolls() && content.list.getHeight() < 300, "tres filas y una barra"); shot ("50_buscador_3x3.png"); content.closeList();
      int n = 51; for (int m : { mThroat, mSpectral, mFreq, mReson, mCloud, mGlitch }) { p.place (m, 0); content.editModule (m); play(); shot (("" + juce::String (n++) + "_raro.png").toRawUTF8()); }
      content.showPage (0); play(); shot ("57_raros_fila.png"); check (showsNow (p, pEsNote) == (juce::roundToInt (p.value (pEsMode)) == Spectral::kRobot), "nota del robot solo en robot");
      for (int m = 0; m < kNumModules; ++m) p.place (m, m); { juce::MemoryBlock all; p.getStateInformation (all); const auto row = p.chain(); for (int m = 0; m < kNumModules; ++m) p.removeFromChain (m); p.setStateInformation (all.getData(), (int) all.getSize()); check (p.chain() == row && (int) row.size() == kNumModules, "guardar mas de 32 efectos"); }
      for (int m = 0; m < kNumModules; ++m) p.removeFromChain (m);
      content.showPage (3); shot ("58_pedalera_vacia.png"); for (int i = 0; i < (int) getBoardPresets().size(); ++i) { p.applyBoardPreset (i); check (p.currentBoardPreset() == i, "preset de pedalera"); }
      p.applyBoardPreset (8); play(); content.refresh(); shot ("59_pedalera.png"); check (p.value (pBoardOn) > 0.5f, "el preset enciende la pedalera");
      p.putBoard ({}); p.putPedal (0, pdWah); p.putPedal (1, pdMetal); p.putPedal (2, pdSpring); p.setParam (pPd1T + 6 + 2, 77.f); p.movePedal (1, 0); check (p.pedalAt (0) == pdMetal && p.pedalAt (1) == pdWah && p.pedalAt (2) == pdSpring && std::abs (p.value (pPd1T + 2) - 77.f) < 0.6f, "mover un pedal con sus perillas");
      using U = UserPresets; const auto row = p.chain(); check (p.saveUserPreset (U::board, -1, "Mi pedalera"), "guardar pedalera"); p.applyBoardPreset (2); check (p.loadUserPreset (U::board, -1, U::fileFor (U::board, -1, "Mi pedalera")) && p.pedalAt (0) == pdMetal && p.pedalAt (1) == pdWah && p.boardName() == "Mi pedalera" && p.chain() == row, "cargar mi pedalera"); p.applyPreset (3); check (p.pedalAt (0) == pdMetal, "un preset de la fila no toca la pedalera");
      content.board.openPicker (3); shot ("60_elegir_pedal.png"); content.board.closePicker(); p.putBoard ({}); content.showPage (0); }
    { // Analizar la cancion
      content.showPage (2); content.song.open(); audio.clear(); p.processBlock (audio, midi); shot ("36_analizar_esperando.png");
      int at = 0; auto song = [&] (int blocks) { for (int b = 0; b < blocks; ++b) { for (int i = 0; i < 512; ++i, ++at) { const float t = (float) at / 48000.f, beat = std::fmod (t, 0.5f), hat = std::fmod (t + 0.25f, 0.5f);
        const float x = 0.5f * std::sin (6.2831853f * 55.f * beat) * std::exp (-9.f * beat) + 0.1f * (random.nextFloat() - 0.5f) * std::exp (-40.f * hat) + 0.06f * std::sin (6.2831853f * 330.f * t); audio.setSample (0, i, x); audio.setSample (1, i, x); } p.processBlock (audio, midi); content.refresh(); } };
      for (int m = 0; m < kNumModules; ++m) p.removeFromChain (m);
      auto idle = [&] { for (int i = 0; i < 80; ++i) content.refresh(); };
      song (900); idle(); check (! content.song.finished(), "con pocos segundos no se precipita"); p.prepareToPlay (48000, 512); song (1500); check (! content.song.finished() && p.listener().heard() > 2400, "sigue mientras suena"); shot ("37_analizar_escuchando.png");
      content.song.dismiss(); song (200); check (p.listener().active(), "cerrar el cuadro no corta la escucha"); idle(); check (content.song.finished(), "al parar la cancion recomienda");
      p.prepareToPlay (48000, 512); content.song.open(); shot ("38_analizar_resultado.png"); std::printf ("cancion: %.0f bpm, %.1f LUFS\n", content.song.result().bpm, content.song.result().loudness);
      check (std::abs (content.song.result().bpm - 120.f) < 3.f, "tempo de la cancion"); content.song.genre.setSelectedId (6, juce::sendNotificationSync); check (content.song.advice().genre == 4, "elegir el genero a mano");
      const auto wanted = ReverbProcessor::genreName (content.song.advice().genre, content.song.advice().character); content.song.use.onClick(); check (p.masterName() == wanted && ! content.song.isVisible() && p.isOn (mMLim), "aplicar la recomendada"); play(); shot ("39_master_por_genero.png");
      // La misma cancion desde un archivo
      const auto file = juce::File::createTempFile (".wav"); { juce::AudioBuffer<float> whole (2, 44100 * 30); for (int i = 0; i < whole.getNumSamples(); ++i) { const float t = (float) i / 44100.f, beat = std::fmod (t, 0.5f), hat = std::fmod (t + 0.25f, 0.5f);
        const float x = 0.5f * std::sin (6.2831853f * 55.f * beat) * std::exp (-9.f * beat) + 0.1f * (random.nextFloat() - 0.5f) * std::exp (-40.f * hat) + 0.06f * std::sin (6.2831853f * 330.f * t); whole.setSample (0, i, x); whole.setSample (1, i, x); }
        juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (file), 44100, 2, 24, {}, 0)); w->writeFromAudioSampleBuffer (whole, 0, whole.getNumSamples()); }
      const auto heard = content.song.result().loudness; content.song.open(); content.song.readFile (file); for (int i = 0; i < 300 && ! content.song.finished(); ++i) { juce::Thread::sleep (50); content.refresh(); }
      check (content.song.finished() && std::abs (content.song.result().bpm - 120.f) < 3.f && std::abs (content.song.result().loudness - heard) < 0.7f, "analizar un archivo da lo mismo que escucharlo"); file.deleteFile();
      const auto broken = juce::File::createTempFile (".wav"); broken.replaceWithText ("no es audio"); content.song.readFile (broken); for (int i = 0; i < 100 && ! content.song.failed(); ++i) { juce::Thread::sleep (20); content.refresh(); } check (content.song.failed(), "un archivo malo avisa"); shot ("42_archivo_malo.png"); broken.deleteFile(); content.song.dismiss(); }
    for (int m : { mReverb, mDelay, mDist, mSat, mPitch, mCrush }) p.place (m, 0); content.showPage (0); play(); shot ("40_seco_y_efecto.png"); content.editModule (mReverb); shot ("41_editar_seco.png");
    UserPresets::root().deleteRecursively();
    for (int i = 0; i < (int) getPresets().size(); ++i) p.applyPreset (i);
    check (p.currentPreset() == (int) getPresets().size() - 1, "cargar todos los presets");
    return failures;
}
