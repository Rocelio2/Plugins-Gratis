// En su propio archivo para que sus nombres no se mezclen con los de Olimpo
#include "../../Hermes/Source/Editor.h"
#include "Polytheist.h"

std::unique_ptr<juce::AudioProcessor> crearHermes() { return std::make_unique<hermes::Procesador>(); }
