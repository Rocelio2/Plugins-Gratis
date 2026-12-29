#pragma once
#include "Aspecto.h"
#include "Notas.h"
#include "Teclas.h"

// El piano roll. Lo usan Olimpo (con el clip elegido) y cada instrumento (con su propio cuaderno de notas)
namespace olimpo
{
struct Dueno // quien tiene las notas
{
    virtual ~Dueno() = default;
    virtual std::vector<Nota>* notas() = 0; // nullptr: no hay donde escribir, y porQueNo() lo explica
    virtual String porQueNo() { return {}; } virtual bool bloqueado() { return false; } virtual String rotuloEncima() { return {}; }
    virtual double largo() = 0; virtual double origen() { return 0; } virtual double posicion() = 0; virtual void saltar (double) {}
    virtual void cambiar (std::function<void()> f, bool deshacible) = 0; virtual void deshacer (bool) {}
    virtual void tocarNota (int tono, float vel) = 0; // vel 0: soltar
    virtual int raiz() = 0; virtual int escala_() = 0; virtual void ponerEscala (int raiz, int escala) = 0; virtual Compas compas() = 0;
    virtual juce::Colour color() { return juce::Colour (0xff3f9c86); }
    virtual int padBateria() { return -1; } // primera nota de los golpes, si es una bateria
    virtual bool escalaFuera() { return false; } // la escala se elige en otro sitio de la ventana
    virtual bool crear() { return false; } // no habia donde escribir y se ha hecho clic: se prepara
    virtual bool alargar (double) { return false; } // se quiere escribir mas alla del final
    virtual std::vector<Nota> fantasmas() { return {}; } // lo que suena a la vez en otras pistas, para verlo de fondo
    virtual String nombreFila (int) { return {}; } virtual double largoMinimo (int) { return 0; }
};

class Rollo : public juce::Component
{
public:
    explicit Rollo (Dueno& x) : d (x) { setWantsKeyboardFocus (true); }
    enum Herr { hLapiz, hElegir, hBorrar, hCortar, kHerr }; int herr = hLapiz;
    static constexpr int kTeclas = 74, kFuerza = 52, kRegla = 18; int fila = 13, abajo = 40; double zoom = 44, desde = 0, rejilla = 0.25, ultimo = 1; bool soloEscala = false; int sello = -1; std::set<int> elegidas;
    bool ritmo() const { return d.padBateria() >= 0; } int raiz() const { return d.raiz(); } const Escala& esc() const { return escala (d.escala_()); }
    int altoNotas() const { return getHeight() - kFuerza - kRegla; }
    float x (double b) const { return (float) kTeclas + (float) ((b - desde) * zoom); } double beat (float px) const { return desde + (px - (float) kTeclas) / zoom; }
    float y (int tono) const { return (float) (kRegla + altoNotas() - (tono - abajo + 1) * fila); } int tono (float py) const { return juce::jlimit (0, 127, abajo + (int) std::floor (((float) (kRegla + altoNotas()) - py) / (float) fila)); }
    juce::Rectangle<float> caja (const Nota& n) const { return { x (n.inicio), y (n.tono), juce::jmax (3.f, (float) (n.largo * zoom)), (float) fila }; }
    double ajustar (double b, bool abajo_ = false) const { return (abajo_ ? std::floor (b / rejilla + 1e-6) : std::round (b / rejilla)) * rejilla; }
    int maximo() const { return juce::jmax (0, 128 - altoNotas() / fila); }
    void centrar()
    {
        elegidas.clear(); desde = 0; auto* k = d.notas(); if (k == nullptr) return; int lo = 127, hi = 0; for (auto& n : *k) { lo = juce::jmin (lo, n.tono); hi = juce::jmax (hi, n.tono); } if (k->empty()) lo = hi = ritmo() ? d.padBateria() + 4 : 60;
        const int filas = altoNotas() / fila; if (hi - lo >= filas - 1 && ! k->empty()) { const Nota* una = &(*k)[0]; for (auto& n : *k) if (n.inicio < una->inicio) una = &n; lo = hi = una->tono; } // si no caben todas, se ve la primera
        abajo = juce::jlimit (0, maximo(), (lo + hi) / 2 - filas / 2); zoom = juce::jlimit (12.0, 90.0, (getWidth() - kTeclas - 10) / juce::jmax (4.0, juce::jmin (32.0, d.largo())));
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); auto* k = d.notas(); const bool rit = ritmo(); const int piso = kRegla + altoNotas(); const double cp = d.compas().negras(), pulso = d.compas().pulso(); const auto color = d.color();
        if (k == nullptr) { rotulo (g, d.porQueNo(), getLocalBounds(), 16.f, col::tenue, true, juce::Justification::centred); return; }
        g.saveState(); g.reduceClipRegion (0, kRegla, getWidth(), altoNotas());
        for (int t = abajo; t < 128 && y (t) > (float) kRegla - (float) fila; ++t)
        {
            const bool negra = juce::MidiMessage::isMidiNoteBlack (t), dentro = rit || enEscala (t, raiz(), esc()), rz = ! rit && t % 12 == raiz(); const float py = y (t);
            g.setColour (rz ? color.withAlpha (0.24f) : dentro ? col::panel.brighter (negra ? 0.03f : 0.09f) : col::fondo.darker (0.25f)); g.fillRect ((float) kTeclas, py, (float) getWidth(), (float) fila - 1.f);
            g.setColour (rit ? col::panel.brighter (0.1f) : negra ? col::tinta : col::crema); g.fillRect (0.f, py, (float) kTeclas - 2.f, (float) fila - 1.f); if (t == sonando || encendidas.count (t)) { g.setColour (color); g.fillRect (0.f, py, (float) kTeclas - 2.f, (float) fila - 1.f); }
            auto n = d.nombreFila (t); if (n.isEmpty() && ! rit && (t % 12 == 0 || fila >= 15)) n = notaConOctava (t); rotulo (g, n, { 4, (int) py, kTeclas - 8, fila - 1 }, 10.5f, rit || negra ? col::crema : col::tinta);
        }
        double fino = rejilla; while (fino * zoom < 5) fino *= 2; for (double b = std::floor (desde / fino) * fino; x (b) < (float) getWidth(); b += fino) if (x (b) >= (float) kTeclas) { g.setColour (col::tenue.withAlpha (0.18f)); g.drawVerticalLine ((int) x (b), (float) kRegla, (float) piso); }
        for (double b = std::floor (desde / cp) * cp; x (b) < (float) getWidth(); b += cp) for (double q = 0; q < cp - 1e-6; q += pulso) if (x (b + q) >= (float) kTeclas && (q == 0 || pulso * zoom >= 8)) { g.setColour (col::tenue.withAlpha (q == 0 ? 0.75f : 0.36f)); g.drawVerticalLine ((int) x (b + q), (float) kRegla, (float) piso); }
        g.reduceClipRegion (kTeclas, 0, getWidth(), getHeight()); const float fin = x (d.largo()); g.setColour (col::fondo.withAlpha (0.65f)); g.fillRect (fin, (float) kRegla, juce::jmax (0.f, (float) getWidth() - fin), (float) altoNotas());
        if (! rit) { g.setColour (col::crema.withAlpha (0.16f)); for (auto& n : d.fantasmas()) g.fillRoundedRectangle (caja (n).reduced (0.5f, 1.5f), 2.f); }
        for (int i = 0; i < (int) k->size(); ++i) { const auto& n = (*k)[(size_t) i]; const auto r = caja (n).reduced (0.5f); const bool el = elegidas.count (i) > 0; g.setColour (color.withMultipliedBrightness (0.6f + 0.6f * n.vel)); g.fillRoundedRectangle (r, 3.f); g.setColour (el ? col::luz : col::fondo); g.drawRoundedRectangle (r, 3.f, el ? 2.f : 1.f); if (r.getWidth() > 34 && fila > 10 && ! rit) rotulo (g, notaConOctava (n.tono), r.toNearestInt().reduced (4, 0), 10.f, col::crema); }
        if (modo == marcar) { g.setColour (col::luz.withAlpha (0.2f)); g.fillRect (cuadro); g.setColour (col::luz); g.drawRect (cuadro, 1.f); }
        g.restoreState(); g.setColour (col::cremaOscura); g.fillRect (0, 0, getWidth(), kRegla); for (double b = std::floor (desde / cp) * cp; x (b) < (float) getWidth(); b += cp) if (x (b) >= (float) kTeclas) rotulo (g, String ((int) std::floor ((d.origen() + b) / cp + 1e-6) + 1), { (int) x (b) + 3, 0, 40, kRegla }, 11.f, col::tinta);
        g.setColour (col::panel); g.fillRect (0, piso, getWidth(), kFuerza); rotulo (g, "Fuerza", { 6, piso, kTeclas - 8, kFuerza }, 11.f, col::tenue); for (int i = 0; i < (int) k->size(); ++i) { const auto& n = (*k)[(size_t) i]; const float px = x (n.inicio); if (px < (float) kTeclas) continue; const float h = n.vel * (float) (kFuerza - 8); g.setColour (elegidas.count (i) ? col::luz : color); g.fillRect (px, (float) (piso + kFuerza - 3) - h, 4.f, h); }
        const double p = d.posicion(); if (p >= 0 && p <= d.largo() && x (p) >= (float) kTeclas) { g.setColour (col::luz); g.fillRect (x (p) - 0.75f, 0.f, 1.5f, (float) getHeight()); }
        if (const auto e = d.rotuloEncima(); e.isNotEmpty()) { g.setColour (col::fondo.withAlpha (0.6f)); g.fillAll(); rotulo (g, e, getLocalBounds(), 18.f, col::crema, true, juce::Justification::centred); }
    }
    int buscar (juce::Point<float> p) const { auto* k = d.notas(); if (k == nullptr || p.x < (float) kTeclas || p.y < (float) kRegla || p.y > (float) (kRegla + altoNotas())) return -1; for (int i = (int) k->size(); --i >= 0;) if (caja ((*k)[(size_t) i]).contains (p)) return i; return -1; }
    void mouseMove (const juce::MouseEvent& m) override { const int i = buscar (m.position); if (herr != hLapiz && m.position.x > (float) kTeclas) { setMouseCursor (herr == hElegir && i >= 0 ? juce::MouseCursor::DraggingHandCursor : herr == hCortar ? juce::MouseCursor::IBeamCursor : juce::MouseCursor::CrosshairCursor); return; } setMouseCursor (i >= 0 && caja ((*d.notas())[(size_t) i]).getRight() - m.position.x < 7 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
    void escuchar (int t, float v = 0.8f) { callar(); if (t < 0 || t > 127) return; sonando = t; d.tocarNota (t, v); }
    void callar() { if (sonando < 0) return; d.tocarNota (sonando, 0.f); sonando = -1; }
    void acercar (double cuanto, float px = -1) { if (px < 0) px = (float) (kTeclas + getWidth()) * 0.5f; const double b = beat (px); zoom = juce::jlimit (8.0, 300.0, zoom * juce::jlimit (0.2, 5.0, cuanto)); desde = juce::jmax (0.0, b - (px - (float) kTeclas) / zoom); repaint(); }
    void paintOverChildren (juce::Graphics& g) override { if (d.notas() == nullptr) return; for (int i = 0; i < 2; ++i) { const juce::Rectangle<int> r (1 + i * 36, 1, 34, kRegla - 2); g.setColour (col::cremaOscura); g.fillRoundedRectangle (r.toFloat(), 3.f); rotulo (g, i == 0 ? "-" : "+", r, 15.f, col::tinta, true, juce::Justification::centred); } } // alejar y acercar
    void mouseDown (const juce::MouseEvent& m) override
    {
        grabKeyboardFocus(); modo = nada; primera = true; if (d.notas() != nullptr && m.position.x < (float) kTeclas && m.position.y < (float) kRegla) { acercar (m.position.x < 36.f ? 1 / 1.25 : 1.25); return; } auto* k = d.notas(); if (k == nullptr) { if (d.crear()) { centrar(); repaint(); } return; } if (m.position.x < (float) kTeclas && m.position.y > (float) kRegla && m.position.y < (float) (kRegla + altoNotas())) { modo = teclas; escuchar (tono (m.position.y)); repaint(); return; }
        if (m.position.y < (float) kRegla) { d.saltar (juce::jmax (0.0, ajustar (beat (m.position.x)))); return; } if (d.bloqueado()) return;
        if (m.position.y > (float) (kRegla + altoNotas())) { modo = fuerza; mouseDrag (m); return; }
        const int i = buscar (m.position); ancla = m.position; copiando = false; if (m.mods.isPopupMenu() || herr == hBorrar) { modo = borrar; borrarEn (m.position); return; }
        if (herr == hCortar) { if (i >= 0) partir (i, ajustar (beat (m.position.x))); return; }
        if (i < 0 && (herr == hElegir || m.mods.isShiftDown() || m.mods.isCommandDown())) { modo = marcar; cuadro = {}; elegidas.clear(); return; }
        if (i < 0)
        {
            int t = tono (m.position.y); if (soloEscala && ! ritmo()) t = ajustarAEscala (t, raiz(), esc()); const double en = juce::jmax (0.0, ajustar (beat (m.position.x), true)); bool alargado = false; if (en >= d.largo()) { if (! d.alargar (en)) return; alargado = true; k = d.notas(); if (k == nullptr || en >= d.largo()) return; } std::vector<int> n { 0 }; if (sello >= 0 && ! ritmo()) n = acordes()[(size_t) sello].notas;
            const double l = juce::jmin (juce::jmax (d.largoMinimo (t), ultimo), d.largo() - en); elegidas.clear(); d.cambiar ([&] { for (int s : n) if (t + s < 128) { elegidas.insert ((int) k->size()); k->push_back ({ en, l, t + s, 0.8f }); } }, ! alargado); primera = false; modo = mover; agarrada = (int) k->size() - (int) elegidas.size(); escuchar (t);
        }
        else { if (elegidas.count (i) == 0) { if (! m.mods.isCommandDown()) elegidas.clear(); elegidas.insert (i); } agarrada = i; modo = caja ((*k)[(size_t) i]).getRight() - m.position.x < 7 ? estirar : mover; escuchar ((*k)[(size_t) i].tono, (*k)[(size_t) i].vel);
            if (m.mods.isShiftDown() && modo == mover) // con Mayus se arrastra una copia
            {
                std::vector<Nota> v; int cual = 0; for (int q : elegidas) if (q < (int) k->size()) { if (q == i) cual = (int) v.size(); v.push_back ((*k)[(size_t) q]); } separarArpegios (v, 0); const int base = (int) k->size(); d.cambiar ([&] { k->insert (k->end(), v.begin(), v.end()); }, true); elegidas.clear(); for (int q = 0; q < (int) v.size(); ++q) elegidas.insert (base + q); agarrada = base + cual; copiando = true; primera = false;
            }
        }
        originales = *k; repaint();
    }
    void mouseDrag (const juce::MouseEvent& m) override
    {
        auto* k = d.notas(); if (k == nullptr) return; if (modo == teclas) { if (tono (m.position.y) != sonando) escuchar (tono (m.position.y)); repaint(); return; }
        if (modo == borrar) { borrarEn (m.position); return; }
        if (modo == marcar) { cuadro = { ancla, m.position }; elegidas.clear(); for (int i = 0; i < (int) k->size(); ++i) if (caja ((*k)[(size_t) i]).intersects (cuadro)) elegidas.insert (i); repaint(); return; }
        if (modo == fuerza) { const float v = juce::jlimit (0.05f, 1.f, ((float) (getHeight() - 3) - m.position.y) / (float) (kFuerza - 8)); int c = -1; float cerca = 9; for (int i = 0; i < (int) k->size(); ++i) if (const float q = std::abs (x ((*k)[(size_t) i].inicio) + 2 - m.position.x); q < cerca) { cerca = q; c = i; } if (c >= 0) { const double en = (*k)[(size_t) c].inicio; d.cambiar ([&] { for (int i = 0; i < (int) k->size(); ++i) if (std::abs ((*k)[(size_t) i].inicio - en) < 0.001 && (elegidas.empty() || elegidas.count (i) || ! elegidas.count (c))) (*k)[(size_t) i].vel = v; }, primera); primera = false; } repaint(); return; }
        if ((modo != mover && modo != estirar) || agarrada >= (int) originales.size() || originales.size() != k->size() || (primera && ancla.getDistanceFrom (m.position) < 3)) return; const auto& o = originales[(size_t) agarrada]; const double q = (m.position.x - ancla.x) / zoom;
        if (modo == estirar) { const double l = juce::jmax (rejilla, ajustar (o.inicio + o.largo + q) - o.inicio) - o.largo; d.cambiar ([&] { for (int i : elegidas) (*k)[(size_t) i].largo = juce::jmax (rejilla * 0.5, originales[(size_t) i].largo + l); }, primera); ultimo = o.largo + l; }
        else { const double dx = juce::jmax (ajustar (o.inicio + q), 0.0) - o.inicio; const int dy = tono (m.position.y) - tono (ancla.y); d.cambiar ([&] { for (int i : elegidas) { auto& n = (*k)[(size_t) i]; n = originales[(size_t) i]; n.inicio = juce::jlimit (0.0, juce::jmax (0.0, d.largo() - 0.05), n.inicio + dx); n.tono = juce::jlimit (0, 127, n.tono + dy); if (soloEscala && dy != 0 && ! ritmo()) n.tono = ajustarAEscala (n.tono, raiz(), esc()); } }, primera); if (const int t = (*k)[(size_t) agarrada].tono; t != sonando) escuchar (t); }
        primera = false; repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { callar(); if (auto* k = d.notas(); copiando && k != nullptr && agarrada < (int) k->size() && agarrada < (int) originales.size() && k->size() >= elegidas.size() && (*k)[(size_t) agarrada].inicio == originales[(size_t) agarrada].inicio && (*k)[(size_t) agarrada].tono == originales[(size_t) agarrada].tono) { d.cambiar ([&] { k->resize (k->size() - elegidas.size()); }, false); elegidas.clear(); modo = nada; } copiando = false; if (auto* k = d.notas(); modo == mover && k != nullptr && ! d.bloqueado()) if (auto v = *k; seguirArpegios (originales, v)) d.cambiar ([&] { *k = v; }, false); if (auto* k = d.notas(); modo == mover && agarrada >= 0 && k != nullptr && agarrada < (int) k->size()) ultimo = (*k)[(size_t) agarrada].largo; modo = nada; repaint(); }
    void mouseWheelMove (const juce::MouseEvent& m, const juce::MouseWheelDetails& w) override
    {
        if (m.mods.isCommandDown() || m.position.y < (float) kRegla) acercar (1 + w.deltaY, juce::jmax ((float) kTeclas, m.position.x)); else if (m.mods.isAltDown()) { const int t = tono (m.position.y); fila = juce::jlimit (8, 30, fila + (w.deltaY + w.deltaX > 0 ? 1 : -1)); abajo = juce::jlimit (0, maximo(), t - (int) (((float) (kRegla + altoNotas()) - m.position.y) / (float) fila)); } else if (m.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY)) desde = juce::jmax (0.0, desde - (w.deltaX + w.deltaY) * 200 / zoom); else abajo = juce::jlimit (0, maximo(), abajo + (w.deltaY > 0 ? 3 : -3)); repaint();
    }

    // Cambia todas las notas de una vez, para las herramientas. "primera" falso: es parte del mismo cambio y se deshace junto
    bool poner (const std::vector<Nota>& n, bool primeraVez) { auto* k = d.notas(); if (k == nullptr || d.bloqueado()) return false; d.cambiar ([&] { *k = n; }, primeraVez); elegidas.clear(); repaint(); return true; }
    void borrarEn (juce::Point<float> p) { const int i = buscar (p); auto* k = d.notas(); if (i >= 0 && k != nullptr) { d.cambiar ([&] { k->erase (k->begin() + i); }, primera); primera = false; elegidas.clear(); } repaint(); }
    void partir (int i, double en) { auto* k = d.notas(); if (k == nullptr || i < 0 || i >= (int) k->size()) return; auto a = (*k)[(size_t) i]; if (en <= a.inicio + 0.01 || en >= a.inicio + a.largo - 0.01) en = a.inicio + a.largo * 0.5; auto b = a; a.largo = en - a.inicio; b.inicio = en; b.largo -= a.largo; d.cambiar ([&] { (*k)[(size_t) i] = a; k->push_back (b); }, true); elegidas.clear(); repaint(); }
    // Repite lo elegido (o todo) justo despues, a partir del siguiente tiempo
    void duplicar()
    {
        auto* k = d.notas(); if (k == nullptr || k->empty() || d.bloqueado()) return; std::vector<Nota> v; for (int i = 0; i < (int) k->size(); ++i) if (elegidas.empty() || elegidas.count (i)) v.push_back ((*k)[(size_t) i]); if (v.empty()) return; double a = kEterno, z = 0; for (auto& n : v) { a = juce::jmin (a, n.inicio); z = juce::jmax (z, n.inicio + n.largo); }
        const double q = d.compas().pulso(), salto = juce::jmax (q, std::ceil ((z - std::floor (a / q + 1e-6) * q) / q - 1e-6) * q); bool alargado = false; if (z + salto > d.largo() + 1e-6) { alargado = d.alargar (z + salto - 0.01); k = d.notas(); if (k == nullptr) return; }
        for (auto& n : v) n.inicio += salto; separarArpegios (v, salto); elegidas.clear(); d.cambiar ([&] { for (auto n : v) { if (n.inicio < d.largo() - 0.01) { elegidas.insert ((int) k->size()); k->push_back (n); } } }, ! alargado); repaint();
    }
    void borrarElegidas() { auto* k = d.notas(); if (k == nullptr || elegidas.empty() || d.bloqueado()) return; std::vector<Nota> n; for (int i = 0; i < (int) k->size(); ++i) if (! elegidas.count (i)) n.push_back ((*k)[(size_t) i]); poner (n, true); }
    void todoAEscala() { auto* k = d.notas(); if (k == nullptr || ritmo() || d.bloqueado()) return; d.cambiar ([&] { for (auto& n : *k) n.tono = ajustarAEscala (n.tono, raiz(), esc()); }, true); repaint(); }
    // Los arpegios elegidos (o todos) vuelven a ser los acordes con los que se hicieron
    bool volverAcordes() { auto* k = d.notas(); if (k == nullptr || d.bloqueado()) return false; const auto cuales = arpegiosEn (*k, elegidas); if (cuales.empty()) return false; std::vector<Nota> n; for (auto& x : *k) if (cuales.count (x.arp) == 0) n.push_back (x); for (int id : cuales) { Arpegio a; Arpegios::uno().dar (id, a); for (auto& x : a.acordes) if (x.inicio < d.largo() - 0.01) n.push_back (x); } return poner (n, true); }
    void juntar() { auto* k = d.notas(); if (k == nullptr || d.bloqueado()) return; std::vector<Nota> n, v; for (int i = 0; i < (int) k->size(); ++i) (elegidas.empty() || elegidas.count (i) ? v : n).push_back ((*k)[(size_t) i]); for (auto& x : juntarEnAcordes (v, d.compas().negras())) n.push_back (x); poner (n, true); }
    void cuadrar() { auto* k = d.notas(); if (k == nullptr || d.bloqueado()) return; d.cambiar ([&] { for (int i = 0; i < (int) k->size(); ++i) if (elegidas.empty() || elegidas.count (i)) (*k)[(size_t) i].inicio = juce::jmin (ajustar ((*k)[(size_t) i].inicio), juce::jmax (0.0, d.largo() - rejilla)); }, true); repaint(); }
    bool keyPressed (const juce::KeyPress& t) override
    {
        auto* k = d.notas(); if (k == nullptr) return false; const auto ctrl = juce::ModifierKeys::commandModifier; if (t == juce::KeyPress::deleteKey || t == juce::KeyPress::backspaceKey) { borrarElegidas(); return true; }
        if (t == juce::KeyPress ('a', ctrl, 0)) { for (int i = 0; i < (int) k->size(); ++i) elegidas.insert (i); repaint(); return true; }
        if (t == juce::KeyPress ('d', ctrl, 0) || t == juce::KeyPress ('b', ctrl, 0)) { duplicar(); return true; }
        if (t == juce::KeyPress ('c', ctrl, 0) || t == juce::KeyPress ('x', ctrl, 0)) { copia.clear(); for (int i : elegidas) if (i < (int) k->size()) copia.push_back ((*k)[(size_t) i]); if (t.getKeyCode() == 'x' || t.getKeyCode() == 'X') borrarElegidas(); return true; }
        if (t == juce::KeyPress ('v', ctrl, 0)) { if (copia.empty() || d.bloqueado()) return true; double a = kEterno; for (auto& n : copia) a = juce::jmin (a, n.inicio); const double en = juce::jlimit (0.0, juce::jmax (0.0, d.largo() - 0.05), ajustar (d.posicion())); auto v = copia; for (auto& n : v) n.inicio += en - a; separarArpegios (v, en - a); elegidas.clear(); d.cambiar ([&] { for (auto n : v) { if (n.inicio < d.largo()) { elegidas.insert ((int) k->size()); k->push_back (n); } } }, true); repaint(); return true; }
        const bool sube = t.getKeyCode() == juce::KeyPress::upKey, baja = t.getKeyCode() == juce::KeyPress::downKey; if ((sube || baja) && ! elegidas.empty() && ! d.bloqueado()) { const int q = (sube ? 1 : -1) * (t.getModifiers().isShiftDown() ? 12 : 1); auto v = *k; for (int i : elegidas) if (i < (int) v.size()) v[(size_t) i].tono = juce::jlimit (0, 127, v[(size_t) i].tono + q); seguirArpegios (*k, v); d.cambiar ([&] { *k = v; }, true); repaint(); return true; } return false;
    }
    std::set<int> encendidas; Dueno& d; // encendidas: las que se tocan con el teclado del ordenador
private:
    enum Modo { nada, mover, estirar, marcar, fuerza, teclas, borrar }; bool copiando = false; Modo modo = nada; juce::Point<float> ancla; juce::Rectangle<float> cuadro; std::vector<Nota> originales, copia; int agarrada = 0, sonando = -1; bool primera = true;
};

// Las ventanitas de Arpegio y Humanizar: cada cambio se oye al momento sobre las notas de partida
class Herramienta : public juce::Component
{
public:
    Herramienta (Rollo& r, bool azar) : rollo (&r), esAzar (azar)
    {
        setLookAndFeel (&aspecto); if (auto* k = r.d.notas()) antes = *k; cuales = r.elegidas;
        if (azar) { barra (a, 0, 100, 1, 25, " %"); barra (b, 0, 100, 1, 30, " %"); for (auto* s : { &a, &b }) { s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18); s->setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff3f9c86)); } a.setTooltip (tx ("Cuánto cambia el volumen de cada nota")); b.setTooltip (tx ("Cuánto se separan las notas de un acorde")); boton.setButtonText ("Otra vez"); boton.onClick = [this] { ++semilla; aplicar(); }; }
        else
        {
            for (const char* g : { "Clásicas", "Dibujos", "Con ritmo", "Con acordes" }) { modo.addSectionHeading (tx (g)); for (int i = 0; i < kArpegios; ++i) if (std::strcmp (formaArpegio (i).grupo, g) == 0) modo.addItem (tx (nombreArpegio (i)), i + 1); } modo.setSelectedId (1, juce::dontSendNotification); for (int i = 0; i < (int) divisiones().size(); ++i) paso.addItem (divisiones()[(size_t) i].nombre, i + 1); paso.setSelectedId (divisionDe (0.25) + 1, juce::dontSendNotification);
            modo.onChange = paso.onChange = [this] { aplicar(); }; addAndMakeVisible (modo); addAndMakeVisible (paso); barra (a, 1, 4, 1, 1, ""); barra (b, 10, 100, 1, 85, " %"); boton.setButtonText ("Cambiar el azar"); boton.onClick = [this] { ++semilla; aplicar(); };
            volver.setButtonText ("Volver a los acordes"); volver.onClick = [this] { quitar(); }; addAndMakeVisible (volver); preparar();
        }
        addAndMakeVisible (boton); setSize (330, azar ? 158 : 208); if (! yaEra) aplicar();
    }
    ~Herramienta() override { setLookAndFeel (nullptr); }
    void aplicar()
    {
        if (rollo == nullptr) return; std::vector<Nota> n;
        if (esAzar) n = alAzar (antes, cuales, a.getValue() * 0.01, b.getValue() * 0.01, semilla, rollo->d.largo());
        else
        {
            n = fuera; for (auto& g : grupos)
            {
                Arpegio q; q.acordes = g.acordes; q.modo = modo.getSelectedId() - 1; q.paso = divisiones()[(size_t) juce::jmax (0, paso.getSelectedId() - 1)].negras; q.octavas = (int) a.getValue(); q.puerta = b.getValue() * 0.01; q.semilla = semilla;
                if (g.id == 0) g.id = Arpegios::uno().nuevo (q); else Arpegios::uno().poner (g.id, q); for (auto x : arpegiar (q.acordes, q.modo, q.paso, q.octavas, q.puerta, q.semilla)) if (x.inicio < rollo->d.largo() - 0.001) { x.arp = g.id; n.push_back (x); }
            }
        }
        if (rollo->poner (n, primera)) primera = false;
    }
    // Los acordes de siempre, sin arpegio. Si luego se mueve un mando, vuelve a arpegiar
    void quitar() { if (rollo == nullptr) return; auto n = fuera; for (auto& g : grupos) for (auto x : g.acordes) if (x.inicio < rollo->d.largo() - 0.01) { x.arp = 0; n.push_back (x); } if (rollo->poner (n, primera)) primera = false; }
    // Lo que ya es un arpegio se cambia desde sus acordes, y la ventana se abre con sus mandos. Lo demas se arpegia por primera vez
    void preparar()
    {
        const auto ya = arpegiosEn (antes, cuales); std::vector<Nota> sueltas; for (int i = 0; i < (int) antes.size(); ++i) { const auto& n = antes[(size_t) i]; if (ya.count (n.arp)) continue; (cuales.empty() ? ya.empty() : cuales.count (i) > 0) ? sueltas.push_back (n) : fuera.push_back (n); }
        for (int id : ya) { Arpegio q; Arpegios::uno().dar (id, q); if (grupos.empty()) { modo.setSelectedId (q.modo + 1, juce::dontSendNotification); paso.setSelectedId (divisionDe (q.paso) + 1, juce::dontSendNotification); a.setValue (q.octavas, juce::dontSendNotification); b.setValue (q.puerta * 100, juce::dontSendNotification); semilla = q.semilla; } grupos.push_back ({ 0, q.acordes }); }
        yaEra = ! ya.empty() && sueltas.empty(); if (! sueltas.empty()) grupos.push_back ({ 0, sueltas });
    }
    void paint (juce::Graphics& g) override { if (esAzar) { rotulo (g, "Separar notas", { 10, 8, 155, 18 }, 13.5f, col::crema, false, juce::Justification::centred); rotulo (g, "Volumen", { 165, 8, 155, 18 }, 13.5f, col::crema, false, juce::Justification::centred); rotulo (g, cuales.empty() ? "En todas las notas" : "En las notas elegidas", { 10, 122, 170, 26 }, 12.f, col::tenue); return; } rotulo (g, tx (yaEra ? "Cambiando el arpegio que ya tenías" : "Tus acordes quedan guardados: puedes volver siempre"), { 10, 182, 310, 18 }, 12.f, col::tenue); static const char* q[] { "Orden", "Velocidad", "Octavas", "Largo" }; for (int i = 0; i < 4; ++i) rotulo (g, q[i], { 10, 10 + i * 34, 80, 26 }, 13.5f, col::crema); }
    void resized() override { if (esAzar) { b.setBounds (45, 28, 85, 88); a.setBounds (200, 28, 85, 88); boton.setBounds (190, 122, 130, 26); return; } auto r = getLocalBounds().reduced (10); auto f = [&] (juce::Component& c) { c.setBounds (r.removeFromTop (26).withTrimmedLeft (80)); r.removeFromTop (8); }; f (modo); f (paso); f (a); f (b); auto u = r.removeFromTop (26); boton.setBounds (u.removeFromRight (130)); volver.setBounds (u.removeFromLeft (168)); }
    juce::ComboBox modo, paso; juce::Slider a, b; Boton volver;
private:
    struct Grupo { int id; std::vector<Nota> acordes; }; std::vector<Grupo> grupos; std::vector<Nota> fuera; bool yaEra = false;
    void barra (juce::Slider& s, double lo, double hi, double q, double v, const char* fin) { s.setSliderStyle (juce::Slider::LinearBar); s.setRange (lo, hi, q); s.setValue (v, juce::dontSendNotification); s.setTextValueSuffix (fin); s.setColour (juce::Slider::trackColourId, juce::Colour (0xff3f9c86)); s.onValueChange = [this] { aplicar(); }; addAndMakeVisible (s); }
    SafePointer<Rollo> rollo; bool esAzar, primera = true; hefesto::Aspecto aspecto; std::vector<Nota> antes; std::set<int> cuales; int semilla = 1; Boton boton;
};

class PanelRollo : public juce::Component, private juce::Timer // El piano roll con su barra de mandos
{
public:
    explicit PanelRollo (Dueno& x) : rollo (x), d (x)
    {
        for (int i = 0; i < 12; ++i) raiz.addItem (nombreNota (i), i + 1); String grupo; for (int i = 0; i < (int) escalas().size(); ++i) { const auto& q = escalas()[(size_t) i]; if (tx (q.grupo) != grupo) cual.addSectionHeading (grupo = tx (q.grupo)); cual.addItem (tx (q.nombre), i + 1); }
        raiz.onChange = cual.onChange = [this] { d.ponerEscala (raiz.getSelectedId() - 1, juce::jmax (0, cual.getSelectedId() - 1)); poner(); rollo.repaint(); };
        acorde.addItem ("Notas sueltas", 1); grupo = {}; for (int i = 0; i < (int) acordes().size(); ++i) { const auto& q = acordes()[(size_t) i]; if (tx (q.grupo) != grupo) acorde.addSectionHeading (grupo = tx (q.grupo)); acorde.addItem (tx (q.nombre) + (String (q.simbolo).isEmpty() ? "" : "  (" + tx (q.simbolo) + ")"), i + 2); } acorde.setSelectedId (1, juce::dontSendNotification); acorde.onChange = [this] { rollo.sello = acorde.getSelectedId() - 2; }; acorde.setTooltip (tx ("Elige un acorde y cada clic lo pondrá completo"));
        for (int i = 0; i < (int) divisiones().size(); ++i) paso.addItem (divisiones()[(size_t) i].nombre, i + 1); paso.setSelectedId (divisionDe (0.25) + 1, juce::dontSendNotification); paso.onChange = [this] { rollo.rejilla = divisiones()[(size_t) juce::jmax (0, paso.getSelectedId() - 1)].negras; rollo.repaint(); }; paso.setTooltip (tx ("División de la rejilla"));
        auto boton = [this] (Boton& b, const char* ayuda, std::function<void()> f) { b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        boton (solo, "Las notas nuevas y las que tocas con el teclado caen siempre dentro de la escala", [this] { rollo.soloEscala = ! rollo.soloEscala; poner(); }); boton (arpegio, "Toca los acordes nota a nota. Si ya hay un arpegio, lo cambia o vuelve a los acordes. Elige una de sus notas para cambiar solo ese", [this] { herramienta (false); }); arpegio.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffc9861c)); startTimerHz (4); boton (mas, "Ritmos ya hechos, arpegio, cuadrar y corregir a la escala", [this] { menuHerramientas(); }); boton (humano, "Que suene como tocado a mano: separa un poco las notas de cada acorde y cambia su volumen. Elige unas notas para hacerlo solo en ellas", [this] { herramienta (true); });
        const char* th[] { "Lápiz", "Elegir", "Borrar", "Cortar" }; const char* ah[] { "Clic: poner una nota. Arrastra para moverla y su borde para alargarla. Clic derecho: borrar. Con Mayús arrastras una copia", "Arrastra un cuadro para elegir varias notas", "Pasa por encima de las notas para borrarlas", "Clic en una nota para partirla en dos" }; for (int i = 0; i < Rollo::kHerr; ++i) { herrs[i].setButtonText (tx (th[i])); herrs[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); boton (herrs[i], ah[i], [this, i] { rollo.herr = i; poner(); }); }
        boton (teclado, "Toca con el teclado del ordenador: A S D F G H J K L. Con Z y X cambias de octava", [this] { teclas.activo = ! teclas.activo; if (! teclas.activo) teclas.soltarTodo(); poner(); });
        teclas.tocar = [this] (int t, float v) { d.tocarNota (t, v); if (v > 0) rollo.encendidas.insert (t); else rollo.encendidas.erase (t); rollo.repaint(); if (v > 0 && (t < rollo.abajo || rollo.y (t) < Rollo::kRegla)) rollo.abajo = juce::jlimit (0, rollo.maximo(), t - rollo.altoNotas() / rollo.fila / 2); }; teclas.alCambiarOctava = [this] { poner(); };
        for (juce::Component* c : std::initializer_list<juce::Component*> { &raiz, &cual, &acorde, &paso, &rollo }) addAndMakeVisible (c); refrescar();
    }
    void poner() { for (int i = 0; i < Rollo::kHerr; ++i) herrs[i].setToggleState (rollo.herr == i, juce::dontSendNotification); solo.setToggleState (rollo.soloEscala, juce::dontSendNotification); teclado.setToggleState (teclas.activo, juce::dontSendNotification); teclado.setButtonText ("Teclas, octava " + String (teclas.octava - 1)); teclas.soloEscala = rollo.soloEscala && ! rollo.ritmo(); teclas.raiz = d.raiz(); teclas.escala = d.escala_(); }
    void refrescar() { raiz.setSelectedId (d.raiz() + 1, juce::dontSendNotification); cual.setSelectedId (juce::jlimit (0, (int) escalas().size() - 1, d.escala_()) + 1, juce::dontSendNotification); const bool r = rollo.ritmo(); for (juce::Component* c : std::initializer_list<juce::Component*> { &raiz, &cual, &acorde, &solo }) c->setEnabled (! r); if (r != eraRitmo) { eraRitmo = r; if (r) teclas.octava = 2; else if (teclas.octava == 2) teclas.octava = 4; } poner(); rollo.repaint(); }
    void herramienta (bool deAzar)
    {
        auto* k = d.notas(); if (k == nullptr || d.bloqueado()) return; if (k->empty()) { if (avisar) avisar (tx (deAzar ? "Escribe primero algunas notas." : "Escribe primero un acorde: el arpegio lo toca nota a nota.")); return; }
        juce::CallOutBox::launchAsynchronously (std::make_unique<Herramienta> (rollo, deAzar), (deAzar ? humano : arpegio).getScreenBounds(), nullptr);
    }
    void menuHerramientas()
    {
        juce::PopupMenu m, todos; const bool r = rollo.ritmo(), hay = d.notas() != nullptr && ! d.bloqueado(); std::vector<std::pair<String, juce::PopupMenu>> g; auto en = [&] (const char* n) -> juce::PopupMenu& { for (auto& x : g) if (x.first == tx (n)) return x.second; g.push_back ({ tx (n), {} }); return g.back().second; };
        if (rollo.ritmo()) for (int i = 0; i < (int) ritmosBateria().size(); ++i) en (ritmosBateria()[(size_t) i].grupo).addItem (tx (ritmosBateria()[(size_t) i].nombre), [this, i] { ponerRitmoN (i); });
        else for (int i = 0; i < (int) ritmosNotas().size(); ++i) en (ritmosNotas()[(size_t) i].grupo).addItem (tx (ritmosNotas()[(size_t) i].nombre), [this, i] { ponerRitmoN (i); });
        for (auto& x : g) todos.addSubMenu (x.first, x.second); m.addSubMenu ("Ritmos ya hechos", todos, hay); if (! r) { const bool ya = hayArpegio(); m.addItem (ya ? "Cambiar el arpegio..." : "Arpegio...", hay, false, [this] { herramienta (false); }); m.addItem ("Quitar el arpegio y volver a los acordes", hay && ya, false, [this] { rollo.volverAcordes(); }); m.addItem (tx ("Juntar en un acorde por compás"), hay, false, [this] { rollo.juntar(); }); } m.addSeparator();
        m.addItem ("Cuadrar a la rejilla", hay, false, [this] { rollo.cuadrar(); }); if (! r) m.addItem ("Corregir a la escala", hay, false, [this] { rollo.todoAEscala(); }); m.addItem ("Duplicar   (Ctrl+D)", hay, false, [this] { rollo.duplicar(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (mas));
    }
    bool hayArpegio() { auto* k = d.notas(); return k != nullptr && ! arpegiosEn (*k, rollo.elegidas).empty(); }
    void timerCallback() override { const bool ya = hayArpegio(); arpegio.setEnabled (! rollo.ritmo()); if (ya != arpegio.getToggleState()) { arpegio.setToggleState (ya, juce::dontSendNotification); arpegio.setButtonText (ya ? "Cambiar arpegio" : "Arpegio"); } }
    void ponerRitmoN (int i)
    {
        auto* k = d.notas(); if (k == nullptr || d.bloqueado()) return; const bool r = rollo.ritmo(); auto n = r ? golpesDe (ritmosBateria()[(size_t) i], d.largo(), d.compas(), d.padBateria()) : ponerRitmo (ritmosNotas()[(size_t) i], *k, d.largo(), d.compas(), d.raiz(), escala (d.escala_()));
        rollo.poner (n, true); const double z = rollo.zoom, a = rollo.desde; rollo.centrar(); rollo.zoom = z; rollo.desde = a; rollo.repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds(); struct Uno { juce::Component* c; int w; }; const Uno l[] { { &herrs[0], 52 }, { &herrs[1], 56 }, { &herrs[2], 58 }, { &herrs[3], 58 }, { &raiz, 66 }, { &cual, 150 }, { &paso, 104 }, { &acorde, 150 }, { &solo, 102 }, { &arpegio, 116 }, { &humano, 84 }, { &mas, 104 }, { &teclado, 118 } };
        const bool fuera = d.escalaFuera(); raiz.setVisible (! fuera); cual.setVisible (! fuera); const int w = getWidth() - (ficha != nullptr ? anchoFicha + 8 : 0); if (ficha != nullptr) ficha->setBounds (w, 3, anchoFicha, 24);
        int x = 8, y = 3; for (auto& u : l) { if (fuera && (u.c == &raiz || u.c == &cual)) continue; if (x + u.w > w - 6 && x > 8) { x = 8; y += 28; } u.c->setBounds (x, y, u.w, 24); x += u.w + 5; } r.removeFromTop (y + 27); rollo.setBounds (r);
    }
    bool keyPressed (const juce::KeyPress& k) override { return teclas.pulsada (k); }
    bool keyStateChanged (bool) override { return teclas.mirar(); }
    Rollo rollo; Teclas teclas; std::function<void (const String&)> avisar;
    juce::Component* ficha = nullptr; int anchoFicha = 0; // algo mas a la derecha, si quien lo usa lo pone
    Boton solo { "Solo la escala" }, mas { "Herramientas" }, arpegio { "Arpegio" }, humano { "Humanizar" }, teclado, herrs[Rollo::kHerr]; juce::ComboBox raiz, cual, acorde, paso;
private:
    Dueno& d; bool eraRitmo = false;
};
}
