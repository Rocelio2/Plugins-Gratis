#pragma once
#include "Tienda.h"
#include "Teoria.h"

namespace olimpo
{
namespace col = hefesto::col;
inline void rotulo (juce::Graphics& g, const String& s, juce::Rectangle<int> r, float alto, juce::Colour c, bool negrita = false, juce::Justification j = juce::Justification::centredLeft)
{ g.setColour (c); g.setFont (juce::FontOptions (alto, negrita ? juce::Font::bold : juce::Font::plain)); g.drawFittedText (s, r, j, 1, 0.75f); }

struct Boton : juce::TextButton { Boton (const String& t = {}, std::function<void()> f = {}) : TextButton (t) { onClick = std::move (f); setWantsKeyboardFocus (false); } };

// Lo que esta elegido en pantalla
struct BarraPan : public juce::Slider // La raya va del centro hacia el lado al que suena
{
    void poner (double v, const char* ayuda)
    {
        setSliderStyle (juce::Slider::LinearBar); setRange (-1, 1, 0.01); textFromValueFunction = [] (double x) { const int n = juce::roundToInt (std::abs (x) * 100); return n == 0 ? String ("Centro") : (x < 0 ? "Izq " : "Der ") + String (n); };
        setValue (v, juce::dontSendNotification); setDoubleClickReturnValue (true, 0); setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack); setTooltip (tx (ayuda)); updateText();
    }
    void paintOverChildren (juce::Graphics& g) override { const float m = (float) getWidth() * 0.5f, x = m + (float) getValue() * (m - 2.f), y = (float) getHeight() - 4.f; g.setColour (col::tenue); g.fillRect (m - 0.5f, y - 1.f, 1.f, 4.f); g.setColour (col::luz); g.fillRect (juce::jmin (m, x), y, std::abs (x - m), 2.f); }
};
struct Seleccion { PistaPtr pista; int clip = -1; std::function<void()> cambio, abrirNotas; std::function<void (PistaPtr)> exportar, grabar; std::function<void (UnidadPtr)> abrir; };

class Cabecera : public juce::Component // Mandos de una pista, a la izquierda
{
public:
    Cabecera (Estudio& x, Seleccion& s, PistaPtr p) : e (x), sel (s), pista (p)
    {
        auto pon = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (t); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        pon (mudo, "M", "Silenciar", [this] { pista->mandos->mudo = ! pista->mandos->mudo; }); pon (solo, "S", "Escuchar solo esta pista", [this] { pista->mandos->solo = ! pista->mandos->solo; });
        pon (hielo, "Congelar", "Guarda el sonido de la pista y saca sus plugins de la memoria. Se puede deshacer", [this] { if (pista->congelada != nullptr) e.descongelar (pista); else e.congelar (pista); });
        pon (mas, "...", "Más opciones", [this] { menu(); });
        vol.setSliderStyle (juce::Slider::LinearBar); vol.setRange (-60, 6, 0.1); vol.setSkewFactorFromMidPoint (-12); vol.setValue (pista->mandos->vol.load(), juce::dontSendNotification); vol.setDoubleClickReturnValue (true, 0);
        vol.textFromValueFunction = [] (double v) { return v < -59 ? String ("Mudo") : String (v, 1) + " dB"; }; vol.updateText(); vol.onValueChange = [this] { pista->mandos->vol = (float) vol.getValue(); }; vol.setColour (juce::Slider::trackColourId, pista->color.withMultipliedBrightness (0.75f)); vol.setTooltip ("Volumen");
        pan.poner (pista->mandos->pan.load(), "Paneo de la pista. Doble clic: centro"); pan.onValueChange = [this] { pista->mandos->pan = (float) pan.getValue(); }; addAndMakeVisible (vol); addAndMakeVisible (pan); refrescar();
    }
    void refrescar()
    {
        mudo.setToggleState (pista->mandos->mudo, juce::dontSendNotification); solo.setToggleState (pista->mandos->solo, juce::dontSendNotification); hielo.setToggleState (pista->congelada != nullptr, juce::dontSendNotification); hielo.setButtonText (pista->congelada != nullptr ? "Congelada" : "Congelar");
        const float a = pista->mandos->picoI.exchange (0), b = pista->mandos->picoD.exchange (0); nivel = juce::jmax (nivel * 0.86f, a, b); repaint();
    }
    void menu()
    {
        juce::PopupMenu m; const auto i = std::find (e.c.pistas.begin(), e.c.pistas.end(), pista) - e.c.pistas.begin();
        m.addItem ("Cambiar nombre", [this] { renombrar(); }); m.addItem ("Subir", i > 0, false, [this, i] { e.cambiar ([&] { std::swap (e.c.pistas[(size_t) i], e.c.pistas[(size_t) i - 1]); }, false); }); m.addItem ("Bajar", i + 1 < (int) e.c.pistas.size(), false, [this, i] { e.cambiar ([&] { std::swap (e.c.pistas[(size_t) i], e.c.pistas[(size_t) i + 1]); }, false); });
        m.addItem ("Exportar esta pista a WAV", [this] { sel.exportar (pista); }); m.addItem (tx ("Sonido por género"), pista->congelada == nullptr, false, [this] { sel.grabar (pista); }); m.addSeparator(); m.addItem ("Borrar pista", [this] { auto p = pista; auto& s = sel; auto& x = e; x.cambiar ([&] { auto& v = x.c.pistas; v.erase (std::remove (v.begin(), v.end(), p), v.end()); }, false); if (s.pista == p) { s.pista = x.c.pistas.empty() ? nullptr : x.c.pistas[0]; s.clip = -1; } s.cambio(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (mas));
    }
    void renombrar()
    {
        auto* t = new juce::TextEditor(); editor.reset (t); addAndMakeVisible (t); t->setBounds (14, 5, 140, 20); t->setText (pista->nombre, false); t->selectAll(); t->grabKeyboardFocus();
        SafePointer<Cabecera> yo (this); auto listo = [this, yo] { if (editor == nullptr) return; const auto n = editor->getText().trim(); if (n.isNotEmpty()) e.cambiar ([&] { pista->nombre = n; }, false); juce::MessageManager::callAsync ([yo] { if (yo != nullptr) yo->editor.reset(); }); }; t->onReturnKey = listo; t->onFocusLost = listo;
    }
    void mouseDown (const juce::MouseEvent&) override { sel.pista = pista; sel.clip = pista->clips.empty() ? -1 : 0; sel.cambio(); }
    void mouseDoubleClick (const juce::MouseEvent& m) override { if (m.y < 28) renombrar(); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().reduced (0, 1); g.setColour (sel.pista == pista ? col::panel.brighter (0.16f) : col::panel); g.fillRect (r); g.setColour (pista->color); g.fillRect (r.withWidth (6)); rotulo (g, pista->nombre, { 14, 5, 150, 20 }, 14.f, col::crema, true);
        const float v = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (nivel, -48.f) + 48.f) / 48.f); g.setColour (col::fondo); g.fillRect (getWidth() - 7, 6, 4, getHeight() - 12); g.setColour (nivel > 1.f ? juce::Colour (0xffb23a3a) : juce::Colour (0xff3f9c86)); const int h = (int) ((float) (getHeight() - 12) * v); g.fillRect (getWidth() - 7, getHeight() - 6 - h, 4, h);
    }
    void resized() override { mas.setBounds (getWidth() - 44, 5, 30, 20); solo.setBounds (getWidth() - 72, 5, 24, 20); mudo.setBounds (getWidth() - 100, 5, 24, 20); vol.setBounds (14, 32, 92, 22); pan.setBounds (110, 32, 46, 22); hielo.setBounds (160, 32, getWidth() - 174, 22); }
    PistaPtr pista;
private:
    Estudio& e; Seleccion& sel; Boton mudo, solo, hielo, mas; juce::Slider vol; BarraPan pan; std::unique_ptr<juce::TextEditor> editor; float nivel = 0;
};

class Lineas : public juce::Component, public juce::FileDragAndDropTarget // Los clips de todas las pistas sobre el tiempo
{
public:
    static constexpr int kRegla = 24, kAlto = 62; enum { kIzq = 236 };
    Lineas (Estudio& x, Seleccion& s) : e (x), sel (s) { setWantsKeyboardFocus (true); }
    double zoom = 14, desde = 0; int arriba = 0;
    float x (double beat) const { return (float) ((beat - desde) * zoom); } double beat (float px) const { return juce::jmax (0.0, desde + px / zoom); }
    static double redondear (double b, double paso) { return std::round (b / paso) * paso; }
    double paso (const juce::MouseEvent& m) const { return m.mods.isAltDown() ? 0.0625 : zoom > 30 ? 0.25 : 1.0; }
    juce::Rectangle<float> caja (int t, const Clip& k) const { return { x (k.inicio), (float) (kRegla + t * kAlto - arriba + 2), (float) (k.largo * zoom), (float) kAlto - 4 }; }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); const int n = (int) e.c.pistas.size(); g.saveState(); g.reduceClipRegion (0, kRegla, getWidth(), getHeight());
        for (int t = 0; t < n; ++t) { g.setColour (e.c.pistas[(size_t) t] == sel.pista ? col::panel.brighter (0.05f) : col::panel.withAlpha (0.6f)); g.fillRect (0, kRegla + t * kAlto - arriba + 1, getWidth(), kAlto - 2); }
        const double cada = zoom < 5 ? 16 : zoom < 9 ? 8 : zoom > 24 ? 1 : 4; for (double b = std::floor (desde / cada) * cada; x (b) < (float) getWidth(); b += cada) { g.setColour (col::tenue.withAlpha (std::fmod (b, 16) < 0.01 ? 0.45f : std::fmod (b, 4) < 0.01 ? 0.22f : 0.1f)); g.drawVerticalLine ((int) x (b), (float) kRegla, (float) getHeight()); }
        for (int t = 0; t < n; ++t)
        {
            auto& p = *e.c.pistas[(size_t) t]; for (int i = 0; i < (int) p.clips.size(); ++i)
            {
                auto& k = p.clips[(size_t) i]; const auto r = caja (t, k); if (r.getRight() < 0 || r.getX() > (float) getWidth()) continue; const bool el = &p == sel.pista.get() && i == sel.clip;
                g.setColour (p.color.withMultipliedBrightness (p.congelada != nullptr ? 0.45f : el ? 1.f : 0.72f)); g.fillRoundedRectangle (r, 5.f); g.setColour (el ? col::luz : p.color.darker (0.5f)); g.drawRoundedRectangle (r.reduced (0.5f), 5.f, el ? 1.8f : 1.f);
                g.saveState(); g.reduceClipRegion (r.reduced (3, 2).toNearestInt()); rotulo (g, k.nombre.isEmpty() ? p.nombre : k.nombre, r.toNearestInt().reduced (6, 2).withHeight (15), 11.5f, col::crema);
                const auto d = r.withTrimmedTop (17).reduced (2, 3); g.setColour (col::crema.withAlpha (0.8f));
                if (k.audio != nullptr && ! k.audio->dibujo.empty())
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
        if (n == 0) { rotulo (g, tx ("Empieza con el botón + Pista, o suelta aquí un sample"), getLocalBounds(), 18.f, col::tenue, true, juce::Justification::centred); }
        g.setColour (col::cremaOscura); g.fillRect (0, 0, getWidth(), kRegla); if (e.c.bucle) { g.setColour (juce::Colour (0xff3f9c86)); g.fillRect (x (e.c.bucleDesde), 0.f, (float) ((e.c.bucleHasta - e.c.bucleDesde) * zoom), 7.f); }
        for (double b = std::floor (desde / 4) * 4; x (b) < (float) getWidth(); b += 4) { const int c = (int) (b / 4), salto = zoom < 5 ? 8 : zoom < 9 ? 4 : zoom < 16 ? 2 : 1; g.setColour (col::tinta.withAlpha (0.5f)); g.drawVerticalLine ((int) x (b), 15.f, (float) kRegla); if (c % salto == 0) rotulo (g, String (c + 1), { (int) x (b) + 4, 7, 50, 16 }, 11.5f, col::tinta); }
        g.setColour (col::luz); const float px = x (e.motor.posicion.load()); g.fillRect (px - 0.75f, 0.f, 1.5f, (float) getHeight());
    }
    bool buscar (juce::Point<int> m, int& t, int& i) const
    {
        t = (m.y - kRegla + arriba) / kAlto; i = -1; if (m.y < kRegla || t < 0 || t >= (int) e.c.pistas.size()) { t = -1; return false; } auto& k = e.c.pistas[(size_t) t]->clips; for (int q = (int) k.size(); --q >= 0;) if (caja (t, k[(size_t) q]).contains (m.toFloat())) { i = q; return true; } return false;
    }
    void mouseMove (const juce::MouseEvent& m) override { int t, i; const bool h = buscar (m.getPosition(), t, i); setMouseCursor (h && caja (t, e.c.pistas[(size_t) t]->clips[(size_t) i]).getRight() - m.position.x < 9 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& m) override
    {
        grabKeyboardFocus(); modo = nada; primera = true; if (m.y < kRegla) { modo = regla; ancla = beat (m.position.x); return; }
        int t, i; const bool hay = buscar (m.getPosition(), t, i); if (t < 0) return; sel.pista = e.c.pistas[(size_t) t]; sel.clip = i; sel.cambio(); if (! hay) { repaint(); return; }
        const auto k = sel.pista->clips[(size_t) i]; if (m.mods.isPopupMenu()) { menu(); return; } original = k; modo = caja (t, k).getRight() - m.position.x < 9 ? estirar : mover; ancla = beat (m.position.x); repaint();
    }
    void mouseDrag (const juce::MouseEvent& m) override
    {
        if (modo == regla) { if (std::abs (m.getDistanceFromDragStartX()) < 5) return; double a = redondear (ancla, 4), z = redondear (beat (m.position.x), 4); if (a > z) std::swap (a, z); if (z - a >= 1) { e.cambiar ([&] { e.c.bucle = true; e.c.bucleDesde = a; e.c.bucleHasta = z; }, false); arrastroRegla = true; } return; }
        if ((modo != mover && modo != estirar) || sel.pista == nullptr || sel.clip < 0 || std::abs (m.getDistanceFromDragStartX()) + std::abs (m.getDistanceFromDragStartY()) < 4 || e.congelada (sel.pista)) return; const double q = paso (m), d = beat (m.position.x) - ancla;
        if (modo == estirar) { const double max = original.audio != nullptr ? (original.audio->segundos() - original.salto) * e.c.tempo / 60.0 : kEterno, l = juce::jlimit (juce::jmin (q, max), max, redondear (original.inicio + original.largo + d, q) - original.inicio); e.cambiar ([&] { sel.pista->clips[(size_t) sel.clip].largo = l; }, primera); }
        else
        {
            const int t = juce::jlimit (0, (int) e.c.pistas.size() - 1, (m.y - kRegla + arriba) / kAlto); auto otra = e.c.pistas[(size_t) t]; const double ini = juce::jmax (0.0, redondear (original.inicio + d, q));
            e.cambiar ([&] { auto& v = sel.pista->clips; if (otra != sel.pista && otra->audio == sel.pista->audio && otra->congelada == nullptr) { auto k = v[(size_t) sel.clip]; v.erase (v.begin() + sel.clip); otra->clips.push_back (k); sel.pista = otra; sel.clip = (int) otra->clips.size() - 1; } sel.pista->clips[(size_t) sel.clip].inicio = ini; }, primera);
        }
        primera = false; repaint();
    }
    void mouseUp (const juce::MouseEvent& m) override { if (modo == regla && ! arrastroRegla) e.motor.saltar = redondear (beat (m.position.x), 1); if (modo == regla) { arrastroRegla = false; if (! e.motor.tocando) e.motor.posicion = redondear (ancla, 1); } if (! primera) sel.cambio(); modo = nada; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent& m) override { int t, i; if (m.y < kRegla) return; const bool hay = buscar (m.getPosition(), t, i); if (t < 0) return; auto p = e.c.pistas[(size_t) t]; if (p->audio) return; if (! hay) nuevoClip (p, std::floor (beat (m.position.x) / 4) * 4); sel.abrirNotas(); }
    void nuevoClip (PistaPtr p, double en) { if (e.congelada (p)) return; Clip k; k.inicio = en; k.largo = 16; for (auto& o : p->clips) if (o.inicio > en) k.largo = juce::jmin (k.largo, o.inicio - en); e.cambiar ([&] { p->clips.push_back (k); }); sel.pista = p; sel.clip = (int) p->clips.size() - 1; sel.cambio(); }
    void duplicar() { if (sel.pista == nullptr || sel.clip < 0 || e.congelada (sel.pista)) return; auto k = sel.pista->clips[(size_t) sel.clip]; k.inicio += k.audio != nullptr ? std::ceil (k.largo) : k.largo; e.cambiar ([&] { sel.pista->clips.push_back (k); }); sel.clip = (int) sel.pista->clips.size() - 1; sel.cambio(); }
    void borrar() { if (sel.pista == nullptr || sel.clip < 0 || e.congelada (sel.pista)) return; e.cambiar ([&] { sel.pista->clips.erase (sel.pista->clips.begin() + sel.clip); }); sel.clip = -1; sel.cambio(); }
    void cortar (double en)
    {
        if (sel.pista == nullptr || sel.clip < 0 || e.congelada (sel.pista)) return; auto a = sel.pista->clips[(size_t) sel.clip], b = a; const double d = en - a.inicio; if (d < 0.05 || d > a.largo - 0.05) { e.aviso = tx ("Pon la línea de reproducción dentro del clip para cortarlo ahí."); return; }
        a.largo = d; b.inicio = en; b.largo -= d; b.salto += d * 60.0 / e.c.tempo; a.notas.clear(); b.notas.clear(); for (auto n : sel.pista->clips[(size_t) sel.clip].notas) { if (n.inicio < d) { auto m = n; m.largo = juce::jmin (m.largo, d - m.inicio); a.notas.push_back (m); if (n.inicio + n.largo > d + 0.01) { n.largo -= d - n.inicio; n.inicio = 0; b.notas.push_back (n); } } else { n.inicio -= d; b.notas.push_back (n); } }
        e.cambiar ([&] { sel.pista->clips[(size_t) sel.clip] = a; sel.pista->clips.push_back (b); }); sel.cambio();
    }
    void menu()
    {
        juce::PopupMenu m; const bool au = sel.pista->clips[(size_t) sel.clip].audio != nullptr; if (! au) m.addItem ("Editar notas", [this] { sel.abrirNotas(); }); m.addItem ("Duplicar  (Ctrl+D)", [this] { duplicar(); }); m.addItem (tx ("Cortar en la línea"), [this] { cortar (e.motor.posicion.load()); });
        if (au) { juce::PopupMenu v; for (int d : { -12, -6, -3, 0, 3, 6 }) v.addItem (String (d) + " dB", [this, d] { if (! e.congelada (sel.pista)) e.cambiar ([&] { sel.pista->clips[(size_t) sel.clip].ganancia = juce::Decibels::decibelsToGain ((float) d); }); }); m.addSubMenu ("Volumen del sample", v); } m.addSeparator(); m.addItem ("Borrar  (Supr)", [this] { borrar(); }); m.showMenuAsync ({});
    }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { borrar(); return true; } if (k == juce::KeyPress ('d', juce::ModifierKeys::commandModifier, 0)) { duplicar(); return true; } return false; }
    void mouseWheelMove (const juce::MouseEvent& m, const juce::MouseWheelDetails& w) override
    {
        if (m.mods.isCommandDown()) { const double b = beat (m.position.x); zoom = juce::jlimit (2.5, 80.0, zoom * (1 + w.deltaY)); desde = juce::jmax (0.0, b - m.position.x / zoom); }
        else if (m.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY)) desde = juce::jmax (0.0, desde - (w.deltaX + w.deltaY) * 220 / zoom); else { arriba = juce::jlimit (0, juce::jmax (0, (int) e.c.pistas.size() * kAlto + kRegla - getHeight()), arriba - (int) (w.deltaY * 160)); if (alMover) alMover(); } repaint();
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& s : f) if (s.endsWithIgnoreCase (".wav") || s.endsWithIgnoreCase (".mp3") || s.endsWithIgnoreCase (".flac") || s.endsWithIgnoreCase (".ogg") || s.endsWithIgnoreCase (".aif") || s.endsWithIgnoreCase (".aiff") || esMidi (s)) return true; return false; }
    void filesDropped (const juce::StringArray& f, int px, int y) override { const int t = (y - kRegla + arriba) / kAlto; PistaPtr p = t >= 0 && t < (int) e.c.pistas.size() ? e.c.pistas[(size_t) t] : nullptr; for (auto& s : f) if (esMidi (s)) alMidi (juce::File (s), std::floor (beat ((float) px) / 4) * 4); else e.ponerSample (juce::File (s), p, redondear (beat ((float) px), 1)); sel.cambio(); }
    static bool esMidi (const String& s) { return s.endsWithIgnoreCase (".mid") || s.endsWithIgnoreCase (".midi"); }
    std::function<void()> alMover; std::function<void (juce::File, double)> alMidi;
private:
    enum Modo { nada, mover, estirar, regla }; Estudio& e; Seleccion& sel; Modo modo = nada; Clip original; double ancla = 0; bool primera = true, arrastroRegla = false;
};

class VistaCancion : public juce::Component // Cabeceras + lineas
{
public:
    VistaCancion (Estudio& x, Seleccion& s) : lineas (x, s), e (x), sel (s) { addAndMakeVisible (lineas); addAndMakeVisible (marco); lineas.alMover = [this] { colocar(); }; lineas.alMidi = [this] (juce::File f, double b) { abrirMidi (f, b); }; pista.setTooltip (tx ("Añade un instrumento, un ritmo o un sample")); pista.onClick = [this] { menu(); }; addAndMakeVisible (pista); }
    void reconstruir() { bool igual = cabeceras.size() == (int) e.c.pistas.size(); for (int i = 0; igual && i < cabeceras.size(); ++i) igual = cabeceras[i]->pista == e.c.pistas[(size_t) i]; if (! igual) { cabeceras.clear(); for (auto& p : e.c.pistas) marco.addAndMakeVisible (cabeceras.add (new Cabecera (e, sel, p))); } colocar(); }
    void latir() { for (auto* c : cabeceras) c->refrescar(); if (e.motor.tocando || e.motor.sigueDaw) { const float x = lineas.x (e.motor.posicion.load()); if (x > (float) lineas.getWidth() - 20 || x < 0) lineas.desde = juce::jmax (0.0, e.motor.posicion.load() - 2); } lineas.repaint(); }
    void colocar() { for (int i = 0; i < cabeceras.size(); ++i) cabeceras[i]->setBounds (0, i * Lineas::kAlto - lineas.arriba, Lineas::kIzq, Lineas::kAlto); }
    void menu()
    {
        juce::PopupMenu m; m.addSectionHeader ("Instrumentos"); String grupo; for (auto& p : e.todos()) if (! p.efecto) { if (const String g = ! p.propio ? "" : p.delPc() ? "Instalados en tu PC" : "De tu carpeta"; g != grupo) { grupo = g; m.addSectionHeader (g); } const bool hay = e.cargador.disponible (p); m.addItem (hay ? p.nombre : p.nombre + "  (descargar)", [this, id = p.id, hay] { if (! hay) { if (irAPlugins) irAPlugins(); return; } if (auto t = e.nuevaPista (id)) { sel.pista = t; sel.clip = t->clips.empty() ? -1 : 0; } sel.cambio(); }); }
        m.addSectionHeader ("Audio"); m.addItem ("Cargar un sample", [this] { selector = std::make_unique<juce::FileChooser> ("Elige un sample", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { e.ponerSample (c.getResult(), sel.pista, std::floor (e.motor.posicion.load())); sel.cambio(); } }); });
        if (e.carpeta != nullptr) // cada subcarpeta de Audios, en su propio menu
        {
            juce::PopupMenu todo; const auto base = propios::raiz().getChildFile ("Audios"); std::map<String, juce::PopupMenu> sub; auto pon = [this] (juce::PopupMenu& x, const juce::File& f) { x.addItem (f.getFileName(), [this, f] { e.ponerSample (f, sel.pista, std::floor (juce::jmax (0.0, e.motor.posicion.load()))); sel.cambio(); }); };
            for (auto& f : e.carpeta->audios) { const auto d = f.getParentDirectory(); if (d == base) pon (todo, f); else pon (sub[d.getRelativePathFrom (base)], f); } for (auto& x : sub) todo.addSubMenu (x.first, x.second); if (e.carpeta->audios.isEmpty()) todo.addItem (tx ("Está vacía. Pon ahí tus audios"), false, false, [] {}); todo.addSeparator(); todo.addItem ("Abrir la carpeta Audios", [base] { base.startAsProcess(); }); m.addSubMenu ("De tu carpeta Audios", todo);
        }
        m.addItem (tx ("Grabar voz o un instrumento"), [this] { sel.grabar (nullptr); }); m.addItem ("Abrir un archivo MIDI", [this] { selector = std::make_unique<juce::FileChooser> ("Elige un archivo MIDI", juce::File(), "*.mid;*.midi"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) abrirMidi (c.getResult(), 0); }); });
        m.addItem (tx ("Pista de audio vacía"), [this] { sel.pista = e.nuevaPista ({}); sel.clip = -1; sel.cambio(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (pista));
    }
    // Las notas de un MIDI no traen sonido: se pregunta con que instrumento suenan
    void abrirMidi (const juce::File& f, double beat)
    {
        juce::PopupMenu m; m.addSectionHeader (tx ("¿Con qué instrumento suena?")); int n = 0; for (auto& p : e.todos()) if (! p.efecto && p.id != "hefesto" && e.cargador.disponible (p)) { ++n; m.addItem (p.nombre, [this, f, beat, id = p.id] { if (e.ponerMidi (f, id, beat)) { sel.pista = e.c.pistas.back(); sel.clip = 0; } sel.cambio(); }); }
        if (n == 0) { e.aviso = tx ("Descarga primero un instrumento en la pestaña Plugins para que suenen las notas."); if (irAPlugins) irAPlugins(); return; } m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (pista));
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::fondo); }
    void resized() override { pista.setBounds (4, 1, Lineas::kIzq - 8, Lineas::kRegla - 3); marco.setBounds (0, Lineas::kRegla, Lineas::kIzq, getHeight() - Lineas::kRegla); lineas.setBounds (Lineas::kIzq, 0, getWidth() - Lineas::kIzq, getHeight()); colocar(); }
    Lineas lineas; std::function<void()> irAPlugins;
private:
    Estudio& e; Seleccion& sel; juce::Component marco; juce::OwnedArray<Cabecera> cabeceras; Boton pista { "+ Pista" }; std::unique_ptr<juce::FileChooser> selector;
};
}
