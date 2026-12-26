#pragma once
#include "Editor.h"
#include "../../Comun/Cuaderno.h"

namespace hefesto
{
// Hefesto con su piano roll. Si no hay notas escritas, lo que se congela y se arrastra es el patron del secuenciador
class Completo : public olimpo::Con<Procesador>
{
public:
    Completo()
    {
        siempreDespierto = true; Cuaderno::bateria = kNotaPad;
        Cuaderno::nombreFila = [this] (int t) { return t >= kNotaPatron && t < kNotaPatron + kPatrones ? tx ("Patrón ") + juce::String::charToString ((juce::juce_wchar) ('A' + t - kNotaPatron)) : t >= kNotaPad && t < kNotaPad + kPads ? Procesador::nombre (t - kNotaPad) : juce::String(); };
        Cuaderno::deFabrica = [this] (double& largo)
        {
            std::vector<olimpo::Nota> n; const auto q = (size_t) patron.load(); const int l = largos[q]; largo = l * 0.25; const double retraso = 0.125 * gen (gSwing) * 0.01;
            for (int p = 0; p < kPads; ++p) for (int i = 0; i < l; ++i) if (const int v = pasos[q][(size_t) p][(size_t) i]) n.push_back ({ i * 0.25 + (i & 1 ? retraso : 0.0), 0.2, kNotaPad + p, (float) v / 127.f });
            return n;
        };
    }
};
}
