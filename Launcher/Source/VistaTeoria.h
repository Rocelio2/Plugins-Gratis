#pragma once
#include "VistaNotas.h"
#include <BinaryData.h>

namespace olimpo
{
class VistaTeoria : public juce::Component, private juce::ListBoxModel
{
public:
    VistaTeoria (Estudio& x, Seleccion& s) : e (x), sel (s)
    {
        const char* t[] { "Escalas", "Acordes", tx_ }; for (int i = 0; i < 3; ++i) { partes[i].setButtonText (tx (t[i])); partes[i].onClick = [this, i] { elegirParte (i); }; partes[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86)); addAndMakeVisible (partes[i]); }
        lista.setModel (this); lista.setRowHeight (28); lista.setColour (juce::ListBox::backgroundColourId, col::panel); addAndMakeVisible (lista);
        texto.setMultiLine (true); texto.setReadOnly (true); texto.setCaretVisible (false); texto.setScrollbarsShown (true); texto.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); texto.setColour (juce::TextEditor::textColourId, col::crema); texto.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); texto.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); texto.setColour (juce::TextEditor::highlightColourId, col::tenue); texto.setColour (juce::TextEditor::highlightedTextColourId, col::crema); texto.setLineSpacing (1.2f); addAndMakeVisible (texto);
        for (int i = 0; i < 12; ++i) raiz.addItem (nombreNota (i), i + 1); raiz.setSelectedId (e.c.raiz + 1, juce::dontSendNotification); raiz.onChange = [this] { mostrar(); }; raiz.setTooltip (tx ("Raíz")); addAndMakeVisible (raiz);
        oir.onClick = [this] { escuchar(); }; addAndMakeVisible (oir); usar.onClick = [this] { if (parte == 0) { e.cambiar ([&] { e.c.raiz = raiz.getSelectedId() - 1; e.c.escala = cual; }, false); e.aviso = nombreNota (e.c.raiz) + " " + tx (escala (cual).nombre).toLowerCase() + tx (": ya se ilumina en las notas."); } else ponerAcordes ({ notasAcorde() }); }; addAndMakeVisible (usar);
        for (int i = 0; i < 5; ++i) { suena[i].setButtonText ("Escuchar"); suena[i].onClick = [this, i] { tocar (acordesDe (escala (cual).prog[(size_t) i], escala (cual), 48 + raiz.getSelectedId() - 1)); }; pon[i].setButtonText ("Poner en la pista"); pon[i].onClick = [this, i] { ponerAcordes (acordesDe (escala (cual).prog[(size_t) i], escala (cual), 48 + raiz.getSelectedId() - 1)); }; addChildComponent (suena[i]); addChildComponent (pon[i]); }
        elegirParte (0);
    }
    ~VistaTeoria() override { lista.setModel (nullptr); }
    void elegirParte (int p)
    {
        parte = p; filas.clear(); String g; auto mete = [&] (const char* grupo, int i) { if (tx (grupo) != g) { g = tx (grupo); filas.push_back ({ -1, g }); } filas.push_back ({ i, {} }); };
        if (p == 0) for (int i = 0; i < (int) escalas().size(); ++i) { mete (escalas()[(size_t) i].grupo, i); filas.back().texto = tx (escalas()[(size_t) i].nombre); } else if (p == 1) for (int i = 0; i < (int) acordes().size(); ++i) { mete (acordes()[(size_t) i].grupo, i); filas.back().texto = tx (acordes()[(size_t) i].nombre); } else for (int i = 0; i < (int) guia().size(); ++i) filas.push_back ({ i, tx (guia()[(size_t) i].titulo) });
        for (int i = 0; i < 3; ++i) partes[i].setToggleState (i == p, juce::dontSendNotification); cual = 0; lista.updateContent(); lista.selectRow (p == 2 ? 0 : 1); mostrar();
    }
    void elegir (int p, int i) { elegirParte (p); for (int f = 0; f < (int) filas.size(); ++f) if (filas[(size_t) f].id == i) lista.selectRow (f); }
    std::vector<int> notasAcorde() const { std::vector<int> n; for (int x : acordes()[(size_t) cual].notas) n.push_back (48 + raiz.getSelectedId() - 1 + x); return n; }
    void tocar (const std::vector<std::vector<int>>& a) { e.motor.previa.callar = true; std::vector<int> antes; double t = 0.05; for (auto n : a) { n = acercar (n, antes); antes = n; for (int x : n) e.motor.previa.tocar (x, t, 0.85, 0.6f); e.motor.previa.tocar (n[0] - 12, t, 0.85, 0.5f); t += 0.9; } }
    void escuchar()
    {
        if (parte == 1) { e.motor.previa.callar = true; const auto n = notasAcorde(); double t = 0.05; for (int x : n) { e.motor.previa.tocar (x, t, 0.3, 0.6f); t += 0.16; } for (int x : n) e.motor.previa.tocar (x, t + 0.15, 1.6, 0.6f); return; }
        e.motor.previa.callar = true; double t = 0.05; auto p = escala (cual).pasos; p.push_back (12); const int r = 60 + raiz.getSelectedId() - 1; for (int x : p) { e.motor.previa.tocar (r + x, t, 0.22); t += 0.24; } for (int i = (int) p.size() - 1; --i >= 0;) { e.motor.previa.tocar (r + p[(size_t) i], t, 0.22); t += 0.24; }
    }
    // Un acorde por compas en la pista elegida, detras de lo ultimo que haya
    void ponerAcordes (std::vector<std::vector<int>> a)
    {
        auto p = sel.pista; if (p == nullptr || p->audio || p->automatica || p->soloRitmo()) { p = nullptr; for (auto& q : e.c.pistas) if (! q->audio && ! q->automatica && ! q->soloRitmo()) { p = q; break; } }
        if (p == nullptr) { e.aviso = tx ("Primero añade un instrumento en la pestaña Canción."); return; } if (e.congelada (p)) return;
        Clip k; const double cp = e.c.compas.negras(); for (auto& o : p->clips) k.inicio = juce::jmax (k.inicio, std::ceil ((o.inicio + o.largo) / cp - 1e-6) * cp); k.largo = cp * (double) a.size(); k.nombre = "Acordes"; std::vector<int> antes; double t = 0; for (auto n : a) { n = acercar (n, antes); antes = n; for (int x : n) k.notas.push_back ({ t, cp - 0.1, juce::jlimit (0, 127, x + 12), 0.7f }); t += cp; }
        e.cambiar ([&] { p->clips.push_back (k); }); sel.pista = p; sel.clip = (int) p->clips.size() - 1; sel.cambio(); e.aviso = "Acordes puestos en " + p->nombre + tx (", compás ") + String ((int) (k.inicio / cp + 1e-6) + 1) + ".";
    }
    void mostrar()
    {
        auto& t = texto; t.clear(); auto titulo = [&] (const String& s) { t.setFont (juce::FontOptions (22.f, juce::Font::bold)); t.setColour (juce::TextEditor::textColourId, col::luz); t.insertTextAtCaret (s + "\n"); }; auto parr = [&] (const char* rotulo_, const String& s) { if (rotulo_ != nullptr) { t.setFont (juce::FontOptions (13.f, juce::Font::bold)); t.setColour (juce::TextEditor::textColourId, juce::Colour (0xff5fc4b0)); t.insertTextAtCaret (tx (rotulo_) + "\n"); } t.setFont (juce::FontOptions (15.f)); t.setColour (juce::TextEditor::textColourId, col::crema); t.insertTextAtCaret (s + "\n\n"); };
        const int r = juce::jmax (0, raiz.getSelectedId() - 1); usar.setButtonText (parte == 0 ? tx ("Usar en la canción") : tx ("Poner en la pista")); usar.setVisible (parte < 2); oir.setVisible (parte < 2); raiz.setVisible (parte < 2);
        if (parte == 0) { const auto& q = escala (cual); titulo (tx (q.nombre)); String n; for (int x : q.pasos) n << nombreNota (r + x) << "   "; parr (nullptr, tx (q.caracter)); parr ("Notas", n); parr ("Cómo usarla", tx (q.uso)); parr ("Su nota especial", tx (q.color)); parr ("Cuidado con", tx (q.evita)); parr ("Dónde se oye", tx (q.generos)); String a; const auto& h = armoniaDe (q); for (int g = 1; g <= (int) h.pasos.size() && h.pasos.size() <= 8; ++g) { const auto c = delGrado (h, r, g, false); a << nombreNota (c[0]) << simboloDe (c) << "   "; } parr ("Acordes que encajan", a); }
        else if (parte == 1) { const auto& q = acordes()[(size_t) cual]; titulo (tx (q.nombre) + "   " + nombreNota (r) + tx (q.simbolo)); String n; for (int x : q.notas) n << nombreNota (r + x) << "   "; parr ("Notas", n); parr ("Cómo suena", tx (q.suena)); parr ("Cuándo usarlo", tx (q.uso)); parr ("Consejo", tx (q.consejo)); }
        else { const auto& q = guia()[(size_t) cual]; titulo (tx (q.titulo)); parr (nullptr, tx (q.texto)); }
        t.setCaretPosition (0); t.scrollEditorToPositionCaret (0, 0); const int n = parte == 0 ? (int) escala (cual).prog.size() : 0; for (int i = 0; i < 5; ++i) { suena[i].setVisible (i < n); pon[i].setVisible (i < n); } resized(); repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); if (parte < 2) { const auto k = piano.toFloat(); std::set<int> on; const int r = raiz.getSelectedId() - 1; if (parte == 0) for (int x : escala (cual).pasos) { on.insert (r + x); on.insert (r + x + 12); } else for (int x : acordes()[(size_t) cual].notas) on.insert (r + x); const float w = k.getWidth() / 21.f; int b = 0; for (int pase = 0; pase < 2; ++pase) { b = 0; for (int n = 0; n < 36; ++n) { const bool negra = juce::MidiMessage::isMidiNoteBlack (n); if (! negra) ++b; if (negra != (pase == 1)) continue; const auto t = negra ? juce::Rectangle<float> (k.getX() + w * (float) b - w * 0.3f, k.getY(), w * 0.6f, k.getHeight() * 0.62f) : juce::Rectangle<float> (k.getX() + w * (float) (b - 1), k.getY(), w - 1.5f, k.getHeight()); const bool si = on.count (n) > 0; g.setColour (si ? (n % 12 == r ? juce::Colour (0xffc8622e) : juce::Colour (0xff3f9c86)) : negra ? col::tinta : col::crema); g.fillRoundedRectangle (t, 2.5f); if (negra) { g.setColour (col::fondo); g.drawRoundedRectangle (t, 2.5f, 1.f); } if (si) rotulo (g, nombreNota (n), t.toNearestInt().removeFromBottom (18), 10.f, col::crema, true, juce::Justification::centred); } } }
        if (parte == 0) { const auto& q = escala (cual); g.setColour (col::panel); g.fillRoundedRectangle (progr.toFloat(), 7.f); rotulo (g, "Secuencias recomendadas", progr.withHeight (34).reduced (14, 0), 15.f, col::crema, true); auto r = progr.withTrimmedTop (34); for (auto& p : q.prog) { auto f = r.removeFromTop (altoFila()).reduced (14, 2); String a; for (auto& c : acordesDe (p, q, raiz.getSelectedId() - 1)) a << nombreNota (c[0]) << simboloDe (c) << "  "; rotulo (g, tx (p.nombre), f.removeFromTop (18), 13.5f, col::luz, true); rotulo (g, a, f.removeFromTop (18), 13.f, col::crema); g.setColour (col::cremaOscura); g.setFont (juce::FontOptions (12.f)); g.drawFittedText (tx (p.nota), f.removeFromTop (30), juce::Justification::topLeft, 2, 0.85f); } }
    }
    int altoFila() const { return juce::jmin (104, (progr.getHeight() - 38) / 5); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (10); auto izq = r.removeFromLeft (250); auto b = izq.removeFromTop (30); for (int i = 0; i < 3; ++i) partes[i].setBounds (b.removeFromLeft (izq.getWidth() / 3).reduced (2, 1)); izq.removeFromTop (6); lista.setBounds (izq); r.removeFromLeft (14); if (parte == 0) { progr = r.removeFromRight (372); r.removeFromRight (14); }
        if (parte < 2) { auto a = r.removeFromTop (30); raiz.setBounds (a.removeFromLeft (74)); a.removeFromLeft (8); oir.setBounds (a.removeFromLeft (110)); a.removeFromLeft (8); usar.setBounds (a.removeFromLeft (170)); r.removeFromTop (10); piano = r.removeFromTop (86); r.removeFromTop (8); } texto.setBounds (r);
        auto p = progr.withTrimmedTop (34); for (int i = 0; i < 5; ++i) { auto f = p.removeFromTop (altoFila()).reduced (12, 2); auto d = f.removeFromBottom (24); pon[i].setBounds (d.removeFromRight (130).reduced (0, 1)); d.removeFromRight (6); suena[i].setBounds (d.removeFromRight (84).reduced (0, 1)); }
    }
private:
    struct Fila { int id; String texto; }; static constexpr const char* tx_ = "Guía";
    int getNumRows() override { return (int) filas.size(); }
    void paintListBoxItem (int f, juce::Graphics& g, int w, int h, bool el) override { if (f < 0 || f >= (int) filas.size()) return; const auto& x = filas[(size_t) f]; if (x.id < 0) { rotulo (g, x.texto, { 10, 6, w - 14, h - 6 }, 12.f, juce::Colour (0xff5fc4b0), true); return; } if (el) { g.setColour (col::crema); g.fillRoundedRectangle (4.f, 1.f, (float) w - 8.f, (float) h - 2.f, 4.f); } rotulo (g, x.texto, { 16, 0, w - 22, h }, 14.f, el ? col::tinta : col::crema); }
    void selectedRowsChanged (int f) override { if (f < 0 || f >= (int) filas.size()) return; if (filas[(size_t) f].id < 0) { lista.selectRow (f + 1); return; } cual = filas[(size_t) f].id; mostrar(); }
    Estudio& e; Seleccion& sel; int parte = 0, cual = 0; std::vector<Fila> filas; Boton partes[3], oir { "Escuchar" }, usar, suena[5], pon[5]; juce::ListBox lista; juce::TextEditor texto; juce::ComboBox raiz; juce::Rectangle<int> progr, piano;
};

class VistaPlugins : public juce::Component // Descargar, actualizar y borrar
{
public:
    VistaPlugins (Estudio& x, Tienda& t) : e (x), tienda (t)
    {
        todos.onClick = [this] { std::vector<Producto> l; for (auto& p : e.catalogo.plugins) if (p.version.isNotEmpty() && tienda.estado (p) != Tienda::alDia) l.push_back (p); tienda.instalar (l, ventana()); }; mirar.onClick = [this] { tienda.mirar (true); }; carpeta.onClick = [this] { (e.carpeta != nullptr ? propios::raiz() : e.cargador.carpeta).startAsProcess(); }; for (auto* b : { &todos, &mirar, &carpeta }) addAndMakeVisible (b); vista.setViewedComponent (&marco, false); vista.setScrollBarsShown (true, false); addAndMakeVisible (vista); reconstruir();
    }
    void* ventana() { return getPeer() != nullptr ? getPeer()->getNativeHandle() : nullptr; }
    void reconstruir() { tarjetas.clear(); for (auto& p : e.todos (true)) marco.addAndMakeVisible (tarjetas.add (new Tarjeta (*this, p))); resized(); latir(); }
    void latir() { int faltan = 0; for (auto* t : tarjetas) { t->refrescar(); if (t->estado != Tienda::alDia && t->p.version.isNotEmpty()) ++faltan; } todos.setEnabled (faltan > 0 && ! tienda.trabajando); todos.setButtonText (faltan > 0 ? String ("Instalar todo (") + String (faltan) + ")" : tx ("Todo al día")); mirar.setEnabled (! tienda.trabajando); repaint(); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); rotulo (g, e.carpeta == nullptr ? tx ("Descarga los plugins que quieras. Se pueden usar aquí y en cualquier DAW. Una vez descargados no necesitan internet.") : e.carpeta->mirando ? tx ("Leyendo tus plugins... La primera vez puede tardar.") : tx ("Aquí salen los VST3 instalados en tu PC y los VST3 y SoundFonts (.sf2) que pongas en la carpeta de Olimpo."), { 16, 12, getWidth() - 490, 30 }, 14.f, col::cremaOscura); const auto r = getLocalBounds().removeFromBottom (36).reduced (16, 6); rotulo (g, tienda.mensaje, r, 14.f, col::luz, true); if (tienda.trabajando) { const auto b = r.withLeft (getWidth() - 320).reduced (0, 6).toFloat(); g.setColour (col::panel); g.fillRoundedRectangle (b, 4.f); g.setColour (juce::Colour (0xff3f9c86)); g.fillRoundedRectangle (b.withWidth (b.getWidth() * juce::jlimit (0.f, 1.f, tienda.avance.load())), 4.f); }
    }
    void resized() override { auto r = getLocalBounds(); auto a = r.removeFromTop (52).reduced (16, 11); todos.setBounds (a.removeFromRight (150)); a.removeFromRight (8); mirar.setBounds (a.removeFromRight (150)); a.removeFromRight (8); carpeta.setBounds (a.removeFromRight (130)); r.removeFromBottom (36); vista.setBounds (r); const int w = (r.getWidth() - 16 * 4 - 10) / 3, h = 286, n = tarjetas.size(); marco.setSize (r.getWidth() - 10, juce::jmax (1, (n + 2) / 3 * (h + 14))); for (int i = 0; i < n; ++i) tarjetas[i]->setBounds (16 + (i % 3) * (w + 16), (i / 3) * (h + 14), w, h); }

    struct Tarjeta : juce::Component
    {
        Tarjeta (VistaPlugins& x, Producto q) : v (x), p (std::move (q))
        {
            static const std::map<String, std::pair<const char*, int>> img { { "polytheist", { BinaryData::Polytheist_png, BinaryData::Polytheist_pngSize } }, { "hefesto", { BinaryData::Hefesto_png, BinaryData::Hefesto_pngSize } }, { "hermes", { BinaryData::Hermes_png, BinaryData::Hermes_pngSize } }, { "synth-atenea", { BinaryData::SynthAtenea_png, BinaryData::SynthAtenea_pngSize } }, { "bajo-hades", { BinaryData::BajoHades_png, BinaryData::BajoHades_pngSize } }, { "apolo", { BinaryData::Apolo_png, BinaryData::Apolo_pngSize } }, { "retro-loki", { BinaryData::RetroLoki_png, BinaryData::RetroLoki_pngSize } }, { "zeus", { BinaryData::Zeus_png, BinaryData::Zeus_pngSize } } };
            if (const auto i = img.find (p.id); i != img.end()) foto = juce::ImageCache::getFromMemory (i->second.first, i->second.second).rescaled (620, 372, juce::Graphics::highResamplingQuality);
            poner.onClick = [this] { v.tienda.instalar ({ p }, v.ventana()); }; quitar.onClick = [this] { if (seguro == 0) { seguro = 90; refrescar(); } else { seguro = 0; v.tienda.quitar (p, v.ventana()); } }; addAndMakeVisible (poner); addAndMakeVisible (quitar);
        }
        void refrescar() { if (seguro > 0) --seguro; if (++cuenta % 30 == 1 || v.tienda.trabajando != antes) { antes = v.tienda.trabajando; estado = v.tienda.estado (p); instalada = instalador::mirar (v.e.cargador.carpeta, p).version; } if (p.propio) instalada = {}; poner.setVisible (estado != Tienda::alDia); poner.setEnabled (p.version.isNotEmpty() && ! v.tienda.trabajando); poner.setButtonText (estado == Tienda::hayNueva ? "Actualizar" : "Descargar"); quitar.setVisible (estado != Tienda::sinInstalar && ! p.delPc()); quitar.setEnabled (! v.tienda.trabajando); quitar.setButtonText (seguro > 0 ? tx ("¿Seguro?") : String ("Borrar")); resized(); repaint(); }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat(); juce::Path c; c.addRoundedRectangle (r, 9.f); g.saveState(); g.reduceClipRegion (c); g.fillAll (col::panel); const auto a = getLocalBounds().removeFromTop (152); g.setColour (juce::Colour (p.color)); g.fillRect (a); if (foto.isValid()) { g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); const int alto = foto.getWidth() * a.getHeight() / a.getWidth(); g.drawImage (foto, a.getX(), a.getY(), a.getWidth(), a.getHeight(), 0, 0, foto.getWidth(), juce::jmin (alto, foto.getHeight())); } else rotulo (g, p.nombre.substring (0, 1), a, 70.f, col::crema, true, juce::Justification::centred); g.setColour (juce::Colour (p.color)); g.fillRect (0, 152, getWidth(), 5); g.restoreState();
            rotulo (g, p.nombre, { 14, 164, getWidth() - 28, 24 }, 18.f, col::crema, true); rotulo (g, p.malo ? "" : p.id.startsWith ("sf:") ? "SoundFont" : p.efecto ? "Efecto" : "Instrumento", { getWidth() - 110, 166, 96, 20 }, 12.f, col::tenue, false, juce::Justification::centredRight); g.setColour (col::cremaOscura); g.setFont (juce::FontOptions (13.f)); g.drawFittedText (p.descripcion, 14, 190, getWidth() - 28, 38, juce::Justification::topLeft, 2, 0.9f);
            String s; juce::Colour k = col::tenue; if (p.propio) { s = p.malo ? "No funciona" : p.delPc() ? "Instalado en tu PC" : "En tu carpeta"; k = p.malo ? juce::Colour (0xffe08a7a) : juce::Colour (0xff5fc4b0); } else if (estado == Tienda::alDia) { s = "Instalado " + instalada; k = juce::Colour (0xff5fc4b0); } else if (estado == Tienda::hayNueva) { s = p.version.isNotEmpty() ? "Hay nueva: " + p.version : "Instalado " + instalada; k = col::luz; } else s = Cargador::incluido (p.id) ? tx ("Ya viene dentro de Olimpo") : p.version.isEmpty() ? tx ("Conéctate para descargar") : String ((double) p.bytes / 1048576.0, 1) + " MB"; rotulo (g, s, { 14, 246, getWidth() - 220, 28 }, 13.f, k, true);
        }
        void resized() override { auto r = getLocalBounds().removeFromBottom (44).reduced (14, 8); quitar.setBounds (r.removeFromRight (84)); if (estado != Tienda::hayNueva) { poner.setBounds (r.withX (getWidth() - 114).withWidth (100)); } else { r.removeFromRight (6); poner.setBounds (r.removeFromRight (100)); } }
        VistaPlugins& v; Producto p; int estado = 0, seguro = 0, cuenta = 0; bool antes = false; String instalada; juce::Image foto; Boton poner, quitar;
    };
    juce::OwnedArray<Tarjeta> tarjetas;
private:
    Estudio& e; Tienda& tienda; Boton todos, mirar { "Buscar novedades" }, carpeta { "Abrir carpeta" }; juce::Viewport vista; juce::Component marco;
};
}
