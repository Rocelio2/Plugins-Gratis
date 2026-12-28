// Abre la ventana sin pantalla, comprueba que los controles funcionan y guarda capturas de todas las guitarras.
#include "../Source/Plugin.cpp"
#include <cstdio>
#include <set>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "bien " : "FALLA", what); if (! ok) ++failures; }

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1])); folder.createDirectory();
    ApoloProcessor p; p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto& content = dynamic_cast<ApoloEditor&> (*base).content;
    juce::AudioBuffer<float> audio (2, 512);
    using M = juce::MidiMessage;
    auto play = [&] (std::vector<M> events, int blocks) { float top = 0; for (int b = 0; b < blocks; ++b) { juce::MidiBuffer m; if (b == 0) for (auto& e : events) m.addEvent (e, 100); p.processBlock (audio, m); top = juce::jmax (top, audio.getMagnitude (0, 512)); } return top; };
    auto shot = [&] (const juce::String& name) { content.refresh(); auto image = base->createComponentSnapshot (base->getLocalBounds()); auto file = folder.getChildFile (name); file.deleteFile(); juce::FileOutputStream stream (file); juce::PNGImageFormat().writeImageToStream (image, stream); };
    check (play ({}, 5) == 0.f, "empieza en silencio"); content.modes_[0]->onClick();
    for (int b = 0; b < ap::kGuitars; ++b)
    {
        content.tabs[(size_t) b]->onClick(); check (p.guitar() == b && content.shown == b, "elegir guitarra");
        content.ways_[(size_t) (b % 4)]->onClick(); play ({}, 8);
        check (p.technique == b % 4, "elegir forma de tocar");
        check (play ({ M::noteOn (1, 52, 0.9f) }, 12) > 0.02f && p.playing == 1, "suena con notas MIDI");
        shot (juce::String (b + 1) + "_guitarra.png"); play ({ M::allSoundOff (1) }, 20);
    }
    std::set<int> seen; int bound = 0;
    content.tabs[3]->onClick(); for (int page = 0; page < 3; ++page) { content.pages_[(size_t) page]->onClick(); if (page > 0) shot (page == 1 ? "15_sonido.png" : "16_pedales.png");
    for (auto& pn : content.panels) for (auto& it : pn.items)
    {
        seen.insert (it.code); auto* param = p.state.getParameter (ap::defs[it.code].id); const float before = param->getValue(); param->setValueNotifyingHost (1.f);
        if (auto* f = dynamic_cast<Dial*> (it.control)) { f->slider.setValue (f->slider.getMinimum(), juce::sendNotificationSync); bound += param->getValue() < 0.001f; }
        else if (auto* c = dynamic_cast<Choice*> (it.control)) bound += c->value == dynamic_cast<juce::AudioParameterChoice*> (param)->choices.size() - 1;
        param->setValueNotifyingHost (before);
    } }
    content.pages_[0]->onClick();
    std::printf ("%d de %d controles conectados\n", bound, (int) seen.size()); check (bound == (int) seen.size() && bound == ap::kParams - 3, "ningun control sin su perilla");
    // Las teclas graves cambian la forma de tocar y el boton vuelve a mandar
    content.ways_[0]->onClick(); play ({}, 2); play ({ M::noteOn (1, 16, 0.8f), M::noteOff (1, 16) }, 2); check (p.technique == 2 && p.playing == 0, "la tecla Palm cambia la forma y no suena");
    content.ways_[0]->onClick(); play ({}, 2); check (p.technique == 0, "el boton vuelve a la pua");
    for (int m = 0; m < 5; ++m) { content.modes_[(size_t) m]->onClick(); check (ap::patterns[p.pattern.load()].mode == m, "elegir modo"); play ({ M::noteOn (1, 48, 0.8f), M::noteOn (1, 52, 0.8f), M::noteOn (1, 55, 0.8f) }, 30); check (p.playing > 0, "el modo suena"); if (m > 0) shot ("2" + juce::String (m) + "_ritmo.png"); play ({ M::noteOff (1, 48), M::noteOff (1, 52), M::noteOff (1, 55) }, 60); check (p.playing == 0, "y para al soltar"); }
    content.choose (7); const float nail = p.value (ap::pPick); const auto name = p.name;
    juce::MemoryBlock saved; p.getStateInformation (saved); content.choose (2); p.setStateInformation (saved.getData(), (int) saved.getSize());
    check (p.value (ap::pPick) == nail && p.name == name && p.chosen == 7, "guardar y recuperar el proyecto");
    const auto file = folder.getChildFile ("prueba.apolo"); check (p.saveSound (file), "guardar un sonido"); p.applyPreset (0);
    check (p.loadSound (file) && std::abs (p.value (ap::pPick) - nail) < 1e-4f, "abrir un sonido"); file.replaceWithText ("roto"); check (! p.loadSound (file), "un archivo malo no se abre"); file.deleteFile();
    content.after(); content.step (1); check (p.chosen == 1, "siguiente preset");
    for (int i = 0; i < ap::kPresets; ++i) { content.choose (i); check (p.name == u8 (ap::presets[i].name), "nombre del preset"); play ({}, 12); if (play ({ M::noteOn (1, 45, 0.8f) }, 20) < 0.03f) check (false, ap::presets[i].name); play ({ M::allSoundOff (1) }, 4); }
    content.choose (0); play ({}, 4);
    p.keyboard.noteOn (1, 40, 0.8f); check (play ({}, 20) > 0.01f, "suena con el teclado de la ventana"); p.keyboard.noteOff (1, 40, 0.f); play ({}, 10);
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
