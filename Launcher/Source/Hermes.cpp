// En su propio archivo para que sus nombres no se mezclen con los de Olimpo
#include "../../Hermes/Source/Editor.h"
#include "Polytheist.h"

std::unique_ptr<juce::AudioProcessor> crearHermes() { return std::make_unique<hermes::Procesador>(); }
juce::StringArray presetsHermes() { juce::StringArray l; for (auto& p : hermes::presets()) l.add (juce::String::fromUTF8 (p.grupo) + "|" + juce::String::fromUTF8 (p.nombre)); return l; }
bool ponerPresetHermes (juce::AudioProcessor& a, int i) { auto* p = dynamic_cast<hermes::Procesador*> (&a); if (p == nullptr || i < 0 || i >= (int) hermes::presets().size()) return false; p->ponerPreset (i); return true; }
