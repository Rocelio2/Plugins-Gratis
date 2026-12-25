// Abre la ventana sin pantalla, comprueba que los controles funcionan y guarda capturas de los ocho bajos.
#include "../Source/Plugin.cpp"
#include <cstdio>
#include <set>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "bien " : "FALLA", what); if (! ok) ++failures; }

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1])); folder.createDirectory();
    BajoProcessor p; p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto& content = dynamic_cast<BajoEditor&> (*base).content;
    juce::AudioBuffer<float> audio (2, 512);
    using M = juce::MidiMessage;
    auto play = [&] (std::vector<M> events, int blocks) { float top = 0; for (int b = 0; b < blocks; ++b) { juce::MidiBuffer m; if (b == 0) for (auto& e : events) m.addEvent (e, 100); p.processBlock (audio, m); top = juce::jmax (top, audio.getMagnitude (0, 512)); } return top; };
    auto shot = [&] (const juce::String& name) { content.refresh(); auto image = base->createComponentSnapshot (base->getLocalBounds()); auto file = folder.getChildFile (name); file.deleteFile(); juce::FileOutputStream stream (file); juce::PNGImageFormat().writeImageToStream (image, stream); };
    check (play ({}, 5) == 0.f, "empieza en silencio");
    for (int b = 0; b < sb::kBasses; ++b)
    {
        content.tabs[(size_t) b]->onClick(); check (p.bass() == b && content.shown == b, "elegir bajo");
        content.ways_[(size_t) (b % 3)]->onClick(); play ({}, 8);
        check (p.technique == b % 3, "elegir forma de tocar");
        check (play ({ M::noteOn (1, 31, 0.9f) }, 12) > 0.02f && p.playing == 1, "suena con notas MIDI");
        shot (juce::String (b + 1) + "_bajo.png"); play ({ M::allSoundOff (1) }, 20);
    }
    std::set<int> seen; int bound = 0;
    for (auto& pn : content.panels) for (auto& it : pn.items)
    {
        seen.insert (it.code); auto* param = p.state.getParameter (sb::defs[it.code].id); const float before = param->getValue(); param->setValueNotifyingHost (1.f);
        if (auto* f = dynamic_cast<Dial*> (it.control)) { f->slider.setValue (f->slider.getMinimum(), juce::sendNotificationSync); bound += param->getValue() < 0.001f; }
        else if (auto* c = dynamic_cast<Choice*> (it.control)) bound += c->value == dynamic_cast<juce::AudioParameterChoice*> (param)->choices.size() - 1;
        param->setValueNotifyingHost (before);
    }
    std::printf ("%d de %d controles conectados\n", bound, (int) seen.size()); check (bound == (int) seen.size() && bound == sb::kParams - 2, "ningun control sin su perilla");
    // Las teclas graves cambian la forma de tocar y el boton vuelve a mandar
    content.ways_[0]->onClick(); play ({}, 2); play ({ M::noteOn (1, 16, 0.8f), M::noteOff (1, 16) }, 2); check (p.technique == 2 && p.playing == 0, "la tecla Slap cambia la forma y no suena");
    content.ways_[0]->onClick(); play ({}, 2); check (p.technique == 0, "el boton vuelve a dedos");
    content.choose (7); const float nail = p.value (sb::pNail); const auto name = p.name;
    juce::MemoryBlock saved; p.getStateInformation (saved); content.choose (2); p.setStateInformation (saved.getData(), (int) saved.getSize());
    check (p.value (sb::pNail) == nail && p.name == name && p.chosen == 7, "guardar y recuperar el proyecto");
    const auto file = folder.getChildFile ("prueba.superbajo"); check (p.saveSound (file), "guardar un sonido"); p.applyPreset (0);
    check (p.loadSound (file) && std::abs (p.value (sb::pNail) - nail) < 1e-4f, "abrir un sonido"); file.replaceWithText ("roto"); check (! p.loadSound (file), "un archivo malo no se abre"); file.deleteFile();
    content.after(); content.step (1); check (p.chosen == 1, "siguiente preset");
    for (int i = 0; i < sb::kPresets; ++i) { content.choose (i); play ({}, 12); if (play ({ M::noteOn (1, 33, 0.8f) }, 20) < 0.03f) check (false, sb::presets[i].name); play ({ M::allSoundOff (1) }, 4); }
    p.keyboard.noteOn (1, 40, 0.8f); check (play ({}, 20) > 0.01f, "suena con el teclado de la ventana"); p.keyboard.noteOff (1, 40, 0.f); play ({}, 10);
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
