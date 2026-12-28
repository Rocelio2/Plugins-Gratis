#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace juce
{
// Un clic cambia el idioma de todos los plugins. Pone el nombre del otro idioma, en su idioma
inline String otroIdioma() { return Idioma::ingles() ? String::fromUTF8 ("Espa\xc3\xb1ol") : String ("English"); }
inline void cambiarIdioma (Component* desde)
{
    Idioma::poner (Idioma::ingles()); if (desde != nullptr) if (auto* t = desde->getTopLevelComponent()) { t->sendLookAndFeelChange(); t->repaint(); }
    auto& d = Desktop::getInstance(); for (int i = d.getNumComponents(); --i >= 0;) if (auto* c = d.getComponent (i)) { c->sendLookAndFeelChange(); c->repaint(); }
}
struct BotonIdioma : TextButton, private Timer
{
    explicit BotonIdioma (bool corto_ = false) : corto (corto_) { setWantsKeyboardFocus (false); onClick = [this] { cambiarIdioma (this); timerCallback(); }; timerCallback(); startTimer (1000); }
    void timerCallback() override { const int a = Idioma::ingles() ? 1 : 0; if (a == antes) return; const bool otro = antes >= 0; antes = a; setButtonText (corto ? String (a ? "ES" : "EN") : otroIdioma()); setTooltip (a ? String::fromUTF8 ("Poner todos los plugins en espa\xc3\xb1ol") : String ("Switch all the plugins to English")); if (otro) if (auto* t = getTopLevelComponent()) t->repaint(); }
    bool corto; int antes = -1;
};
}
