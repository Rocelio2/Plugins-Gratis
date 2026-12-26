#pragma once
#include <juce_audio_formats/juce_audio_formats.h>

// Guarda audio segun la extension del archivo: wav, mp3, flac u ogg. El MP3 lo hace el codificador que ya trae Windows
namespace exportar
{
inline juce::StringArray tipos() { return { "wav", "mp3", "flac", "ogg" }; }
bool guardar (const juce::File& destino, const juce::AudioBuffer<float>& audio, double frecuencia, juce::String& error);
}
