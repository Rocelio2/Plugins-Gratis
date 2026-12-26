// En su propio archivo para que sus nombres no se mezclen con los de Olimpo
#include "../../Dioniso/Source/Completo.h"
#include "Polytheist.h"

std::unique_ptr<juce::AudioProcessor> crearDioniso() { return std::make_unique<dioniso::Completo>(); }
bool dionisoPonerAudio (juce::AudioProcessor& p, const juce::File& f) { juce::String e; auto* d = dynamic_cast<dioniso::Procesador*> (&p); return d != nullptr && d->cargar (f, e); }
bool dionisoNotas (juce::AudioProcessor& p, std::vector<olimpo::Nota>& n, double& largo) { auto* d = dynamic_cast<dioniso::Procesador*> (&p); if (d == nullptr) return false; n = d->notasDe (dioniso::oIgual, largo); return ! n.empty(); }
