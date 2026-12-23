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
    ReverbProcessor p;
    p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto& content = dynamic_cast<ReverbEditor&> (*base).content;
    juce::AudioBuffer<float> audio (2, 512);
    juce::MidiBuffer midi;
    juce::Random random (3);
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
    content.openList(); content.startCarry (mTune, { 520, 330 }, true); shot ("3_buscar_y_soltar.png");
    content.drop ({ 520, 330 }); content.closeList();
    check (p.chain()[2] == mTune || p.chain()[3] == mTune, "soltar desde el buscador");
    content.showPage (1); shot ("4_editar.png");
    for (int m = 0; m < kNumModules; ++m) p.place (m, m);
    content.showPage (0); play(); shot ("5_los_catorce.png");
    for (int m : { mMRes, mMEq, mMComp, mMLim }) p.setParam (pOnReverb + m, 1.f);
    p.setParam (pQLow, 4.f); p.setParam (pQM2, -5.f); p.setParam (pQHigh, 3.f); p.setParam (pQCut, 40.f); p.setParam (pLGain, 8.f); p.setParam (pQAna, 50.f); p.setParam (pKAna, 50.f); p.setParam (pRDepth, 90.f);
    content.showPage (2); play(); shot ("6_master.png");
    for (int i = 0; i < (int) getPresets().size(); ++i) p.applyPreset (i);
    check (p.currentPreset() == (int) getPresets().size() - 1, "cargar todos los presets");
    return failures;
}
