// Abre la ventana sin pantalla, comprueba que los controles funcionan y guarda capturas.
#include "../Source/Plugin.cpp"
#include <cstdio>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "bien " : "FALLA", what); if (! ok) ++failures; }

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1]));
    folder.createDirectory();
    ZeusProcessor p;
    p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto& content = dynamic_cast<ZeusEditor&> (*base).content;
    juce::AudioBuffer<float> audio (2, 512);
    auto play = [&] (std::vector<juce::MidiMessage> events, int blocks) { float top = 0; for (int b = 0; b < blocks; ++b) { juce::MidiBuffer m; if (b == 0) for (auto& e : events) m.addEvent (e, 100); p.processBlock (audio, m); top = audio.getMagnitude (0, 512); } return top; };
    auto shot = [&] (const char* name)
    {
        content.refresh();
        auto image = base->createComponentSnapshot (base->getLocalBounds());
        auto file = folder.getChildFile (name); file.deleteFile();
        juce::FileOutputStream stream (file); juce::PNGImageFormat().writeImageToStream (image, stream);
    };
    auto control = [&] (int item, bool global) -> Control* { for (auto& pn : content.panels) if (pn.global == global) for (size_t i = 0; i < pn.items.size(); ++i) if (pn.items[i] == item) return pn.controls[i].get(); return nullptr; };

    check (play ({}, 5) == 0.f, "en silencio sin notas");
    check (play ({ juce::MidiMessage::noteOn (1, 60, 0.8f), juce::MidiMessage::noteOn (1, 64, 0.8f), juce::MidiMessage::noteOn (1, 67, 0.8f) }, 60) > 0.02f, "suena con notas MIDI");
    check (p.playing == 3, "tres voces");
    shot ("1_principal.png");
    play ({ juce::MidiMessage::allNotesOff (1) }, 300);
    check (p.playing == 0, "se apaga");
    p.keyboard.noteOn (1, 62, 0.8f); check (play ({}, 40) > 0.01f, "suena con el teclado de la ventana"); p.keyboard.noteOff (1, 62, 0.f); play ({}, 300);

    int all = 0, bound = 0;
    for (auto& pn : content.panels) for (size_t i = 0; i < pn.items.size(); ++i)
    {
        ++all;
        const auto id = pn.global ? juce::String (zeus::globalDefs[pn.items[i]].id) : ZeusProcessor::layerId (0, pn.items[i]);
        auto* param = p.state.getParameter (id);
        const float before = param->getValue();
        param->setValueNotifyingHost (1.f);
        if (auto* f = dynamic_cast<Fader*> (pn.controls[i].get())) { f->slider.setValue (f->slider.getMinimum(), juce::sendNotificationSync); bound += param->getValue() < 0.001f; }
        else if (auto* c = dynamic_cast<Choice*> (pn.controls[i].get())) bound += c->value == dynamic_cast<juce::AudioParameterChoice*> (param)->choices.size() - 1;
        param->setValueNotifyingHost (before);
    }
    check (all == zeus::kLayer + zeus::kGlobal && bound == all, "todos los controles estan en la ventana y conectados");

    content.showPanel (1);
    dynamic_cast<Fader*> (control (zeus::cutoff, false))->slider.setValue (0.2, juce::sendNotificationSync);
    check (std::abs (p.layerValue (1, zeus::cutoff) - 0.2f) < 0.001f && p.layerValue (0, zeus::cutoff) > 0.3f, "editar Inferior no toca Superior");
    content.choose (6);
    check (p.names[1] == u8 (zeus::presets[6].name) && p.names[0] == u8 (zeus::presets[0].name), "un preset solo cambia la capa que editas");
    juce::MemoryBlock saved; p.getStateInformation (saved);
    const float a = p.layerValue (0, zeus::cutoff), b = p.layerValue (1, zeus::cutoff);
    int dual = 0; while (! zeus::presets[dual].global) ++dual;
    content.choose (dual);
    check (p.globalValue (zeus::keyMode) == 1.f, "preset de dos capas");
    play ({ juce::MidiMessage::noteOn (1, 55, 0.8f), juce::MidiMessage::noteOn (1, 62, 0.8f) }, 60);
    check (p.playing == 4, "dual toca las dos capas");
    shot ("2_dual.png");
    play ({ juce::MidiMessage::allNotesOff (1) }, 10);
    p.setStateInformation (saved.getData(), (int) saved.getSize());
    check (p.layerValue (0, zeus::cutoff) == a && p.layerValue (1, zeus::cutoff) == b && p.names[1] == u8 (zeus::presets[6].name) && p.globalValue (zeus::keyMode) == 0.f, "guardar y recuperar el proyecto");
    const auto file = folder.getChildFile ("prueba.zeus8");
    check (p.saveSound (file), "guardar un sonido"); p.applyPreset (3);
    check (p.loadSound (file) && p.layerValue (1, zeus::cutoff) == b, "abrir un sonido");
    file.replaceWithText ("roto"); check (! p.loadSound (file), "un archivo dañado no se abre"); file.deleteFile();
    content.connectAll(); shot ("3_inferior.png");
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
