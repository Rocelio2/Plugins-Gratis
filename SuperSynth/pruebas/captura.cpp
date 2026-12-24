// Abre la ventana sin pantalla, comprueba que los controles funcionan y guarda capturas de los cuatro sintes.
#include "../Source/Plugin.cpp"
#include <cstdio>
#include <set>

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "bien " : "FALLA", what); if (! ok) ++failures; }

int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1]));
    folder.createDirectory();
    SuperProcessor p;
    p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto& content = dynamic_cast<SuperEditor&> (*base).content;
    juce::AudioBuffer<float> audio (2, 512);
    auto play = [&] (std::vector<juce::MidiMessage> events, int blocks) { float top = 0; for (int b = 0; b < blocks; ++b) { juce::MidiBuffer m; if (b == 0) for (auto& e : events) m.addEvent (e, 100); p.processBlock (audio, m); top = juce::jmax (top, audio.getMagnitude (0, 512)); } return top; };
    auto shot = [&] (const juce::String& name)
    {
        content.refresh();
        auto image = base->createComponentSnapshot (base->getLocalBounds());
        auto file = folder.getChildFile (name); file.deleteFile();
        juce::FileOutputStream stream (file); juce::PNGImageFormat().writeImageToStream (image, stream);
    };
    check (p.model() == 0 && play ({}, 5) == 0.f, "empieza en el Mini y en silencio");
    const char* names[] = { "1_mini.png", "2_juno.png", "3_prophet.png", "4_fm.png" };
    std::set<juce::String> seen;
    for (int m = 0; m < ss::kModels; ++m)
    {
        content.tabs[(size_t) m]->onClick();
        check (p.model() == m && content.shown == m, "la pesta\xc3\xb1" "a cambia de sinte");
        check (play ({ juce::MidiMessage::noteOn (1, 60, 0.8f), juce::MidiMessage::noteOn (1, 64, 0.8f), juce::MidiMessage::noteOn (1, 67, 0.8f) }, 60) > 0.02f, "suena con notas MIDI");
        check (p.playing == (m == 0 ? 1 : 3), "voces");
        shot (names[m]);
        play ({ juce::MidiMessage::allSoundOff (1) }, 30);
        int all = 0, bound = 0;
        for (int op = 0; op < (m == ss::fm ? 6 : 1); ++op)
        {
            if (m == ss::fm) content.pickOp (op);
            for (auto& pn : content.panels) for (auto& it : pn.items) if (it.control)
            {
                const auto id = content.idOf (it); ++all; seen.insert (id);
                auto* param = p.state.getParameter (id); const float before = param->getValue();
                param->setValueNotifyingHost (1.f);
                if (auto* f = dynamic_cast<Dial*> (it.control)) { f->slider.setValue (f->slider.getMinimum(), juce::sendNotificationSync); bound += param->getValue() < 0.001f; }
                else if (auto* c = dynamic_cast<Choice*> (it.control)) bound += c->value == dynamic_cast<juce::AudioParameterChoice*> (param)->choices.size() - 1;
                param->setValueNotifyingHost (before);
            }
        }
        std::printf ("%d de %d conectados\n", bound, all); check (all == bound, "controles conectados");
    }
    int every = ss::kGlobal - 1; for (int c : ss::kCount) every += c;
    std::printf ("%d controles de %d\n", (int) seen.size(), every); check ((int) seen.size() == every, "ningun control se queda sin su perilla");
    for (int a = 0; a < 32; ++a)
    {
        const auto n = AlgorithmView::build (a); int c = 0; bool clash = false;
        for (int i = 0; i < 6; ++i) { c += n[(size_t) i].into.empty(); for (int j = 0; j < i; ++j) clash |= n[(size_t) i].depth == n[(size_t) j].depth && std::abs (n[(size_t) i].x - n[(size_t) j].x) < 0.95f; }
        if (c != ss::carriers (a) || clash) { std::printf ("algoritmo %d\n", a + 1); check (false, "dibujo del algoritmo"); }
    }
    content.pickOp (2); p.set ("f_alg", 22); shot ("5_fm_otro_operador.png");

    // Cada sinte conserva su sonido
    p.setModel (1); content.build(); content.choose (6);
    const float cut = p.value (ss::juno, ss::jCut); const auto name = p.names[1];
    p.setModel (0); content.build(); content.choose (3); p.setModel (1); content.build();
    check (p.value (ss::juno, ss::jCut) == cut && p.names[1] == name, "cambiar de sinte no pierde el sonido");
    juce::MemoryBlock saved; p.getStateInformation (saved);
    content.choose (2); p.setModel (3); p.setStateInformation (saved.getData(), (int) saved.getSize());
    check (p.model() == 1 && p.value (ss::juno, ss::jCut) == cut && p.names[1] == name && p.chosen[1] == 6, "guardar y recuperar el proyecto");
    const auto file = folder.getChildFile ("prueba.supersynth");
    check (p.saveSound (file), "guardar un sonido"); p.applyPreset (1, 0); p.setModel (2);
    check (p.loadSound (file) && p.model() == 1 && std::abs (p.value (ss::juno, ss::jCut) - cut) < 1e-4f, "abrir un sonido vuelve a su sinte");
    file.replaceWithText ("roto"); check (! p.loadSound (file), "un archivo da\xc3\xb1" "ado no se abre"); file.deleteFile();
    content.build(); content.step (1); check (p.chosen[1] == 7 || p.chosen[1] == 1, "siguiente preset");
    p.setCurrentProgram (ss::kPresets - 1); check (p.model() == 3 && p.getCurrentProgram() == ss::kPresets - 1, "lista de presets del programa");
    p.keyboard.noteOn (1, 62, 0.8f); check (play ({}, 40) > 0.01f, "suena con el teclado de la ventana"); p.keyboard.noteOff (1, 62, 0.f); play ({}, 10);
    std::printf (failures ? "HAY %d FALLOS\n" : "TODO BIEN\n", failures);
    return failures ? 1 : 0;
}
