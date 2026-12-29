#pragma once
#include "Curvas.h"
#include "../../Comun/Teoria.h"

namespace olimpo
{
// Botones pequenos con dibujo: el iman y la tijera
struct Icono : Boton
{
    explicit Icono (bool t) : tijera (t) { setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); }
    void paintButton (juce::Graphics& g, bool encima, bool abajo) override
    {
        getLookAndFeel().drawButtonBackground (g, *this, findColour (getToggleState() ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId), encima, abajo); const auto z = juce::Rectangle<float> (12.f, 12.f).withCentre (getLocalBounds().toFloat().getCentre()); const float cx = z.getCentreX(), y0 = z.getY(), y1 = z.getBottom(); g.setColour (getToggleState() ? col::crema : col::tinta); juce::Path p;
        if (tijera) { p.startNewSubPath (cx - 4.f, y0); p.lineTo (cx + 2.5f, y1 - 4.f); p.startNewSubPath (cx + 4.f, y0); p.lineTo (cx - 2.5f, y1 - 4.f); p.addEllipse (cx - 5.5f, y1 - 4.5f, 4.f, 4.f); p.addEllipse (cx + 1.5f, y1 - 4.5f, 4.f, 4.f); g.strokePath (p, juce::PathStrokeType (1.5f)); return; }
        p.startNewSubPath (cx - 4.f, y0 + 3.f); p.lineTo (cx - 4.f, y1 - 5.f); p.addCentredArc (cx, y1 - 5.f, 4.f, 4.f, 0, juce::MathConstants<float>::pi * 1.5f, juce::MathConstants<float>::halfPi); p.lineTo (cx + 4.f, y0 + 3.f); g.strokePath (p, juce::PathStrokeType (3.f)); g.fillRect (cx - 5.5f, y0 - 0.5f, 3.f, 2.f); g.fillRect (cx + 2.5f, y0 - 0.5f, 3.f, 2.f);
    }
    bool tijera;
};

// Los instrumentos y efectos de una pista, con su nombre. Clic: abrirlo. La x: quitarlo
class CadenaVst : public juce::Component, public juce::SettableTooltipClient
{
public:
    CadenaVst (Estudio& x, Seleccion& s, PistaPtr p) : e (x), sel (s), pista (std::move (p)) { setTooltip (tx ("Clic: abrirlo. La x lo quita, y Ctrl+Z lo devuelve. Clic derecho: más opciones")); }
    struct Ficha { UnidadPtr u; juce::Rectangle<int> r; bool inst; }; // sin u: los que no caben
    std::vector<Ficha> fichas() const
    {
        std::vector<Ficha> v; for (auto& u : pista->instrumentos) v.push_back ({ u, {}, true }); for (auto& u : pista->efectos) v.push_back ({ u, {}, false }); if (v.empty()) return v;
        const int caben = juce::jmax (1, (getWidth() + 4) / 52); if ((int) v.size() > caben) { v.resize ((size_t) caben); v.back().u = nullptr; } const int n = (int) v.size(), w = juce::jmin (150, (getWidth() + 4) / n); for (int i = 0; i < n; ++i) v[(size_t) i].r = { i * w, 0, w - 4, getHeight() }; return v;
    }
    int total() const { return (int) (pista->instrumentos.size() + pista->efectos.size()); }
    void mirar() { String s; for (auto* l : { &pista->instrumentos, &pista->efectos }) for (auto& u : *l) s << u->nombre << (u->activa.load() ? "1" : "0") << (u->falta() ? "f" : "") << ";"; if (s != visto) { visto = s; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const auto v = fichas(); for (auto& f : v) { const auto r = f.r.toFloat(); if (f.u == nullptr) { g.setColour (col::cremaOscura); g.fillRoundedRectangle (r, 4.f); rotulo (g, "+" + String (total() - (int) v.size() + 1), f.r, 12.5f, col::tinta, true, juce::Justification::centred); continue; }
            const bool vale = f.u->activa.load() && ! f.u->falta(); g.setColour ((f.inst ? pista->color.withMultipliedBrightness (0.8f) : col::fondo.brighter (0.25f)).withMultipliedAlpha (vale ? 1.f : 0.4f)); g.fillRoundedRectangle (r, 4.f); rotulo (g, f.u->nombre, f.r.withTrimmedLeft (6).withTrimmedRight (16), 12.f, vale ? col::crema : col::tenue, f.inst); rotulo (g, "x", f.r.withTrimmedLeft (f.r.getWidth() - 15), 12.f, col::crema.withAlpha (0.75f)); }
    }
    void mouseUp (const juce::MouseEvent& m) override
    {
        if (m.getDistanceFromDragStart() > 6) return; for (auto& f : fichas()) if (f.r.contains (m.getPosition())) { sel.pista = pista; if (f.u == nullptr) { juce::PopupMenu t; for (auto* l : { &pista->instrumentos, &pista->efectos }) for (auto& u : *l) t.addSubMenu (u->nombre, opciones (u)); t.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)); return; } if (m.mods.isPopupMenu()) { opciones (f.u).showMenuAsync ({}); return; } if (m.x >= f.r.getRight() - 16) quitar (f.u); else if (f.u->falta()) e.aviso = f.u->nombre + tx (pista->congelada != nullptr ? ": la pista está congelada" : ": falta por instalar"); else if (sel.abrir) sel.abrir (f.u); return; }
    }
    void quitar (UnidadPtr u) { juce::MessageManager::callAsync ([&x = e, u, v = e.vivoSiempre()] { if (*v) x.quitarUnidad (u); }); }
private:
    juce::PopupMenu opciones (UnidadPtr u) { juce::PopupMenu t; t.addItem ("Abrir", ! u->falta(), false, [this, u] { sel.abrir (u); }); t.addItem ("Encendido", true, u->activa.load(), [u] { u->activa = ! u->activa.load(); }); t.addItem ("Quitar", pista->congelada == nullptr, false, [this, u] { quitar (u); }); return t; }
    Estudio& e; Seleccion& sel; PistaPtr pista; String visto;
};

class Cabecera : public juce::Component, public juce::DragAndDropTarget // Mandos de una pista, a la izquierda
{
public:
    Cabecera (Estudio& x, Seleccion& s, PistaPtr p) : pista (p), cadena (x, s, p), e (x), sel (s)
    {
        setWantsKeyboardFocus (true);
        auto pon = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (tx (t)); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        pon (mudo, "M", "Silenciar", [this] { pista->mandos->mudo = ! pista->mandos->mudo; if (pista->automatica) e.cambiar ([] {}, false); }); pon (mas, "...", "Más opciones", [this] { menu(); });
        if (pista->automatica) { pon (destino, "", "Lo que mueve esta curva. Puedes añadir varios mandos", [this] { menuDestinos(); }); refrescar(); return; }
        pon (solo, "S", "Escuchar solo esta pista", [this] { pista->mandos->solo = ! pista->mandos->solo; });
        pon (graba, "●", pista->audio ? "Grabar en esta pista" : "Grabar lo que tocas en esta pista", [this] { if (e.grabandoMicro()) { e.terminarToma(); return; } if (e.motor.grabando) { e.motor.grabando = false; return; } sel.pista = pista; sel.cambio(); if (pista->audio || pista->instrumentos.empty()) sel.grabar (nullptr); else e.grabarMidi(); }); graba.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffb23a3a)); graba.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a));
        pon (abrir, "", pista->audio ? "" : "Abre el instrumento de esta pista", [this] { if (pista->congelada != nullptr) e.descongelar (pista); else if (! pista->instrumentos.empty()) sel.abrir (pista->instrumentos[0]); else elegirInstrumento(); }); abrir.setVisible (! pista->audio); addAndMakeVisible (cadena);
        pon (efectos, "+", "Efectos de esta pista", [this] { menuEfectos(); }); pon (canal, "", "Canal de la mixer por el que sale", [this] { menuCanal(); });
        vol.setSliderStyle (juce::Slider::LinearBar); vol.setRange (-60, 6, 0.1); vol.setSkewFactorFromMidPoint (-12); vol.setValue (pista->mandos->vol.load(), juce::dontSendNotification); vol.setDoubleClickReturnValue (true, 0);
        vol.textFromValueFunction = [] (double v) { return v < -59 ? String ("Mudo") : String (v, 1) + " dB"; }; vol.updateText(); vol.onValueChange = [this] { pista->mandos->vol = (float) vol.getValue(); }; vol.setColour (juce::Slider::trackColourId, pista->color.withMultipliedBrightness (0.75f)); vol.setTooltip ("Volumen");
        pan.poner (pista->mandos->pan.load(), "Paneo de la pista. Doble clic: centro"); pan.onValueChange = [this] { pista->mandos->pan = (float) pan.getValue(); }; addAndMakeVisible (vol); addAndMakeVisible (pan); refrescar();
    }
    void refrescar()
    {
        mudo.setToggleState (pista->mandos->mudo, juce::dontSendNotification); if (pista->automatica) { const auto n = pista->destinos.size(); destino.setButtonText (n == 0 ? "+ Destino" : e.nombreDestino (pista->destinos[0]) + (n > 1 ? "  y " + String ((int) n - 1) + tx (" más") : String())); if (sel.pista == pista || eraElegida) repaint(); eraElegida = sel.pista == pista; return; }
        solo.setToggleState (pista->mandos->solo, juce::dontSendNotification); const bool mia = sel.pista == pista; graba.setToggleState (mia && (e.motor.grabando || e.grabandoMicro()), juce::dontSendNotification);
        canal.setButtonText (pista->canal > 0 ? "C" + String (pista->canal) : String ("Mst")); efectos.setButtonText ("+ fx"); cadena.mirar(); { const bool vacia = pista->instrumentos.empty() && pista->congelada == nullptr; abrir.setButtonText (pista->congelada != nullptr ? "Hielo" : "+ VST"); if (const bool se = ! pista->audio && (vacia || pista->congelada != nullptr); se != abrir.isVisible()) { abrir.setVisible (se); resized(); } abrir.setTooltip (tx (pista->congelada != nullptr ? "Pista congelada. Pulsa para volver a editarla" : vacia ? "Elige el instrumento de esta pista" : "Abre el instrumento de esta pista")); abrir.setColour (juce::TextButton::buttonColourId, vacia ? juce::Colour (0xff3f9c86) : col::cremaOscura); abrir.setColour (juce::TextButton::textColourOffId, vacia ? col::crema : col::tinta); } if (! vol.isMouseButtonDown()) vol.setValue (pista->mandos->vol.load(), juce::dontSendNotification); if (! pan.isMouseButtonDown()) pan.setValue (pista->mandos->pan.load(), juce::dontSendNotification); // una automatizacion los puede mover
        const float a = pista->mandos->picoI.exchange (0), b = pista->mandos->picoD.exchange (0), antes = nivel; nivel = juce::jmax (nivel * 0.86f, a, b); if (nivel < 1e-4f) nivel = 0; if (nivel != antes) repaint (getWidth() - 8, 0, 8, getHeight()); if (mia != eraElegida || encima != eraEncima) { eraElegida = mia; eraEncima = encima; repaint(); }
    }
    void elegirInstrumento() { juce::PopupMenu m; llenarPlugins (m, e, false, [this] (String id) { if (e.sumarUnidad (pista->instrumentos, id)) sel.llega (pista, true); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (abrir)); }
    void menuEfectos()
    {
        juce::PopupMenu m; const bool frio = pista->congelada != nullptr; for (auto& u : pista->efectos) { juce::PopupMenu s; s.addItem ("Abrir", ! u->falta(), false, [this, u] { sel.abrir (u); }); s.addItem ("Encendido", true, u->activa.load(), [u] { u->activa = ! u->activa.load(); }); s.addItem ("Quitar", ! frio, false, [this, u] { e.quitarUnidad (u); }); m.addSubMenu (u->nombre, s, true, juce::Image(), u->activa.load()); }
        if (! pista->efectos.empty()) m.addSeparator(); if (! frio) llenarPlugins (m, e, true, [this] (String id) { if (e.sumarUnidad (pista->efectos, id)) sel.llega (pista, false); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (efectos));
    }
    void menuCanal() { juce::PopupMenu m; m.addItem ("Directo al Master", true, pista->canal == 0, [this] { e.cambiar ([&] { pista->canal = 0; }, false); }); m.addSeparator(); for (int i = 1; i <= kCanales; ++i) m.addItem (String (i) + "  " + e.nombreCanal (i), true, pista->canal == i, [this, i] { e.cambiar ([&] { pista->canal = i; }, false); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (canal).withMaximumNumColumns (2)); }
    void menuDestinos()
    {
        juce::PopupMenu m; for (int i = 0; i < (int) pista->destinos.size(); ++i) { const auto d = pista->destinos[(size_t) i]; juce::PopupMenu s; auto rango = [this, i] (juce::PopupMenu& q, const char* n, float a, float z, const Destino& x) { q.addItem (tx (n), true, std::abs (x.min - a) < 0.01f && std::abs (x.max - z) < 0.01f, [this, i, a, z] { if (i < (int) pista->destinos.size()) e.cambiar ([&] { pista->destinos[(size_t) i].min = a; pista->destinos[(size_t) i].max = z; }, false); }); }; rango (s, "Todo el recorrido", 0, 1, d); rango (s, "Solo la mitad de abajo", 0, 0.5f, d); rango (s, "Solo la mitad de arriba", 0.5f, 1, d); rango (s, "Solo el centro", 0.25f, 0.75f, d); rango (s, "Al revés", 1, 0, d); s.addSeparator(); s.addItem ("Quitar", [this, i] { if (i < (int) pista->destinos.size()) e.cambiar ([&] { pista->destinos.erase (pista->destinos.begin() + i); }, false); }); m.addSubMenu (e.nombreDestino (d), s); }
        if (! pista->destinos.empty()) m.addSeparator(); juce::PopupMenu n; automatizar::llenar (n, e, [this] (Destino d) { e.sumarDestino (pista, d); }); m.addSubMenu (tx ("Añadir otro mando"), n); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (destino));
    }
    void menu()
    {
        juce::PopupMenu m; const auto i = std::find (e.c.pistas.begin(), e.c.pistas.end(), pista) - e.c.pistas.begin();
        for (int q = 0; q < 4; ++q) m.addItem (tx (nombreOrden (q)), q != 3 || e.pistaCopiada != nullptr, false, [this, q] { orden (q); }); m.addSeparator(); m.addItem ("Cambiar nombre", [this] { renombrar(); }); m.addItem ("Subir", i > 0, false, [this, i] { e.cambiar ([&] { std::swap (e.c.pistas[(size_t) i], e.c.pistas[(size_t) i - 1]); }, false); }); m.addItem ("Bajar", i + 1 < (int) e.c.pistas.size(), false, [this, i] { e.cambiar ([&] { std::swap (e.c.pistas[(size_t) i], e.c.pistas[(size_t) i + 1]); }, false); });
        juce::PopupMenu colores; for (int k = 0; k < 8; ++k) { juce::PopupMenu::Item it (tx (nombreColor (k))); it.colour = hefesto::colorPad (k).darker (0.2f); it.action = [this, k] { e.cambiar ([&] { pista->color = hefesto::colorPad (k); }, false); repaint(); }; colores.addItem (it); } m.addSubMenu ("Color", colores);
        if (! pista->automatica) { auto autom = [this] (int que) { Destino d; d.que = que; d.de = pista->id; e.nuevaAutomatizacion (d); sel.pista = e.c.pistas.back(); sel.clip = 0; sel.cambio(); }; m.addItem ("Automatizar el volumen", [autom] { autom (Destino::volPista); }); m.addItem ("Automatizar el paneo", [autom] { autom (Destino::panPista); }); m.addSeparator(); { juce::PopupMenu q; auto pon = [&] (std::vector<UnidadPtr>& l, const char* t) { if (! l.empty()) q.addSectionHeader (t); for (auto& u : l) q.addItem (u->nombre, [this, u] { e.quitarUnidad (u); }); }; pon (pista->instrumentos, "Instrumentos"); pon (pista->efectos, "Efectos"); if (q.getNumItems() > 0) m.addSubMenu ("Quitar un instrumento o efecto", q, pista->congelada == nullptr); } m.addItem ("Exportar esta pista", [this] { sel.exportar (pista); }); m.addItem (pista->audio ? "Ver sus efectos" : "Ver sus instrumentos y efectos", [this] { sel.pista = pista; sel.cambio(); if (sel.abrirPista) sel.abrirPista(); }); m.addItem (pista->congelada != nullptr ? tx ("Descongelar") : tx ("Congelar, para que gaste menos"), [this] { if (pista->congelada != nullptr) e.descongelar (pista); else e.congelar (pista); }); m.addItem (tx ("Sonido por género"), pista->congelada == nullptr, false, [this] { sel.grabar (pista); }); } m.addSeparator(); m.addItem ("Borrar pista", [this] { auto p = pista; auto& s = sel; auto& x = e; x.cambiar ([&] { auto& v = x.c.pistas; v.erase (std::remove (v.begin(), v.end(), p), v.end()); }, false); if (s.pista == p) { s.pista = x.c.pistas.empty() ? nullptr : x.c.pistas[0]; s.clip = -1; } s.cambio(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (mas));
    }
    // La pista entera: duplicar, copiar, cortar y pegar. Va despues del clic porque puede borrar esta cabecera
    static const char* nombreOrden (int q) { static const char* n[] { "Duplicar pista   (Ctrl+D)", "Copiar pista   (Ctrl+C)", "Cortar pista   (Ctrl+X)", "Pegar pista debajo   (Ctrl+V)" }; return n[q & 3]; }
    void orden (int q) { juce::MessageManager::callAsync ([&x = e, &s = sel, p = pista, q, v = e.vivoSiempre()] { if (*v) hacer (x, s, p, q); }); }
    static void hacer (Estudio& e, Seleccion& s, PistaPtr p, int q)
    {
        if (q == 1) { e.copiarPista (p); return; } PistaPtr n; if (q == 0) n = e.duplicarPista (p); else if (q == 3) n = e.pegarPista (p); else { e.copiarPista (p); const auto i = std::find (e.c.pistas.begin(), e.c.pistas.end(), p) - e.c.pistas.begin(); e.quitarPista (p); if (! e.c.pistas.empty()) n = e.c.pistas[(size_t) juce::jmin ((int) i, (int) e.c.pistas.size() - 1)]; else { s.pista = nullptr; s.clip = -1; s.cambio(); } }
        if (n != nullptr) { s.pista = n; s.clip = n->clips.empty() ? -1 : 0; s.cambio(); }
    }
    bool keyPressed (const juce::KeyPress& k) override { const auto ctrl = juce::ModifierKeys::commandModifier; const char t[] { 'd', 'c', 'x', 'v' }; for (int q = 0; q < 4; ++q) if (k == juce::KeyPress (t[q], ctrl, 0)) { orden (q); return true; } return false; }
    static const char* nombreColor (int k) { static const char* n[] { "Rojo", "Naranja", "Dorado", "Verde", "Turquesa", "Azul verdoso", "Azul", "Violeta" }; return n[k & 7]; }
    // Un instrumento o un efecto soltado desde el explorador
    bool isInterestedInDragSource (const SourceDetails& d) override { const auto s = d.description.toString(); return ! pista->automatica && pista->congelada == nullptr && ((s.startsWith ("inst:") && ! pista->audio) || s.startsWith ("fx:")); }
    void itemDragEnter (const SourceDetails&) override { encima = true; } void itemDragExit (const SourceDetails&) override { encima = false; }
    void itemDropped (const SourceDetails& d) override { encima = false; soltar (e, sel, pista, d.description.toString(), this); }
    static void soltar (Estudio& e, Seleccion& sel, PistaPtr p, const String& s, juce::Component* donde)
    {
        const auto id = s.fromFirstOccurrenceOf (":", false, false); auto listo = [&sel, p] { sel.llega (p, true); }; if (s.startsWith ("fx:")) { if (e.sumarUnidad (p->efectos, id)) { e.aviso = p->efectos.back()->nombre + tx (" añadido a ") + p->nombre + "."; sel.llega (p, false); } return; }
        if (p->instrumentos.empty()) { if (e.sumarUnidad (p->instrumentos, id)) listo(); return; } juce::PopupMenu m; m.addItem ("Cambiar " + p->instrumentos[0]->nombre + " por " + e.producto (id).nombre, [&e, p, id, listo] { if (e.sumarUnidad (p->instrumentos, id, true)) listo(); }); m.addItem ("Que suenen los dos a la vez", [&e, p, id, listo] { if (e.sumarUnidad (p->instrumentos, id)) listo(); }); m.addItem ("Ponerlo en una pista nueva", [&e, &sel, id] { if (auto q = e.nuevaPista (id)) sel.llega (q, true); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (donde));
    }
    void renombrar()
    {
        auto* t = new juce::TextEditor(); editor.reset (t); addAndMakeVisible (t); t->setBounds (14, 5, 186, 20); t->setText (pista->nombre, false); t->selectAll(); t->grabKeyboardFocus();
        SafePointer<Cabecera> yo (this); auto listo = [this, yo] { if (editor == nullptr) return; const auto n = editor->getText().trim(); if (n.isNotEmpty()) e.cambiar ([&] { pista->nombre = n; }, false); juce::MessageManager::callAsync ([yo] { if (yo != nullptr) yo->editor.reset(); }); }; t->onReturnKey = listo; t->onFocusLost = listo;
    }
    void mouseDown (const juce::MouseEvent& m) override { grabKeyboardFocus(); if (m.mods.isPopupMenu()) { sel.pista = pista; sel.clip = pista->clips.empty() ? -1 : 0; sel.cambio(); menu(); return; } sel.pista = pista; sel.clip = pista->clips.empty() ? -1 : 0; sel.cambio(); }
    void mouseDoubleClick (const juce::MouseEvent& m) override { if (m.y < 28) renombrar(); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().reduced (0, 1); g.setColour (sel.pista == pista ? col::panel.brighter (0.16f) : col::panel); g.fillRect (r); g.setColour (pista->color); g.fillRect (r.withWidth (6)); rotulo (g, pista->nombre, { 14, 5, 190, 20 }, 14.f, col::crema, true); if (encima) { g.setColour (col::luz); g.drawRect (r, 2); } if (pista->automatica) return;
        const float v = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (nivel, -48.f) + 48.f) / 48.f); g.setColour (col::fondo); g.fillRect (getWidth() - 7, 6, 4, getHeight() - 12); g.setColour (nivel > 1.f ? juce::Colour (0xffb23a3a) : juce::Colour (0xff3f9c86)); const int h = (int) ((float) (getHeight() - 12) * v); g.fillRect (getWidth() - 7, getHeight() - 6 - h, 4, h);
    }
    void resized() override
    {
        auto r0 = getLocalBounds().withTrimmedRight (12).withTrimmedLeft (14); auto a = r0.withTrimmedTop (5).withHeight (20), b = r0.withTrimmedTop (30).withHeight (22), c = r0.withTrimmedTop (56).withHeight (22); auto der = [] (juce::Rectangle<int>& r, juce::Component& c, int w) { c.setBounds (r.removeFromRight (w)); r.removeFromRight (3); };
        der (a, mas, 26); if (pista->automatica) { der (a, mudo, 24); destino.setBounds (b); return; } der (a, solo, 22); der (a, mudo, 22); der (a, graba, 22); der (b, canal, 36); der (c, efectos, 44); if (abrir.isVisible()) { abrir.setBounds (c.removeFromLeft (58)); c.removeFromLeft (3); } cadena.setBounds (c); pan.setBounds (b.removeFromRight (54)); b.removeFromRight (3); vol.setBounds (b);
    }
    PistaPtr pista; CadenaVst cadena;
private:
    Estudio& e; Seleccion& sel; Boton mudo, solo, mas, graba, abrir, efectos, canal, destino; juce::Slider vol; BarraPan pan; std::unique_ptr<juce::TextEditor> editor; float nivel = 0; bool encima = false, eraEncima = false, eraElegida = false;
};

class Lineas : public juce::Component, public juce::FileDragAndDropTarget, public juce::DragAndDropTarget // Los clips de todas las pistas sobre el tiempo
{
public:
    static constexpr int kRegla = 24, kAlto = 84; enum { kIzq = 320 };
    Lineas (Estudio& x, Seleccion& s) : e (x), sel (s), curva { x } { setWantsKeyboardFocus (true); }
    double zoom = 28, desde = 0, rejilla = 0; int arriba = 0; bool iman = true, tijera = false; // rejilla 0: se adapta a lo cerca que mires
    float x (double beat) const { return (float) ((beat - desde) * zoom); } double beat (float px) const { return juce::jmax (0.0, desde + px / zoom); }
    static double redondear (double b, double paso) { return std::round (b / paso) * paso; }
    double paso (const juce::MouseEvent& m) const { return iman && m.mods.isAltDown() ? 0.0625 : pasoNormal(); }
    double pasoNormal() const { return ! iman ? 0.001 : rejilla > 0 ? rejilla : zoom > 30 ? 0.25 : zoom < 6 ? cp() : e.c.compas.pulso(); } double cp() const { return e.c.compas.negras(); }
    static bool esCurva (const Pista& p, const Clip& k) { return p.automatica && ! k.puntos.empty(); } static juce::Rectangle<float> zonaCurva (juce::Rectangle<float> r) { return r.withTrimmedTop (18).withTrimmedBottom (4); }
    juce::Rectangle<float> caja (int t, const Clip& k) const { return { x (k.inicio), (float) (kRegla + t * kAlto - arriba + 2), (float) (k.largo * zoom), (float) kAlto - 4 }; }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); const int n = (int) e.c.pistas.size(); g.saveState(); g.reduceClipRegion (0, kRegla, getWidth(), getHeight());
        for (int t = 0; t < n; ++t) { g.setColour (e.c.pistas[(size_t) t] == sel.pista ? col::panel.brighter (0.05f) : col::panel.withAlpha (0.6f)); g.fillRect (0, kRegla + t * kAlto - arriba + 1, getWidth(), kAlto - 2); if (auto& p = *e.c.pistas[(size_t) t]; p.clips.empty() && ! p.automatica && t != encimaDe) rotulo (g, p.audio ? tx ("Arrastra aquí un audio") : p.instrumentos.empty() ? tx ("Arrastra aquí un instrumento, o pulsa + VST") : tx ("Doble clic para escribir notas"), { 16, kRegla + t * kAlto - arriba, getWidth() - 20, kAlto }, 13.f, col::tenue.withAlpha (0.75f)); }
        const double c1 = cp(), pulso = e.c.compas.pulso(); double fino = rejilla > 0 ? rejilla : zoom >= 40 ? 0.25 : pulso; while (fino * zoom < 5) fino *= 2; // muy lejos, se ve una de cada dos
        if (fino < c1 - 1e-6) for (double b = std::floor (desde / fino) * fino; x (b) < (float) getWidth(); b += fino) { g.setColour (col::tenue.withAlpha (std::abs (std::remainder (b, pulso)) < 1e-6 ? 0.34f : 0.18f)); g.drawVerticalLine ((int) x (b), (float) kRegla, (float) getHeight()); }
        for (int q = (int) (desde / c1); x (q * c1) < (float) getWidth(); ++q) { const bool grande = q % 4 == 0; if (! grande && c1 * zoom < 12) continue; g.setColour (col::tenue.withAlpha (grande ? 0.9f : 0.6f)); g.drawVerticalLine ((int) x (q * c1), (float) kRegla, (float) getHeight()); }
        for (int t = 0; t < n; ++t)
        {
            auto& p = *e.c.pistas[(size_t) t]; for (int i = 0; i < (int) p.clips.size(); ++i)
            {
                auto& k = p.clips[(size_t) i]; const auto r = caja (t, k); if (r.getRight() < 0 || r.getX() > (float) getWidth()) continue; const bool el = (&p == sel.pista.get() && i == sel.clip) || marcado (e.c.pistas[(size_t) t], i);
                g.setColour (p.color.withMultipliedBrightness (p.congelada != nullptr ? 0.45f : el ? 1.f : 0.72f)); g.fillRoundedRectangle (r, 5.f); g.setColour (el ? col::luz : p.color.darker (0.5f)); g.drawRoundedRectangle (r.reduced (0.5f), 5.f, el ? 1.8f : 1.f);
                g.saveState(); g.reduceClipRegion (r.reduced (3, 2).toNearestInt()); rotulo (g, k.nombre.isEmpty() ? p.nombre : k.nombre, r.toNearestInt().reduced (6, 2).withHeight (15), 11.5f, col::crema);
                const auto d = r.withTrimmedTop (17).reduced (2, 3); g.setColour (col::crema.withAlpha (0.8f));
                if (p.automatica) Curva::pintar (g, k.puntos, zonaCurva (r), zoom, el ? col::luz : col::crema, false);
                else if (k.audio != nullptr && ! k.audio->dibujo.empty())
                {
                    const auto& w = k.audio->dibujo; const double seg = 60.0 / e.c.tempo / zoom, total = juce::jmax (0.001, k.audio->segundos()); for (float px = juce::jmax (0.f, d.getX()); px < juce::jmin (d.getRight(), (float) getWidth()); px += 2) { const double s = (k.salto + (px - r.getX()) * seg) / total; if (s >= 1) break; const float v = juce::jmin (1.f, w[(size_t) (s * (double) w.size())] * k.ganancia) * d.getHeight(); g.fillRect (px, d.getCentreY() - v * 0.5f, 1.4f, juce::jmax (1.f, v)); }
                }
                else if (! k.notas.empty())
                {
                    int lo = 127, hi = 0; for (auto& o : k.notas) { lo = juce::jmin (lo, o.tono); hi = juce::jmax (hi, o.tono); } const float h = juce::jmin (5.f, d.getHeight() / (float) (hi - lo + 1)); for (auto& o : k.notas) if (o.inicio < k.largo) g.fillRect (r.getX() + (float) (o.inicio * zoom), d.getY() + (hi == lo ? d.getHeight() * 0.4f : (float) (hi - o.tono) / (float) (hi - lo) * (d.getHeight() - h)), juce::jmax (1.5f, (float) (juce::jmin (o.largo, k.largo - o.inicio) * zoom) - 1), juce::jmax (1.5f, h - 0.5f));
                }
                g.restoreState();
            }
        }
        g.restoreState();
        if (n == 0) { rotulo (g, tx ("Empieza con el botón + Pista, arrastra un instrumento desde la derecha o suelta aquí un audio"), getLocalBounds(), 18.f, col::tenue, true, juce::Justification::centred); }
        g.setColour (col::cremaOscura); g.fillRect (0, 0, getWidth(), kRegla); if (e.c.bucle) { g.setColour (juce::Colour (0xff3f9c86)); g.fillRect (x (e.c.bucleDesde), 0.f, (float) ((e.c.bucleHasta - e.c.bucleDesde) * zoom), 7.f); }
        for (int c = (int) (desde / c1); x (c * c1) < (float) getWidth(); ++c) { const double b = c * c1; const int salto = c1 * zoom < 20 ? 8 : c1 * zoom < 36 ? 4 : c1 * zoom < 64 ? 2 : 1; g.setColour (col::tinta.withAlpha (0.5f)); g.drawVerticalLine ((int) x (b), 15.f, (float) kRegla); if (c % salto == 0) rotulo (g, String (c + 1), { (int) x (b) + 4, 7, 50, 16 }, 11.5f, col::tinta, true); if (pulso * zoom >= 34) for (int q = 1; q * pulso < c1 - 1e-6; ++q) { g.setColour (col::tinta.withAlpha (0.3f)); g.drawVerticalLine ((int) x (b + q * pulso), 18.f, (float) kRegla); rotulo (g, String (c + 1) + "." + String (q + 1), { (int) x (b + q * pulso) + 3, 8, 40, 15 }, 10.f, col::tinta.withAlpha (0.7f)); } }
        if (alSoltar.isNotEmpty()) { const auto r = juce::Rectangle<int> (juce::jmin (getWidth() - 20, 420), 34).withCentre ({ getWidth() / 2, juce::jlimit (kRegla + 24, juce::jmax (kRegla + 24, getHeight() - 24), kRegla + n * kAlto - arriba + 24) }); g.setColour (juce::Colour (0xff3f9c86)); g.fillRoundedRectangle (r.toFloat(), 6.f); rotulo (g, alSoltar, r.reduced (10, 0), 14.f, col::crema, true, juce::Justification::centred); }
        if (encimaDe >= 0) { g.setColour (col::luz.withAlpha (0.8f)); g.drawRect (0, kRegla + encimaDe * kAlto - arriba + 1, getWidth(), kAlto - 2, 2); }
        if (modo == marco) { g.setColour (col::luz.withAlpha (0.14f)); g.fillRect (cuadro); g.setColour (col::luz); g.drawRect (cuadro, 1.f); } if (tijera && corte.x >= 0) { g.setColour (col::luz); const float a = (float) (kRegla + (((int) corte.y - kRegla + arriba) / kAlto) * kAlto - arriba); for (float q = a + 3; q < a + (float) kAlto - 4; q += 7) g.fillRect (corte.x - 0.5f, q, 1.5f, 4.f); }
        g.setColour (col::luz); const float px = x (e.oida()); g.fillRect (px - 0.75f, 0.f, 1.5f, (float) getHeight());
    }
    bool buscar (juce::Point<int> m, int& t, int& i) const
    {
        t = (m.y - kRegla + arriba) / kAlto; i = -1; if (m.y < kRegla || t < 0 || t >= (int) e.c.pistas.size()) { t = -1; return false; } auto& k = e.c.pistas[(size_t) t]->clips; for (int q = (int) k.size(); --q >= 0;) if (caja (t, k[(size_t) q]).contains (m.toFloat())) { i = q; return true; } return false;
    }
    void mouseMove (const juce::MouseEvent& m) override { int t, i; const bool h = buscar (m.getPosition(), t, i); if (tijera) { const auto antes = corte; corte = h ? juce::Point<float> { x (puntoCorte (m, e.c.pistas[(size_t) t]->clips[(size_t) i])), m.position.y } : juce::Point<float> { -1, 0 }; if (corte != antes) repaint(); setMouseCursor (h ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor); return; } setMouseCursor (h && caja (t, e.c.pistas[(size_t) t]->clips[(size_t) i]).getRight() - m.position.x < 9 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& m) override
    {
        grabKeyboardFocus(); modo = nada; primera = true; { int t0, i0; if (m.mods.isPopupMenu() && ! buscar (m.getPosition(), t0, i0)) { auto p = t0 >= 0 ? e.c.pistas[(size_t) t0] : nullptr; if (p != nullptr) { sel.pista = p; sel.clip = -1; sel.cambio(); } menuVacio (p, beat (m.position.x)).showMenuAsync ({}); return; } } if (m.y < kRegla) { modo = regla; ancla = beat (m.position.x); return; }
        int t, i; const bool hay = buscar (m.getPosition(), t, i); cuadro = {}; if (t < 0) { varios.clear(); modo = marco; repaint(); return; } auto grupo = elegidos (true); sel.pista = e.c.pistas[(size_t) t]; sel.clip = i; sel.cambio(); if (! hay) { varios.clear(); modo = marco; repaint(); return; }
        if (tijera && ! m.mods.isPopupMenu()) { varios.clear(); cortar (puntoCorte (m, sel.pista->clips[(size_t) i])); repaint(); return; }
        if (m.mods.isCommandDown() && ! m.mods.isPopupMenu()) { const Uno u { sel.pista, i }; if (const auto q = std::find (grupo.begin(), grupo.end(), u); q != grupo.end()) { grupo.erase (q); sel.clip = -1; if (! grupo.empty()) { sel.pista = grupo.back().first; sel.clip = grupo.back().second; } sel.cambio(); } else grupo.push_back (u); marcar (grupo); return; }
        if (! marcado (sel.pista, i)) varios.clear();
        const auto k = sel.pista->clips[(size_t) i]; if (esCurva (*sel.pista, k) && m.position.y > zonaCurva (caja (t, k)).getY() - 4 && caja (t, k).getRight() - m.position.x >= 5 && curva.bajar (sel.pista->clips[(size_t) i], zonaCurva (caja (t, k)), zoom, m.position, m.mods, pasoNormal())) { if (! m.mods.isPopupMenu()) { modo = punto; filaCurva = t; } repaint(); return; } if (m.mods.isPopupMenu()) { menu (redondear (beat (m.position.x), pasoNormal())); return; } original = k; modo = caja (t, k).getRight() - m.position.x < 9 ? estirar : mover; juntos.clear(); if (modo == mover && varios.size() > 1) for (auto& u : elegidos()) juntos.push_back ({ u, u.first->clips[(size_t) u.second].inicio }); ancla = beat (m.position.x); repaint();
    }
    void mouseDrag (const juce::MouseEvent& m) override
    {
        if (modo == regla) { if (std::abs (m.getDistanceFromDragStartX()) < 5) return; double a = redondear (ancla, cp()), z = redondear (beat (m.position.x), cp()); if (a > z) std::swap (a, z); if (z - a >= 1) { e.cambiar ([&] { e.c.bucle = true; e.c.bucleDesde = a; e.c.bucleHasta = z; }, false); arrastroRegla = true; } return; }
        if (modo == punto) { if (sel.pista == nullptr || sel.clip < 0 || sel.clip >= (int) sel.pista->clips.size()) return; auto& k = sel.pista->clips[(size_t) sel.clip]; curva.mover (k, zonaCurva (caja (filaCurva, k)), zoom, m.position, m.mods.isAltDown(), pasoNormal()); e.aviso = Curva::texto (e, sel.pista, juce::jlimit (0.f, 1.f, (zonaCurva (caja (filaCurva, k)).getBottom() - m.position.y) / zonaCurva (caja (filaCurva, k)).getHeight())); repaint(); return; }
        if (modo == marco) { if (m.getDistanceFromDragStart() < 4) return; cuadro = juce::Rectangle<float> (m.mouseDownPosition, m.position).getIntersection (getLocalBounds().withTrimmedTop (kRegla).toFloat()); encerrar (cuadro); return; }
        if ((modo != mover && modo != estirar) || sel.pista == nullptr || sel.clip < 0 || std::abs (m.getDistanceFromDragStartX()) + std::abs (m.getDistanceFromDragStartY()) < 4 || e.congelada (sel.pista)) return; const double q = paso (m), d = beat (m.position.x) - ancla;
        if (modo == estirar) { const double max = original.audio != nullptr ? (original.audio->segundos() - original.salto) * e.c.tempo / 60.0 : kEterno, l = juce::jlimit (juce::jmin (juce::jmax (0.05, q), max), max, redondear (original.inicio + original.largo + d, q) - original.inicio); e.cambiar ([&] { sel.pista->clips[(size_t) sel.clip].largo = l; }, primera); }
        else if (juntos.size() > 1)
        {
            double menos = redondear (original.inicio + d, q) - original.inicio; for (auto& u : juntos) menos = juce::jmax (menos, -u.second); e.cambiar ([&] { for (auto& u : juntos) if (u.first.second < (int) u.first.first->clips.size()) u.first.first->clips[(size_t) u.first.second].inicio = u.second + menos; }, primera); revVarios = e.revision;
        }
        else
        {
            const int t = juce::jlimit (0, (int) e.c.pistas.size() - 1, (m.y - kRegla + arriba) / kAlto); auto otra = e.c.pistas[(size_t) t]; const double ini = juce::jmax (0.0, redondear (original.inicio + d, q));
            e.cambiar ([&] { auto& v = sel.pista->clips; if (otra != sel.pista && otra->audio == sel.pista->audio && otra->automatica == sel.pista->automatica && otra->congelada == nullptr) { auto k = v[(size_t) sel.clip]; v.erase (v.begin() + sel.clip); otra->clips.push_back (k); sel.pista = otra; sel.clip = (int) otra->clips.size() - 1; } sel.pista->clips[(size_t) sel.clip].inicio = ini; }, primera);
        }
        primera = false; repaint();
    }
    void mouseUp (const juce::MouseEvent& m) override { curva.soltar(); if (modo == regla && ! arrastroRegla) e.motor.saltar = redondear (beat (m.position.x), 1); if (modo == regla) { arrastroRegla = false; if (! e.motor.tocando) e.motor.posicion = redondear (ancla, 1); } if (! primera) sel.cambio(); if (modo == marco && ! varios.empty()) { sel.pista = varios.front().first; sel.clip = varios.front().second; sel.cambio(); } modo = nada; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { if (corte.x >= 0) { corte = { -1, 0 }; repaint(); } }
    void mouseDoubleClick (const juce::MouseEvent& m) override { int t, i; if (m.y < kRegla || tijera) return; const bool hay = buscar (m.getPosition(), t, i); if (t < 0) return; auto p = e.c.pistas[(size_t) t]; if (p->audio) return; if (! hay) nuevoClip (p, std::floor (beat (m.position.x) / cp()) * cp()); if (p->automatica) { if (sel.abrirCurva) sel.abrirCurva(); } else sel.abrirNotas(); }
    void nuevoClip (PistaPtr p, double en) { if (e.congelada (p)) return; Clip k; k.inicio = en; k.largo = 4 * cp(); for (auto& o : p->clips) if (o.inicio > en) k.largo = juce::jmin (k.largo, o.inicio - en); if (p->automatica) { const float v = p->destinos.empty() ? 0.5f : e.valorDe (p->destinos[0]); k.nombre = p->nombre; k.puntos = { { 0, v, 0 }, { k.largo, v, 0 } }; } e.cambiar ([&] { p->clips.push_back (k); }); sel.pista = p; sel.clip = (int) p->clips.size() - 1; sel.cambio(); }
    //==== Varios clips a la vez
    using Uno = std::pair<PistaPtr, int>; using Varios = std::vector<Uno>;
    bool marcado (const PistaPtr& p, int i) const { return revVarios == e.revision && std::find (varios.begin(), varios.end(), Uno { p, i }) != varios.end(); }
    void marcar (Varios v) { varios = std::move (v); revVarios = e.revision; repaint(); }
    // Los marcados, o el elegido si no hay varios. Si la cancion cambio por otro lado, la marca ya no vale
    Varios elegidos (bool congelados = false) { if (revVarios != e.revision) varios.clear(); auto v = varios; if (v.empty() && sel.pista != nullptr && sel.clip >= 0 && sel.clip < (int) sel.pista->clips.size()) v.push_back ({ sel.pista, sel.clip }); if (! congelados) v.erase (std::remove_if (v.begin(), v.end(), [] (const Uno& u) { return u.first->congelada != nullptr; }), v.end()); return v; }
    void encerrar (juce::Rectangle<float> r) { Varios v; for (int t = 0; t < (int) e.c.pistas.size(); ++t) for (int i = 0; i < (int) e.c.pistas[(size_t) t]->clips.size(); ++i) if (caja (t, e.c.pistas[(size_t) t]->clips[(size_t) i]).intersects (r)) v.push_back ({ e.c.pistas[(size_t) t], i }); marcar (std::move (v)); }
    void marcarTodo() { Varios v; for (auto& p : e.c.pistas) for (int i = 0; i < (int) p->clips.size(); ++i) v.push_back ({ p, i }); marcar (std::move (v)); }
    void ponerJuntos (const std::vector<std::pair<PistaPtr, Clip>>& l) { Varios v; e.cambiar ([&] { for (auto& x_ : l) { x_.first->clips.push_back (x_.second); v.push_back ({ x_.first, (int) x_.first->clips.size() - 1 }); } }); sel.pista = v.front().first; sel.clip = v.front().second; sel.cambio(); marcar (std::move (v)); }
    double puntoCorte (const juce::MouseEvent& m, const Clip& k) const { const double b = beat (m.position.x), r = redondear (b, paso (m)); return r > k.inicio + 0.05 && r < k.inicio + k.largo - 0.05 ? r : b; }
    void duplicar()
    {
        if (const auto v = elegidos(); v.size() > 1) { double a = 1e9, z = 0; for (auto& u : v) { const auto& k = u.first->clips[(size_t) u.second]; a = juce::jmin (a, k.inicio); z = juce::jmax (z, k.inicio + k.largo); } const double salto = std::ceil ((z - a) / cp() - 1e-6) * cp(); std::vector<std::pair<PistaPtr, Clip>> l; for (auto& u : v) { l.push_back ({ u.first, u.first->clips[(size_t) u.second] }); l.back().second.inicio += salto; } ponerJuntos (l); return; }
        if (sel.pista == nullptr || sel.clip < 0 || e.congelada (sel.pista)) return; auto k = sel.pista->clips[(size_t) sel.clip]; k.inicio += k.audio != nullptr ? std::ceil (k.largo) : k.largo; e.cambiar ([&] { sel.pista->clips.push_back (k); }); sel.clip = (int) sel.pista->clips.size() - 1; sel.cambio();
    }
    //==== Cortar, copiar y pegar
    static int tipoDe (const Pista& p) { return p.audio ? 1 : p.automatica ? 2 : 0; }
    bool copiar() { const auto v = elegidos (true); copias.clear(); if (v.size() > 1) for (auto& u : v) copias.push_back ({ u.first, u.first->clips[(size_t) u.second] }); if (v.empty()) { e.aviso = tx ("Elige primero un clip de la canción."); return false; } copia = v[0].first->clips[(size_t) v[0].second]; tipoCopia = tipoDe (*v[0].first); e.aviso = tx ("Copiado. Ctrl+V lo pega en la línea de reproducción."); return true; }
    void cortarClip() { if (sel.pista != nullptr && e.congelada (sel.pista)) return; if (copiar()) borrar(); }
    // Va a la pista dada, o a la primera donde quepa ese tipo de clip. Si ahi ya empieza otro, se pone detras
    void pegar (PistaPtr p, double en)
    {
        if (tipoCopia < 0) { e.aviso = tx ("Copia primero un clip."); return; }
        if (! copias.empty()) { double a = 1e9; for (auto& x_ : copias) a = juce::jmin (a, x_.second.inicio); std::vector<std::pair<PistaPtr, Clip>> l; for (auto& x_ : copias) if (x_.first->congelada == nullptr && std::find (e.c.pistas.begin(), e.c.pistas.end(), x_.first) != e.c.pistas.end()) { l.push_back (x_); l.back().second.inicio += juce::jmax (0.0, en) - a; } if (l.empty()) e.aviso = tx ("No hay ninguna pista para ese clip."); else ponerJuntos (l); return; } // cada uno en su pista
        if (p == nullptr || tipoDe (*p) != tipoCopia) { p = nullptr; for (auto& x_ : e.c.pistas) if (p == nullptr && tipoDe (*x_) == tipoCopia && x_->congelada == nullptr) p = x_; } if (p == nullptr && tipoCopia == 1) p = e.nuevaPista ({}); if (p == nullptr) { e.aviso = tx ("No hay ninguna pista para ese clip."); return; } if (e.congelada (p)) return;
        auto k = copia; k.inicio = juce::jmax (0.0, en); for (bool otra = true; otra;) { otra = false; for (auto& o : p->clips) if (std::abs (o.inicio - k.inicio) < 0.01) { k.inicio = o.inicio + juce::jmax (0.05, o.largo); otra = true; } } e.cambiar ([&] { p->clips.push_back (k); }); sel.pista = p; sel.clip = (int) p->clips.size() - 1; sel.cambio(); repaint();
    }
    void pegarEnLinea() { pegar (sel.pista, redondear (juce::jmax (0.0, e.motor.posicion.load()), pasoNormal())); }
    double final_() const { double f = e.c.bucle ? e.c.bucleHasta : 0; for (auto& p : e.c.pistas) for (auto& k : p->clips) f = juce::jmax (f, k.inicio + k.largo); return f; }
    void acercar (double cuanto, float px = -1) { if (px < 0) px = (float) getWidth() * 0.5f; const double b = beat (px); zoom = juce::jlimit (2.5, 200.0, zoom * juce::jlimit (0.2, 5.0, cuanto)); desde = juce::jmax (0.0, b - px / zoom); repaint(); } // lo que hay bajo px no se mueve
    void asomar (double b) { if (x (b) < 0 || x (b) > (float) getWidth() - 20) { desde = juce::jmax (0.0, b - 2); repaint(); } }
    void verTodo() { zoom = juce::jlimit (2.5, 80.0, (getWidth() - 30) / juce::jmax (4 * cp(), final_())); desde = 0; arriba = 0; if (alMover) alMover(); repaint(); }
    // Clic derecho donde no hay ningun clip
    juce::PopupMenu menuVacio (PistaPtr p, double en)
    {
        const double b = std::floor (en / cp() + 1e-6) * cp(), fino = std::floor (en / pasoNormal() + 1e-6) * pasoNormal(); juce::PopupMenu m, inst, fx, autom; m.addItem (tx ("Pegar aquí   (Ctrl+V)"), tipoCopia >= 0, false, [this, p, fino] { pegar (p, fino); }); if (p != nullptr && ! p->audio) m.addItem (p->automatica ? tx ("Curva nueva aquí") : tx ("Clip de notas nuevo aquí"), p->congelada == nullptr, false, [this, p, b] { nuevoClip (p, b); if (p->automatica) { if (sel.abrirCurva) sel.abrirCurva(); } else if (sel.abrirNotas) sel.abrirNotas(); }); m.addSeparator();
        const bool aqui = p != nullptr && ! p->audio && ! p->automatica && p->congelada == nullptr && p->instrumentos.empty(); llenarPlugins (inst, e, false, [this, p, aqui, b] (String id) { if (aqui) { if (e.sumarUnidad (p->instrumentos, id)) { if (p->clips.empty()) e.clipInicial (p, b); sel.llega (p, true); } } else if (auto q = e.nuevaPista (id)) { if (q->clips.empty()) e.clipInicial (q, b); sel.llega (q, true); } }); m.addSubMenu (aqui ? tx ("Poner un instrumento en esta pista") : tx ("Pista nueva con un instrumento"), inst);
        if (p != nullptr && ! p->automatica && p->congelada == nullptr) { llenarPlugins (fx, e, true, [this, p] (String id) { if (e.sumarUnidad (p->efectos, id)) sel.llega (p, false); }); m.addSubMenu (tx ("Añadir un efecto a esta pista"), fx); } m.addItem ("Pegar la pista copiada", e.pistaCopiada != nullptr, false, [this, p] { if (auto n = e.pegarPista (p)) { sel.pista = n; sel.clip = n->clips.empty() ? -1 : 0; sel.cambio(); } }); m.addItem ("Cargar un audio...", [this, p, fino] { if (alCargar) alCargar (p, fino); }); automatizar::llenar (autom, e, [this] (Destino d) { sel.pista = e.nuevaAutomatizacion (d); sel.clip = 0; sel.cambio(); }); m.addSubMenu (tx ("Automatizar"), autom); m.addSeparator();
        m.addItem (tx ("Play desde aquí"), ! e.motor.sigueDaw, false, [this, fino] { e.motor.posicion = fino; e.motor.saltar = fino; e.motor.tocando = true; }); m.addItem (tx ("Repetir en bucle este compás"), [this, b] { e.cambiar ([&] { e.c.bucle = true; e.c.bucleDesde = b; e.c.bucleHasta = b + cp(); }, false); }); m.addSeparator(); m.addItem ("Acercar", [this] { acercar (1.5); }); m.addItem ("Alejar", [this] { acercar (1 / 1.5); }); m.addItem (tx ("Ver toda la canción"), [this] { verTodo(); }); return m;
    }
    void borrar() { auto v = elegidos(); if (v.empty()) { if (sel.pista != nullptr) e.congelada (sel.pista); return; } std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.second > b.second; }); /* del ultimo al primero, para que los numeros sigan valiendo */ e.cambiar ([&] { for (auto& u : v) u.first->clips.erase (u.first->clips.begin() + u.second); }); varios.clear(); sel.clip = -1; sel.cambio(); }
    void cortar (double en)
    {
        if (sel.pista == nullptr || sel.clip < 0 || e.congelada (sel.pista)) return; auto a = sel.pista->clips[(size_t) sel.clip], b = a; const double d = en - a.inicio; if (d < 0.05 || d > a.largo - 0.05) { e.aviso = tx ("Ahí no se puede partir: el corte tiene que caer dentro del clip."); return; }
        a.largo = d; b.inicio = en; b.largo -= d; b.salto += d * 60.0 / e.c.tempo; a.notas.clear(); b.notas.clear(); if (! a.puntos.empty()) { const float v = valorEn (a.puntos, d); std::vector<Punto> i, z { { 0, v, 0 } }; for (auto x_ : a.puntos) if (x_.t < d) i.push_back (x_); else { x_.t -= d; z.push_back (x_); } i.push_back ({ d, v, 0 }); a.puntos = i; b.puntos = z; } for (auto n : sel.pista->clips[(size_t) sel.clip].notas) { if (n.inicio < d) { auto m = n; m.largo = juce::jmin (m.largo, d - m.inicio); a.notas.push_back (m); if (n.inicio + n.largo > d + 0.01) { n.largo -= d - n.inicio; n.inicio = 0; b.notas.push_back (n); } } else { n.inicio -= d; b.notas.push_back (n); } } separarArpegios (a.notas, 0); separarArpegios (b.notas, -d);
        e.cambiar ([&] { sel.pista->clips[(size_t) sel.clip] = a; sel.pista->clips.push_back (b); }); sel.cambio();
    }
    void menu (double aqui)
    {
        juce::PopupMenu m; const bool au = sel.pista->clips[(size_t) sel.clip].audio != nullptr; const bool cur = sel.pista->automatica; if (cur) { m.addItem ("Editar en grande", [this] { if (sel.abrirCurva) sel.abrirCurva(); }); juce::PopupMenu f; Curva::formas (f, e, sel.pista, sel.clip); m.addSubMenu ("Poner una forma", f); } else if (! au) m.addItem ("Editar notas", [this] { sel.abrirNotas(); }); m.addSeparator(); m.addItem ("Cortar   (Ctrl+X)", [this] { cortarClip(); }); m.addItem ("Copiar   (Ctrl+C)", [this] { copiar(); }); m.addItem (tx ("Pegar en la línea   (Ctrl+V)"), tipoCopia >= 0, false, [this] { pegarEnLinea(); }); m.addItem ("Duplicar   (Ctrl+D)", [this] { duplicar(); }); m.addItem (tx ("Partir aquí"), [this, aqui] { cortar (aqui); }); m.addItem (tx ("Partir en la línea"), [this] { cortar (e.motor.posicion.load()); });
        if (au) { juce::PopupMenu v; for (int d : { -12, -6, -3, 0, 3, 6 }) v.addItem (String (d) + " dB", [this, d] { if (! e.congelada (sel.pista)) e.cambiar ([&] { sel.pista->clips[(size_t) sel.clip].ganancia = juce::Decibels::decibelsToGain ((float) d); }); }); m.addSubMenu ("Volumen del sample", v); m.addItem ("Trocear con Dioniso", [this] { if (sel.pista == nullptr || sel.clip < 0 || sel.clip >= (int) sel.pista->clips.size()) return; const auto k = sel.pista->clips[(size_t) sel.clip]; if (k.audio == nullptr) return; const auto antes = sel.pista; if (auto p = e.trocear (k.audio->archivo, k.inicio)) { antes->mandos->mudo = true; e.aviso = tx ("El audio original queda callado y sus trozos suenan en una pista nueva."); sel.pista = p; sel.clip = 0; } sel.cambio(); }); } m.addSeparator(); m.addItem ("Borrar  (Supr)", [this] { borrar(); }); m.showMenuAsync ({});
    }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress ('a', juce::ModifierKeys::commandModifier, 0)) { marcarTodo(); return true; } if (k == juce::KeyPress::escapeKey && ! varios.empty()) { varios.clear(); repaint(); return true; } if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { borrar(); return true; } const auto ctrl = juce::ModifierKeys::commandModifier; if (k == juce::KeyPress ('d', ctrl, 0)) { duplicar(); return true; } if (k == juce::KeyPress ('x', ctrl, 0)) { cortarClip(); return true; } if (k == juce::KeyPress ('c', ctrl, 0)) { copiar(); return true; } if (k == juce::KeyPress ('v', ctrl, 0)) { pegarEnLinea(); return true; } return false; }
    void mouseWheelMove (const juce::MouseEvent& m, const juce::MouseWheelDetails& w) override
    {
        if (m.mods.isCommandDown() || m.position.y < (float) kRegla) acercar (1 + w.deltaY, juce::jmax (0.f, m.position.x));
        else if (m.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY)) desde = juce::jmax (0.0, desde - (w.deltaX + w.deltaY) * 220 / zoom); else { arriba = juce::jlimit (0, juce::jmax (0, (int) e.c.pistas.size() * kAlto + kRegla - getHeight()), arriba - (int) (w.deltaY * 160)); if (alMover) alMover(); } repaint();
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& s : f) if (s.endsWithIgnoreCase (".wav") || s.endsWithIgnoreCase (".mp3") || s.endsWithIgnoreCase (".flac") || s.endsWithIgnoreCase (".ogg") || s.endsWithIgnoreCase (".aif") || s.endsWithIgnoreCase (".aiff") || esMidi (s)) return true; return false; }
    void filesDropped (const juce::StringArray& f, int px, int y) override { const int t = (y - kRegla + arriba) / kAlto; PistaPtr p = t >= 0 && t < (int) e.c.pistas.size() ? e.c.pistas[(size_t) t] : nullptr; encimaDe = -1; for (auto& s : f) if (esMidi (s)) { const double en = std::floor (beat ((float) px) / cp()) * cp(); if (p != nullptr && ! p->audio && ! p->automatica && ! p->instrumentos.empty()) { if (e.ponerMidiEn (juce::File (s), p, en)) { sel.pista = p; sel.clip = (int) p->clips.size() - 1; } } else alMidi (juce::File (s), en); } else ponerAudio (juce::File (s), p, px); sel.cambio(); }
    void ponerAudio (const juce::File& f, PistaPtr p, int px) { if (e.ponerSample (f, p, redondear (beat ((float) px), pasoNormal()))) if (p == nullptr || ! p->audio) p = e.c.pistas.back(); if (p != nullptr && p->audio && ! p->clips.empty()) { sel.pista = p; sel.clip = (int) p->clips.size() - 1; } }
    void fileDragMove (const juce::StringArray&, int, int y) override { marcarFila (y); } void fileDragExit (const juce::StringArray&) override { encimaDe = -1; repaint(); }
    void marcarFila (int y) { const int t = (y - kRegla + arriba) / kAlto, n = y >= kRegla && t < (int) e.c.pistas.size() ? t : -1; if (n != encimaDe) { encimaDe = n; repaint(); } }
    // Desde el explorador: instrumentos, efectos y audios
    bool isInterestedInDragSource (const SourceDetails& d) override { const auto s = d.description.toString(); return s.startsWith ("inst:") || s.startsWith ("fx:") || s.startsWith ("audio:") || s.startsWith ("clip:"); }
    // Un instrumento va a la pista vacia que tenga debajo; en cualquier otro sitio crea la suya
    PistaPtr pistaPara (const String& s, int y) const { const int t = (y - kRegla + arriba) / kAlto; if (y < kRegla || t < 0 || t >= (int) e.c.pistas.size()) return nullptr; auto p = e.c.pistas[(size_t) t]; if (s.startsWith ("audio:")) return p; if (p->automatica || p->congelada != nullptr) return nullptr; if (s.startsWith ("inst:") && (p->audio || ! p->instrumentos.empty())) return nullptr; if (s.startsWith ("clip:") && p->audio) return nullptr; return p; }
    void itemDragMove (const SourceDetails& d) override
    {
        const auto s = d.description.toString(); const auto p = pistaPara (s, d.localPosition.y); const String antes = alSoltar; alSoltar = p != nullptr ? String() : s.startsWith ("inst:") ? "Pista nueva con " + e.producto (s.substring (5)).nombre : s.startsWith ("fx:") ? tx ("Lleva el efecto hasta una pista") : String();
        if (p != nullptr || s.startsWith ("audio:")) marcarFila (d.localPosition.y); else if (encimaDe >= 0) { encimaDe = -1; repaint(); } if (antes != alSoltar) repaint();
    }
    void itemDragExit (const SourceDetails&) override { encimaDe = -1; alSoltar = {}; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        encimaDe = -1; alSoltar = {}; repaint(); const auto s = d.description.toString(); auto p = pistaPara (s, d.localPosition.y); const double en = std::floor (beat ((float) d.localPosition.x) / cp() + 1e-6) * cp(); const auto id = s.fromFirstOccurrenceOf (":", false, false);
        if (s.startsWith ("audio:")) { if (juce::File::isAbsolutePath (id)) { if (esMidi (id)) filesDropped ({ id }, d.localPosition.x, d.localPosition.y); else ponerAudio (juce::File (id), p, d.localPosition.x); } sel.cambio(); return; }
        if (s.startsWith ("clip:")) // las notas del piano roll, copiadas donde se sueltan
        {
            auto de = sel.pista; if (de == nullptr || sel.clip < 0 || sel.clip >= (int) de->clips.size()) return; auto k = de->clips[(size_t) sel.clip]; if (p == nullptr) p = de; if (k.audio != nullptr || e.congelada (p)) return; k.inicio = en; e.cambiar ([&] { p->clips.push_back (k); }); sel.pista = p; sel.clip = (int) p->clips.size() - 1; sel.cambio(); return;
        }
        if (p != nullptr && s.startsWith ("inst:")) { if (e.sumarUnidad (p->instrumentos, id)) { if (p->clips.empty()) e.clipInicial (p, en); sel.llega (p, true); } return; }
        if (p != nullptr) { Cabecera::soltar (e, sel, p, s, this); return; }
        if (s.startsWith ("inst:")) { if (auto q = e.nuevaPista (id)) { if (q->clips.empty()) e.clipInicial (q, en); else q->clips[0].inicio = en; e.cambiar ([] {}, false); sel.llega (q, true); } else sel.cambio(); } else e.aviso = tx ("Suelta el efecto encima de una pista o de un canal de la mixer.");
    }
    static bool esMidi (const String& s) { return s.endsWithIgnoreCase (".mid") || s.endsWithIgnoreCase (".midi"); }
    std::function<void()> alMover; std::function<void (juce::File, double)> alMidi; std::function<void (PistaPtr, double)> alCargar; int tipoCopia = -1;
private:
    enum Modo { nada, mover, estirar, regla, punto, marco }; Estudio& e; Seleccion& sel; Curva curva; int filaCurva = 0, encimaDe = -1; String alSoltar; Modo modo = nada; Clip original, copia; double ancla = 0; bool primera = true, arrastroRegla = false; Varios varios; int revVarios = -1; std::vector<std::pair<Uno, double>> juntos; std::vector<std::pair<PistaPtr, Clip>> copias; juce::Rectangle<float> cuadro; juce::Point<float> corte { -1, 0 };
};

class VistaCancion : public juce::Component, private juce::ScrollBar::Listener // Cabeceras + lineas
{
public:
    VistaCancion (Estudio& x, Seleccion& s) : lineas (x, s), e (x), sel (s) { addAndMakeVisible (lineas); addAndMakeVisible (marco); for (auto* b : { &lados, &alto }) { b->setAutoHide (false); b->setColour (juce::ScrollBar::thumbColourId, col::tenue); b->addListener (this); addAndMakeVisible (b); } lineas.alCargar = [this] (PistaPtr p, double en) { cargar (p, en); }; lineas.alMover = [this] { colocar(); }; lineas.alMidi = [this] (juce::File f, double b) { abrirMidi (f, b); }; pista.setTooltip (tx ("Añade un instrumento, un ritmo o un sample")); pista.onClick = [this] { menu(); }; addAndMakeVisible (pista);
        ajuste.addItem ("Ajuste: auto", 1); for (int i = 0; i < (int) divisiones().size(); ++i) ajuste.addItem (divisiones()[(size_t) i].nombre, i + 2); ajuste.addItem (tx ("Compás"), 100); ajuste.setSelectedId (1, juce::dontSendNotification); ajuste.setTooltip (tx ("A qué división se pegan los clips al moverlos. Con Alt se mueven casi libres")); ajuste.onChange = [this] { const int i = ajuste.getSelectedId(); lineas.rejilla = i == 1 ? 0 : i == 100 ? e.c.compas.negras() : divisiones()[(size_t) (i - 2)].negras; if (lineas.rejilla > 0 && lineas.rejilla * lineas.zoom < 8) lineas.acercar (8 / (lineas.rejilla * lineas.zoom)); /* que se vean al elegirlas */ lineas.repaint(); }; addAndMakeVisible (ajuste);
        auto pon = [this] (Boton& b, const char* ayuda, std::function<void()> f) { b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); }; pon (iman, "Imán: los clips se pegan a las divisiones. Apágalo para moverlos libres", [this] { lineas.iman = ! lineas.iman; iman.setToggleState (lineas.iman, juce::dontSendNotification); }); iman.setToggleState (true, juce::dontSendNotification); pon (tijera, "Tijera: haz clic en un clip para partirlo justo ahí", [this] { lineas.tijera = ! lineas.tijera; tijera.setToggleState (lineas.tijera, juce::dontSendNotification); lineas.repaint(); });
        pon (lejos, "Alejar. También con Ctrl + rueda, o con la rueda sobre los números", [this] { lineas.acercar (1 / 1.25); }); pon (cerca, "Acercar. También con Ctrl + rueda, o con la rueda sobre los números", [this] { lineas.acercar (1.25); }); for (auto* b : { &lejos, &cerca }) b->setRepeatSpeed (350, 90);
    }
    void reconstruir() { bool igual = cabeceras.size() == (int) e.c.pistas.size(); for (int i = 0; igual && i < cabeceras.size(); ++i) igual = cabeceras[i]->pista == e.c.pistas[(size_t) i]; if (! igual) { cabeceras.clear(); for (auto& p : e.c.pistas) marco.addAndMakeVisible (cabeceras.add (new Cabecera (e, sel, p))); } colocar(); }
    static constexpr int kBarra = 14;
    // Las barras siguen a la vista, venga el movimiento de donde venga. Siempre queda sitio de sobra por delante
    void barras()
    {
        const double cabe = lineas.getWidth() / lineas.zoom, todo = juce::jmax (lineas.final_() + 8 * lineas.cp(), lineas.desde + cabe, 32 * lineas.cp()); if (! lados.isMouseButtonDown()) lados.setRangeLimits (0, todo, juce::dontSendNotification); lados.setCurrentRange (lineas.desde, juce::jmin (cabe, todo), juce::dontSendNotification);
        const int ve = juce::jmax (1, lineas.getHeight() - Lineas::kRegla), hay = (int) e.c.pistas.size() * Lineas::kAlto; alto.setRangeLimits (0, juce::jmax (ve, hay), juce::dontSendNotification); alto.setCurrentRange (lineas.arriba, ve, juce::dontSendNotification);
    }
    void scrollBarMoved (juce::ScrollBar* b, double v) override { if (b == &lados) lineas.desde = juce::jmax (0.0, v); else { lineas.arriba = juce::jmax (0, juce::roundToInt (v)); colocar(); } lineas.repaint(); }
    void cargar (PistaPtr p, double en) { selector = std::make_unique<juce::FileChooser> ("Elige un audio", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, p, en] (const juce::FileChooser& c) { if (! c.getResult().existsAsFile()) return; const bool suya = p != nullptr && p->audio; if (e.ponerSample (c.getResult(), suya ? p : nullptr, en)) { sel.pista = suya ? p : e.c.pistas.back(); sel.clip = (int) sel.pista->clips.size() - 1; } sel.cambio(); }); }
    void latir() { barras(); const double ahora = e.motor.posicion.load(); const bool quieto = ! e.motor.tocando && ! e.motor.sigueDaw && ahora == vista; vista = ahora; for (auto* c : cabeceras) c->refrescar(); if (e.motor.tocando || e.motor.sigueDaw) { const float x = lineas.x (e.motor.posicion.load()); if (x > (float) lineas.getWidth() - 20 || x < 0) lineas.desde = juce::jmax (0.0, e.motor.posicion.load() - 2); } if (! quieto) lineas.repaint(); }
    void colocar() { for (int i = 0; i < cabeceras.size(); ++i) cabeceras[i]->setBounds (0, i * Lineas::kAlto - lineas.arriba, Lineas::kIzq, Lineas::kAlto); }
    void menu()
    {
        juce::PopupMenu m; m.addSectionHeader ("Instrumentos"); String grupo; for (auto& p : e.todos()) if (! p.efecto) { if (const String g = ! p.propio ? "" : p.delPc() ? "Instalados en tu PC" : "De tu carpeta"; g != grupo) { grupo = g; m.addSectionHeader (g); } const bool hay = e.cargador.disponible (p); m.addItem (hay ? p.nombre : p.nombre + "  (descargar)", [this, id = p.id, hay] { if (! hay) { if (irAPlugins) irAPlugins(); return; } if (auto t = e.nuevaPista (id)) sel.llega (t, true); else sel.cambio(); }); }
        m.addSectionHeader ("Audio"); m.addItem ("Cargar un sample", [this] { selector = std::make_unique<juce::FileChooser> ("Elige un sample", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { e.ponerSample (c.getResult(), sel.pista, std::floor (e.motor.posicion.load())); sel.cambio(); } }); });
        if (e.carpeta != nullptr) // cada subcarpeta de Audios, en su propio menu
        {
            juce::PopupMenu todo; const auto base = propios::raiz().getChildFile ("Audios"); std::map<String, juce::PopupMenu> sub; auto pon = [this] (juce::PopupMenu& x, const juce::File& f) { x.addItem (f.getFileName(), [this, f] { e.ponerSample (f, sel.pista, std::floor (juce::jmax (0.0, e.motor.posicion.load()))); sel.cambio(); }); };
            for (auto& f : e.carpeta->audios) { const auto d = f.getParentDirectory(); if (d == base) pon (todo, f); else pon (sub[d.getRelativePathFrom (base)], f); } for (auto& x : sub) todo.addSubMenu (x.first, x.second); if (e.carpeta->audios.isEmpty()) todo.addItem (tx ("Está vacía. Pon ahí tus audios"), false, false, [] {}); todo.addSeparator(); todo.addItem ("Abrir la carpeta Audios", [base] { base.startAsProcess(); }); m.addSubMenu ("De tu carpeta Audios", todo);
        }
        m.addItem (tx ("Grabar voz o un instrumento"), [this] { sel.grabar (nullptr); }); m.addItem ("Abrir un archivo MIDI", [this] { selector = std::make_unique<juce::FileChooser> ("Elige un archivo MIDI", juce::File(), "*.mid;*.midi"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) abrirMidi (c.getResult(), 0); }); });
        juce::PopupMenu autom; automatizar::llenar (autom, e, [this] (Destino d) { sel.pista = e.nuevaAutomatizacion (d); sel.clip = 0; sel.cambio(); }); m.addSubMenu (tx ("Automatización"), autom);
        m.addItem (tx ("Pista de audio vacía"), [this] { sel.pista = e.nuevaPista ({}); sel.clip = -1; sel.cambio(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (pista));
    }
    // Las notas de un MIDI no traen sonido: se pregunta con que instrumento suenan
    void abrirMidi (const juce::File& f, double beat)
    {
        juce::PopupMenu m; m.addSectionHeader (tx ("¿Con qué instrumento suena?")); int n = 0; for (auto& p : e.todos()) if (! p.efecto && p.id != "hefesto" && e.cargador.disponible (p)) { ++n; m.addItem (p.nombre, [this, f, beat, id = p.id] { if (e.ponerMidi (f, id, beat)) { sel.pista = e.c.pistas.back(); sel.clip = 0; } sel.cambio(); }); }
        if (n == 0) { e.aviso = tx ("Descarga primero un instrumento en la pestaña Plugins para que suenen las notas."); if (irAPlugins) irAPlugins(); return; } m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (pista));
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::fondo); }
    void resized() override { { int x = 4; auto pon = [&] (juce::Component& c, int w) { c.setBounds (x, 1, w, Lineas::kRegla - 3); x += w + 4; }; pon (pista, 68); pon (ajuste, 118); for (juce::Component* c : std::initializer_list<juce::Component*> { &iman, &tijera, &lejos, &cerca }) pon (*c, 26); } marco.setBounds (0, Lineas::kRegla, Lineas::kIzq, getHeight() - Lineas::kRegla); lineas.setBounds (Lineas::kIzq, 0, getWidth() - Lineas::kIzq - kBarra, getHeight() - kBarra); lados.setBounds (Lineas::kIzq, getHeight() - kBarra, getWidth() - Lineas::kIzq - kBarra, kBarra); alto.setBounds (getWidth() - kBarra, Lineas::kRegla, kBarra, getHeight() - Lineas::kRegla - kBarra); colocar(); barras(); }
    Lineas lineas; std::function<void()> irAPlugins; juce::ScrollBar& scrollBar (bool deLados) { return deLados ? lados : alto; }
private:
    Estudio& e; Seleccion& sel; juce::Component marco; juce::ScrollBar lados { false }, alto { true }; juce::OwnedArray<Cabecera> cabeceras; Boton pista { "+ Pista" }, lejos { "-" }, cerca { "+" }; Icono iman { false }, tijera { true }; juce::ComboBox ajuste; double vista = -1; std::unique_ptr<juce::FileChooser> selector;
};
}
