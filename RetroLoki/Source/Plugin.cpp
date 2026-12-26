#include "Editor.h"
#include "../../Comun/Cuaderno.h"

juce::AudioProcessorEditor* RetroProcessor::createEditor() { return new RetroEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new olimpo::Con<RetroProcessor>(); }
