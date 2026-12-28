#include "Editor.h"
#include "../../Comun/Cuaderno.h"

juce::AudioProcessorEditor* ApoloProcessor::createEditor() { return new ApoloEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new olimpo::Con<ApoloProcessor>(); }
