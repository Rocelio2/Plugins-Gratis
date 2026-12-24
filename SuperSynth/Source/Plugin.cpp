#include "Editor.h"

juce::AudioProcessorEditor* SuperProcessor::createEditor() { return new SuperEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SuperProcessor(); }
