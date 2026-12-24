// Abre la ventana sin pantalla, comprueba que los controles funcionan y guarda capturas de las ocho epocas.
#include "../Source/Plugin.cpp"
#include <cstdio>
#include <set>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "bien " : "FALLA", what); if (! ok) ++failures; }

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1])); folder.createDirectory();
    RetroProcessor p; p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto& content = dynamic_cast<RetroEditor&> (*base).content;
    juce::AudioBuffer<float> audio (2, 512);
    using M = juce::MidiMessage;
    auto play = [&] (std::vector<M> events, int blocks) { float top = 0; for (int b = 0; b < blocks; ++b) { juce::MidiBuffer m; if (b == 0) for (auto& e : events) m.addEvent (e, 100); p.processBlock (audio, m); top = juce::jmax (top, audio.getMagnitude (0, 512)); } return top; };
    auto shot = [&] (const juce::String& name) { content.refresh(); auto image = base->createComponentSnapshot (base->getLocalBounds()); auto file = folder.getChildFile (name); file.deleteFile(); juce::FileOutputStream stream (file); juce::PNGImageFormat().writeImageToStream (image, stream); };
    check (play ({}, 5) == 0.f, "empieza en silencio");
    for (int e = sr::kEras; --e >= 0;)
    {
        content.tabs[(size_t) e]->onClick(); check (p.era() == e && content.shown == e && sr::presets[p.chosen].era == e, "elegir epoca");
        play ({}, 8); check (play ({ M::noteOn (1, 57, 0.9f) }, 25) > 0.02f && p.playing == 1, "suena con notas MIDI");
        shot (juce::String (e + 1) + "_epoca.png"); play ({ M::allSoundOff (1) }, 20);
    }
    std::set<int> seen; int bound = 0, all = 0;
    for (int s = 0; s < 6; ++s)
    {
        p.set (sr::pSrc, (float) s); content.after(); check (content.source == s, "cambiar de fuente");
        for (auto& pn : content.panels) for (auto& it : pn.items)
        {
            seen.insert (it.code); ++all; auto* param = p.state.getParameter (sr::defs[it.code].id); const float before = param->getValue(); param->setValueNotifyingHost (1.f);
            if (auto* f = dynamic_cast<Dial*> (it.control)) { f->slider.setValue (f->slider.getMinimum(), juce::sendNotificationSync); bound += param->getValue() < 0.001f; }
            else if (auto* c = dynamic_cast<Choice*> (it.control)) bound += c->value == dynamic_cast<juce::AudioParameterChoice*> (param)->choices.size() - 1;
            param->setValueNotifyingHost (before);
        }
        if (s == sr::srcInst || s == sr::srcWave || s == sr::srcDrums) shot ("fuente_" + juce::String (s) + ".png");
    }
    std::printf ("%d de %d conectados, %d controles de %d\n", bound, all, (int) seen.size(), (int) sr::kParams); check (bound == all && (int) seen.size() == sr::kParams, "ningun control sin su mando");
    content.choose (40); const float a = p.value (sr::pL1); const auto name = p.name;
    juce::MemoryBlock saved; p.getStateInformation (saved); content.choose (2); p.setStateInformation (saved.getData(), (int) saved.getSize());
    check (p.value (sr::pL1) == a && p.name == name && p.chosen == 40, "guardar y recuperar el proyecto");
    const auto file = folder.getChildFile ("prueba.superretro"); check (p.saveSound (file), "guardar un sonido"); p.applyPreset (0);
    check (p.loadSound (file) && std::abs (p.value (sr::pL1) - a) < 1e-4f && p.chosen == 40, "abrir un sonido"); file.replaceWithText ("roto"); check (! p.loadSound (file), "un archivo malo no se abre"); file.deleteFile();
    content.after(); content.step (1); check (p.chosen == 41, "siguiente preset");
    for (int i = 0; i < sr::kPresets; ++i) { content.choose (i); play ({}, 12); if (play ({ M::noteOn (1, 48, 0.8f) }, 30) < 0.03f) check (false, sr::presets[i].name); play ({ M::allSoundOff (1) }, 4); }
    p.keyboard.noteOn (1, 60, 0.8f); check (play ({}, 20) > 0.01f, "suena con el teclado de la ventana"); p.keyboard.noteOff (1, 60, 0.f); play ({}, 10);
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
