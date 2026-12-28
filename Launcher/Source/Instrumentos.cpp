// Los instrumentos que vienen dentro de Olimpo. Cada uno en su espacio, porque varios usan los mismos nombres para sus mandos.
// Todo lo que incluyen de fuera va antes: dentro de un espacio no se puede incluir
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <emmintrin.h>
#include <vector>
#include <xmmintrin.h>
#include "../../Comun/Cuaderno.h"
#include "Polytheist.h"

namespace dentro_Zeus
{
#include "../../Zeus/Source/Editor.h"
juce::AudioProcessorEditor* ZeusProcessor::createEditor() { return new ZeusEditor (*this); }
}
namespace dentro_SynthAtenea
{
#include "../../SynthAtenea/Source/Editor.h"
juce::AudioProcessorEditor* SuperProcessor::createEditor() { return new SuperEditor (*this); }
}
namespace dentro_BajoHades
{
#include "../../BajoHades/Source/Editor.h"
juce::AudioProcessorEditor* BajoProcessor::createEditor() { return new BajoEditor (*this); }
}
namespace dentro_RetroLoki
{
#include "../../RetroLoki/Source/Editor.h"
juce::AudioProcessorEditor* RetroProcessor::createEditor() { return new RetroEditor (*this); }
}
namespace dentro_Apolo
{
#include "../../Apolo/Source/Editor.h"
juce::AudioProcessorEditor* ApoloProcessor::createEditor() { return new ApoloEditor (*this); }
}

std::unique_ptr<juce::AudioProcessor> crearInstrumento (const juce::String& id)
{
    if (id == "zeus") return std::make_unique<olimpo::Con<dentro_Zeus::ZeusProcessor>>();
    if (id == "synth-atenea") return std::make_unique<olimpo::Con<dentro_SynthAtenea::SuperProcessor>>();
    if (id == "bajo-hades") return std::make_unique<olimpo::Con<dentro_BajoHades::BajoProcessor>>();
    if (id == "retro-loki") return std::make_unique<olimpo::Con<dentro_RetroLoki::RetroProcessor>>();
    if (id == "apolo") return std::make_unique<olimpo::Con<dentro_Apolo::ApoloProcessor>>();
    return nullptr;
}
