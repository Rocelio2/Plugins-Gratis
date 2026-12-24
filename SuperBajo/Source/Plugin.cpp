#include "Editor.h"

juce::AudioProcessorEditor* BajoProcessor::createEditor() { return new BajoEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BajoProcessor(); }
