#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

struct tsf;
namespace olimpo
{
// Un instrumento hecho con un archivo .sf2 del usuario
class SoundFont : public juce::AudioProcessor
{
public:
    SoundFont(); ~SoundFont() override;
    bool cargar (const juce::File&, juce::String& error);
    juce::StringArray sonidos() const; int sonido() const { return elegido.load(); } void elegir (int); // sonidos del archivo
    bool bateria() const; // el sonido elegido es de bateria (banco 128)

    void prepareToPlay (double, int) override; void releaseResources() override {} void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    const juce::String getName() const override { return "SoundFont"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // Ataque, caida, sostener y soltar, de 0 a 1. Hasta que se tocan valen los del archivo
    float envolvente (int) const; void ponerEnvolvente (int i, float v) { adsr[(size_t) i] = juce::jlimit (0.f, 1.f, v); } juce::String textoEnvolvente (int) const;
    juce::File archivo; std::array<std::atomic<float>, 4> adsr { -1.f, -1.f, -1.f, -1.f }; std::atomic<float> volumen { 0.f }; std::atomic<int> octava { 0 };
private:
    void medir(); struct Info { juce::String nombre; int banco, numero; }; std::vector<Info> lista; tsf* f = nullptr; std::atomic<int> elegido { 0 }; int puesto = -1, octavaPuesta = 0; double sr = 48000; juce::AudioBuffer<float> mezcla;
};
}
