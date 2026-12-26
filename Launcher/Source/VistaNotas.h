#pragma once
#include "VistaCancion.h"

namespace olimpo
{
class Rollo : public juce::Component // Piano roll del clip elegido
{
public:
    Rollo (Estudio& x, Seleccion& s) : e (x), sel (s) { setWantsKeyboardFocus (true); }
    static constexpr int kTeclas = 74, kFuerza = 44, kRegla = 16; int fila = 13, abajo = 40; double zoom = 44, desde = 0, rejilla = 0.25, ultimo = 1; bool soloEscala = false; int sello = -1; std::set<int> elegidas;
    Clip* clip() const { return sel.pista != nullptr && ! sel.pista->audio && sel.clip >= 0 && sel.clip < (int) sel.pista->clips.size() ? &sel.pista->clips[(size_t) sel.clip] : nullptr; }
    int altoNotas() const { return getHeight() - kFuerza - kRegla; }
    float x (double b) const { return (float) kTeclas + (float) ((b - desde) * zoom); } double beat (float px) const { return desde + (px - (float) kTeclas) / zoom; }
    float y (int tono) const { return (float) (kRegla + altoNotas() - (tono - abajo + 1) * fila); } int tono (float py) const { return juce::jlimit (0, 127, abajo + (int) std::floor (((float) (kRegla + altoNotas()) - py) / (float) fila)); }
    juce::Rectangle<float> caja (const Nota& n) const { return { x (n.inicio), y (n.tono), juce::jmax (3.f, (float) (n.largo * zoom)), (float) fila }; }
    double ajustar (double b, bool abajo_ = false) const { return (abajo_ ? std::floor (b / rejilla + 1e-6) : std::round (b / rejilla)) * rejilla; }
    int maximo() const { return juce::jmax (0, 128 - altoNotas() / fila); }
    String nombreFila (int t) const
    {
        if (sel.pista != nullptr && sel.pista->soloRitmo()) { if (t >= hefesto::kNotaPatron && t < hefesto::kNotaPatron + 8) return tx ("Patrón ") + String::charToString ((juce::juce_wchar) ('A' + t - hefesto::kNotaPatron)); if (t >= hefesto::kNotaPad && t < hefesto::kNotaPad + 8) if (auto* h = dynamic_cast<hefesto::Procesador*> (sel.pista->instrumentos[0]->p.get())) return h->nombre (t - hefesto::kNotaPad); return {}; }
        return t % 12 == 0 || fila >= 15 ? notaConOctava (t) : String();
    }
    void centrar()
    {
        elegidas.clear(); desde = 0; auto* k = clip(); if (k == nullptr) return; int lo = 127, hi = 0; for (auto& n : k->notas) { lo = juce::jmin (lo, n.tono); hi = juce::jmax (hi, n.tono); } if (k->notas.empty()) lo = hi = sel.pista->soloRitmo() ? 60 : 60;
        const int filas = altoNotas() / fila; if (hi - lo >= filas - 1 && ! k->notas.empty()) { const Nota* una = &k->notas[0]; for (auto& n : k->notas) if (n.inicio < una->inicio) una = &n; lo = hi = una->tono; } /* si no caben todas, se ve la primera */ abajo = juce::jlimit (0, maximo(), (lo + hi) / 2 - filas / 2); zoom = juce::jlimit (12.0, 90.0, (getWidth() - kTeclas - 10) / juce::jmax (4.0, juce::jmin (32.0, k->largo)));
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); auto* k = clip(); const auto& esc = escala (e.c.escala); const bool ritmo = sel.pista != nullptr && sel.pista->soloRitmo(); const int piso = kRegla + altoNotas();
        if (k == nullptr) { rotulo (g, sel.pista == nullptr ? tx ("Añade una pista para escribir notas") : sel.pista->audio ? tx ("Las pistas de audio no tienen notas") : tx ("Haz doble clic en la pista para crear un clip"), getLocalBounds(), 16.f, col::tenue, true, juce::Justification::centred); return; }
        g.saveState(); g.reduceClipRegion (0, kRegla, getWidth(), altoNotas());
        for (int t = abajo; t < 128 && y (t) > (float) kRegla - (float) fila; ++t)
        {
            const bool negra = juce::MidiMessage::isMidiNoteBlack (t), dentro = ritmo || enEscala (t, e.c.raiz, esc), raiz = ! ritmo && t % 12 == e.c.raiz; const float py = y (t);
            g.setColour (raiz ? sel.pista->color.withAlpha (0.24f) : dentro ? col::panel.brighter (negra ? 0.03f : 0.09f) : col::fondo.darker (0.25f)); g.fillRect ((float) kTeclas, py, (float) getWidth(), (float) fila - 1.f);
            g.setColour (ritmo ? col::panel.brighter (0.1f) : negra ? col::tinta : col::crema); g.fillRect (0.f, py, (float) kTeclas - 2.f, (float) fila - 1.f); if (t == sonando) { g.setColour (sel.pista->color); g.fillRect (0.f, py, (float) kTeclas - 2.f, (float) fila - 1.f); }
            rotulo (g, nombreFila (t), { 4, (int) py, kTeclas - 8, fila - 1 }, 10.5f, ritmo || negra ? col::crema : col::tinta);
        }
        const int az = getWidth(); for (double b = std::floor (desde / rejilla) * rejilla; x (b) < (float) az; b += rejilla) { if (x (b) < (float) kTeclas) continue; const bool compas = std::abs (std::remainder (b, 4.0)) < 0.001, tiempo = std::abs (std::remainder (b, 1.0)) < 0.001; if (! tiempo && rejilla * zoom < 6) continue; g.setColour (col::tenue.withAlpha (compas ? 0.55f : tiempo ? 0.25f : 0.09f)); g.drawVerticalLine ((int) x (b), (float) kRegla, (float) piso); }
        g.reduceClipRegion (kTeclas, 0, getWidth(), getHeight()); const float fin = x (k->largo); g.setColour (col::fondo.withAlpha (0.65f)); g.fillRect (fin, (float) kRegla, juce::jmax (0.f, (float) getWidth() - fin), (float) altoNotas());
        for (int i = 0; i < (int) k->notas.size(); ++i) { const auto& n = k->notas[(size_t) i]; const auto r = caja (n).reduced (0.5f); const bool el = elegidas.count (i) > 0; g.setColour (sel.pista->color.withMultipliedBrightness (0.6f + 0.6f * n.vel)); g.fillRoundedRectangle (r, 3.f); g.setColour (el ? col::luz : col::fondo); g.drawRoundedRectangle (r, 3.f, el ? 2.f : 1.f); if (r.getWidth() > 34 && fila > 10 && ! ritmo) rotulo (g, notaConOctava (n.tono), r.toNearestInt().reduced (4, 0), 10.f, col::crema); }
        if (modo == marcar) { g.setColour (col::luz.withAlpha (0.2f)); g.fillRect (cuadro); g.setColour (col::luz); g.drawRect (cuadro, 1.f); }
        g.restoreState(); g.setColour (col::cremaOscura); g.fillRect (0, 0, getWidth(), kRegla); for (double b = std::floor (desde / 4) * 4; x (b) < (float) getWidth(); b += 4) if (x (b) >= (float) kTeclas) rotulo (g, String ((int) ((k->inicio + b) / 4) + 1), { (int) x (b) + 3, 0, 40, kRegla }, 11.f, col::tinta);
        g.setColour (col::panel); g.fillRect (0, piso, getWidth(), kFuerza); rotulo (g, "Fuerza", { 6, piso, kTeclas - 8, kFuerza }, 11.f, col::tenue); for (int i = 0; i < (int) k->notas.size(); ++i) { const auto& n = k->notas[(size_t) i]; const float px = x (n.inicio); if (px < (float) kTeclas) continue; const float h = n.vel * (float) (kFuerza - 8); g.setColour (elegidas.count (i) ? col::luz : sel.pista->color); g.fillRect (px, (float) (piso + kFuerza - 3) - h, 4.f, h); }
        const double p = e.motor.posicion.load() - k->inicio; if (p >= 0 && p <= k->largo && x (p) >= (float) kTeclas) { g.setColour (col::luz); g.fillRect (x (p) - 0.75f, 0.f, 1.5f, (float) getHeight()); }
        if (sel.pista->congelada != nullptr) { g.setColour (col::fondo.withAlpha (0.6f)); g.fillAll(); rotulo (g, "Pista congelada", getLocalBounds(), 18.f, col::crema, true, juce::Justification::centred); }
    }
    int buscar (juce::Point<float> p) const { auto* k = clip(); if (k == nullptr || p.x < (float) kTeclas || p.y < (float) kRegla || p.y > (float) (kRegla + altoNotas())) return -1; for (int i = (int) k->notas.size(); --i >= 0;) if (caja (k->notas[(size_t) i]).contains (p)) return i; return -1; }
    void mouseMove (const juce::MouseEvent& m) override { const int i = buscar (m.position); setMouseCursor (i >= 0 && caja (clip()->notas[(size_t) i]).getRight() - m.position.x < 7 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
    void escuchar (int t, float v = 0.8f) { callar(); if (t < 0 || t > 127) return; sonando = t; auto a = juce::MidiMessage::noteOn (1, t, v); a.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001); e.motor.teclado.addMessageToQueue (a); }
    void callar() { if (sonando < 0) return; auto a = juce::MidiMessage::noteOff (1, sonando); a.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001); e.motor.teclado.addMessageToQueue (a); sonando = -1; }
    void mouseDown (const juce::MouseEvent& m) override
    {
        grabKeyboardFocus(); modo = nada; primera = true; auto* k = clip(); if (k == nullptr) return; if (m.position.x < (float) kTeclas && m.position.y > (float) kRegla && m.position.y < (float) (kRegla + altoNotas())) { modo = teclas; escuchar (tono (m.position.y)); repaint(); return; }
        if (m.position.y < (float) kRegla) { e.motor.saltar = k->inicio + juce::jmax (0.0, ajustar (beat (m.position.x))); if (! e.motor.tocando) e.motor.posicion = k->inicio + juce::jmax (0.0, ajustar (beat (m.position.x))); return; } if (e.congelada (sel.pista)) return;
        if (m.position.y > (float) (kRegla + altoNotas())) { modo = fuerza; mouseDrag (m); return; }
        const int i = buscar (m.position); ancla = m.position; if (m.mods.isPopupMenu()) { if (i >= 0) { e.cambiar ([&] { k->notas.erase (k->notas.begin() + i); }); elegidas.clear(); } return; }
        if (i < 0 && (m.mods.isShiftDown() || m.mods.isCommandDown())) { modo = marcar; cuadro = {}; elegidas.clear(); return; }
        if (i < 0)
        {
            int t = tono (m.position.y); if (soloEscala && ! sel.pista->soloRitmo()) t = ajustarAEscala (t, e.c.raiz, escala (e.c.escala)); const double en = juce::jmax (0.0, ajustar (beat (m.position.x), true)); if (en >= k->largo) return; std::vector<int> n { 0 }; if (sello >= 0 && ! sel.pista->soloRitmo()) n = acordes()[(size_t) sello].notas;
            const double l = juce::jmin (sel.pista->soloRitmo() && t >= hefesto::kNotaPatron ? juce::jmax (4.0, ultimo) : ultimo, k->largo - en); elegidas.clear(); e.cambiar ([&] { for (int s : n) if (t + s < 128) { elegidas.insert ((int) k->notas.size()); k->notas.push_back ({ en, l, t + s, 0.8f }); } }); primera = false; modo = mover; agarrada = (int) k->notas.size() - (int) elegidas.size(); escuchar (t);
        }
        else { if (elegidas.count (i) == 0) { if (! m.mods.isCommandDown()) elegidas.clear(); elegidas.insert (i); } agarrada = i; modo = caja (k->notas[(size_t) i]).getRight() - m.position.x < 7 ? estirar : mover; escuchar (k->notas[(size_t) i].tono, k->notas[(size_t) i].vel); }
        originales = k->notas; repaint();
    }
    void mouseDrag (const juce::MouseEvent& m) override
    {
        auto* k = clip(); if (k == nullptr) return; if (modo == teclas) { if (tono (m.position.y) != sonando) escuchar (tono (m.position.y)); repaint(); return; }
        if (modo == marcar) { cuadro = { ancla, m.position }; elegidas.clear(); for (int i = 0; i < (int) k->notas.size(); ++i) if (caja (k->notas[(size_t) i]).intersects (cuadro)) elegidas.insert (i); repaint(); return; }
        if (modo == fuerza) { const float v = juce::jlimit (0.05f, 1.f, ((float) (getHeight() - 3) - m.position.y) / (float) (kFuerza - 8)); int c = -1; float d = 9; for (int i = 0; i < (int) k->notas.size(); ++i) if (const float q = std::abs (x (k->notas[(size_t) i].inicio) + 2 - m.position.x); q < d) { d = q; c = i; } if (c >= 0) { const double en = k->notas[(size_t) c].inicio; e.cambiar ([&] { for (int i = 0; i < (int) k->notas.size(); ++i) if (std::abs (k->notas[(size_t) i].inicio - en) < 0.001 && (elegidas.empty() || elegidas.count (i) || ! elegidas.count (c))) k->notas[(size_t) i].vel = v; }, primera); primera = false; } repaint(); return; }
        if ((modo != mover && modo != estirar) || agarrada >= (int) originales.size() || (primera && ancla.getDistanceFrom (m.position) < 3)) return; const auto& o = originales[(size_t) agarrada]; const double d = (m.position.x - ancla.x) / zoom;
        if (modo == estirar) { const double l = juce::jmax (rejilla, ajustar (o.inicio + o.largo + d) - o.inicio) - o.largo; e.cambiar ([&] { for (int i : elegidas) k->notas[(size_t) i].largo = juce::jmax (rejilla * 0.5, originales[(size_t) i].largo + l); }, primera); ultimo = o.largo + l; }
        else { const double dx = juce::jmax (ajustar (o.inicio + d), 0.0) - o.inicio; const int dy = tono (m.position.y) - tono (ancla.y); e.cambiar ([&] { for (int i : elegidas) { auto& n = k->notas[(size_t) i]; n = originales[(size_t) i]; n.inicio = juce::jlimit (0.0, juce::jmax (0.0, k->largo - 0.05), n.inicio + dx); n.tono = juce::jlimit (0, 127, n.tono + dy); if (soloEscala && dy != 0 && ! sel.pista->soloRitmo()) n.tono = ajustarAEscala (n.tono, e.c.raiz, escala (e.c.escala)); } }, primera); if (const int t = k->notas[(size_t) agarrada].tono; t != sonando) escuchar (t); }
        primera = false; repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { callar(); if (modo == mover && agarrada >= 0 && clip() != nullptr && agarrada < (int) clip()->notas.size()) ultimo = clip()->notas[(size_t) agarrada].largo; modo = nada; repaint(); }
    void mouseWheelMove (const juce::MouseEvent& m, const juce::MouseWheelDetails& w) override
    {
        if (m.mods.isCommandDown()) { const double b = beat (m.position.x); zoom = juce::jlimit (8.0, 300.0, zoom * (1 + w.deltaY)); desde = juce::jmax (0.0, b - (m.position.x - (float) kTeclas) / zoom); } else if (m.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY)) desde = juce::jmax (0.0, desde - (w.deltaX + w.deltaY) * 200 / zoom); else abajo = juce::jlimit (0, maximo(), abajo + (w.deltaY > 0 ? 3 : -3)); repaint();
    }
    void borrarElegidas() { auto* k = clip(); if (k == nullptr || elegidas.empty() || e.congelada (sel.pista)) return; e.cambiar ([&] { std::vector<Nota> n; for (int i = 0; i < (int) k->notas.size(); ++i) if (! elegidas.count (i)) n.push_back (k->notas[(size_t) i]); k->notas = n; }); elegidas.clear(); repaint(); }
    void todoAEscala() { auto* k = clip(); if (k == nullptr || sel.pista->soloRitmo() || e.congelada (sel.pista)) return; e.cambiar ([&] { for (auto& n : k->notas) n.tono = ajustarAEscala (n.tono, e.c.raiz, escala (e.c.escala)); }); repaint(); }
    void cuadrar() { auto* k = clip(); if (k == nullptr || e.congelada (sel.pista)) return; e.cambiar ([&] { for (int i = 0; i < (int) k->notas.size(); ++i) if (elegidas.empty() || elegidas.count (i)) k->notas[(size_t) i].inicio = juce::jmin (ajustar (k->notas[(size_t) i].inicio), juce::jmax (0.0, k->largo - rejilla)); }); repaint(); }
    bool keyPressed (const juce::KeyPress& t) override
    {
        auto* k = clip(); if (k == nullptr) return false; if (t == juce::KeyPress::deleteKey || t == juce::KeyPress::backspaceKey) { borrarElegidas(); return true; }
        if (t == juce::KeyPress ('a', juce::ModifierKeys::commandModifier, 0)) { for (int i = 0; i < (int) k->notas.size(); ++i) elegidas.insert (i); repaint(); return true; }
        if (t == juce::KeyPress ('c', juce::ModifierKeys::commandModifier, 0)) { copia.clear(); for (int i : elegidas) copia.push_back (k->notas[(size_t) i]); return true; }
        if (t == juce::KeyPress ('v', juce::ModifierKeys::commandModifier, 0)) { if (copia.empty() || e.congelada (sel.pista)) return true; double a = kEterno; for (auto& n : copia) a = juce::jmin (a, n.inicio); const double en = juce::jlimit (0.0, k->largo - 0.05, ajustar (e.motor.posicion.load() - k->inicio)); elegidas.clear(); e.cambiar ([&] { for (auto n : copia) { n.inicio += en - a; if (n.inicio < k->largo) { elegidas.insert ((int) k->notas.size()); k->notas.push_back (n); } } }); repaint(); return true; }
        const bool sube = t.getKeyCode() == juce::KeyPress::upKey, baja = t.getKeyCode() == juce::KeyPress::downKey; if ((sube || baja) && ! elegidas.empty() && ! e.congelada (sel.pista)) { const int d = (sube ? 1 : -1) * (t.getModifiers().isShiftDown() ? 12 : 1); e.cambiar ([&] { for (int i : elegidas) k->notas[(size_t) i].tono = juce::jlimit (0, 127, k->notas[(size_t) i].tono + d); }); repaint(); return true; } return false;
    }
private:
    enum Modo { nada, mover, estirar, marcar, fuerza, teclas }; Estudio& e; Seleccion& sel; Modo modo = nada; juce::Point<float> ancla; juce::Rectangle<float> cuadro; std::vector<Nota> originales, copia; int agarrada = 0, sonando = -1; bool primera = true;
};

class PanelNotas : public juce::Component
{
public:
    PanelNotas (Estudio& x, Seleccion& s) : rollo (x, s), e (x)
    {
        for (int i = 0; i < 12; ++i) raiz.addItem (nombreNota (i), i + 1); String grupo; for (int i = 0; i < (int) escalas().size(); ++i) { const auto& q = escalas()[(size_t) i]; if (tx (q.grupo) != grupo) cual.addSectionHeading (grupo = tx (q.grupo)); cual.addItem (tx (q.nombre), i + 1); }
        raiz.onChange = [this] { if (raiz.getSelectedId() - 1 != e.c.raiz) e.cambiar ([&] { e.c.raiz = raiz.getSelectedId() - 1; }, false); rollo.repaint(); }; cual.onChange = [this] { if (cual.getSelectedId() - 1 != e.c.escala) e.cambiar ([&] { e.c.escala = cual.getSelectedId() - 1; }, false); rollo.repaint(); };
        acorde.addItem ("Notas sueltas", 1); grupo = {}; for (int i = 0; i < (int) acordes().size(); ++i) { const auto& q = acordes()[(size_t) i]; if (tx (q.grupo) != grupo) acorde.addSectionHeading (grupo = tx (q.grupo)); acorde.addItem (tx (q.nombre) + (String (q.simbolo).isEmpty() ? "" : "  (" + tx (q.simbolo) + ")"), i + 2); } acorde.setSelectedId (1, juce::dontSendNotification); acorde.onChange = [this] { rollo.sello = acorde.getSelectedId() - 2; }; acorde.setTooltip (tx ("Elige un acorde y cada clic lo pondrá completo"));
        const char* n[] { "1/4", "1/8", "1/8 tresillo", "1/16", "1/16 tresillo", "1/32" }; static const double v[] { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 }; for (int i = 0; i < 6; ++i) paso.addItem (n[i], i + 1); paso.setSelectedId (4, juce::dontSendNotification); paso.onChange = [this] { rollo.rejilla = v[paso.getSelectedId() - 1]; rollo.repaint(); }; paso.setTooltip ("Rejilla");
        solo.setTooltip (tx ("Las notas nuevas caen siempre dentro de la escala")); solo.onClick = [this] { rollo.soloEscala = ! rollo.soloEscala; solo.setToggleState (rollo.soloEscala, juce::dontSendNotification); }; todo.onClick = [this] { rollo.todoAEscala(); }; todo.setTooltip ("Corrige las notas que se salen de la escala"); cuadra.onClick = [this] { rollo.cuadrar(); }; cuadra.setTooltip (tx ("Lleva el comienzo de las notas a la rejilla"));
        for (juce::Component* c : std::initializer_list<juce::Component*> { &raiz, &cual, &acorde, &paso, &solo, &todo, &cuadra, &rollo }) addAndMakeVisible (c); refrescar();
    }
    void refrescar() { raiz.setSelectedId (e.c.raiz + 1, juce::dontSendNotification); cual.setSelectedId (juce::jlimit (0, (int) escalas().size() - 1, e.c.escala) + 1, juce::dontSendNotification); rollo.repaint(); }
    void resized() override { auto r = getLocalBounds(); auto f = r.removeFromTop (30).reduced (8, 3); auto pon = [&] (juce::Component& c, int w) { c.setBounds (f.removeFromLeft (w)); f.removeFromLeft (6); }; pon (raiz, 70); pon (cual, 180); pon (solo, 130); pon (todo, 130); f.removeFromLeft (12); pon (acorde, 230); f.removeFromLeft (12); pon (paso, 120); pon (cuadra, 80); rollo.setBounds (r); }
    Rollo rollo;
private:
    Estudio& e; juce::ComboBox raiz, cual, acorde, paso; Boton solo { "Solo la escala" }, todo { "Corregir a escala" }, cuadra { "Cuadrar" };
};

class FilaUnidad : public juce::Component // Un instrumento o un efecto
{
public:
    FilaUnidad (Estudio& x, Seleccion& s, UnidadPtr q, bool inst, bool frio, std::function<void (int)> accion) : e (x), u (q), instrumento (inst)
    {
        abrir.setButtonText (u->falta() ? (frio ? "Congelado" : "No instalado") : "Abrir"); abrir.setEnabled (! u->falta()); abrir.onClick = [&s, q] { s.abrir (q); }; addAndMakeVisible (abrir); on.setClickingTogglesState (true); on.setToggleState (u->activa, juce::dontSendNotification); on.onClick = [this] { u->activa = on.getToggleState(); }; on.setTooltip ("Encender o apagar"); addAndMakeVisible (on); quitar.onClick = [accion] { accion (0); }; quitar.setTooltip ("Quitar"); quitar.setEnabled (! frio); addAndMakeVisible (quitar); subir.onClick = [accion] { accion (-1); }; subir.setTooltip ("Subir"); subir.setEnabled (! frio); if (! inst) addAndMakeVisible (subir);
        if (! inst) return; rango.setSliderStyle (juce::Slider::TwoValueHorizontal); rango.setRange (0, 127, 1); rango.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); rango.setMinAndMaxValues (u->bajo, u->alto, juce::dontSendNotification); rango.setTooltip (tx ("Notas que toca este instrumento")); rango.onValueChange = [this] { e.cambiar ([&] { u->bajo = (int) rango.getMinValue(); u->alto = (int) rango.getMaxValue(); }, false); repaint(); }; addAndMakeVisible (rango);
        auto barra = [this] (juce::Slider& c, double a, double z, double p, double v, const char* t) { c.setSliderStyle (juce::Slider::LinearBar); c.setRange (a, z, p); c.setValue (v, juce::dontSendNotification); c.setDoubleClickReturnValue (true, 0); c.setTooltip (tx (t)); c.setColour (juce::Slider::trackColourId, col::tenue.withAlpha (0.5f)); addAndMakeVisible (c); };
        barra (sube, -36, 36, 1, u->sube, "Subir o bajar en semitonos"); sube.textFromValueFunction = [] (double v) { return (v > 0 ? "+" : "") + String ((int) v) + " st"; }; sube.updateText(); sube.onValueChange = [this] { e.cambiar ([&] { u->sube = (int) sube.getValue(); }, false); }; barra (vol, -60, 6, 0.1, u->vol.load(), "Volumen del instrumento"); vol.setSkewFactorFromMidPoint (-12); vol.textFromValueFunction = [] (double v) { return String (v, 1) + " dB"; }; vol.updateText(); vol.onValueChange = [this] { u->vol = (float) vol.getValue(); };
        pan.poner (u->pan.load(), "Paneo del instrumento. Doble clic: centro"); pan.onValueChange = [this] { u->pan = (float) pan.getValue(); }; addAndMakeVisible (pan);
    }
    void paint (juce::Graphics& g) override { const auto r = getLocalBounds().reduced (0, 2); g.setColour (col::panel.brighter (0.1f)); g.fillRoundedRectangle (r.toFloat(), 5.f); rotulo (g, u->nombre, { 44, 2, instrumento ? 102 : 150, getHeight() - 4 }, 13.5f, col::crema, true); if (instrumento) rotulo (g, notaConOctava (u->bajo) + " a " + notaConOctava (u->alto), { getWidth() - 322, 2, 86, getHeight() - 4 }, 11.5f, col::cremaOscura); }
    void resized() override { auto r = getLocalBounds().reduced (6, 6); on.setBounds (r.removeFromLeft (30)); quitar.setBounds (r.removeFromRight (24)); r.removeFromRight (6); if (! instrumento) { subir.setBounds (r.removeFromRight (30)); r.removeFromRight (6); abrir.setBounds (r.removeFromRight (86)); return; } vol.setBounds (r.removeFromRight (76)); r.removeFromRight (6); pan.setBounds (r.removeFromRight (56)); r.removeFromRight (6); sube.setBounds (r.removeFromRight (52)); r.removeFromRight (94); r.removeFromLeft (112); abrir.setBounds (r.removeFromLeft (70)); r.removeFromLeft (6); rango.setBounds (r); }
private:
    Estudio& e; UnidadPtr u; bool instrumento; Boton abrir, on { "On" }, quitar { "x" }, subir { tx ("▲") }; juce::Slider rango, sube, vol; BarraPan pan;
};

class PanelPista : public juce::Component // Instrumentos, efectos de la pista y efectos generales
{
public:
    PanelPista (Estudio& x, Seleccion& s) : e (x), sel (s)
    {
        for (juce::Component* c : std::initializer_list<juce::Component*> { &masInst, &repartir, &juntos, &masEfecto, &masMaster }) addAndMakeVisible (c); masInst.onClick = [this] { menu (0, masInst); }; masEfecto.onClick = [this] { menu (1, masEfecto); }; masMaster.onClick = [this] { menu (2, masMaster); };
        repartir.setTooltip ("Da un trozo del teclado a cada instrumento"); repartir.onClick = [this] { if (sel.pista == nullptr) return; e.cambiar ([&] { auto& v = sel.pista->instrumentos; const int n = (int) v.size(); for (int i = 0; i < n; ++i) { v[(size_t) i]->bajo = i == 0 ? 0 : 36 + 60 * i / n; v[(size_t) i]->alto = i == n - 1 ? 127 : 35 + 60 * (i + 1) / n; } }, false); reconstruir(); }; juntos.setTooltip ("Todos los instrumentos suenan a la vez con cada nota"); juntos.onClick = [this] { if (sel.pista == nullptr) return; e.cambiar ([&] { for (auto& u : sel.pista->instrumentos) { u->bajo = 0; u->alto = 127; } }, false); reconstruir(); };
        for (int i = 0; i < 3; ++i) { vista[i].setViewedComponent (&lista[i], false); vista[i].setScrollBarsShown (true, false); addAndMakeVisible (vista[i]); }
    }
    ~PanelPista() override { for (auto& f : filas) f.clear(); }
    std::vector<UnidadPtr>* de (int q) { return q == 2 ? &e.c.master : sel.pista == nullptr ? nullptr : q == 0 ? &sel.pista->instrumentos : &sel.pista->efectos; }
    void reconstruir()
    {
        for (int q = 0; q < 3; ++q) { filas[q].clear(); if (auto* v = de (q)) for (auto& u : *v) { SafePointer<PanelPista> yo (this); auto accion = [this, q, u, yo] (int d) { juce::MessageManager::callAsync ([this, q, u, d, yo] { if (yo == nullptr) return; auto* l = de (q); if (l == nullptr) return; const auto i = std::find (l->begin(), l->end(), u); if (i == l->end()) return; e.cambiar ([&] { if (d == 0) l->erase (i); else if (i != l->begin()) std::iter_swap (i, i - 1); }, false); reconstruir(); }); }; lista[q].addAndMakeVisible (filas[q].add (new FilaUnidad (e, sel, u, q == 0, q < 2 && sel.pista->congelada != nullptr, accion))); } }
        const bool hay = sel.pista != nullptr && ! sel.pista->audio, frio = sel.pista != nullptr && sel.pista->congelada != nullptr; masInst.setEnabled (hay && ! frio); repartir.setEnabled (hay && sel.pista->instrumentos.size() > 1); juntos.setEnabled (repartir.isEnabled()); masEfecto.setEnabled (sel.pista != nullptr && ! frio); resized(); repaint();
    }
    void menu (int q, juce::Component& b)
    {
        juce::PopupMenu m; String grupo; for (auto& p : e.todos()) if (p.efecto == (q > 0)) { if (const String g = ! p.propio ? "" : p.delPc() ? "Instalados en tu PC" : "De tu carpeta"; g != grupo) { grupo = g; m.addSectionHeader (g); } const bool hay = e.cargador.disponible (p); m.addItem (hay ? p.nombre : p.nombre + "  (descargar)", [this, q, id = p.id, hay] { if (! hay) { if (irAPlugins) irAPlugins(); return; } auto u = e.nuevaUnidad (id); if (u->falta()) return; if (auto* h = dynamic_cast<hefesto::Procesador*> (u->p.get())) h->poner ("modo", 1); if (auto* v = de (q)) e.cambiar ([&] { v->push_back (u); }, false); reconstruir(); }); } m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (b));
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = zonas(); const String t[] { "Instrumentos", sel.pista == nullptr ? "Efectos de la pista" : "Efectos de " + sel.pista->nombre, tx ("Efectos de toda la canción") }; for (int i = 0; i < 3; ++i) { g.setColour (col::panel); g.fillRoundedRectangle (r[(size_t) i].toFloat(), 7.f); rotulo (g, t[i], r[(size_t) i].withHeight (32).reduced (12, 0), 14.f, col::crema, true); if (auto* v = de (i); v == nullptr || v->empty()) rotulo (g, i == 0 ? (sel.pista != nullptr && sel.pista->audio ? tx ("Esta pista lleva samples") : tx ("Combina varios instrumentos en una pista")) : tx ("Sin efectos"), r[(size_t) i].withTrimmedTop (30), 13.f, col::tenue, false, juce::Justification::centred); }
        if (sel.pista != nullptr && ! sel.pista->instrumentos.empty()) { const auto k = teclado().toFloat(); const float w = k.getWidth() / 128.f; for (int n = 0; n < 128; ++n) { g.setColour (juce::MidiMessage::isMidiNoteBlack (n) ? col::tinta : col::crema); g.fillRect (k.getX() + w * (float) n, k.getY(), w - 0.4f, 16.f); } const auto& v = sel.pista->instrumentos; for (size_t i = 0; i < v.size(); ++i) { g.setColour (hefesto::colorPad ((int) i * 3)); g.fillRect (k.getX() + w * (float) v[i]->bajo, k.getY() + 18.f + (float) i * 4.f, w * (float) (v[i]->alto - v[i]->bajo + 1), 3.f); } }
    }
    std::array<juce::Rectangle<int>, 3> zonas() const { auto r = getLocalBounds().reduced (8, 6); const int w = r.getWidth(); auto a = r.removeFromLeft (w * 54 / 100); r.removeFromLeft (8); auto b = r.removeFromLeft (r.getWidth() / 2 - 4); r.removeFromLeft (8); return { a, b, r }; }
    juce::Rectangle<int> teclado() const { return zonas()[0].reduced (12, 8).removeFromBottom (36); }
    void resized() override
    {
        const auto z = zonas(); auto a = z[0].withHeight (32).reduced (8, 4); juntos.setBounds (a.removeFromRight (100)); a.removeFromRight (6); repartir.setBounds (a.removeFromRight (120)); a.removeFromRight (6); masInst.setBounds (a.removeFromRight (110)); masEfecto.setBounds (z[1].withHeight (32).reduced (8, 4).removeFromRight (34)); masMaster.setBounds (z[2].withHeight (32).reduced (8, 4).removeFromRight (34));
        for (int q = 0; q < 3; ++q) { auto r = z[(size_t) q].withTrimmedTop (34).reduced (8, 2); if (q == 0) r.removeFromBottom (42); vista[q].setBounds (r); const int alto = 38 * filas[q].size(), w = r.getWidth() - (alto > r.getHeight() ? 10 : 0); lista[q].setSize (w, juce::jmax (1, alto)); for (int i = 0; i < filas[q].size(); ++i) filas[q][i]->setBounds (0, i * 38, w, 38); }
    }
    std::function<void()> irAPlugins;
private:
    Estudio& e; Seleccion& sel; Boton masInst { "+ Instrumento" }, repartir { "Repartir teclado" }, juntos { "Todos juntos" }, masEfecto { "+" }, masMaster { "+" }; juce::Component lista[3]; juce::OwnedArray<FilaUnidad> filas[3]; juce::Viewport vista[3];
};
}
