#pragma once
// Lo que comparten Olimpo y los instrumentos: textos, colores y botones
#include <juce_audio_utils/juce_audio_utils.h>
#include <functional>
#include <set>
#include <vector>

#ifndef OLIMPO_TX
#define OLIMPO_TX
inline juce::String tx (const char* s) { return juce::String::fromUTF8 (s); }
#endif

namespace olimpo
{
using juce::String;
inline constexpr double kEterno = 1.0e9;
struct Nota { double inicio = 0, largo = 1; int tono = 60; float vel = 0.8f; int arp = 0; }; // en negras. arp: de que arpegio sale, ver Arpegio en Notas.h
}
