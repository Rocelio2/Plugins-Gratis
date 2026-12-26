#pragma once
#include "Teoria.h"

// Tocar con el teclado del ordenador. A S D F G H J K L son las teclas blancas y W E T Y U O P las negras.
// Con "solo la escala", A S D F G H J K L son las notas de la escala, una detras de otra. Z y X cambian de octava
namespace olimpo
{
class Teclas
{
public:
    std::function<void (int tono, float vel)> tocar; // vel 0: soltar
    std::function<int (char)> propia; // el instrumento decide que toca cada letra (el sampler). -1: nada, -2: lo normal
    bool activo = true, soloEscala = false; int octava = 4, raiz = 0, escala = 0;
    static constexpr const char* kBlancas = "ASDFGHJKL"; static constexpr const char* kNegras = "WETYUOP";

    int tonoDe (char c) const // -1: esa tecla no toca nada
    {
        if (propia) if (const int t = propia (c); t != -2) return t;
        const int base = 12 * (octava + 1); const String b (kBlancas), n (kNegras);
        if (const int i = b.indexOfChar ((juce::juce_wchar) c); i >= 0)
        {
            if (soloEscala) { const auto& p = olimpo::escala (escala).pasos; return dentro (base + raiz + 12 * (i / (int) p.size()) + p[(size_t) (i % (int) p.size())]); }
            static const int s[] { 0, 2, 4, 5, 7, 9, 11, 12, 14 }; return dentro (base + s[i]);
        }
        if (const int i = n.indexOfChar ((juce::juce_wchar) c); i >= 0 && ! soloEscala) { static const int s[] { 1, 3, 6, 8, 10, 13, 15 }; return dentro (base + s[i]); }
        return -1;
    }
    static bool escribiendo() { auto* c = juce::Component::getCurrentlyFocusedComponent(); return dynamic_cast<juce::TextEditor*> (c) != nullptr; }
    const char* letras() const { return propia ? "ABCDEFGHIJKLMNOPQRSTUVWXYZ" : "ASDFGHJKLWETYUOP"; }
    bool esLetra (const juce::KeyPress& k) const { const auto c = juce::CharacterFunctions::toUpperCase (k.getTextCharacter()); return ! k.getModifiers().isAnyModifierKeyDown() && c > 0 && String (propia ? "ABCDEFGHIJKLMNOPQRSTUVWXYZ" : "ASDFGHJKLWETYUOPZX").containsChar (c); }

    // Desde keyPressed: evita el pitido de Windows y cambia de octava
    bool pulsada (const juce::KeyPress& k)
    {
        if (! activo || escribiendo() || ! esLetra (k)) return false; const auto c = juce::CharacterFunctions::toUpperCase (k.getTextCharacter());
        if ((c == 'Z' || c == 'X') && (! propia || propia ((char) c) == -2)) { soltarTodo(); octava = juce::jlimit (0, 8, octava + (c == 'Z' ? -1 : 1)); if (alCambiarOctava) alCambiarOctava(); } return true;
    }
    // Desde keyStateChanged y de vez en cuando, por si la ventana pierde el foco con una tecla abajo
    bool mirar (bool conFoco = true)
    {
        bool algo = false; const bool vale = activo && conFoco && ! escribiendo() && ! juce::ModifierKeys::currentModifiers.isCommandDown() && ! juce::ModifierKeys::currentModifiers.isAltDown();
        for (const char* p = letras(); *p != 0; ++p) algo = poner (*p, vale && juce::KeyPress::isKeyCurrentlyDown (*p)) || algo; return algo;
    }
    bool poner (char c, bool abajo)
    {
        auto& s = sonando[(size_t) (c - 'A')]; if (abajo == (s >= 0)) return false;
        if (abajo) { const int t = tonoDe (c); if (t < 0) return false; s = t; if (tocar) tocar (t, 0.8f); } else { const int t = s; s = -1; bool otra = false; for (int x : sonando) otra = otra || x == t; if (! otra && tocar) tocar (t, 0.f); } return true;
    }
    void soltarTodo() { for (int i = 0; i < 26; ++i) poner ((char) ('A' + i), false); }
    std::function<void()> alCambiarOctava;
private:
    static int dentro (int t) { return t >= 0 && t < 128 ? t : -1; } std::array<int, 26> sonando = [] { std::array<int, 26> a; a.fill (-1); return a; }();
};
}
