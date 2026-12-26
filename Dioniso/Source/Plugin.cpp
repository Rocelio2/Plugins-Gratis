#include "Completo.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new dioniso::Completo(); }
