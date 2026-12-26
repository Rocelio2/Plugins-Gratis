#include "Editor.h"
#include "../../Comun/Cuaderno.h"

juce::AudioProcessorEditor* BajoProcessor::createEditor() { return new BajoEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new olimpo::Con<BajoProcessor>(); }
