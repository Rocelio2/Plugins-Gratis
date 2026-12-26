#include "Editor.h"
#include "../../Comun/Cuaderno.h"

juce::AudioProcessorEditor* ZeusProcessor::createEditor() { return new ZeusEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new olimpo::Con<ZeusProcessor>(); }
