#pragma once
#include "Modelo.h"
#include "SoundFont.h"

// Los cuatro mandos de ADSR de Olimpo mueven los del propio instrumento. Cada uno los llama a su manera: aqui se buscan
namespace olimpo
{
struct MandoAdsr
{
    struct Uno { juce::AudioProcessorParameter* p; bool reves; float desde; }; std::vector<Uno> l; SoundFont* sf = nullptr; int cual = 0; bool movido = false;
    bool hay() const { return sf != nullptr || ! l.empty(); }
    float valor() const { return sf != nullptr ? sf->envolvente (cual) : l.empty() ? 0.f : l[0].reves ? 1.f - l[0].p->getValue() : l[0].p->getValue(); }
    String texto() const { return sf != nullptr ? sf->textoEnvolvente (cual) : l.empty() ? String ("-") : l[0].reves ? String (juce::roundToInt (valor() * 100)) + " %" : l[0].p->getCurrentValueAsText(); }
    void empezar() { if (movido) return; movido = true; for (auto& x : l) { x.desde = x.p->getValue(); x.p->beginChangeGesture(); } }
    // Con varios a la vez (dos capas, ocho baterias) se mueven juntos y guardan su diferencia
    void poner (float v) { if (sf != nullptr) { sf->ponerEnvolvente (cual, v); return; } if (l.empty()) return; const bool suelto = ! movido; if (suelto) empezar(); const float d = (l[0].reves ? 1.f - v : v) - l[0].desde; for (auto& x : l) x.p->setValueNotifyingHost (juce::jlimit (0.f, 1.f, x.desde + d)); if (suelto) soltar(); }
    void soltar() { if (! movido) return; movido = false; for (auto& x : l) x.p->endChangeGesture(); }
};
using Adsr = std::array<MandoAdsr, 4>; // ataque, caida, sostener, soltar

// En Synth Atenea cada sintetizador tiene los suyos
inline int modeloDe (const Unidad& u) { if (u.p == nullptr || u.tipo != "synth-atenea") return 0; for (auto* x : u.p->getParameters()) if (x->getName (60) == "Sinte" || x->getName (60) == "Synth") return juce::roundToInt (x->getValue() * 3.f); return 0; }

inline Adsr buscarAdsr (Unidad& u)
{
    Adsr a; for (int i = 0; i < 4; ++i) a[(size_t) i].cual = i; if (u.p == nullptr) return a; if (auto* s = dynamic_cast<SoundFont*> (u.p.get())) { for (auto& x : a) x.sf = s; return a; }
    const auto& ps = u.p->getParameters(); std::map<String, juce::AudioProcessorParameter*> por; for (auto* x : ps) por.insert ({ x->getName (100), x });
    auto pon = [&] (int k, const String& n, bool reves = false) { if (const auto i = por.find (n); i != por.end()) a[(size_t) k].l.push_back ({ i->second, reves, 0.f }); };
    const String es[] { "Ataque", "Decay", "Sostener", "Soltar" }; const auto& t = u.tipo;
    if (t == "zeus") for (auto* c : { "S ENV-2 ", "I ENV-2 " }) for (int k = 0; k < 4; ++k) pon (k, c + es[k]);
    else if (t == "synth-atenea")
    {
        const int m = modeloDe (u); const String de[] { "Mono 70 Volumen ", "Poly 82 ", "Cinco 78 Volumen " };
        if (m < 3) for (int k = 0; k < 4; ++k) pon (k, de[m] + es[k]);
        else for (int o = 1; o <= 6; ++o) { const String c = "FM 83 Op" + String (o) + " "; pon (0, c + "Vel. 1", true); pon (1, c + "Vel. 2", true); pon (1, c + "Vel. 3", true); pon (2, c + "Nivel 3"); pon (3, c + "Vel. 4", true); }
    }
    else if (t == "bajo-hades" || t == "apolo") pon (3, "Soltar");
    else if (t == "retro-loki") { pon (0, "Ataque"); pon (1, tx ("Caída")); pon (2, tx ("Sostén")); pon (3, "Soltar"); }
    else if (t == "hefesto") for (int k = 1; k <= 8; ++k) pon (1, String (k) + tx (" Caída"));
    else if (t == "dioniso") { pon (0, "Ataque"); pon (3, "Final"); }
    else if (t != "hermes") { const char* en[] { "attack", "decay", "sustain", "release" }; for (int k = 0; k < 4; ++k) for (auto* x : ps) if (a[(size_t) k].l.empty() && x->getName (100).toLowerCase().contains (en[k])) a[(size_t) k].l.push_back ({ x, false, 0.f }); }
    return a;
}
}
