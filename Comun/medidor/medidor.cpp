// Pasa un WAV por un plugin VST3 y guarda lo que sale, para comparar efectos.
// uso: Medidor <plugin> lista                          escribe sus parametros
//      Medidor <plugin> <entrada.wav> <salida.wav> [indice=valor ...]    valores de 0 a 1
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
int main (int n, char** a)
{
    juce::ScopedJuceInitialiser_GUI gui; if (n < 3) return 2; juce::AudioPluginFormatManager m; m.addFormat (new juce::VST3PluginFormat()); juce::OwnedArray<juce::PluginDescription> l;
    m.getFormat (0)->findAllTypesForFile (l, juce::String::fromUTF8 (a[1])); if (l.isEmpty()) { std::printf ("no se abre\n"); return 1; } juce::String e; auto p = m.createPluginInstance (*l[0], 48000, 256, e); if (p == nullptr) { std::printf ("%s\n", e.toRawUTF8()); return 1; }
    const juce::String que (a[2]); auto& ps = p->getParameters();
    if (que == "lista") { std::printf ("%s %s, entradas %d, salidas %d, retraso %d\n", l[0]->name.toRawUTF8(), l[0]->version.toRawUTF8(), p->getTotalNumInputChannels(), p->getTotalNumOutputChannels(), p->getLatencySamples()); for (auto* x : ps) std::printf ("%d %s = %.4f (%s) pasos %d\n", x->getParameterIndex(), x->getName (60).toRawUTF8(), x->getValue(), x->getCurrentValueAsText().toRawUTF8(), x->getNumSteps()); return 0; }
    if (n < 4) return 2; juce::AudioFormatManager f; f.registerBasicFormats(); const auto aqui = juce::File::getCurrentWorkingDirectory(); std::unique_ptr<juce::AudioFormatReader> r (f.createReaderFor (aqui.getChildFile (que))); if (r == nullptr) { std::printf ("no hay entrada\n"); return 1; }
    for (int i = 4; i < n; ++i) { const juce::String s (a[i]); const int k = s.upToFirstOccurrenceOf ("=", false, false).getIntValue(); if (k >= 0 && k < ps.size()) ps[k]->setValue (s.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); }
    const int t = (int) r->lengthInSamples, canales = juce::jmax (2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()); juce::AudioBuffer<float> x (2, t), y (2, t), b (canales, 256); r->read (&x, 0, t, 0, true, true); y.clear(); p->prepareToPlay (r->sampleRate, 256); juce::MidiBuffer midi;
    for (int i = 0; i + 256 <= t; i += 256) { b.clear(); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, x, c, i, 256); p->processBlock (b, midi); for (int c = 0; c < 2; ++c) y.copyFrom (c, i, b, c, 0, 256); } p->releaseResources();
    auto salida = aqui.getChildFile (juce::String (a[3])); salida.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> z (w.createWriterFor (new juce::FileOutputStream (salida), r->sampleRate, 2, 32, {}, 0)); if (z == nullptr) return 1; z->writeFromAudioSampleBuffer (y, 0, t); for (auto* q : ps) std::printf ("%d=%s ", q->getParameterIndex(), q->getCurrentValueAsText().toRawUTF8()); std::printf ("\n"); return 0;
}
