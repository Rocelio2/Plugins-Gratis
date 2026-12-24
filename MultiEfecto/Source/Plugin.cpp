#include "Editor.h"

juce::AudioProcessorEditor* ReverbProcessor::createEditor() { return new ReverbEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverbProcessor(); }
