#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include "../../Comun/Base.h"

std::unique_ptr<juce::AudioProcessor> crearInstrumento (const juce::String& id); // Zeus, Synth Atenea, Bajo Hades, Retro Loki y Apolo, en Instrumentos.cpp
std::unique_ptr<juce::AudioProcessor> crearHermes(); // Hermes entero, en Hermes.cpp
std::unique_ptr<juce::AudioProcessor> crearDioniso(); // Dioniso con su piano roll, en Dioniso.cpp
bool dionisoPonerAudio (juce::AudioProcessor&, const juce::File&); // para trocear un audio desde el explorador
bool dionisoNotas (juce::AudioProcessor&, std::vector<olimpo::Nota>&, double& largo); // sus trozos en orden

// Polytheist entero, dentro de Olimpo: los presets de grabacion funcionan sin descargar nada
namespace polytheist
{
std::unique_ptr<juce::AudioProcessor> crear();
// Pone una cadena de efectos. nota: 0 a 11; escala: la del afinador (0 cromatica, 1 mayor, 2 menor). false si algo no es valido
bool poner (juce::AudioProcessor&, const char* activos, const char* orden, const char* valores, float volumen, const juce::String& nombre, int nota, int escala);
juce::String nombreActual (juce::AudioProcessor&);
}
// Los presets de los dos efectos, para elegirlos desde la vista del plugin. Cada texto es "Grupo|Nombre"
juce::StringArray presetsPolytheist(); bool ponerPresetPolytheist (juce::AudioProcessor&, int);
juce::StringArray presetsHermes(); bool ponerPresetHermes (juce::AudioProcessor&, int);
