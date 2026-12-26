#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>

std::unique_ptr<juce::AudioProcessor> crearHermes(); // Hermes entero, en Hermes.cpp

// Polytheist entero, dentro de Olimpo: los presets de grabacion funcionan sin descargar nada
namespace polytheist
{
std::unique_ptr<juce::AudioProcessor> crear();
// Pone una cadena de efectos. nota: 0 a 11; escala: la del afinador (0 cromatica, 1 mayor, 2 menor). false si algo no es valido
bool poner (juce::AudioProcessor&, const char* activos, const char* orden, const char* valores, float volumen, const juce::String& nombre, int nota, int escala);
juce::String nombreActual (juce::AudioProcessor&);
}
