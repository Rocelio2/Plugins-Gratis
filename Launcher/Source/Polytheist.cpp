// En su propio archivo para que sus nombres no se mezclen con los de Olimpo
#include "../../Polytheist/Source/Editor.h"
#include "Polytheist.h"

juce::AudioProcessorEditor* ReverbProcessor::createEditor() { return new ReverbEditor (*this); }

namespace polytheist
{
std::unique_ptr<juce::AudioProcessor> crear() { return std::make_unique<ReverbProcessor>(); }
bool poner (juce::AudioProcessor& a, const char* activos, const char* orden, const char* valores, float volumen, const juce::String& nombre, int nota, int escala)
{
    auto* p = dynamic_cast<ReverbProcessor*> (&a); if (p == nullptr) return false;
    const Preset x { "", "", activos, orden, valores }; if (! p->usePreset (x, -1, nombre)) return false;
    p->setParam (pOut, volumen); p->setParam (pAKey, (float) nota); p->setParam (pAScale, (float) escala); return true;
}
juce::String nombreActual (juce::AudioProcessor& a) { auto* p = dynamic_cast<ReverbProcessor*> (&a); return p != nullptr ? p->chainName() : juce::String(); }
}
