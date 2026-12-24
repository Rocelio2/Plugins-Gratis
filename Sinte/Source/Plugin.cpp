#include "Editor.h"

juce::AudioProcessorEditor* ZeusProcessor::createEditor() { return new ZeusEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ZeusProcessor(); }
