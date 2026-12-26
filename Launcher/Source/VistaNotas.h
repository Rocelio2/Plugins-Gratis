#pragma once
#include "VistaCancion.h"
#include "../../Comun/Rollo.h"

namespace olimpo
{
// Las notas del piano roll, para arrastrarlas a otra parte de la cancion o, fuera de Olimpo, a otro programa
struct FichaNotas : juce::Component, juce::SettableTooltipClient
{
    FichaNotas() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTooltip (tx ("Arrástralas a la canción para copiarlas en otro sitio o en otra pista")); }
    void paint (juce::Graphics& g) override { g.setColour (juce::Colour (0xff3f9c86)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.f); g.setColour (col::crema); for (int i = 0; i < 3; ++i) g.fillRect (9 + i * 5, 7 + (i * 7) % 11, 7, 3); rotulo (g, "Arrastrar notas", getLocalBounds().withTrimmedLeft (31), 12.5f, col::crema, true); }
    void mouseDrag (const juce::MouseEvent& m) override { if (m.getDistanceFromDragStart() < 6 || ! archivo) return; auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this); if (c == nullptr || c->isDragAndDropActive()) return; if (const auto f = archivo(); f != juce::File()) c->startDragging ("clip:" + f.getFullPathName(), this); }
    std::function<juce::File()> archivo;
};

// El piano roll del clip elegido
class PanelNotas : public juce::Component, private Dueno
{
public:
    PanelNotas (Estudio& x, Seleccion& s) : e (x), sel (s), panel (*this), rollo (panel.rollo) { rollo.fila = 15; panel.ficha = &ficha; panel.anchoFicha = 134; panel.addAndMakeVisible (ficha); ficha.archivo = [this] { auto* k = clip(); if (k == nullptr || k->notas.empty()) { e.aviso = tx ("Escribe primero algunas notas."); return juce::File(); } const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Olimpo").getChildFile (juce::File::createLegalFileName (sel.pista->nombre) + ".mid"); return guardarNotasMidi (f, k->notas, k->largo, e.c.tempo, e.c.compas, sel.pista->nombre) ? f : juce::File(); }; panel.avisar = [this] (const String& t) { e.aviso = t; }; panel.teclas.propia = [this] (char k) { auto* c = sampler(); return c != nullptr && c->teclaPropia ? c->teclaPropia (k) : -2; }; addAndMakeVisible (panel); }
    Cuaderno* sampler() const { return sel.pista != nullptr && sel.pista->instrumentos.size() == 1 && sel.pista->instrumentos[0]->tipo == "dioniso" ? dynamic_cast<Cuaderno*> (sel.pista->instrumentos[0]->p.get()) : nullptr; }
    Clip* clip() const { return sel.pista != nullptr && ! sel.pista->audio && ! sel.pista->automatica && sel.clip >= 0 && sel.clip < (int) sel.pista->clips.size() ? &sel.pista->clips[(size_t) sel.clip] : nullptr; }
    void refrescar() { panel.refrescar(); }
    void resized() override { panel.setBounds (getLocalBounds()); }
private:
    std::vector<Nota>* notas() override { auto* k = clip(); return k != nullptr ? &k->notas : nullptr; }
    String porQueNo() override { return sel.pista == nullptr ? tx ("Añade una pista para escribir notas") : sel.pista->audio ? tx ("Las pistas de audio no tienen notas") : sel.pista->automatica ? tx ("Esta pista es una automatización: haz doble clic en su curva") : tx ("Haz clic aquí para empezar a escribir en ") + sel.pista->nombre; }
    bool bloqueado() override { return sel.pista != nullptr && e.congelada (sel.pista); } String rotuloEncima() override { return sel.pista != nullptr && sel.pista->congelada != nullptr ? "Pista congelada" : ""; }
    bool crear() override { auto p = sel.pista; if (p == nullptr || p->audio || p->automatica || e.congelada (p)) return false; const double cp = e.c.compas.negras(); if (p->clips.empty()) e.clipInicial (p, std::floor (juce::jmax (0.0, e.motor.posicion.load()) / cp + 1e-6) * cp); sel.clip = (int) p->clips.size() - 1; sel.cambio(); return true; }
    bool escalaFuera() override { return true; } // esta en la barra de tocar
    // Escribir despues del final alarga el clip por compases, hasta donde empieza el siguiente
    bool alargar (double en) override
    {
        auto* k = clip(); if (k == nullptr || bloqueado()) return false; const double cp = e.c.compas.negras(); double l = (std::floor (en / cp + 1e-6) + 1) * cp; for (auto& o : sel.pista->clips) if (&o != k && o.inicio > k->inicio + 1e-6) l = juce::jmin (l, o.inicio - k->inicio); if (l <= k->largo + 1e-6 || l > 1024) return false; const int i = sel.clip; e.cambiar ([&] { sel.pista->clips[(size_t) i].largo = l; }); return true;
    }
    std::vector<Nota> fantasmas() override
    {
        std::vector<Nota> v; auto* k = clip(); if (k == nullptr || padBateria() >= 0) return v; for (auto& p : e.c.pistas) if (p != sel.pista && ! p->audio && ! p->automatica && ! p->soloRitmo() && ! (p->instrumentos.size() == 1 && p->instrumentos[0]->tipo == "dioniso")) for (auto& o : p->clips) { if (o.inicio >= k->inicio + k->largo || o.inicio + o.largo <= k->inicio) continue; for (auto n : o.notas) { if (n.inicio >= o.largo || v.size() > 1500) continue; n.inicio += o.inicio - k->inicio; if (n.inicio + n.largo > 0 && n.inicio < k->largo) v.push_back (n); } } return v;
    }
    double largo() override { auto* k = clip(); return k != nullptr ? k->largo : 0; } double origen() override { auto* k = clip(); return k != nullptr ? k->inicio : 0; } double posicion() override { return e.motor.posicion.load() - origen(); }
    void saltar (double b) override { e.motor.saltar = origen() + b; if (! e.motor.tocando) e.motor.posicion = origen() + b; }
    void cambiar (std::function<void()> f, bool deshacible) override { e.cambiar (f, deshacible); } void deshacer (bool r) override { e.deshacer (r); }
    void tocarNota (int t, float v) override
    {
        if (sel.pista == nullptr || sel.pista->instrumentos.empty() || sel.pista->congelada != nullptr) { if (v > 0) e.motor.previa.tocar (t, 0, 0.5, v); return; } // sin instrumento suena un tono sencillo
        auto a = v > 0 ? juce::MidiMessage::noteOn (1, t, v) : juce::MidiMessage::noteOff (1, t); a.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001); e.motor.teclado.addMessageToQueue (a);
    }
    int raiz() override { return e.c.raiz; } int escala_() override { return e.c.escala; } void ponerEscala (int r, int q) override { if (r != e.c.raiz || q != e.c.escala) e.cambiar ([&] { e.c.raiz = r; e.c.escala = q; }, false); }
    Compas compas() override { return e.c.compas; } juce::Colour color() override { return sel.pista != nullptr ? sel.pista->color : col::tenue; }
    int padBateria() override { if (auto* c = sampler()) return c->bateria; return sel.pista != nullptr && sel.pista->soloRitmo() ? (int) hefesto::kNotaPad : -1; } double largoMinimo (int t) override { return sampler() == nullptr && padBateria() >= 0 && t >= hefesto::kNotaPatron ? e.c.compas.negras() : 0; }
    String nombreFila (int t) override
    {
        if (auto* c = sampler()) return c->nombreFila ? c->nombreFila (t) : String(); if (padBateria() < 0) return {}; if (t >= hefesto::kNotaPatron && t < hefesto::kNotaPatron + hefesto::kPatrones) return tx ("Patrón ") + String::charToString ((juce::juce_wchar) ('A' + t - hefesto::kNotaPatron)); if (t >= hefesto::kNotaPad && t < hefesto::kNotaPad + hefesto::kPads) if (auto* h = dynamic_cast<hefesto::Procesador*> (sel.pista->instrumentos[0]->p.get())) return h->nombre (t - hefesto::kNotaPad); return {};
    }
    Estudio& e; Seleccion& sel; FichaNotas ficha;
public:
    PanelRollo panel; Rollo& rollo;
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
        for (int q = 0; q < 3; ++q) { filas[q].clear(); if (auto* v = de (q)) for (auto& u : *v) { SafePointer<PanelPista> yo (this); auto accion = [this, q, u, yo] (int d) { juce::MessageManager::callAsync ([this, q, u, d, yo] { if (yo == nullptr) return; auto* l = de (q); if (l == nullptr) return; const auto i = std::find (l->begin(), l->end(), u); if (i == l->end()) return; if (d == 0) { e.quitarUnidad (u); reconstruir(); return; } e.cambiar ([&] { if (d == 0) l->erase (i); else if (i != l->begin()) std::iter_swap (i, i - 1); }, false); reconstruir(); }); }; lista[q].addAndMakeVisible (filas[q].add (new FilaUnidad (e, sel, u, q == 0, q < 2 && sel.pista->congelada != nullptr, accion))); } }
        const bool hay = sel.pista != nullptr && ! sel.pista->audio, frio = sel.pista != nullptr && sel.pista->congelada != nullptr; masInst.setEnabled (hay && ! frio); repartir.setEnabled (hay && sel.pista->instrumentos.size() > 1); juntos.setEnabled (repartir.isEnabled()); masEfecto.setEnabled (sel.pista != nullptr && ! frio); resized(); repaint();
    }
    void menu (int q, juce::Component& b)
    {
        juce::PopupMenu m; String grupo; for (auto& p : e.todos()) if (p.efecto == (q > 0)) { if (const String g = ! p.propio ? "" : p.delPc() ? "Instalados en tu PC" : "De tu carpeta"; g != grupo) { grupo = g; m.addSectionHeader (g); } const bool hay = e.cargador.disponible (p); m.addItem (hay ? p.nombre : p.nombre + "  (descargar)", [this, q, id = p.id, hay] { if (! hay) { if (irAPlugins) irAPlugins(); return; } auto u = e.nuevaUnidad (id); if (u->falta()) return; if (auto* h = dynamic_cast<hefesto::Procesador*> (u->p.get())) h->poner ("modo", 1); if (auto* v = de (q)) e.cambiar ([&] { v->push_back (u); }, false); reconstruir(); sel.abrir (u); }); } m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (b));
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
