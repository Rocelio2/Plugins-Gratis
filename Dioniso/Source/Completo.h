#pragma once
#include "Editor.h"
#include "../../Comun/Cuaderno.h"

namespace dioniso
{
// Dioniso con su piano roll: cada fila es un trozo, o una nota si esta en modo melodia
class Completo : public olimpo::Con<Procesador>
{
public:
    Completo()
    {
        Procesador::tocar = [this] (int t, float v) { Cuaderno::nota (t, v); }; Cuaderno::teclaPropia = [this] (char c) { return si (gMelodia) ? -2 : notaDeTecla (c); };
        Cuaderno::nombreFila = [this] (int t) { if (si (gMelodia)) return String(); for (int i = 0; i < (int) trozos.size(); ++i) if (notaDe (i) == t) { const int k = teclaDe (i); return "Trozo " + String (i + 1) + (k > 0 ? "  " + String::charToString ((juce::juce_wchar) k) : String()); } return String(); };
        Procesador::alCambiar = [this] { const int b = si (gMelodia) ? -1 : kNotaTrozo; if (b != Cuaderno::bateria) { Cuaderno::bateria = b; } ++Cuaderno::revision; }; Procesador::alCambiar();
        Procesador::alCargar = [this] { if (muestra != nullptr && Cuaderno::p.notas.empty()) Cuaderno::cambiar ([this] { Cuaderno::p.tempo = juce::jlimit (40.0, 240.0, muestra->bpm); }, false); };
        Procesador::ponerNotas = [this] (std::vector<olimpo::Nota> n, double largo) { Cuaderno::cambiar ([&] { Cuaderno::p.notas = n; Cuaderno::p.largo = largo; }); }; Cuaderno::deFabrica = [this] (double& l) { return si (gMelodia) ? std::vector<olimpo::Nota>() : notasDe (oIgual, l); };
    }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { Procesador::tempoLibre = Cuaderno::p.tempo; olimpo::Con<Procesador>::processBlock (b, m); }
    using Procesador::processBlock;
};
}
