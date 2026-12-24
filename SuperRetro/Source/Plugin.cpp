#include "Editor.h"

juce::AudioProcessorEditor* RetroProcessor::createEditor() { return new RetroEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RetroProcessor(); }
