#pragma once
#include "VistaTeoria.h"

namespace olimpo
{
// "Que quieres grabar?": general y a grabar, o un instrumento con su sonido por genero
class VistaGrabar : public juce::Component, private juce::Timer
{
public:
    VistaGrabar (Estudio& x, Seleccion& s) : e (x), sel (s)
    {
        setWantsKeyboardFocus (true); auto marca = [this] (Boton& b, const String& t, std::function<void()> f, juce::uint32 c = 0xff3f9c86) { b.setButtonText (t); b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (c)); b.onClick = [this, f] { f(); refrescar(); }; addAndMakeVisible (b); };
        for (int i = 0; i < kFuentes; ++i) { auto* b = fichas.add (new Ficha (i)); b->onClick = [this, i] { elegirFuente (i); }; addAndMakeVisible (b); }
        for (int i = 0; i <= kGeneros; ++i) marca (*generos.add (new Boton()), i == kGeneros ? String ("Sin preset") : tx (genero (i)), [this, i] { g = i == kGeneros ? -1 : i; }, 0xffc8622e);
        marca (hombre, "Voz masculina", [this] { mujer = false; }); marca (ella, "Voz femenina", [this] { mujer = true; }); marca (porMic, tx ("Micrófono o cable"), [this] { midi = false; abrirMic(); }); marca (porMidi, "Teclado MIDI", [this] { midi = true; cerrarMic(); });
        marca (metro, tx ("Metrónomo"), [this] { e.motor.metronomo = ! e.motor.metronomo; }); marca (cuenta, tx ("Un compás antes"), [this] { e.conCuenta = ! e.conCuenta; }); marca (oirme, "Escucharme", [this] { e.motor.escuchar = ! e.motor.escuchar; }); oirme.setTooltip (tx ("Oírte con el sonido elegido mientras grabas. Usa audífonos para que no se acople")); cuenta.setTooltip (tx ("Te da unos golpes para entrar a tiempo"));
        marca (sistema_, "Salida y MIDI", [] { if (sistema.ajustes) sistema.ajustes(); }); marca (cancelar, "Cancelar", [this] { cerrar(); }); marca (listo, "Grabar", [this] { aceptar(); }, 0xffb23a3a); listo.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffb23a3a)); listo.setColour (juce::TextButton::textColourOffId, col::crema); sistema_.setVisible (false);
        tono.addItem (tx ("Tono: no lo sé"), 1); for (int m = 0; m < 2; ++m) for (int n = 0; n < 12; ++n) tono.addItem ("Tono: " + notaDe (n) + (m == 0 ? " mayor" : " menor"), 2 + m * 12 + n); tono.setTooltip (tx ("El afinador corrige la voz a las notas de este tono. Si no lo sabes, corrige a la nota más cercana")); addAndMakeVisible (tono);
        mic.onChange = [this] { if (mic.getSelectedId() > 0) { e.microfono = mic.getText(); abrirMic(); } }; mic.setTextWhenNothingSelected (tx ("Ningún micrófono")); mic.setTextWhenNoChoicesAvailable (tx ("Ningún micrófono")); addAndMakeVisible (mic);
        ajuste.setSliderStyle (juce::Slider::LinearBar); ajuste.setRange (-300, 300, 1); ajuste.setDoubleClickReturnValue (true, 0); ajuste.textFromValueFunction = [] (double v) { return "Ajustar toma: " + String ((int) v) + " ms"; }; ajuste.updateText(); ajuste.setColour (juce::Slider::textBoxTextColourId, col::tinta); ajuste.setTooltip (tx ("Si tus tomas suenan tarde, súbelo. Si suenan adelantadas, bájalo")); ajuste.setColour (juce::Slider::trackColourId, col::tenue.withAlpha (0.5f)); ajuste.onValueChange = [this] { e.ajuste = (int) ajuste.getValue(); }; addAndMakeVisible (ajuste);
    }
    ~VistaGrabar() override { stopTimer(); if (isVisible() && ! e.grabandoMicro()) e.motor.mic.cerrar(); }

    // Sin pista: grabar. Con pista: solo cambiar el sonido de lo que ya tiene
    void abrir (PistaPtr p)
    {
        pista = p; error = {}; const auto mira = p != nullptr ? p : sel.pista; f = mira != nullptr && mira->fuente >= 0 ? mira->fuente : -1; g = mira != nullptr && mira->genero >= 0 ? mira->genero : 0; mujer = mira != nullptr && mira->mujer; midi = p == nullptr && f > fGeneral && fuente (f).midi && mira != nullptr && ! mira->audio;
        if (p != nullptr && f <= fGeneral) f = -1; const int t = e.tonoCancion(); tono.setSelectedId (t + 2, juce::dontSendNotification); ajuste.setValue (e.ajuste, juce::dontSendNotification); setVisible (true); toFront (true); grabKeyboardFocus(); if (p == nullptr && ! midi) abrirMic(); refrescar(); startTimerHz (30);
    }
    void cerrar() { stopTimer(); if (! e.grabandoMicro()) e.motor.mic.cerrar(); e.guardarGrabar(); setVisible (false); }
    void elegirFuente (int i)
    {
        f = i; if (! fuente (i).midi && midi) { midi = false; abrirMic(); } if (i == fGeneral && pista == nullptr) { midi = false; g = -1; aceptar(); return; } if (g < 0) g = 0; refrescar();
    }
    void aceptar()
    {
        if (f < 0) { error = tx ("Elige primero qué vas a grabar."); repaint(); return; } const int t = tono.getSelectedId() - 2;
        if (pista != nullptr) { if (g >= 0) e.ponerSonido (pista, f, g, mujer, t); else e.cambiar ([&] { auto& v = pista->efectos; v.erase (std::remove_if (v.begin(), v.end(), [] (auto& u) { return u->tipo == "polytheist"; }), v.end()); pista->genero = -1; }, false); auto p = pista; cerrar(); sel.pista = p; sel.cambio(); return; }
        PistaPtr p = sel.pista; if (midi)
        {
            if (p == nullptr || p->audio || p->automatica || p->congelada != nullptr || p->soloRitmo()) { const auto id = instrumento(); if (id.isEmpty()) { error = tx ("Descarga primero un instrumento en la pestaña Plugins, o graba con micrófono o cable."); repaint(); return; } p = e.nuevaPista (id); if (p == nullptr) { error = e.aviso; repaint(); return; } }
            if (g >= 0) e.ponerSonido (p, f, g, mujer, t); else p->fuente = f; cerrar(); elegida (p); e.grabarMidi(); return;
        }
        if (p == nullptr || ! p->audio || p->congelada != nullptr || (p->fuente != f && ! (p->clips.empty() && p->efectos.empty()))) { p = e.nuevaPista ({}); if (p == nullptr) return; } if (p->fuente != f && p->clips.empty()) { int n = 1; const auto base = tx (f == fGeneral ? "Grabación" : fuente (f).nombre); String q = base; for (bool otra = true; otra;) { otra = false; for (auto& o : e.c.pistas) if (o != p && o->nombre == q) { q = base + " " + String (++n); otra = true; } } p->nombre = q; }
        if (f > fGeneral && g >= 0) e.ponerSonido (p, f, g, mujer, t); p->fuente = f; elegida (p); String x; if (e.grabarMicro (p, fuente (f).mono, x)) { cerrar(); return; } error = x; repaint();
    }
    void refrescar()
    {
        const bool conPreset = f > fGeneral, grabando = pista == nullptr; for (int i = 0; i < kFuentes; ++i) { fichas[i]->setToggleState (i == f, juce::dontSendNotification); fichas[i]->setVisible (grabando || i != fGeneral); } for (int i = 0; i <= kGeneros; ++i) { generos[i]->setVisible (conPreset); generos[i]->setToggleState (g == (i == kGeneros ? -1 : i), juce::dontSendNotification); }
        auto on = [] (Boton& b, bool v) { b.setToggleState (v, juce::dontSendNotification); }; on (hombre, ! mujer); on (ella, mujer); on (porMic, ! midi); on (porMidi, midi); on (metro, e.motor.metronomo); on (cuenta, e.conCuenta); on (oirme, e.motor.escuchar); hombre.setVisible (f == fVoz); ella.setVisible (f == fVoz); tono.setVisible (f == fVoz && g >= 0); porMic.setVisible (grabando && conPreset && fuente (f).midi); porMidi.setVisible (porMic.isVisible());
        for (juce::Component* x : std::initializer_list<juce::Component*> { &metro, &cuenta }) x->setVisible (grabando); for (juce::Component* x : std::initializer_list<juce::Component*> { &oirme, &mic, &ajuste }) x->setVisible (grabando && ! midi); sistema_.setVisible (grabando && (bool) sistema.ajustes); listo.setButtonText (grabando ? "Grabar" : "Usar este sonido"); listo.setEnabled (f >= 0); resized(); repaint();
    }
    void paint (juce::Graphics& gr) override
    {
        gr.fillAll (col::fondo.withAlpha (0.82f)); const auto r = caja(); gr.setColour (col::crema); gr.fillRoundedRectangle (r.toFloat(), 12.f); for (int i = 0; i < 8; ++i) { gr.setColour (hefesto::colorPad (i)); gr.fillRect (r.getX() + i * r.getWidth() / 8, r.getY() + 50, r.getWidth() / 8 + 1, 4); }
        rotulo (gr, pista != nullptr ? tx ("Sonido para ") + pista->nombre : tx ("¿Qué quieres grabar?"), r.withHeight (50).reduced (20, 0), 21.f, col::tinta, true); if (f > fGeneral) rotulo (gr, tx ("Sonido por género. Lo puedes cambiar después de grabar"), { r.getX() + 20, r.getY() + 262, r.getWidth() - 40, 24 }, 14.f, col::tinta, true); else if (f < 0) rotulo (gr, pista != nullptr ? tx ("Elige qué suena en esta pista para ver sus géneros.") : tx ("Pulsa General si solo quieres grabar. Elige un instrumento para ver sus sonidos por género."), { r.getX() + 20, r.getY() + 262, r.getWidth() - 40, 24 }, 14.f, col::tinta);
        if (mic.isVisible()) { const auto b = juce::Rectangle<int> (mic.getX(), mic.getBottom() + 5, mic.getWidth(), 6).toFloat(); gr.setColour (col::cremaOscura); gr.fillRoundedRectangle (b, 3.f); const float v = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (nivel, -54.f) + 54.f) / 54.f); gr.setColour (nivel > 0.97f ? juce::Colour (0xffb23a3a) : juce::Colour (0xff3f9c86)); gr.fillRoundedRectangle (b.withWidth (b.getWidth() * v), 3.f); }
        if (error.isNotEmpty()) { gr.setColour (juce::Colour (0xffb23a3a)); gr.setFont (juce::FontOptions (14.f, juce::Font::bold)); gr.drawFittedText (error, juce::Rectangle<int> (r.getX() + 20, r.getBottom() - 50, r.getWidth() - 330, 36), juce::Justification::centredLeft, 2, 0.85f); }
    }
    void resized() override
    {
        const auto r = caja(); auto a = r.withTrimmedTop (66).reduced (20, 0); { auto t = a.removeFromTop (190); int k = 0; for (auto* b : fichas) if (b->isVisible()) { const int w = (t.getWidth() + 8) / 3; b->setBounds (t.getX() + k % 3 * w, t.getY() + k / 3 * 64, w - 8, 57); ++k; } }
        a.removeFromTop (34); { auto t = a.removeFromTop (108); const int w = (t.getWidth() + 6) / 6; for (int i = 0; i <= kGeneros; ++i) generos[i]->setBounds (t.getX() + i % 6 * w, t.getY() + i / 6 * 35, w - 6, 29); } auto fila = a.removeFromTop (32); a.removeFromTop (8);
        if (f == fVoz) { hombre.setBounds (fila.removeFromLeft (130)); fila.removeFromLeft (6); ella.setBounds (fila.removeFromLeft (130)); fila.removeFromLeft (14); tono.setBounds (fila.removeFromLeft (190)); } else { porMic.setBounds (fila.removeFromLeft (170)); fila.removeFromLeft (6); porMidi.setBounds (fila.removeFromLeft (130)); }
        auto b = a.removeFromTop (30); mic.setBounds (b.removeFromLeft (midi ? 0 : 300)); b.removeFromLeft (midi ? 0 : 10); oirme.setBounds (b.removeFromLeft (midi ? 0 : 104)); b.removeFromLeft (midi ? 0 : 6); metro.setBounds (b.removeFromLeft (104)); b.removeFromLeft (6); cuenta.setBounds (b.removeFromLeft (132)); b.removeFromLeft (10); ajuste.setBounds (b);
        auto z = r.withTrimmedTop (r.getHeight() - 50).reduced (20, 8); listo.setBounds (z.removeFromRight (150)); z.removeFromRight (8); cancelar.setBounds (z.removeFromRight (90)); z.removeFromRight (8); if (error.isEmpty()) sistema_.setBounds (z.removeFromLeft (130)); else sistema_.setBounds (0, 0, 0, 0);
    }
    void mouseDown (const juce::MouseEvent& m) override { if (! caja().contains (m.getPosition())) cerrar(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { cerrar(); return true; } if (k == juce::KeyPress::returnKey) { aceptar(); return true; } return k == juce::KeyPress::spaceKey; }
    std::function<void (PistaPtr)> elegida; int f = -1, g = 0; bool mujer = false, midi = false; String error;

private:
    struct Ficha : juce::Button
    {
        explicit Ficha (int q) : Button (tx (fuente (q).nombre)), i (q) { setWantsKeyboardFocus (false); }
        void paintButton (juce::Graphics& g, bool encima, bool) override { const auto r = getLocalBounds().toFloat(); const auto c = hefesto::colorPad (i * 3 + 1); g.setColour (getToggleState() ? c : col::panel.brighter (encima ? 0.18f : 0.05f)); g.fillRoundedRectangle (r, 7.f); g.setColour (c); g.fillRoundedRectangle (r.withWidth (7.f), 3.f); rotulo (g, getName(), { 18, 7, getWidth() - 26, 23 }, 16.f, col::crema, true); rotulo (g, tx (fuente (i).ayuda), { 18, 30, getWidth() - 26, 18 }, 12.5f, col::crema.withAlpha (0.85f)); }
        int i;
    };
    static String notaDe (int n) { static const char* t[] { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" }; return t[n]; }
    juce::Rectangle<int> caja() const { return juce::Rectangle<int> (900, 556).withCentre (getLocalBounds().getCentre()); }
    // El microfono solo se abre con esta ventana delante o mientras se graba
    void abrirMic() { if (e.micSimulado || pista != nullptr) return; error = e.motor.mic.abrir (e.microfono, e.motor.frecuencia()); const auto l = e.motor.mic.lista(); mic.clear (juce::dontSendNotification); mic.addItemList (l, 1); mic.setText (e.motor.mic.actual(), juce::dontSendNotification); }
    void cerrarMic() { e.motor.mic.cerrar(); error = {}; }
    // El instrumento mas parecido de los que hay
    String instrumento() const
    {
        const auto l = e.todos(); auto hay = [&] (const String& id) { for (auto& p : l) if (p.id == id && e.cargador.disponible (p)) return true; return false; }; const std::vector<const char*> v = f == fBajo ? std::vector<const char*> { "bajo-hades", "synth-atenea", "zeus" } : f == fBajoSynth ? std::vector<const char*> { "synth-atenea", "zeus", "bajo-hades" } : f == fSynth ? std::vector<const char*> { "zeus", "synth-atenea", "retro-loki" } : std::vector<const char*> { "synth-atenea", "zeus" };
        if (f == fPiano || f == fTeclado) for (auto& p : l) if (p.id.startsWith ("sf:") && (p.nombre.containsIgnoreCase ("piano") || p.nombre.containsIgnoreCase ("key"))) return p.id; for (auto* id : v) if (hay (id)) return id; for (auto& p : l) if (! p.efecto && p.id != "hefesto" && e.cargador.disponible (p)) return p.id; return {};
    }
    void timerCallback() override { nivel = juce::jmax (nivel * 0.85f, e.motor.mic.pico.exchange (0)); if (mic.isVisible()) repaint (mic.getX(), mic.getBottom(), mic.getWidth(), 14); }
    Estudio& e; Seleccion& sel; PistaPtr pista; juce::OwnedArray<Ficha> fichas; juce::OwnedArray<Boton> generos; Boton hombre, ella, porMic, porMidi, metro, cuenta, oirme, sistema_, cancelar, listo; juce::ComboBox mic, tono; juce::Slider ajuste; float nivel = 0;
};
}
