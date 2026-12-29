#pragma once
#include "Editor.h"
#include "Envolvente.h"

// Olimpo como plugin: una biblioteca de sonidos para elegir y tocar, con varios instrumentos a la vez.
// El estudio con pistas es solo para el programa de escritorio (Editor.h)
namespace olimpo
{
namespace noche { const juce::Colour fondo (0xff12151d), panel (0xff1a1f2b), panel2 (0xff252c3b), borde (0xff3a4459), texto (0xffece8dd), tenue (0xff98a1b5), oro (0xffe5b650), tinta (0xff1c1709), verde (0xff5fc4b0), rojo (0xffe08a7a); }

class AspectoNoche : public hefesto::Aspecto
{
public:
    AspectoNoche()
    {
        setColour (juce::TextButton::buttonColourId, noche::panel2); setColour (juce::TextButton::textColourOffId, noche::texto); setColour (juce::TextButton::buttonOnColourId, noche::oro); setColour (juce::TextButton::textColourOnId, noche::tinta);
        setColour (juce::ComboBox::backgroundColourId, noche::panel2); setColour (juce::ComboBox::textColourId, noche::texto); setColour (juce::ComboBox::arrowColourId, noche::tenue); setColour (juce::ComboBox::outlineColourId, noche::panel2);
        setColour (juce::PopupMenu::backgroundColourId, noche::panel2); setColour (juce::PopupMenu::textColourId, noche::texto); setColour (juce::PopupMenu::headerTextColourId, noche::oro); setColour (juce::PopupMenu::highlightedBackgroundColourId, noche::oro); setColour (juce::PopupMenu::highlightedTextColourId, noche::tinta);
        setColour (juce::TextEditor::backgroundColourId, noche::panel2); setColour (juce::TextEditor::textColourId, noche::texto); setColour (juce::TextEditor::outlineColourId, noche::borde); setColour (juce::TextEditor::focusedOutlineColourId, noche::oro); setColour (juce::TextEditor::highlightColourId, noche::oro.withAlpha (0.4f)); setColour (juce::TextEditor::highlightedTextColourId, noche::texto); setColour (juce::CaretComponent::caretColourId, noche::oro);
        setColour (juce::Slider::rotarySliderFillColourId, noche::oro); setColour (juce::Slider::trackColourId, noche::oro.withAlpha (0.55f)); setColour (juce::Slider::backgroundColourId, noche::panel2); setColour (juce::Slider::textBoxTextColourId, noche::texto); setColour (juce::ScrollBar::thumbColourId, noche::borde);
        setColour (juce::TooltipWindow::backgroundColourId, noche::texto); setColour (juce::TooltipWindow::textColourId, noche::tinta); setColour (juce::BubbleComponent::backgroundColourId, noche::panel2); setColour (juce::BubbleComponent::outlineColourId, noche::borde);
        setColour (juce::AlertWindow::backgroundColourId, noche::panel); setColour (juce::AlertWindow::textColourId, noche::texto); setColour (juce::AlertWindow::outlineColourId, noche::borde); setColour (juce::Label::textColourId, noche::texto);
    }
};

inline juce::Image fotoDe (const String& id)
{
    static std::map<String, juce::Image> hechas; if (const auto i = hechas.find (id); i != hechas.end()) return i->second;
    static const std::map<String, std::pair<const char*, int>> l { { "polytheist", { BinaryData::Polytheist_png, BinaryData::Polytheist_pngSize } }, { "hefesto", { BinaryData::Hefesto_png, BinaryData::Hefesto_pngSize } }, { "hermes", { BinaryData::Hermes_png, BinaryData::Hermes_pngSize } }, { "dioniso", { BinaryData::Dioniso_png, BinaryData::Dioniso_pngSize } }, { "synth-atenea", { BinaryData::SynthAtenea_png, BinaryData::SynthAtenea_pngSize } }, { "bajo-hades", { BinaryData::BajoHades_png, BinaryData::BajoHades_pngSize } }, { "apolo", { BinaryData::Apolo_png, BinaryData::Apolo_pngSize } }, { "retro-loki", { BinaryData::RetroLoki_png, BinaryData::RetroLoki_pngSize } }, { "zeus", { BinaryData::Zeus_png, BinaryData::Zeus_pngSize } } };
    juce::Image m; if (const auto i = l.find (id); i != l.end()) if (const auto g = juce::ImageFileFormat::loadFrom (i->second.first, (size_t) i->second.second); g.isValid()) m = g.rescaled (520, juce::jmax (1, 520 * g.getHeight() / g.getWidth()), juce::Graphics::highResamplingQuality); hechas[id] = m; return m;
}
// La foto del instrumento recortada a ese hueco, desde arriba. Sin foto, su color y su inicial
inline void pintarFoto (juce::Graphics& g, const String& id, const String& nombre, juce::Colour c, juce::Rectangle<int> r, float redondo = 5.f)
{
    juce::Graphics::ScopedSaveState s (g); juce::Path p; p.addRoundedRectangle (r.toFloat(), redondo); g.reduceClipRegion (p); g.setColour (c); g.fillRect (r); const auto f = fotoDe (id);
    if (! f.isValid()) { rotulo (g, nombre.substring (0, 1), r, (float) r.getHeight() * 0.6f, noche::texto, true, juce::Justification::centred); return; }
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); int w = f.getWidth(), h = w * r.getHeight() / juce::jmax (1, r.getWidth()); if (h > f.getHeight()) { h = f.getHeight(); w = h * r.getWidth() / juce::jmax (1, r.getHeight()); } g.drawImage (f, r.getX(), r.getY(), r.getWidth(), r.getHeight(), (f.getWidth() - w) / 2, 0, w, h);
}
inline void estrella (juce::Graphics& g, juce::Rectangle<int> r, bool llena, juce::Colour c) { juce::Path p; const auto q = r.toFloat(); p.addStar (q.getCentre(), 5, q.getWidth() * 0.22f, q.getWidth() * 0.46f); g.setColour (c); if (llena) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.2f)); }

// Palabras para filtrar. Un clic elige una y otro clic la suelta. Las que no darian nada salen apagadas
class Palabras : public juce::Component
{
public:
    void poner (std::vector<String> t) { textos = std::move (t); vale.assign (textos.size(), true); } int elegida = -1; std::vector<bool> vale; std::function<void()> cambio;
    int alto (int w) const { int y = 0; sitios (w, &y); return y; }
    juce::Rectangle<int> sitio (int i) const { return sitios (getWidth(), nullptr)[(size_t) i]; }
    void paint (juce::Graphics& g) override
    {
        const auto l = sitios (getWidth(), nullptr); for (int i = 0; i < (int) l.size(); ++i) { const bool si = i == elegida, v = vale[(size_t) i]; g.setColour (si ? noche::oro : i == encima && v ? noche::borde : noche::panel2); g.fillRoundedRectangle (l[(size_t) i].toFloat(), 12.f); rotulo (g, textos[(size_t) i], l[(size_t) i], 13.f, si ? noche::tinta : v ? noche::texto : noche::tenue.withAlpha (0.45f), si, juce::Justification::centred); }
    }
    void mouseMove (const juce::MouseEvent& m) override { const int a = cual (m.getPosition()); if (a != encima) { encima = a; repaint(); } } void mouseExit (const juce::MouseEvent&) override { encima = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& m) override { const int i = cual (m.getPosition()); if (i < 0 || (! vale[(size_t) i] && i != elegida)) return; elegida = i == elegida ? -1 : i; repaint(); if (cambio) cambio(); }
private:
    std::vector<juce::Rectangle<int>> sitios (int w, int* fin) const { std::vector<juce::Rectangle<int>> l; int x = 0, y = 0; for (auto& t : textos) { const int a = juce::jmin (juce::jmax (40, w), juce::roundToInt (juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (13.f, juce::Font::bold)), t)) + 22); if (x > 0 && x + a > w) { x = 0; y += 29; } l.push_back ({ x, y, a, 24 }); x += a + 6; } if (fin != nullptr) *fin = l.empty() ? 0 : y + 24; return l; }
    int cual (juce::Point<int> p) const { const auto l = sitios (getWidth(), nullptr); for (int i = 0; i < (int) l.size(); ++i) if (l[(size_t) i].contains (p)) return i; return -1; } std::vector<String> textos; int encima = -1;
};

// Una linea de la biblioteca: un sonido, una combinacion, un SoundFont o un sonido guardado por el usuario
struct Fila { enum Que { timbre, combo, mio }; int que = timbre, combo_ = -1, clase = -1; unsigned estilos = 0; Timbre t; juce::File archivo; String nombre, de, clave, busca; juce::Colour color; bool listo = true; };

class ListaSonidos : public juce::Component // Dibuja solo lo que se ve
{
public:
    static constexpr int kAlto = 34; std::vector<const Fila*> filas; const std::set<String>* favoritos = nullptr; String actual; std::function<void (int)> elegir, sumar, marcar, menu;
    void poner (std::vector<const Fila*> l) { filas = std::move (l); encima = -1; setSize (getWidth(), juce::jmax (1, (int) filas.size() * kAlto)); repaint(); }
    juce::Rectangle<int> zonaCapa (int i) const { return { getWidth() - 84, i * kAlto + 5, 74, kAlto - 10 }; }
    void paint (juce::Graphics& g) override
    {
        const auto z = g.getClipBounds(); const int w = getWidth(); for (int i = juce::jmax (0, z.getY() / kAlto); i < (int) filas.size() && i * kAlto < z.getBottom(); ++i)
        {
            const auto& f = *filas[(size_t) i]; const int y = i * kAlto; const bool es = f.clave == actual, fav = favoritos != nullptr && favoritos->count (f.clave) > 0; const juce::Rectangle<int> r (0, y, w, kAlto - 2); g.setColour (es ? noche::oro.withAlpha (0.2f) : i == encima ? noche::panel2 : noche::panel); g.fillRoundedRectangle (r.toFloat(), 5.f); if (es) { g.setColour (noche::oro); g.drawRoundedRectangle (r.toFloat().reduced (0.7f), 5.f, 1.4f); }
            estrella (g, { 8, y + 8, 17, 17 }, fav, fav ? noche::oro : noche::tenue.withAlpha (0.6f)); g.setColour (f.color); g.fillRoundedRectangle (34.f, (float) y + 8, 4.f, (float) kAlto - 18, 2.f); const int util = w - 48 - 90, a = util * 48 / 100, b = util * 28 / 100; const auto tinta = f.listo ? noche::texto : noche::tenue.withAlpha (0.6f);
            rotulo (g, f.nombre, { 48, y, a - 8, kAlto - 2 }, 15.f, tinta, es); rotulo (g, f.de, { 48 + a, y, b - 8, kAlto - 2 }, 13.f, f.listo ? f.color.brighter (0.7f).withMultipliedSaturation (0.7f) : tinta); rotulo (g, f.clase >= 0 ? tx (clase (f.clase)) : String(), { 48 + a + b, y, util - a - b - 6, kAlto - 2 }, 13.f, noche::tenue);
            if (i == encima || es) { const auto q = zonaCapa (i); if (f.listo && f.que == Fila::timbre) { g.setColour (sobreCapa && i == encima ? noche::oro : noche::borde); g.fillRoundedRectangle (q.toFloat(), 4.f); rotulo (g, "+ Capa", q, 13.f, sobreCapa && i == encima ? noche::tinta : noche::texto, false, juce::Justification::centred); } } if (! f.listo) rotulo (g, "Sin instalar", zonaCapa (i), 12.f, noche::tenue, false, juce::Justification::centredRight);
        }
    }
    void mouseMove (const juce::MouseEvent& m) override { const int i = cual (m.y); const bool c = i >= 0 && zonaCapa (i).contains (m.getPosition()); if (i != encima || c != sobreCapa) { encima = i; sobreCapa = c; repaint(); } } void mouseExit (const juce::MouseEvent&) override { encima = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& m) override { const int i = cual (m.y); if (i < 0) return; if (m.mods.isPopupMenu()) { if (menu) menu (i); return; } if (m.x < 32) { if (marcar) marcar (i); return; } if (zonaCapa (i).contains (m.getPosition()) && filas[(size_t) i]->listo && filas[(size_t) i]->que == Fila::timbre) { if (sumar) sumar (i); return; } if (elegir) elegir (i); }
private:
    int cual (int y) const { const int i = y / kAlto; return y >= 0 && i < (int) filas.size() ? i : -1; } int encima = -1; bool sobreCapa = false;
};

class Lateral : public juce::Component // De que instrumento son los sonidos que se ven
{
public:
    struct Entrada { String id, nombre, sub; juce::Colour color; bool foto = false; }; std::vector<Entrada> l; String elegida; std::function<void()> cambio;
    juce::Rectangle<int> sitio (int i) const { int y = 0; for (int k = 0; k < i; ++k) y += l[(size_t) k].foto ? 48 : 32; return { 0, y, getWidth(), l[(size_t) i].foto ? 46 : 30 }; }
    int alto() const { return l.empty() ? 1 : sitio ((int) l.size() - 1).getBottom(); }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < (int) l.size(); ++i) { const auto& x = l[(size_t) i]; auto r = sitio (i); const bool si = x.id == elegida; g.setColour (si ? noche::oro.withAlpha (0.2f) : i == encima ? noche::panel2 : noche::panel); g.fillRoundedRectangle (r.toFloat(), 5.f); if (si) { g.setColour (noche::oro); g.drawRoundedRectangle (r.toFloat().reduced (0.7f), 5.f, 1.4f); }
            if (! x.foto) { rotulo (g, x.nombre, r.reduced (12, 0).withTrimmedRight (38), 14.f, noche::texto, si); rotulo (g, x.sub, r.reduced (10, 0), 12.f, noche::tenue, false, juce::Justification::centredRight); continue; }
            pintarFoto (g, x.id, x.nombre, x.color, r.removeFromLeft (66).reduced (5), 4.f); r.removeFromLeft (4); rotulo (g, x.nombre, r.removeFromTop (26).withTrimmedTop (4), 14.f, noche::texto, si); rotulo (g, x.sub, r.withTrimmedBottom (3), 12.f, noche::tenue); }
    }
    void mouseMove (const juce::MouseEvent& m) override { const int a = cual (m.getPosition()); if (a != encima) { encima = a; repaint(); } } void mouseExit (const juce::MouseEvent&) override { encima = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& m) override { if (const int i = cual (m.getPosition()); i >= 0) { elegida = l[(size_t) i].id; repaint(); if (cambio) cambio(); } }
private:
    int cual (juce::Point<int> p) const { for (int i = 0; i < (int) l.size(); ++i) if (sitio (i).contains (p)) return i; return -1; } int encima = -1;
};

// Lo que suena ahora, siempre a la vista encima de la lista. La parte marcada es la que cambia al elegir un sonido
class Capas : public juce::Component, public juce::SettableTooltipClient
{
public:
    struct Uno { String nombre; juce::Colour color; bool activa = true; }; std::vector<Uno> l; int elegida = 0; bool sumando = false; std::function<void (int)> elegir, quitar; std::function<void()> sumar;
    int ancho() const { return juce::jlimit (80, 220, (getWidth() - 132) / juce::jmax (1, (int) l.size())); } juce::Rectangle<int> sitio (int i) const { return { i * ancho(), 0, ancho() - 6, getHeight() }; } juce::Rectangle<int> mas() const { return { (int) l.size() * ancho(), 0, juce::jmin (126, getWidth() - (int) l.size() * ancho()), getHeight() }; }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < (int) l.size(); ++i) { const auto r = sitio (i); const bool si = i == elegida && ! sumando; g.setColour (l[(size_t) i].color.withMultipliedBrightness (l[(size_t) i].activa ? 0.8f : 0.35f)); g.fillRoundedRectangle (r.toFloat(), 5.f); if (si) { g.setColour (noche::oro); g.drawRoundedRectangle (r.toFloat().reduced (1), 5.f, 2.f); } rotulo (g, l[(size_t) i].nombre, r.reduced (10, 0).withTrimmedRight (16), 13.f, juce::Colours::white, si); if (l.size() > 1) rotulo (g, "x", r.withTrimmedLeft (r.getWidth() - 20), 13.f, juce::Colours::white.withAlpha (0.8f)); }
        if (l.size() < (size_t) Estudio::kPartes) { const auto r = mas(); g.setColour (sumando ? noche::oro : noche::borde); if (sumando) g.fillRoundedRectangle (r.toFloat(), 5.f); else g.drawRoundedRectangle (r.toFloat().reduced (0.7f), 5.f, 1.4f); rotulo (g, l.empty() ? tx ("Elige un sonido") : sumando ? tx ("Elige cuál sumar") : tx ("+ Añadir capa"), r, 13.f, sumando ? noche::tinta : noche::texto, false, juce::Justification::centred); }
    }
    void mouseDown (const juce::MouseEvent& m) override { for (int i = 0; i < (int) l.size(); ++i) if (const auto r = sitio (i); r.contains (m.getPosition())) { if (l.size() > 1 && m.x > r.getRight() - 24) { if (quitar) quitar (i); } else if (elegir) elegir (i); return; } if (! l.empty() && l.size() < (size_t) Estudio::kPartes && mas().contains (m.getPosition()) && sumar) sumar(); }
};

// El teclado de abajo. Encima de las teclas, de que color toca cada parte
class TecladoGrande : public juce::Component
{
public:
    static constexpr int kDesde = 24, kHasta = 108; std::function<void (int, float)> tocar; struct Tramo { int bajo, alto; juce::Colour color; }; std::vector<Tramo> tramos; std::array<bool, 128> pulsada {};
    static bool negra (int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; } static int blancas (int n) { static const int b[] { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 }; return n / 12 * 7 + b[n % 12]; }
    float ancho() const { return (float) getWidth() / (float) (blancas (kHasta) - blancas (kDesde) + 1); }
    juce::Rectangle<float> tecla (int n) const { const float a = ancho(), x = (float) (blancas (n) - blancas (kDesde)) * a, y = 9; return negra (n) ? juce::Rectangle<float> (x - a * 0.31f, y, a * 0.62f, ((float) getHeight() - y) * 0.62f) : juce::Rectangle<float> (x, y, a - 1, (float) getHeight() - y); }
    void paint (juce::Graphics& g) override
    {
        auto suena = [&] (int n) { for (auto& t : tramos) if (n >= t.bajo && n <= t.alto) return true; return tramos.empty(); };
        for (int v = 0; v < 2; ++v) for (int n = kDesde; n <= kHasta; ++n) { if (negra (n) != (v == 1)) continue; const auto r = tecla (n); const bool si = suena (n); g.setColour (pulsada[(size_t) n] ? noche::oro : negra (n) ? juce::Colour (si ? 0xff20242e : 0xff3a3f4b) : juce::Colour (si ? 0xffece8dd : 0xff8b8d93)); g.fillRoundedRectangle (r, 2.f); if (n % 12 == 0) rotulo (g, notaConOctava (n), r.toNearestInt().removeFromBottom (15), 10.f, noche::tinta, false, juce::Justification::centred); }
        const int f = juce::jmax (1, (int) tramos.size()); const float h = 6.f / (float) f; for (int k = 0; k < (int) tramos.size(); ++k) { const auto& t = tramos[(size_t) k]; if (t.alto < kDesde || t.bajo > kHasta) continue; const auto a = tecla (juce::jmax (kDesde, t.bajo)), b = tecla (juce::jmin (kHasta, t.alto)); g.setColour (t.color.brighter (0.35f)); g.fillRect (a.getX(), h * (float) k, b.getRight() - a.getX(), juce::jmax (1.f, h - 0.7f)); }
    }
    void mouseDown (const juce::MouseEvent& m) override { nota (cual (m.position), m.position.y); } void mouseDrag (const juce::MouseEvent& m) override { nota (cual (m.position), m.position.y); } void mouseUp (const juce::MouseEvent&) override { nota (-1, 0); }
    int cual (juce::Point<float> p) const { for (int v = 1; v >= 0; --v) for (int n = kDesde; n <= kHasta; ++n) if (negra (n) == (v == 1) && tecla (n).contains (p)) return n; return -1; }
private:
    void nota (int n, float y) { if (n == sonando) return; if (sonando >= 0 && tocar) tocar (sonando, 0); sonando = n; if (n >= 0 && tocar) tocar (n, juce::jlimit (0.35f, 1.f, 0.4f + 0.6f * y / (float) juce::jmax (1, getHeight()))); } int sonando = -1;
};

struct PerillaNoche : juce::Slider // Perilla con su nombre debajo
{
    PerillaNoche() { setSliderStyle (juce::Slider::RotaryVerticalDrag); setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true); setWantsKeyboardFocus (false); }
    void paintOverChildren (juce::Graphics& g) override { if (nombre.isNotEmpty()) rotulo (g, isMouseOverOrDragging() ? getTextFromValue (getValue()) : nombre, getLocalBounds().removeFromBottom (16), 12.f, noche::texto, false, juce::Justification::centred); }
    void paint (juce::Graphics& g) override { const auto r = getLocalBounds().withTrimmedBottom (nombre.isNotEmpty() ? 16 : 0); const auto p = getRotaryParameters(); getLookAndFeel().drawRotarySlider (g, r.getX(), r.getY(), r.getWidth(), r.getHeight(), (float) valueToProportionOfLength (getValue()), p.startAngleRadians, p.endAngleRadians, *this); }
    void mouseEnter (const juce::MouseEvent& m) override { juce::Slider::mouseEnter (m); repaint(); } void mouseExit (const juce::MouseEvent& m) override { juce::Slider::mouseExit (m); repaint(); } String nombre;
};

// En que teclas suena una parte. Se arrastra cualquiera de los dos extremos
class ZonaTeclas : public juce::Component, public juce::SettableTooltipClient
{
public:
    int bajo = 0, alto = 127; juce::Colour color; std::function<void()> cambio; ZonaTeclas() { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); setTooltip (tx ("Las teclas donde suena. Arrastra los extremos. Doble clic: todo el teclado")); }
    float x (int n) const { return (float) n / 128.f * (float) getWidth(); } String texto() const { return bajo <= 0 && alto >= 127 ? tx ("Todo el teclado") : notaConOctava (bajo) + " a " + notaConOctava (alto); }
    void paint (juce::Graphics& g) override { auto r = getLocalBounds().toFloat(); g.setColour (noche::fondo); g.fillRoundedRectangle (r, 4.f); g.setColour (color); const auto q = r.withLeft (x (bajo)).withRight (x (alto + 1)); g.fillRoundedRectangle (q, 4.f); g.setColour (juce::Colours::white.withAlpha (0.8f)); g.fillRect (q.getX() + 2, 4.f, 2.f, r.getHeight() - 8); g.fillRect (q.getRight() - 4, 4.f, 2.f, r.getHeight() - 8); rotulo (g, texto(), getLocalBounds().reduced (12, 0), 12.f, juce::Colours::white, false, juce::Justification::centred); }
    void mouseDown (const juce::MouseEvent& m) override { izq = std::abs (m.position.x - x (bajo)) < std::abs (m.position.x - x (alto + 1)); } void mouseDoubleClick (const juce::MouseEvent&) override { bajo = 0; alto = 127; avisar(); }
    void mouseDrag (const juce::MouseEvent& m) override { if (m.getDistanceFromDragStart() < 3) return; const int n = juce::jlimit (0, 127, (int) (m.position.x / (float) juce::jmax (1, getWidth()) * 128.f)); if (izq) bajo = juce::jmin (n, alto); else alto = juce::jmax (n, bajo); avisar(); }
private:
    void avisar() { repaint(); if (cambio) cambio(); } bool izq = true;
};

// La ventana propia de un instrumento, sin nada del estudio
struct VentanaInst : juce::DocumentWindow
{
    VentanaInst (UnidadPtr q, std::function<void (VentanaInst*)> f) : DocumentWindow (q->nombre, noche::fondo, DocumentWindow::closeButton), u (std::move (q)), cerrar (std::move (f))
    {
        setUsingNativeTitleBar (true); auto* ed = u->p->createEditorIfNeeded(); if (ed == nullptr) ed = new juce::GenericAudioProcessorEditor (*u->p); const bool estira = ed->isResizable(); setContentOwned (ed, true); setResizable (estira, false); setAlwaysOnTop (true); centreWithSize (getWidth(), getHeight()); setVisible (true); ++u->ventanas;
    }
    ~VentanaInst() override { --u->ventanas; clearContentComponent(); } void closeButtonPressed() override { cerrar (this); } UnidadPtr u; std::function<void (VentanaInst*)> cerrar;
};

// Lo mismo, pero dentro de Olimpo: el instrumento completo, tan grande como quepa
struct HojaInst : juce::Component, private juce::AsyncUpdater
{
    explicit HojaInst (UnidadPtr q) : u (std::move (q)) {}
    // La ventana del instrumento se crea la primera vez que se mira: asi elegir sonidos sigue siendo rapido
    bool abrir() { if (ed != nullptr) return false; ed.reset (u->p->createEditorIfNeeded()); if (ed == nullptr) ed = std::make_unique<juce::GenericAudioProcessorEditor> (*u->p); estira = ed->isResizable(); natural = { juce::jmax (200, ed->getWidth()), juce::jmax (120, ed->getHeight()) }; addAndMakeVisible (*ed); ++u->ventanas; return true; }
    ~HojaInst() override { cancelPendingUpdate(); if (ed != nullptr) --u->ventanas; ed.reset(); }
    void paint (juce::Graphics& g) override { g.fillAll (noche::fondo); }
    // Los plugins de fuera pintan en su propia ventana, que no se encoge con Olimpo: aquí se deshace esa escala y se les da el tamaño que toca
    double escala() const { double k = 1; for (const juce::Component* x = this; x != nullptr; x = x->getParentComponent()) k *= std::sqrt (std::abs ((double) x->getTransform().getDeterminant())); return juce::jmax (0.05, k); }
    void resized() override { intentos = 0; acomodar(); }
    void mirar() { if (std::abs (escala() - puesta) > 0.001) acomodar(); }
    void acomodar()
    {
        if (ed == nullptr || moviendo || getWidth() < 20 || getHeight() < 20) return; const juce::ScopedValueSetter<bool> s (moviendo, true); const double antes = puesta; puesta = escala(); escalar(); /* antes que el tamaño: la ventana de fuera se mide con ella */ if (estira) { const double f = juce::jlimit (0.3, 2.0, juce::jmin (getWidth() * puesta / natural.x, getHeight() * puesta / natural.y)); ed->setSize (juce::roundToInt (natural.x * f), juce::roundToInt (natural.y * f)); } if (std::abs (antes - puesta) > 0.001) ed->setTopLeftPosition (ed->getX() + 1, ed->getY()); centrar();
    }
    // Algunos vuelven a su tamaño al aparecer: se les pide otra vez que quepan
    void childBoundsChanged (juce::Component*) override
    {
        if (moviendo) return; { const juce::ScopedValueSetter<bool> s (moviendo, true); centrar(); } const auto ahora = juce::Time::getMillisecondCounter(); if (ahora - ultimo > 1000) intentos = 0; ultimo = ahora; if (estira && intentos < 5) { ++intentos; triggerAsyncUpdate(); }
    }
    void handleAsyncUpdate() override { acomodar(); }
    void escalar() { ed->setTransform (std::abs (puesta - 1) < 0.001 ? juce::AffineTransform() : juce::AffineTransform::scale ((float) (1 / puesta))); }
    void centrar() { const double k = puesta; ed->setTopLeftPosition (juce::jmax (0, juce::roundToInt ((getWidth() * k - ed->getWidth()) / 2)), juce::jmax (0, juce::roundToInt ((getHeight() * k - ed->getHeight()) / 2))); }
    bool cabe() const { if (ed == nullptr) return false; const auto r = getLocalArea (ed.get(), ed->getLocalBounds()); return r.getRight() <= getWidth() + 2 && r.getBottom() <= getHeight() + 2 && (r.getWidth() >= getWidth() - 4 || r.getHeight() >= getHeight() - 4 || ! estira); }
    double puesta = 1; int intentos = 0; juce::uint32 ultimo = 0;
    UnidadPtr u; std::unique_ptr<juce::AudioProcessorEditor> ed; juce::Point<int> natural { 900, 500 }; bool estira = false, moviendo = false;
};

// Las pestañas de arriba: Olimpo y cada instrumento abierto. Si una se suelta fuera, pasa a tener su ventana
class Solapas : public juce::Component, public juce::SettableTooltipClient
{
public:
    struct Una { String nombre; juce::Colour color; }; std::vector<Una> l; int elegida = -1; std::function<void (int)> ir, cerrar, sacar; // -1: Olimpo
    juce::Rectangle<int> sitio (int i) const { if (i < 0) return { 0, 0, 96, getHeight() }; const int w = juce::jlimit (70, 210, (getWidth() - 100) / juce::jmax (1, (int) l.size())); return { 100 + i * w, 0, w - 4, getHeight() }; }
    juce::Rectangle<int> cruz (int i) const { return sitio (i).removeFromRight (26); }
    void paint (juce::Graphics& g) override
    {
        for (int i = -1; i < (int) l.size(); ++i) { const auto r = sitio (i); const bool si = i == elegida; g.setColour (si ? noche::panel2.brighter (0.1f) : i == encima ? noche::panel2 : noche::panel); g.fillRoundedRectangle (r.toFloat(), 5.f); g.setColour (i < 0 ? noche::oro : l[(size_t) i].color); if (si) g.fillRect (r.getX() + 6, r.getBottom() - 3, r.getWidth() - 12, 3); if (i < 0) { rotulo (g, "Olimpo", r, 14.f, si ? noche::oro : noche::texto, si, juce::Justification::centred); continue; }
            g.fillEllipse ((float) r.getX() + 9, (float) r.getCentreY() - 4, 8, 8); rotulo (g, l[(size_t) i].nombre, r.withTrimmedLeft (24).withTrimmedRight (26), 14.f, noche::texto, si); g.setColour (sobreCruz && i == encima ? noche::texto : noche::tenue); const auto c = cruz (i).toFloat().withSizeKeepingCentre (8, 8); g.drawLine ({ c.getTopLeft(), c.getBottomRight() }, 1.6f); g.drawLine ({ c.getTopRight(), c.getBottomLeft() }, 1.6f); }
        if (fuera) { g.setColour (noche::oro); g.drawRoundedRectangle (sitio (encima).toFloat().reduced (1), 5.f, 2.f); }
    }
    void mouseMove (const juce::MouseEvent& m) override { mira (m.getPosition()); } void mouseExit (const juce::MouseEvent&) override { encima = -2; sobreCruz = false; repaint(); }
    void mouseDown (const juce::MouseEvent& m) override { mira (m.getPosition()); if (encima >= -1 && ! sobreCruz && ir) ir (encima); }
    void mouseDrag (const juce::MouseEvent& m) override { const auto* v = getTopLevelComponent(); const bool f = encima >= 0 && ! sobreCruz && v != nullptr && ! v->getScreenBounds().contains (m.getScreenPosition()); if (f != fuera) { fuera = f; setMouseCursor (f ? juce::MouseCursor::CopyingCursor : juce::MouseCursor::NormalCursor); repaint(); } }
    void mouseUp (const juce::MouseEvent& m) override { const int i = encima; const bool f = fuera; fuera = false; setMouseCursor (juce::MouseCursor::NormalCursor); if (i >= 0 && f) { if (sacar) sacar (i); } else if (i >= 0 && sobreCruz && cruz (i).contains (m.getPosition()) && cerrar) cerrar (i); repaint(); }
private:
    void mira (juce::Point<int> p) { int a = -2; for (int i = -1; i < (int) l.size(); ++i) if (sitio (i).contains (p)) a = i; const bool c = a >= 0 && cruz (a).contains (p); if (a != encima || c != sobreCruz) { encima = a; sobreCruz = c; repaint(); } } int encima = -2; bool sobreCruz = false, fuera = false;
};

class Coleccion : public juce::Component, private juce::Timer
{
public:
    static constexpr int kAncho = 1180, kAlto = 780, kMinAncho = 1000, kMinAlto = 640;
    explicit Coleccion (Estudio& x) : e (x), tienda (x)
    {
        setLookAndFeel (&aspecto); setWantsKeyboardFocus (true); leerAjustes(); auto boton = [this] (Boton& b, const String& t, const char* ayuda, std::function<void()> f) { b.setButtonText (t); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        boton (vistas[0], "Biblioteca", "Busca y elige sonidos", [this] { hoja = -1; ver (0); }); boton (vistas[1], "Capas", "Los instrumentos que suenan: volumen, teclas y octava", [this] { hoja = -1; ver (1); }); boton (vistas[2], "Efectos", "Polytheist entero, para todo lo que suena: reverb, delay, EQ, compresor, chorus...", [this] { abrirEfectos(); }); boton (antes, "<", "Sonido anterior de la lista. También con la flecha arriba", [this] { paso (-1); }); boton (sigue, ">", "Sonido siguiente de la lista. También con la flecha abajo", [this] { paso (1); });
        boton (oir, tx ("▶"), "Vuelve a escuchar el sonido. También con Enter", [this] { empezarFrase(); }); boton (guardar, "Guardar", "Guarda lo que suena ahora en tus sonidos, con sus capas, efectos y mandos", [this] { pedirNombre(); }); boton (mas, tx ("Más"), "", [this] { menuMas(); });
        volumen.setSliderStyle (juce::Slider::LinearBar); volumen.setRange (-60, 6, 0.1); volumen.setSkewFactorFromMidPoint (-12); volumen.setTooltip (tx ("Volumen general. Doble clic: 0 dB")); volumen.setDoubleClickReturnValue (true, 0); volumen.textFromValueFunction = [] (double v) { return v < -59.5 ? tx ("Volumen: nada") : "Volumen " + String (v, 1) + " dB"; }; volumen.onValueChange = [this] { e.motor.volumen = (float) volumen.getValue(); }; volumen.setValue (e.motor.volumen.load(), juce::dontSendNotification); volumen.updateText(); addAndMakeVisible (volumen);
        busca.setTextToShowWhenEmpty (tx ("Busca: bajo, piano, funk, noche..."), noche::tenue); busca.setFont (juce::FontOptions (15.f)); busca.setIndents (10, 6); busca.onTextChange = [this] { filtrar(); }; busca.onEscapeKey = [this] { busca.clear(); filtrar(); grabKeyboardFocus(); }; busca.onReturnKey = [this] { grabKeyboardFocus(); if (! lista.filas.empty()) elegir (0); }; addAndMakeVisible (busca);
        { std::vector<String> a, b; for (int i = 0; i < kClases - 1; ++i) a.push_back (tx (clase (i))); for (int i = 0; i < kEstilos; ++i) b.push_back (tx (estilo (i))); tipos.poner (a); estilos.poner (b); } for (auto* p : { &tipos, &estilos }) { p->cambio = [this] { filtrar(); resized(); }; addAndMakeVisible (p); }
        lateral.elegida = "todo"; lateral.cambio = [this] { filtrar(); abrirInstrumento (lateral.elegida); }; solapas.setTooltip (tx ("Arrastra una pestaña fuera de Olimpo para que tenga su propia ventana")); solapas.ir = [this] (int i) { verHoja (i); }; solapas.cerrar = [this] (int i) { cerrarHoja (i); }; solapas.sacar = [this] (int i) { sacarHoja (i); }; addChildComponent (solapas); vistaLateral.setViewedComponent (&lateral, false); vistaLateral.setScrollBarsShown (true, false); vistaLateral.setScrollBarThickness (7); addAndMakeVisible (vistaLateral); vistaLista.setViewedComponent (&lista, false); vistaLista.setScrollBarsShown (true, false); vistaLista.setScrollBarThickness (11); addAndMakeVisible (vistaLista);
        lista.favoritos = &favoritos; lista.elegir = [this] (int i) { grabKeyboardFocus(); elegir (i); }; lista.sumar = [this] (int i) { capas.sumando = true; elegir (i); }; lista.marcar = [this] (int i) { marcar (lista.filas[(size_t) i]->clave); }; lista.menu = [this] (int i) { menuFila (i); };
        capas.setTooltip (tx ("Lo que suena ahora. El marcado es el que cambia al elegir un sonido de la lista")); capas.elegir = [this] (int i) { parte = i; mirada = {}; const bool s = capas.sumando; capas.sumando = false; if (s) filtrar(); ponerActual(); }; capas.quitar = [this] (int i) { quitarParte (i); }; capas.sumar = [this] { capas.sumando = ! capas.sumando; capas.repaint(); filtrar(); }; addAndMakeVisible (capas);
        boton (abrir, "Abrir instrumento", "Todos los mandos del instrumento, en una pestaña", [this] { abrirParte (parte); }); boton (instalar, "Descargar", "", [this] { bajar(); }); instalar.setColour (juce::TextButton::buttonColourId, noche::oro); instalar.setColour (juce::TextButton::textColourOffId, noche::tinta); boton (favorito, "", "Guarda este sonido en tus favoritos", [this] { if (const auto k = claveActual(); k.isNotEmpty()) marcar (k); }); boton (carpetaSf, "Elegir carpeta", "La carpeta donde tienes tus SoundFonts (.sf2)", [this] { elegirCarpeta(); });
        for (int i = 0; i < kToques; ++i) { auto& p = perillas[(size_t) i]; p.nombre = tx (toque (i).nombre); p.setTooltip (tx (toque (i).ayuda)); uniones[(size_t) i] = std::make_unique<juce::SliderParameterAttachment> (*e.mandos[(size_t) i], p); p.setDoubleClickReturnValue (true, toque (i).parte); const bool centro = toque (i).parte > 0; p.textFromValueFunction = [centro] (double v) { const int n = juce::roundToInt (centro ? (v - 0.5) * 200 : v * 100); return centro && n > 0 ? "+" + String (n) : String (n) + (centro ? "" : " %"); }; addAndMakeVisible (p); }
        static const char* nombresAdsr[] { "Ataque", "Caída", "Sostener", "Soltar" }; static const char* ayudasAdsr[] { "Cuánto tarda en entrar el sonido", "Cuánto tarda en bajar después del golpe", "A qué volumen se queda mientras mantienes la tecla", "Cuánto tarda en apagarse al soltar la tecla" };
        for (int i = 0; i < 4; ++i) { auto& p = envolvente[(size_t) i]; p.nombre = tx (nombresAdsr[i]); p.setTooltip (tx (ayudasAdsr[i]) + tx (". Mueve el mando del propio instrumento")); p.setRange (0, 1); p.setColour (juce::Slider::rotarySliderFillColourId, noche::verde); p.textFromValueFunction = [this, i] (double) { return adsr[(size_t) i].texto(); }; p.onDragStart = [this, i] { adsr[(size_t) i].empezar(); }; p.onValueChange = [this, i] { adsr[(size_t) i].poner ((float) envolvente[(size_t) i].getValue()); envolvente[(size_t) i].repaint(); }; p.onDragEnd = [this, i] { adsr[(size_t) i].soltar(); e.cambiar ([] {}, false); }; addAndMakeVisible (p); }
        teclado.tocar = [this] (int n, float v) { enviar (n, v); }; addAndMakeVisible (teclado); teclas.octava = 3; teclas.tocar = [this] (int n, float v) { enviar (n, v); }; teclas.alCambiarOctava = [this] { decir ("Teclado del ordenador en la octava " + String (teclas.octava - 1)); }; boton (octavas[0], tx ("- Octava"), "Baja una octava el teclado del ordenador (tecla Z)", [this] { moverOctava (-1); }); boton (octavas[1], tx ("+ Octava"), "Sube una octava el teclado del ordenador (tecla X)", [this] { moverOctava (1); });
        vistaRack.setViewedComponent (&marcoRack, false); vistaRack.setScrollBarsShown (true, false); addChildComponent (vistaRack); boton (nuevaCapa, tx ("+ Añadir instrumento"), "Suena a la vez que los demás", [this] { hoja = -1; ver (0); capas.sumando = elegida() != nullptr; filtrar(); }); boton (repartir, "Repartir el teclado", "Que cada instrumento suene en unas teclas distintas, o todos en todas", [this] { menuRepartir(); }); boton (nuevoEfecto, "Abrir efectos", "Polytheist entero, para todo lo que suena", [this] { abrirEfectos(); });
        for (auto* b : { &vistas[0], &vistas[1], &vistas[2], &antes, &sigue, &oir, &guardar, &mas, &abrir }) b->setMouseCursor (juce::MouseCursor::PointingHandCursor);
        rehacer(); setSize (kAncho, kAlto); recuperarHojas(); /* antes que ver(): ver() apunta las pestañas que hay */ startTimerHz (60); if (e.wrapperType != juce::AudioProcessor::wrapperType_Undefined) tienda.mirar (false);
    }
    ~Coleccion() override { stopTimer(); teclas.soltarTodo(); pararFrase(); partes.clear(); efectos.clear(); hojas.clear(); ventanas.clear(); setLookAndFeel (nullptr); }

    //==== Los sonidos
    static juce::File& carpetaMios() { static juce::File f = carpetaOlimpo().getChildFile ("Sonidos"); return f; }
    static juce::File& archivoAjustes() { static juce::File f = Estudio::archivoCatalogo().getSiblingFile ("coleccion.xml"); return f; }
    static String llano (const String& s) { return s.toLowerCase().replaceCharacters (tx ("áéíóúüñ"), "aeiouun"); }
    void rehacer() // todas las filas, de todos los instrumentos
    {
        lista.filas.clear(); todas.clear(); disponibles.clear(); for (auto& p : e.catalogo.plugins) disponibles[p.id] = e.cargador.disponible (p);
        auto cerrarFila = [this] (Fila f) { String b = f.nombre + " " + f.de + " " + f.t.familia; if (f.clase >= 0) b << " " << tx (clase (f.clase)); for (int i = 0; i < kEstilos; ++i) if ((f.estilos & (1u << i)) != 0) b << " " << tx (estilo (i)); f.busca = llano (b) + " " + llano (juce::Idioma::enIngles (f.nombre)) + (f.clase >= 0 ? " " + llano (juce::Idioma::enIngles (tx (clase (f.clase)))) : String()); for (int i = 0; i < kEstilos; ++i) if ((f.estilos & (1u << i)) != 0) f.busca << " " << llano (juce::Idioma::enIngles (tx (estilo (i)))); todas.push_back (std::move (f)); };
        for (const auto& a : juce::RangedDirectoryIterator (carpetaMios(), false, "*.sonido", juce::File::findFiles)) { Fila f; f.que = Fila::mio; f.archivo = a.getFile(); f.nombre = f.archivo.getFileNameWithoutExtension(); f.de = tx ("Tuyo"); f.clave = "mio/" + f.nombre; f.color = noche::oro; cerrarFila (f); }
        for (int i = 0; i < (int) combos().size(); ++i) { const auto& k = combos()[(size_t) i]; Fila f; f.que = Fila::combo; f.combo_ = i; f.nombre = tx (k.nombre); f.de = tx ("Combinación"); f.clave = "combo/" + f.nombre; f.clase = k.clase; f.estilos = k.estilos; f.color = juce::Colour (0xff80559b); for (auto& x : k.partes) f.listo = f.listo && disponibles[x.inst]; cerrarFila (f); }
        for (auto& t : timbres()) { Fila f; f.t = t; f.nombre = t.nombre; f.clase = t.clase == cMio ? -1 : t.clase; f.estilos = t.clase == cMio ? 0 : t.estilos; f.clave = t.clave(); if (const auto* p = e.catalogo.buscar (t.inst)) { f.de = p->nombre; f.color = juce::Colour (p->color); } f.listo = disponibles[t.inst]; cerrarFila (f); }
        for (auto& a : soundfonts) { Fila f; f.t.inst = "sfa:" + a.getFullPathName(); f.t.nombre = f.nombre = a.getFileNameWithoutExtension(); f.t.clase = cMio; f.de = "SoundFont"; f.clave = f.t.clave(); f.color = juce::Colour (0xff5a63a8); cerrarFila (f); }
        lateral.l.clear(); auto cuantos = [&] (std::function<bool (const Fila&)> q) { int n = 0; for (auto& f : todas) n += q (f) ? 1 : 0; return n; }; lateral.l.push_back ({ "todo", "Todos", String (todas.size()), {}, false }); lateral.l.push_back ({ "fav", "Favoritos", String (cuantos ([this] (const Fila& f) { return favoritos.count (f.clave) > 0; })), {}, false }); lateral.l.push_back ({ "mio", tx ("Guardados por ti"), String (cuantos ([] (const Fila& f) { return f.que == Fila::mio; })), {}, false }); lateral.l.push_back ({ "combo", "Combinaciones", String (combos().size()), {}, false });
        for (auto& p : e.catalogo.plugins) { if (p.efecto && p.id != "hermes") continue; const int n = cuantos ([&] (const Fila& f) { return f.que == Fila::timbre && f.t.inst == p.id; }); if (n > 0) lateral.l.push_back ({ p.id, p.nombre, ! disponibles[p.id] ? "Sin instalar" : p.id == "dioniso" ? String ("Tu propio audio") : p.id == "hermes" ? String ("Para tu voz") : String (n) + (p.id == "hefesto" ? tx (" baterías") : String (" sonidos")), juce::Colour (p.color), true }); }
        lateral.l.push_back ({ "sf", "SoundFonts", String (soundfonts.size()), juce::Colour (0xff5a63a8), false }); lateral.setSize (juce::jmax (1, lateral.getWidth()), lateral.alto()); filtrar();
    }
    bool pasa (const Fila& f, bool conTipo, bool conEstilo) const
    {
        if (capas.sumando && f.que != Fila::timbre) return false; const auto& d = lateral.elegida; if (d == "fav" && favoritos.count (f.clave) == 0) return false; if (d == "mio" && f.que != Fila::mio) return false; if (d == "combo" && f.que != Fila::combo) return false; if (d == "sf" && f.de != "SoundFont") return false; if (d != "todo" && d != "fav" && d != "mio" && d != "combo" && d != "sf" && f.t.inst != d) return false;
        if (conTipo && tipos.elegida >= 0 && f.clase != tipos.elegida) return false; if (conEstilo && estilos.elegida >= 0 && (f.estilos & (1u << estilos.elegida)) == 0) return false; for (auto& p : palabras) if (! f.busca.contains (p)) return false; return true;
    }
    void filtrar()
    {
        palabras = juce::StringArray::fromTokens (llano (busca.getText()), " ", {}); palabras.removeEmptyStrings(); std::vector<const Fila*> v; std::fill (tipos.vale.begin(), tipos.vale.end(), false); std::fill (estilos.vale.begin(), estilos.vale.end(), false);
        for (auto& f : todas) { if (pasa (f, true, true)) v.push_back (&f); if (f.clase >= 0 && f.clase < (int) tipos.vale.size() && pasa (f, false, true)) tipos.vale[(size_t) f.clase] = true; if (pasa (f, true, false)) for (int i = 0; i < kEstilos; ++i) if ((f.estilos & (1u << i)) != 0) estilos.vale[(size_t) i] = true; }
        lista.poner (std::move (v)); vistaLista.setViewPosition (0, 0); enVista(); tipos.repaint(); estilos.repaint(); carpetaSf.setVisible (enLista() && lateral.elegida == "sf"); repaint();
    }
    // Un clic en la lista: cambia la parte marcada, o suma otra si se esta añadiendo una capa
    // mostrar: ademas de cargarlo, enseña su instrumento
    void elegir (int i, bool mostrar = true)
    {
        if (i < 0 || i >= (int) lista.filas.size()) return; const Fila f = *lista.filas[(size_t) i]; pararFrase(); mirada = f.t.inst; if (! f.listo) { decir (f.que == Fila::combo ? tx ("A esta combinación le falta un instrumento por instalar.") : f.de + tx (" no está instalado. Puedes descargarlo a la derecha.")); if (f.que == Fila::combo) for (auto& x : combos()[(size_t) f.combo_].partes) if (! disponibles[x.inst]) mirada = x.inst; refrescar(); return; }
        juce::MouseCursor::showWaitCursor(); e.aviso = {}; bool ok = false;
        if (f.que == Fila::combo) { ok = e.ponerCombo (combos()[(size_t) f.combo_]); if (ok) { e.nombre = f.nombre; parte = 0; } }
        else if (f.que == Fila::mio) { ok = abrirMio (f.archivo); parte = 0; }
        else
        {
            // Viniendo de una combinacion, un sonido suelto la quita entera. Las capas puestas a mano se quedan: solo cambia la marcada
            if (auto* v = partesDe(); v != nullptr && ! capas.sumando && e.nombre.isNotEmpty() && ! v->empty()) { const auto queda = (*v)[(size_t) juce::jlimit (0, (int) v->size() - 1, parte)]; e.cambiar ([&] { v->assign (1, queda); queda->bajo = 0; queda->alto = 127; queda->sube = 0; queda->midi = 0; queda->vol = 0.f; queda->pan = 0.f; queda->activa = true; }, false); parte = 0; for (int k = 0; k < kToques; ++k) *e.mandos[(size_t) k] = toque (k).parte; }
            const int en = e.ponerTimbre (f.t, parte, capas.sumando); ok = en >= 0; if (ok) { parte = en; e.nombre = {}; } }
        const bool sumaba = capas.sumando; capas.sumando = false; if (sumaba) filtrar(); juce::MouseCursor::hideWaitCursor(); if (! ok && e.aviso.isEmpty()) e.aviso = tx ("No se pudo abrir ese sonido."); mirada = {}; programas.clear(); refrescar(); if (ok && f.t.clase == cMio && f.t.inst == "dioniso") { decir (tx ("Arrastra un audio dentro del sampler para tocarlo con las teclas.")); abrirParte (parte); return; }
        if (ok) { ponerPestanas (mostrar && ! sumaba); if (f.t.clase == cVoz) decir (tx ("Hermes cambia tu voz: pon Olimpo en la pista de la voz o suelta un audio dentro.")); else if (alElegir) empezarFrase(); }
    }
    void paso (int d) // el sonido de al lado, en la lista que se esta viendo
    {
        const int n = (int) lista.filas.size(); if (n == 0) return; int i = -1; for (int k = 0; k < n; ++k) if (lista.filas[(size_t) k]->clave == lista.actual) i = k; for (int k = 0; k < n; ++k) { i = i < 0 ? (d > 0 ? 0 : n - 1) : (i + d + n) % n; if (lista.filas[(size_t) i]->listo) break; } elegir (i, hoja >= 0);
    }
    void pasoParte (int cual, int d) // otro sonido del mismo instrumento
    {
        auto* v = partesDe(); if (v == nullptr || cual >= (int) v->size()) return; auto& u = *(*v)[(size_t) cual]; pararFrase(); parte = cual;
        if (auto* s = dynamic_cast<SoundFont*> (u.p.get())) { const auto l = s->sonidos(); if (l.size() > 0) { s->elegir ((s->sonido() + d + l.size()) % l.size()); u.sonido = l[s->sonido()]; e.cambiar ([] {}, false); } }
        else { std::vector<const Timbre*> l; int en = -1; for (auto& t : timbres()) if (t.inst == u.tipo) { if (t.nombre == u.sonido) en = (int) l.size(); l.push_back (&t); } if (l.empty()) return; const int n = (int) l.size(); e.ponerTimbre (*l[(size_t) (en < 0 ? 0 : (en + d + n) % n)], cual, false); }
        e.nombre = {}; programas.clear(); refrescar(); if (alElegir) empezarFrase();
    }
    bool abrirMio (const juce::File& f) { juce::MemoryBlock m; if (! f.loadFileAsData (m)) return false; const auto v = juce::ValueTree::readFromGZIPData (m.getData(), m.getSize()); if (! v.hasType ("Olimpo") || ! e.ponerArbol (v)) return false; e.nombre = f.getFileNameWithoutExtension(); return true; }
    bool guardarMio (const String& n)
    {
        const auto legal = juce::File::createLegalFileName (n).trim(); if (legal.isEmpty() || partesDe() == nullptr) return false; const auto antes_ = e.nombre; e.nombre = legal; carpetaMios().createDirectory(); if (! e.guardar (carpetaMios().getChildFile (legal + ".sonido"))) { e.nombre = antes_; e.aviso = tx ("No se pudo guardar."); return false; } decir (legal + tx (" guardado. Está en Guardados por ti.")); rehacer(); refrescar(); return true;
    }
    void marcar (const String& k) { if (favoritos.count (k) > 0) favoritos.erase (k); else favoritos.insert (k); guardarAjustes(); for (auto& x : lateral.l) if (x.id == "fav") { int n = 0; for (auto& f : todas) n += favoritos.count (f.clave) > 0 ? 1 : 0; x.sub = String (n); } if (lateral.elegida == "fav") filtrar(); lateral.repaint(); lista.repaint(); ponerActual(); }

    //==== Las partes que suenan
    std::vector<UnidadPtr>* partesDe() const { return e.c.pistas.empty() || ! e.esRack() ? nullptr : &e.c.pistas[0]->instrumentos; } std::vector<UnidadPtr>* efectosDe() const { return e.c.pistas.empty() || ! e.esRack() ? nullptr : &e.c.pistas[0]->efectos; }
    UnidadPtr elegida() const { auto* v = partesDe(); return v != nullptr && parte >= 0 && parte < (int) v->size() ? (*v)[(size_t) parte] : nullptr; }
    juce::Colour colorDe (const Unidad& u) const { const auto p = e.producto (u.tipo); return p.id.isEmpty() ? noche::tenue : juce::Colour (p.color); }
    static String nombreDe (const Unidad& u) { return u.sonido.isNotEmpty() ? u.sonido : u.nombre; }
    String claveActual() const { if (e.nombre.isNotEmpty()) { for (auto& f : todas) if (f.que != Fila::timbre && f.nombre == e.nombre) return f.clave; } const auto u = elegida(); return u != nullptr ? u->tipo + "/" + (u->tipo.startsWith ("sfa:") ? u->nombre : u->sonido) : String(); }
    void quitarParte (int i) { auto* v = partesDe(); if (v == nullptr || i < 0 || i >= (int) v->size()) return; callar(); const auto u = (*v)[(size_t) i]; e.cambiar ([&] { v->erase (v->begin() + i); if (v->size() == 1) { (*v)[0]->bajo = 0; (*v)[0]->alto = 127; } }, false); if (parte > i || parte >= (int) v->size()) parte = juce::jmax (0, parte - 1); e.nombre = {}; refrescar(); }
    void quitarEfecto (UnidadPtr u) { if (auto* v = efectosDe()) { e.cambiar ([&] { v->erase (std::remove (v->begin(), v->end(), u), v->end()); }, false); refrescar(); } }
    void abrirParte (int i) { auto* v = partesDe(); if (v != nullptr && i >= 0 && i < (int) v->size()) abrirUnidad ((*v)[(size_t) i]); }
    // Cada instrumento se abre en una pestaña de esta misma ventana
    void abrirUnidad (UnidadPtr u)
    {
        if (u == nullptr || u->falta()) return; for (auto* w : ventanas) if (w->u == u) { w->toFront (true); return; } for (int i = 0; i < hojas.size(); ++i) if (hojas[i]->u == u) { verHoja (i); return; }
        addChildComponent (hojas.add (new HojaInst (u))); verHoja (hojas.size() - 1);
    }
    // Cada sonido trae sus instrumentos en pestañas. Las del sonido anterior ya las quito refrescar()
    void ponerPestanas (bool mostrar)
    {
        auto* v = partesDe(); if (v == nullptr || ! abrirAlElegir) return; int sitio = 0; for (auto& u : *v) { if (u->falta()) continue; bool fuera = false; for (auto* w : ventanas) fuera = fuera || w->u == u; if (fuera) continue; int en = -1; for (int i = 0; i < hojas.size(); ++i) if (hojas[i]->u == u) en = i; if (en < 0) { addChildComponent (hojas.add (new HojaInst (u))); en = hojas.size() - 1; } if (en != sitio) { if (hoja == en) hoja = sitio; else if (hoja >= sitio && hoja < en) ++hoja; hojas.move (en, sitio); } ++sitio; }
        int cual = hoja; if (mostrar) for (int i = 0; i < hojas.size(); ++i) if (hojas[i]->u == elegida()) cual = i; verHoja (cual);
    }
    bool enEfectos() const { return hoja >= 0 && hoja < hojas.size() && hojas[hoja]->u->tipo == "polytheist"; }
    // Polytheist tal cual es, puesto detras de todos los instrumentos. La primera vez entra sin ningun efecto encendido
    void abrirEfectos()
    {
        if (! e.esRack()) return; UnidadPtr x; if (auto* f = efectosDe()) for (auto& u : *f) if (x == nullptr && u->tipo == "polytheist" && ! u->falta()) x = u;
        if (x == nullptr) { x = e.nuevaUnidad ("polytheist"); if (x->falta()) { decir (tx ("No se pudo abrir ese plugin.")); return; } polytheist::poner (*x->p, "", nullptr, "", 0.f, "Sin efectos", 0, 0); auto p = e.rack(); e.cambiar ([&] { p->efectos.push_back (x); }, false); refrescar(); }
        abrirUnidad (x);
    }
    // Al elegir un instrumento a la izquierda: si ya suena se abre, y si no, se carga con su primer sonido
    void abrirInstrumento (const String& id)
    {
        if (e.catalogo.buscar (id) == nullptr || ! disponibles[id]) return; auto* v = partesDe(); int en = -1; if (v != nullptr && ! capas.sumando) { for (int i = 0; i < (int) v->size(); ++i) if ((*v)[(size_t) i]->tipo == id && ! (*v)[(size_t) i]->falta() && (en < 0 || i == parte)) en = i; }
        if (en >= 0) { parte = en; mirada = {}; ponerActual(); } else { if (lista.filas.empty()) return; elegir (0); const auto u = elegida(); if (u == nullptr || u->tipo != id) return; } abrirParte (parte);
    }
    void verHoja (int i)
    {
        hoja = juce::jlimit (-1, hojas.size() - 1, i); if (hoja >= 0) { auto& h = *hojas[hoja]; if (auto* v = partesDe()) for (int k = 0; k < (int) v->size(); ++k) if ((*v)[(size_t) k] == h.u) { parte = k; mirada = {}; } if (h.abrir() && crecer) crecer (h.natural.x, h.natural.y + kArribaHoja + (enEfectos() ? 0 : kMandos)); } ver (vista);
    }
    void cerrarHoja (int i) { if (! juce::isPositiveAndBelow (i, hojas.size())) return; hojas.remove (i); verHoja (hoja > i ? hoja - 1 : hoja == i ? juce::jmin (i, hojas.size() - 1) : hoja); }
    void sacarHoja (int i) { if (! juce::isPositiveAndBelow (i, hojas.size())) return; const auto u = hojas[i]->u; cerrarHoja (i); abrirVentana (u); }
    void ponerSolapas() { solapas.l.clear(); for (auto* x : hojas) solapas.l.push_back ({ x->u->nombre, colorDe (*x->u) }); solapas.elegida = hoja; solapas.setVisible (! hojas.isEmpty()); solapas.repaint(); e.hojasAbiertas.clear(); for (auto* x : hojas) e.hojasAbiertas.push_back (x->u->id); e.hojaVista = hoja; }
    void recuperarHojas() { const auto ids = e.hojasAbiertas; const int cual = e.hojaVista; for (auto& id : ids) for (auto* l : { partesDe(), efectosDe() }) if (l != nullptr) for (auto& u : *l) if (u->id == id && ! u->falta()) addChildComponent (hojas.add (new HojaInst (u))); verHoja (juce::jmin (cual, hojas.size() - 1)); }
    void abrirVentana (UnidadPtr u) { ventanas.add (new VentanaInst (u, [this] (VentanaInst* w) { juce::Component::SafePointer<Coleccion> yo (this); juce::MessageManager::callAsync ([yo, w] { if (yo != nullptr) yo->ventanas.removeObject (w); }); })); }
    void repartirTeclas (int modo) // 0 todos en todas las teclas, 1 cada uno en su trozo
    {
        auto* v = partesDe(); if (v == nullptr || v->empty()) return; callar(); const int n = (int) v->size(); e.cambiar ([&] { for (int i = 0; i < n; ++i) { auto& u = *(*v)[(size_t) i]; if (modo == 0 || n == 1) { u.bajo = 0; u.alto = 127; } else { auto corte = [n] (int k) { return n == 2 ? 53 : 36 + k * juce::jmax (5, 60 / n); }; u.bajo = i == 0 ? 0 : corte (i); u.alto = i == n - 1 ? 127 : corte (i + 1) - 1; } } }, false); refrescar();
    }
    void callar() { pararFrase(); teclas.soltarTodo(); auto m = juce::MidiMessage::allNotesOff (1); m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001); e.motor.teclado.addMessageToQueue (m); }

    void ver (int v) { vista = v; for (int k = 0; k < hojas.size(); ++k) hojas[k]->setVisible (k == hoja); const bool libre = hoja < 0, b = v == 0 && libre; for (int i = 0; i < 2; ++i) vistas[i].setToggleState (libre && i == v, juce::dontSendNotification); vistas[2].setToggleState (enEfectos(), juce::dontSendNotification); ponerSolapas(); for (juce::Component* c : std::initializer_list<juce::Component*> { &busca, &tipos, &estilos, &vistaLateral, &vistaLista, &capas }) c->setVisible (b); for (juce::Component* c : std::initializer_list<juce::Component*> { &vistaRack, &nuevaCapa, &repartir, &nuevoEfecto }) c->setVisible (libre && v == 1); if (! libre) for (juce::Component* c : std::initializer_list<juce::Component*> { &abrir, &instalar, &favorito, &carpetaSf }) c->setVisible (false); refrescar(); resized(); }
    void refrescar()
    {
        revision = e.revision; cancion = e.cambioCancion; auto* v = partesDe(); const int n = v != nullptr ? (int) v->size() : 0; parte = juce::jlimit (0, juce::jmax (0, n - 1), parte); capas.l.clear(); teclado.tramos.clear(); if (v != nullptr) for (auto& u : *v) { capas.l.push_back ({ nombreDe (*u), colorDe (*u), u->activa.load() }); if (u->activa.load()) teclado.tramos.push_back ({ u->bajo, u->alto, colorDe (*u) }); }
        for (int i = ventanas.size(); --i >= 0;) { bool esta = false; for (auto* l : { partesDe(), efectosDe() }) if (l != nullptr) for (auto& u : *l) esta = esta || u == ventanas[i]->u; if (! esta) ventanas.remove (i); }
        for (int i = hojas.size(); --i >= 0;) { bool esta = false; for (auto* l : { partesDe(), efectosDe() }) if (l != nullptr) for (auto& u : *l) esta = esta || u == hojas[i]->u; if (! esta) { hojas.remove (i); if (hoja >= i) hoja = hoja == i ? -1 : hoja - 1; ver (vista); return; } }
        ponerActual(); teclado.repaint(); if (vista == 1 && hoja < 0) hacerRack(); volumen.setValue (e.motor.volumen.load(), juce::dontSendNotification);
    }
    void ponerActual() { capas.elegida = parte; capas.repaint(); lista.actual = claveActual(); lista.repaint(); enVista(); const auto u = elegida(); const auto id = idFicha(); const auto p = e.producto (id); const bool sin = p.id.isNotEmpty() && ! p.propio && ! p.efecto && ! e.cargador.disponible (p); instalar.setVisible (enLista() && sin); instalar.setButtonText ("Descargar " + p.nombre); instalar.setEnabled (! tienda.trabajando); abrir.setVisible (enLista() && ! sin && u != nullptr && mirada.isEmpty()); favorito.setVisible (enLista() && ! sin && claveActual().isNotEmpty()); favorito.setButtonText (favoritos.count (claveActual()) > 0 ? "Quitar de favoritos" : tx ("Añadir a favoritos")); repaint(); }
    void enVista() { for (int i = 0; i < (int) lista.filas.size(); ++i) if (lista.filas[(size_t) i]->clave == lista.actual) { const int y = i * ListaSonidos::kAlto, a = vistaLista.getViewPositionY(), h = vistaLista.getViewHeight(); if (h > 0 && (y < a || y + ListaSonidos::kAlto > a + h)) vistaLista.setViewPosition (0, juce::jmax (0, y - h / 2)); return; } }
    String idFicha() const { if (mirada.isNotEmpty()) return mirada; const auto u = elegida(); return u != nullptr ? u->tipo : String(); }

    //==== Escuchar
    juce::MidiMessage notaMidi (int n, float v) { const auto u = elegida(); const int canal = u != nullptr && u->midi > 0 ? u->midi : 1; return v > 0 ? juce::MidiMessage::noteOn (canal, n, v) : juce::MidiMessage::noteOff (canal, n); }
    void enviar (int n, float v) { auto m = notaMidi (n, v); m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001); e.motor.teclado.addMessageToQueue (m); }
    struct Suceso { double ms; int nota; float vel; }; std::vector<Suceso> frase;
    // Unas notas que pegan con ese tipo de sonido. Con el DAW sonando no se toca nada encima
    void empezarFrase()
    {
        pararFrase(); const auto u = elegida(); if (u == nullptr || e.motor.sigueDaw.load()) return; const auto* t = buscarTimbre (u->tipo, u->sonido); const int c = t != nullptr ? t->clase : cTeclas; auto pon = [this] (double en, double dura, int nota, float vel = 0.75f) { frase.push_back ({ en, nota, vel }); frase.push_back ({ en + dura, nota, 0 }); };
        if (u->tipo == "hefesto" && t != nullptr) { const auto& k = hefesto::kits()[(size_t) t->indice]; const double s = 15000.0 / k.tempo; for (int p = 0; p < hefesto::kPads; ++p) for (int i = 0; i < 16 && i < (int) std::strlen (k.pasos[p]); ++i) if (k.pasos[p][i] == 'x' || k.pasos[p][i] == 'o') pon (i * s, s * 0.8, hefesto::kNotaPad + p, k.pasos[p][i] == 'x' ? 0.85f : 0.5f); }
        else switch (c)
        {
            case cBajo: pon (0, 330, 36, 0.85f); pon (400, 120, 36); pon (550, 260, 43); pon (850, 130, 46); pon (1000, 600, 48, 0.85f); break;
            case cPad: case cCuerdas: for (int n : { 48, 60, 64, 67, 71 }) pon (0, 2300, n, 0.65f); break; case cMetales: for (int n : { 60, 64, 67, 72 }) { pon (0, 180, n, 0.85f); pon (300, 900, n, 0.85f); } break;
            case cTeclas: { const int n[] { 48, 60, 64, 67, 71 }; for (int i = 0; i < 5; ++i) pon (i * 70, 1500 - i * 70, n[i], 0.7f); break; } case cCampana: case cPulsado: { const int n[] { 60, 67, 72, 76, 79, 84 }; for (int i = 0; i < 6; ++i) pon (i * 170, 500, n[i], 0.75f); break; }
            case cSolo: case cVientos: { const int n[] { 67, 72, 74, 76, 74, 79 }; const int d[] { 180, 180, 180, 360, 180, 900 }; double en = 0; for (int i = 0; i < 6; ++i) { pon (en, d[i] - 15, n[i], 0.8f); en += d[i]; } break; } default: pon (0, 1700, 60, 0.8f); break;
        }
        for (auto& s : frase) { while (s.nota < u->bajo && s.nota + 12 <= u->alto) s.nota += 12; while (s.nota > u->alto && s.nota - 12 >= u->bajo) s.nota -= 12; } // dentro de sus teclas
        std::stable_sort (frase.begin(), frase.end(), [] (auto& a, auto& b) { return a.ms < b.ms || (a.ms == b.ms && a.vel < b.vel); }); std::vector<Motor::Suceso> s; for (auto& x : frase) s.push_back ({ x.ms * 0.001 + 0.06, notaMidi (x.nota, x.vel) }); e.motor.tocarFrase (std::move (s)); // la lleva el sonido, no el reloj de la ventana
    }
    void pararFrase() { if (frase.empty()) return; e.motor.tocarFrase ({}); std::set<int> n; for (auto& x : frase) n.insert (x.nota); frase.clear(); for (int x : n) enviar (x, 0); }
    void seguirFrase() { if (! frase.empty() && ! e.motor.conFrase()) frase.clear(); }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (teclas.pulsada (k)) return true; if (k.getModifiers().isCommandDown()) { if (k.getKeyCode() == 'F') { hoja = -1; ver (0); busca.grabKeyboardFocus(); return true; } if (k.getKeyCode() == 'S') { pedirNombre(); return true; } return false; }
        if (k == juce::KeyPress::upKey) { paso (-1); return true; } if (k == juce::KeyPress::downKey) { paso (1); return true; } if (k == juce::KeyPress::returnKey) { empezarFrase(); return true; } return false; // la barra espaciadora se la queda el DAW
    }
    // Si se escribe en el piano roll de un instrumento abierto dentro, esas teclas las toca el: aqui sonarian otra vez, en otra octava
    static bool deUnRollo (const juce::Component* foco) { auto* p = foco != nullptr ? foco->findParentComponentOfClass<PanelRollo>() : nullptr; return p != nullptr && p->teclas.activo; }
    bool oyeTeclas() const { return hasKeyboardFocus (true) && ! deUnRollo (juce::Component::getCurrentlyFocusedComponent()); }
    bool keyStateChanged (bool) override { return teclas.mirar (oyeTeclas()); } void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }

    //==== Dibujo
    juce::Rectangle<int> zonaFicha() const { const int y = 66 + altoSolapas(); return { getWidth() - 246, y, 236, getHeight() - y - kBajo }; }
    // Abajo: los mandos, y el teclado si cabe. Con los efectos abiertos y poco sitio, Polytheist se queda con toda la ventana
    int alturaBajo() const { return conTeclas() ? kBajo : enEfectos() ? 0 : kMandos; }
    void rotulosMandos (juce::Graphics& g) { const auto u = elegida(); const auto a = envolvente[0].getBounds().getUnion (envolvente[3].getBounds()), b = perillas[0].getBounds().getUnion (perillas[kToques - 1].getBounds()); rotulo (g, u != nullptr ? "ADSR de " + u->nombre : String ("ADSR"), a.withY (a.getY() - 16).withHeight (15), 12.f, noche::verde, true, juce::Justification::centred); rotulo (g, "Sonido general", b.withY (b.getY() - 16).withHeight (15), 12.f, noche::oro, true, juce::Justification::centred); g.setColour (noche::borde); g.fillRect ((a.getRight() + b.getX()) / 2, a.getY() - 10, 1, a.getHeight() + 4); } juce::Rectangle<int> zonaNombre() const { return { 396, 10, juce::jmax (120, getWidth() - 396 - 500), 40 }; }
    void paint (juce::Graphics& g) override
    {
        const int w = getWidth(), h = getHeight(); g.fillAll (noche::fondo); g.setColour (noche::panel); g.fillRect (0, 0, w, 60); if (const int k = alturaBajo(); k > 0) { g.fillRect (0, h - k + 6, w, k - 6); rotulosMandos (g); } rotulo (g, "OLIMPO", { 16, 0, 100, 60 }, 21.f, noche::oro, true); const auto z = zonaNombre(); g.setColour (noche::fondo); g.fillRoundedRectangle (z.toFloat(), 6.f);
        const auto u = elegida(); { const auto n = e.nombre.isNotEmpty() ? e.nombre : u != nullptr ? nombreDe (*u) : tx ("Elige un sonido"); const int cuantas = (int) capas.l.size(); const String d = mensaje.isNotEmpty() ? mensaje : u == nullptr ? String() : cuantas > 1 ? String (cuantas) + tx (" instrumentos a la vez") : u->nombre; rotulo (g, n, z.withTrimmedBottom (d.isEmpty() ? 0 : 17).reduced (12, 0), 16.f, noche::texto, true, juce::Justification::centred); rotulo (g, d, z.withTrimmedTop (22).reduced (8, 0), 12.f, mensaje.isNotEmpty() ? noche::oro : noche::tenue, false, juce::Justification::centred); }
        { const auto m = volumen.getBounds(); g.setColour (noche::fondo); g.fillRect (m.getX(), m.getBottom() + 3, m.getWidth(), 4); g.setColour (nivel > 0.98f ? noche::rojo : noche::verde); g.fillRect (m.getX(), m.getBottom() + 3, juce::roundToInt ((float) m.getWidth() * juce::jlimit (0.f, 1.f, faderDeDb (juce::Decibels::gainToDecibels (nivel, -60.f)))), 4); }
        if (hoja >= 0) return;
        if (vista == 0)
        {
            auto r = zonaFicha(); g.setColour (noche::panel); g.fillRoundedRectangle (r.toFloat(), 8.f); r = r.reduced (12); const auto p = e.producto (idFicha()); const auto foto = r.removeFromTop (juce::jmin (134, r.getHeight() / 3));
            if (p.id.isEmpty()) { rotulo (g, tx ("Aquí verás el instrumento"), foto, 14.f, noche::tenue, false, juce::Justification::centred); g.setColour (noche::tenue); g.setFont (juce::FontOptions (14.f)); g.drawFittedText (tx ("Haz clic en un sonido de la lista para cargarlo y escucharlo. Luego tócalo con tu teclado MIDI, con las teclas de abajo o con las letras del ordenador."), r.withTrimmedTop (14).removeFromTop (110), juce::Justification::topLeft, 6, 1.f); }
            else { pintarFoto (g, p.id, p.nombre, juce::Colour (p.color), foto, 6.f); r.removeFromTop (10); rotulo (g, p.nombre, r.removeFromTop (24), 18.f, noche::texto, true); g.setColour (noche::tenue); g.setFont (juce::FontOptions (13.f)); g.drawFittedText (p.propio ? String ("SoundFont tuyo") : p.descripcion, r.removeFromTop (54), juce::Justification::topLeft, 3, 0.95f); if (tienda.trabajando) { const auto b = r.removeFromBottom (120).removeFromTop (6); g.setColour (noche::panel2); g.fillRect (b); g.setColour (noche::oro); g.fillRect (b.withWidth (juce::roundToInt ((float) b.getWidth() * tienda.avance.load()))); } }
            if (lista.filas.empty()) rotulo (g, lateral.elegida == "fav" ? tx ("Marca la estrella de un sonido y saldrá aquí") : lateral.elegida == "mio" ? tx ("Pulsa Guardar y tus sonidos saldrán aquí") : lateral.elegida == "sf" && soundfonts.isEmpty() ? tx ("Elige la carpeta donde tienes tus archivos .sf2") : tx ("Nada con esos filtros. Quita alguno."), vistaLista.getBounds().withHeight (70), 15.f, noche::tenue, false, juce::Justification::centred);
        }
        else if (capas.l.empty()) rotulo (g, tx ("Todavía no hay nada sonando. Elige un sonido en la Biblioteca."), vistaRack.getBounds().withHeight (70), 15.f, noche::tenue, false, juce::Justification::centred);
    }
    void resized() override
    {
        const int w = getWidth(), h = getHeight(); vistas[0].setBounds (106, 14, 92, 32); vistas[1].setBounds (202, 14, 66, 32); vistas[2].setBounds (272, 14, 76, 32); const auto z = zonaNombre(); antes.setBounds (z.getX() - 36, 14, 30, 32); sigue.setBounds (z.getRight() + 6, 14, 30, 32); oir.setBounds (z.getRight() + 42, 14, 34, 32); int x = w - 10; mas.setBounds (x -= 62, 14, 62, 32); guardar.setBounds (x -= 86, 14, 80, 32); volumen.setBounds (z.getRight() + 88, 15, juce::jmax (60, x - z.getRight() - 100), 24);
        solapas.setBounds (10, 64, w - 20, 28); const bool toca = conTeclas(); const int pie = alturaBajo(); for (auto& x : perillas) x.setVisible (pie > 0); for (auto& x : envolvente) x.setVisible (pie > 0); for (auto& x : octavas) x.setVisible (toca); teclado.setVisible (toca); if (hoja >= 0) hojas[hoja]->setBounds (0, kArribaHoja, w, juce::jmax (1, h - kArribaHoja - pie));
        const int abajo = h - kBajo; { const int sitio = w - 20 - (toca ? 90 : 0), a = juce::jmin (100, (sitio - 28) / (4 + kToques)), x0 = 10 + (sitio - a * (4 + kToques) - 28) / 2, y0 = h - (pie > 0 ? pie : kBajo) + 27; for (int i = 0; i < 4; ++i) envolvente[(size_t) i].setBounds (x0 + i * a, y0, a, 80); for (int i = 0; i < kToques; ++i) perillas[(size_t) i].setBounds (x0 + 28 + (4 + i) * a, y0, a, 80); for (int i = 0; i < 2; ++i) octavas[1 - i].setBounds (w - 90, abajo + 28 + i * 36, 80, 30); teclado.setBounds (10, abajo + 112, w - 20, kBajo - 120); }
        if (hoja >= 0) return; const int arriba = 66 + altoSolapas(); auto r = juce::Rectangle<int> (10, arriba, w - 20, abajo - arriba); if (vista == 1) { auto t = r.removeFromTop (38); nuevaCapa.setBounds (t.removeFromLeft (170).withHeight (30)); t.removeFromLeft (8); repartir.setBounds (t.removeFromLeft (160).withHeight (30)); t.removeFromLeft (8); nuevoEfecto.setBounds (t.removeFromLeft (150).withHeight (30)); vistaRack.setBounds (r); hacerRack(); return; }
        vistaLateral.setBounds (r.removeFromLeft (196)); lateral.setSize (vistaLateral.getWidth() - (lateral.alto() > vistaLateral.getHeight() ? 8 : 0), lateral.alto()); r.removeFromLeft (10); { auto f = zonaFicha().reduced (12); carpetaSf.setBounds (f.removeFromBottom (30)); f.removeFromBottom (6); favorito.setBounds (f.removeFromBottom (30)); f.removeFromBottom (6); abrir.setBounds (f.removeFromBottom (34)); instalar.setBounds (abrir.getBounds()); } r.removeFromRight (246);
        capas.setBounds (r.removeFromTop (30)); r.removeFromTop (8); busca.setBounds (r.removeFromTop (32)); r.removeFromTop (8); tipos.setBounds (r.removeFromTop (tipos.alto (r.getWidth()))); r.removeFromTop (6); estilos.setBounds (r.removeFromTop (estilos.alto (r.getWidth()))); r.removeFromTop (8); vistaLista.setBounds (r); lista.setSize (r.getWidth() - 13, juce::jmax (1, lista.getHeight())); enVista();
    }

    Estudio& e; Tienda tienda; AspectoNoche aspecto; Lateral lateral; ListaSonidos lista; Palabras tipos, estilos; Capas capas; TecladoGrande teclado; Boton favorito; juce::TextEditor busca; std::array<PerillaNoche, kToques> perillas; std::array<PerillaNoche, 4> envolvente; Adsr adsr; std::vector<Fila> todas; std::set<String> favoritos; int parte = 0, vista = 0; bool alElegir = true, abrirAlElegir = true; juce::Array<juce::File> soundfonts; juce::File carpetaSoundFonts; juce::OwnedArray<VentanaInst> ventanas; juce::OwnedArray<HojaInst> hojas; Solapas solapas; int hoja = -1; std::function<void (int, int)> crecer; Teclas teclas;
    static constexpr int kArribaHoja = 98; int altoSolapas() const { return hojas.isEmpty() ? 0 : 32; } bool enLista() const { return vista == 0 && hoja < 0; }
    // El teclado de abajo se queda si el instrumento cabe entero por encima
    bool conTeclas() const { if (hoja < 0) return true; const auto& x = *hojas[hoja]; const double k = x.escala(); return getHeight() - kArribaHoja - kBajo >= juce::roundToInt (x.natural.y * juce::jmin (1.0, getWidth() * k / x.natural.x) / k); }

    // Una parte en la vista de capas
    struct ParteUI : juce::Component
    {
        ParteUI (Coleccion& x, UnidadPtr q, int i) : c (x), u (std::move (q)), n (i)
        {
            auto pon = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (tx (t)); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
            pon (antes, "<", "Sonido anterior de este instrumento", [this] { c.pasoParte (n, -1); }); pon (sigue, ">", "Sonido siguiente de este instrumento", [this] { c.pasoParte (n, 1); }); pon (cambiar, "Elegir sonido", "Busca otro sonido para esta capa en la biblioteca", [this] { c.parte = n; c.ver (0); }); pon (abrir, "Abrir", "Todos los mandos del instrumento", [this] { c.parte = n; c.abrirUnidad (u); }); pon (quitar, "x", "Quitar este instrumento", [this] { auto& d = c; const int k = n; juce::Component::SafePointer<Coleccion> s (&d); juce::MessageManager::callAsync ([s, k] { if (s != nullptr) s->quitarParte (k); }); });
            pon (activa, "Suena", "Apágalo para que no suene sin quitarlo", [this] { u->activa = ! u->activa.load(); c.e.cambiar ([] {}, false); poner(); }); pon (baja, "-", "Una octava más grave", [this] { octava (-12); }); pon (sube, "+", "Una octava más aguda", [this] { octava (12); });
            vol.nombre = "Volumen"; vol.setRange (-40, 6, 0.1); vol.setSkewFactorFromMidPoint (-9); vol.setDoubleClickReturnValue (true, 0); vol.textFromValueFunction = [] (double v) { return String (v, 1) + " dB"; }; vol.onValueChange = [this] { u->vol = (float) vol.getValue(); }; pan.nombre = "Lado"; pan.setRange (-1, 1, 0.01); pan.setDoubleClickReturnValue (true, 0); pan.textFromValueFunction = [] (double v) { const int k = juce::roundToInt (std::abs (v) * 100); return k == 0 ? String ("Centro") : (v < 0 ? "Izq " : "Der ") + String (k); }; pan.onValueChange = [this] { u->pan = (float) pan.getValue(); }; addAndMakeVisible (vol); addAndMakeVisible (pan);
            for (auto* s : { &vol, &pan }) s->onDragEnd = [this] { c.e.cambiar ([] {}, false); };
            zona.color = c.colorDe (*u); zona.cambio = [this] { c.e.cambiar ([this] { u->bajo = zona.bajo; u->alto = zona.alto; }, false); }; addAndMakeVisible (zona); canal.addItem ("Todos los canales MIDI", 1); for (int i_ = 1; i_ <= 16; ++i_) canal.addItem ("Canal MIDI " + String (i_), i_ + 1); canal.setTooltip (tx ("Que solo escuche un canal, para tocar cada instrumento desde una pista distinta de tu DAW")); canal.setWantsKeyboardFocus (false); canal.onChange = [this] { if (const int k = canal.getSelectedId() - 1; k != u->midi) { c.callar(); c.e.cambiar ([this, k] { u->midi = k; }, false); } }; addAndMakeVisible (canal); poner();
        }
        void octava (int d) { const int k = juce::jlimit (-48, 48, u->sube + d); if (k == u->sube) return; c.callar(); c.e.cambiar ([this, k] { u->sube = k; }, false); }
        void poner() { if (! vol.isMouseButtonDown()) vol.setValue (u->vol.load(), juce::dontSendNotification); if (! pan.isMouseButtonDown()) pan.setValue (u->pan.load(), juce::dontSendNotification); if (! zona.isMouseButtonDown()) { zona.bajo = u->bajo; zona.alto = u->alto; } zona.repaint(); activa.setToggleState (u->activa.load(), juce::dontSendNotification); activa.setButtonText (u->activa.load() ? "Suena" : "Callado"); canal.setSelectedId (u->midi + 1, juce::dontSendNotification); abrir.setEnabled (! u->falta()); const bool pasa = ! u->falta() && u->tipo != "dioniso"; antes.setEnabled (pasa); sigue.setEnabled (pasa); repaint(); }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().withTrimmedBottom (8); const bool si = c.parte == n; g.setColour (noche::panel); g.fillRoundedRectangle (r.toFloat(), 8.f); g.setColour (si ? noche::oro : noche::borde); g.drawRoundedRectangle (r.toFloat().reduced (0.7f), 8.f, si ? 1.6f : 0.8f); pintarFoto (g, u->tipo, u->nombre, c.colorDe (*u), { 10, 10, 128, r.getHeight() - 20 }, 6.f);
            rotulo (g, nombreDe (*u), { 188, 10, antesFin() - 188, 28 }, 16.f, noche::texto, true, juce::Justification::centred); rotulo (g, u->falta() ? u->nombre + tx (": falta por instalar") : u->nombre, { 152, 40, antesFin() - 116, 18 }, 12.5f, u->falta() ? noche::rojo : noche::tenue, false, juce::Justification::centred); rotulo (g, "Octava " + String (u->sube > 0 ? "+" : "") + String (u->sube / 12), { octavaX + 34, 66, 76, 28 }, 12.5f, noche::texto, false, juce::Justification::centred);
        }
        int antesFin() const { return getWidth() - 430 - 40; }
        void resized() override
        {
            const int w = getWidth(); antes.setBounds (152, 10, 30, 28); sigue.setBounds (antesFin() + 6, 10, 30, 28); int x = 152; cambiar.setBounds (x, 66, 104, 28); x += 110; abrir.setBounds (x, 66, 62, 28); x += 72; octavaX = x; baja.setBounds (x, 66, 30, 28); sube.setBounds (x + 114, 66, 30, 28); const int d = w - 420; vol.setBounds (d, 12, 70, 80); pan.setBounds (d + 74, 12, 70, 80); zona.setBounds (d + 156, 14, 214, 28); canal.setBounds (d + 156, 56, 140, 28); activa.setBounds (d + 302, 56, 68, 28); quitar.setBounds (w - 38, 14, 28, 28);
        }
        void mouseDown (const juce::MouseEvent&) override { c.parte = n; c.refrescar(); }
        Coleccion& c; UnidadPtr u; int n, octavaX = 0; Boton antes, sigue, cambiar, abrir, quitar, activa, baja, sube; PerillaNoche vol, pan; ZonaTeclas zona; juce::ComboBox canal;
    };
    struct EfectoUI : juce::Component
    {
        EfectoUI (Coleccion& x, UnidadPtr q) : c (x), u (std::move (q))
        {
            auto pon = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (tx (t)); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); }; pon (preset, "Elegir preset", "Una cadena de efectos ya hecha", [this] { c.menuEfecto (u, preset); }); pon (abrir, "Abrir", "Todos los mandos del efecto", [this] { c.abrirUnidad (u); }); pon (activa, "", "Apágalo para comparar", [this] { u->activa = ! u->activa.load(); c.e.cambiar ([] {}, false); poner(); }); pon (quitar, "x", "Quitar este efecto", [this] { juce::Component::SafePointer<Coleccion> s (&c); auto k = u; juce::MessageManager::callAsync ([s, k] { if (s != nullptr) s->quitarEfecto (k); }); }); poner();
        }
        void poner() { activa.setToggleState (u->activa.load(), juce::dontSendNotification); activa.setButtonText (u->activa.load() ? "Puesto" : "Apagado"); preset.setButtonText (u->sonido.isEmpty() ? "Elegir preset" : u->sonido); repaint(); }
        void paint (juce::Graphics& g) override { const auto r = getLocalBounds().withTrimmedBottom (8); g.setColour (noche::panel); g.fillRoundedRectangle (r.toFloat(), 8.f); g.setColour (c.colorDe (*u)); g.fillRoundedRectangle (10.f, 9.f, 5.f, (float) r.getHeight() - 18.f, 2.f); rotulo (g, "Efecto: " + u->nombre, { 26, 0, 190, r.getHeight() }, 15.f, noche::texto, true); }
        void resized() override { const int w = getWidth(); preset.setBounds (224, 8, juce::jmax (120, w - 224 - 204), 28); abrir.setBounds (w - 196, 8, 62, 28); activa.setBounds (w - 128, 8, 82, 28); quitar.setBounds (w - 38, 8, 28, 28); }
        Coleccion& c; UnidadPtr u; Boton preset, abrir, activa, quitar;
    };
    juce::OwnedArray<ParteUI> partes; juce::OwnedArray<EfectoUI> efectos;
    void hacerRack()
    {
        auto* v = partesDe(); auto* f = efectosDe(); bool igual = partes.size() == (v != nullptr ? (int) v->size() : 0) && efectos.size() == (f != nullptr ? (int) f->size() : 0); if (igual && v != nullptr) for (int i = 0; i < partes.size(); ++i) igual = igual && partes[i]->u == (*v)[(size_t) i]; if (igual && f != nullptr) for (int i = 0; i < efectos.size(); ++i) igual = igual && efectos[i]->u == (*f)[(size_t) i];
        if (! igual) { partes.clear(); efectos.clear(); if (v != nullptr) for (int i = 0; i < (int) v->size(); ++i) marcoRack.addAndMakeVisible (partes.add (new ParteUI (*this, (*v)[(size_t) i], i))); if (f != nullptr) for (auto& u : *f) marcoRack.addAndMakeVisible (efectos.add (new EfectoUI (*this, u))); }
        const int w = juce::jmax (700, vistaRack.getWidth() - 12); int y = 0; for (auto* p : partes) { p->setBounds (0, y, w, 116); p->poner(); y += 116; } for (auto* p : efectos) { p->setBounds (0, y, w, 52); p->poner(); y += 52; } marcoRack.setSize (w, juce::jmax (1, y));
    }
    void menuRepartir() { juce::PopupMenu m; const bool varias = capas.l.size() > 1; m.addItem ("Todos juntos, en todas las teclas", [this] { repartirTeclas (0); }); m.addItem ("Cada uno en su trozo, de grave a agudo", varias, false, [this] { repartirTeclas (1); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (repartir)); }
    // Los presets de los dos efectos por grupos. u: el que se cambia; vacio: poner uno nuevo
    void menuEfecto (UnidadPtr u, juce::Component& donde)
    {
        juce::PopupMenu m; for (auto* id : { "polytheist", "hermes" })
        {
            if (u != nullptr && u->tipo != id) continue; const bool poli = String (id) == "polytheist"; juce::PopupMenu q, g; String grupo; const auto l = poli ? presetsPolytheist() : presetsHermes(); auto cerrarGrupo = [&] { if (grupo.isNotEmpty()) q.addSubMenu (grupo, g); g = {}; }; for (int i = 0; i < l.size(); ++i) { const auto a = l[i].upToFirstOccurrenceOf ("|", false, false), n = l[i].fromFirstOccurrenceOf ("|", false, false); if (a != grupo) { cerrarGrupo(); grupo = a; } g.addItem (n, [this, u, i, n, tipo = String (id)] { ponerEfecto (u, tipo, i, n); }); } cerrarGrupo(); if (u != nullptr) m = q; else m.addSubMenu (poli ? "Polytheist: 28 efectos" : "Hermes: modular la voz", q);
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (donde));
    }
    bool ponerEfecto (UnidadPtr u, const String& tipo, int preset, const String& nombre)
    {
        const bool nuevo = u == nullptr; if (nuevo) { u = e.nuevaUnidad (tipo); if (u->falta()) return false; } const bool ok = tipo == "polytheist" ? ponerPresetPolytheist (*u->p, preset) : ponerPresetHermes (*u->p, preset); if (ok) u->sonido = nombre; auto p = e.rack(); e.cambiar ([&] { if (nuevo) p->efectos.push_back (u); }, false); refrescar(); return ok;
    }
    void pedirNombre()
    {
        if (elegida() == nullptr) { decir (tx ("Elige antes un sonido.")); return; } auto w = std::make_shared<juce::AlertWindow> ("Guardar este sonido", tx ("Se guarda con sus capas, sus efectos y sus mandos."), juce::MessageBoxIconType::NoIcon, this); w->setLookAndFeel (&aspecto); w->addTextEditor ("n", e.nombre.isNotEmpty() ? e.nombre : nombreDe (*elegida()) + tx (" mío")); w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey)); juce::Component::SafePointer<Coleccion> yo (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([w, yo] (int r) { const auto n = w->getTextEditorContents ("n"); w->setVisible (false); w->setLookAndFeel (nullptr); if (r == 1 && yo != nullptr) yo->guardarMio (n); }), false);
    }
    void menuFila (int i)
    {
        const Fila f = *lista.filas[(size_t) i]; juce::PopupMenu m; m.addItem ("Cargar", f.listo, false, [this, k = f.clave] { porClave (k, false); }); if (f.que == Fila::timbre) m.addItem (tx ("Añadir como capa"), f.listo, false, [this, k = f.clave] { porClave (k, true); }); m.addItem (favoritos.count (f.clave) > 0 ? "Quitar de favoritos" : tx ("Añadir a favoritos"), [this, k = f.clave] { marcar (k); }); if (f.que == Fila::mio) m.addItem ("Mandar a la papelera", [this, a = f.archivo] { a.moveToTrash(); rehacer(); }); m.showMenuAsync (juce::PopupMenu::Options());
    }
    void porClave (const String& k, bool capa) { for (int i = 0; i < (int) lista.filas.size(); ++i) if (lista.filas[(size_t) i]->clave == k) { capas.sumando = capa; elegir (i); return; } }
    void menuMas()
    {
        juce::PopupMenu m; m.addItem ("Escuchar cada sonido al elegirlo", true, alElegir, [this] { alElegir = ! alElegir; guardarAjustes(); }); m.addItem ("Abrir el instrumento al elegir un sonido", true, abrirAlElegir, [this] { abrirAlElegir = ! abrirAlElegir; guardarAjustes(); }); m.addItem ("Vaciar todo", elegida() != nullptr, false, [this] { callar(); e.vaciar(); parte = 0; refrescar(); }); if (e.previo.isValid()) m.addItem ("Volver al proyecto con pistas", [this] { callar(); e.deshacerRack(); }); m.addSeparator(); m.addItem (juce::otroIdioma(), [this] { juce::cambiarIdioma (this); }); m.addItem ("Ver la carpeta de tus sonidos", [] { carpetaMios().createDirectory(); carpetaMios().startAsProcess(); }); m.addItem ("Elegir la carpeta de SoundFonts...", [this] { elegirCarpeta(); }); m.addSeparator();
        std::vector<Producto> nuevos; for (auto& p : e.catalogo.plugins) if (p.version.isNotEmpty() && tienda.estado (p) == Tienda::hayNueva) nuevos.push_back (p); m.addItem (nuevos.empty() ? "Buscar novedades" : "Actualizar " + String (nuevos.size()) + " plugins", ! tienda.trabajando, false, [this, nuevos] { if (nuevos.empty()) tienda.mirar (true); else tienda.instalar (nuevos, manejador()); });  m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (mas));
    }
    void elegirCarpeta() { selector = std::make_unique<juce::FileChooser> ("Carpeta de SoundFonts", carpetaSoundFonts.isDirectory() ? carpetaSoundFonts : juce::File::getSpecialLocation (juce::File::userDesktopDirectory)); juce::Component::SafePointer<Coleccion> yo (this); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [yo] (const juce::FileChooser& f) { if (yo != nullptr && f.getResult().isDirectory()) yo->ponerCarpeta (f.getResult()); }); }
    void ponerCarpeta (const juce::File& d) { carpetaSoundFonts = d; guardarAjustes(); buscarSoundFonts(); lateral.elegida = "sf"; rehacer(); decir (soundfonts.isEmpty() ? tx ("En esa carpeta no hay archivos .sf2.") : soundfonts.size() == 1 ? tx ("Un SoundFont encontrado.") : String (soundfonts.size()) + " SoundFonts encontrados."); }
    void decir (const String& s) { mensaje = s; vida = 270; repaint(); }

private:
    static constexpr int kBajo = 210, kMandos = 112;
    // Los mandos de ADSR siguen al instrumento marcado, tambien si se mueven desde su ventana
    void mirarAdsr()
    {
        for (auto& p : envolvente) if (p.isMouseButtonDown()) return; const auto u = elegida(); const int m = u != nullptr ? modeloDe (*u) : 0;
        if (u != deAdsr.lock() || m != modeloAdsr || (u == nullptr) != sinAdsr) { deAdsr = u; modeloAdsr = m; sinAdsr = u == nullptr; adsr = u != nullptr ? buscarAdsr (*u) : Adsr(); repaint (0, getHeight() - kBajo, getWidth(), kBajo); }
        for (int i = 0; i < 4; ++i) { auto& p = envolvente[(size_t) i]; const auto& a = adsr[(size_t) i]; const bool hay = a.hay(); if (p.isEnabled() != hay) { p.setEnabled (hay); p.setAlpha (hay ? 1.f : 0.35f); } if (const double v = hay ? a.valor() : 0.0; std::abs (v - p.getValue()) > 1.0e-4) p.setValue (v, juce::dontSendNotification); }
    }
    std::weak_ptr<Unidad> deAdsr; int modeloAdsr = -1; bool sinAdsr = false;
    void* manejador() { auto* p = getPeer(); return p != nullptr ? p->getNativeHandle() : nullptr; }
    void bajar() { const auto p = e.producto (idFicha()); if (p.zip.isEmpty()) { decir (tx ("Conéctate a internet para descargarlo.")); tienda.mirar (true); return; } tienda.instalar ({ p }, manejador()); }
    void moverOctava (int d) { teclas.soltarTodo(); teclas.octava = juce::jlimit (0, 8, teclas.octava + d); teclas.alCambiarOctava(); }
    void buscarSoundFonts() { soundfonts.clear(); if (carpetaSoundFonts.isDirectory()) propios::buscar (carpetaSoundFonts, "sf2", soundfonts); if (soundfonts.size() > 2000) soundfonts.removeRange (2000, soundfonts.size()); }
    void leerAjustes() { if (auto x = juce::parseXML (archivoAjustes())) { alElegir = x->getBoolAttribute ("escuchar", true); abrirAlElegir = x->getBoolAttribute ("abrir", true); if (const auto d = x->getStringAttribute ("soundfonts"); juce::File::isAbsolutePath (d)) carpetaSoundFonts = juce::File (d); for (auto* f : x->getChildWithTagNameIterator ("Favorito")) favoritos.insert (f->getStringAttribute ("de")); } buscarSoundFonts(); }
    void guardarAjustes() const { juce::XmlElement x ("Coleccion"); x.setAttribute ("escuchar", alElegir); x.setAttribute ("abrir", abrirAlElegir); x.setAttribute ("soundfonts", carpetaSoundFonts.getFullPathName()); for (auto& f : favoritos) x.createNewChildElement ("Favorito")->setAttribute ("de", f); archivoAjustes().getParentDirectory().createDirectory(); x.writeTo (archivoAjustes()); }
    // Si el sonido se cambia desde la ventana del propio instrumento, aqui tambien cambia el nombre
    void mirarProgramas()
    {
        auto* v = partesDe(); if (v == nullptr) return; bool cambio = false; for (auto& u : *v) { if (u->falta() || u->p->getNumPrograms() < 2) continue; const int a = u->p->getCurrentProgram(); const auto k = u->id.toString(); const auto i = programas.find (k); if (u->sonido.isEmpty() || (i != programas.end() && i->second != a)) { const auto n = u->p->getProgramName (a); u->sonido = n.contains (": ") && u->tipo == "synth-atenea" ? n.fromFirstOccurrenceOf (": ", false, false) : n; e.nombre = {}; cambio = true; } programas[k] = a; } if (cambio) refrescar();
    }
    void timerCallback() override
    {
        if (hoja >= 0) hojas[hoja]->mirar(); if (latido % 10 == 0) mirarAdsr();
        seguirFrase(); if (++latido % 4 == 0) teclas.mirar (oyeTeclas()); bool otra = false; for (int i = 0; i < 128; ++i) if (const bool p = e.motor.pulsada[(size_t) i].load(); p != teclado.pulsada[(size_t) i]) { teclado.pulsada[(size_t) i] = p; otra = true; } if (otra) teclado.repaint();
        if (latido % 2 == 0) { const float p = juce::jmax (e.motor.picoI.exchange (0), e.motor.picoD.exchange (0)), n = juce::jmax (p, nivel * 0.88f); if (std::abs (n - nivel) > 0.001f || (nivel > 0 && n < 0.001f)) { nivel = n < 0.001f ? 0 : n; repaint (volumen.getX(), volumen.getBottom(), volumen.getWidth(), 9); } }
        if (e.revision != revision || e.cambioCancion != cancion) { if (e.cambioCancion != cancion) programas.clear(); bool otros = false; for (auto& p : e.catalogo.plugins) { const auto i = disponibles.find (p.id); otros = otros || i == disponibles.end() || i->second != e.cargador.disponible (p); } if (otros) rehacer(); refrescar(); }
        if (latido % 30 == 0) { mirarProgramas(); e.vigilarLatencia(); } if (tienda.trabajando) repaint (zonaFicha()); if (tienda.trabajando != trabajaba) { trabajaba = tienda.trabajando; ponerActual(); } if (tienda.mensaje.isNotEmpty()) { decir (tienda.mensaje); if (! tienda.trabajando) tienda.mensaje = {}; } if (e.aviso.isNotEmpty()) { decir (e.aviso); e.aviso = {}; } if (vida > 0 && --vida == 0) { mensaje = {}; repaint (0, 0, getWidth(), 60); }
    }
    juce::TooltipWindow ayuda { this, 600 }; Boton vistas[3], antes, sigue, oir, guardar, mas, abrir, instalar, carpetaSf, octavas[2], nuevaCapa, repartir, nuevoEfecto; juce::Slider volumen; juce::Viewport vistaLateral, vistaLista, vistaRack; juce::Component marcoRack; std::array<std::unique_ptr<juce::SliderParameterAttachment>, kToques> uniones; std::map<String, bool> disponibles; std::map<String, int> programas; juce::StringArray palabras; std::unique_ptr<juce::FileChooser> selector; String mensaje, mirada; int revision = -1, cancion = 0, latido = 0, vida = 0; float nivel = 0; bool trabajaba = false;
};

// La ventana del plugin. Un proyecto hecho con el Olimpo de antes, con pistas, se abre con su vista de siempre y se puede pasar a la nueva
class EditorPlugin : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit EditorPlugin (Estudio& x) : AudioProcessorEditor (x), e (x)
    {
        pasar.setColour (juce::TextButton::buttonColourId, noche::oro); pasar.setColour (juce::TextButton::textColourOffId, noche::tinta); pasar.onClick = [this] { preguntar(); }; setResizable (true, true); setResizeLimits (760, 480, 4096, 2400); mirar(); int w = Coleccion::kAncho, h = Coleccion::kAlto; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { w = juce::jlimit (760, w, d->userArea.getWidth() - 40); h = juce::jlimit (480, h, d->userArea.getHeight() - 110); } setSize (w, h); startTimerHz (10);
    }
    ~EditorPlugin() override { stopTimer(); }
    void paint (juce::Graphics& g) override { g.fillAll (noche::fondo); if (viejo != nullptr) rotulo (g, tx ("Este proyecto se hizo con el Olimpo de pistas. Suena igual que siempre."), { 14, 0, getWidth() - 260, kFranja }, 14.f, noche::texto); }
    void resized() override { juce::Component* c = nuevo.get(); int a = Coleccion::kMinAncho, b = Coleccion::kMinAlto, y = 0; if (viejo != nullptr) { c = viejo.get(); a = Contenido::kMinAncho; b = Contenido::kMinAlto; y = kFranja; pasar.setBounds (getWidth() - 236, 5, 226, kFranja - 10); } if (c == nullptr || getWidth() < 10 || getHeight() <= y) return; const int h = juce::jmax (1, getHeight() - y); const double s = juce::jmin (1.0, getWidth() / (double) a, h / (double) b); c->setTransform (juce::AffineTransform::scale ((float) s)); c->setBounds (0, juce::roundToInt (y / s), juce::roundToInt (getWidth() / s), juce::roundToInt (h / s)); }
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& f, bool& m) override { return archivosDe (d, f, m); }
    void mirar()
    {
        const bool rack = e.esRack(); if (rack ? nuevo != nullptr : viejo != nullptr) return; nuevo.reset(); viejo.reset(); if (rack) { nuevo = std::make_unique<Coleccion> (e); nuevo->crecer = [this] (int w, int h) { crecer (w, h); }; addAndMakeVisible (*nuevo); removeChildComponent (&pasar); } else { viejo = std::make_unique<Contenido> (e); viejo->velo.cancelar = [this] { e.render.signalThreadShouldExit(); }; addAndMakeVisible (*viejo); addAndMakeVisible (pasar); } resized(); repaint();
    }
    std::unique_ptr<Coleccion> nuevo; std::unique_ptr<Contenido> viejo; Boton pasar { "Pasarlo al Olimpo nuevo" };
private:
    // Si el instrumento no cabe, la ventana crece hasta donde deje la pantalla
    void crecer (int w, int h) { int mw = 4096, mh = 2400; if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) { mw = d->userArea.getWidth() - 40; mh = d->userArea.getHeight() - 110; } w = juce::jmax (getWidth(), juce::jmin (w, mw)); h = juce::jmax (getHeight(), juce::jmin (h, mh)); if (w != getWidth() || h != getHeight()) setSize (w, h); }
    static constexpr int kFranja = 38;
    void timerCallback() override { if (juce::ModalComponentManager::getInstance()->getNumModalComponents() == 0) mirar(); }
    void preguntar() { juce::Component::SafePointer<EditorPlugin> yo (this); juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle ("Pasarlo al Olimpo nuevo").withMessage (tx ("Se quedan los instrumentos con sus sonidos. Las notas y los audios de las pistas no pasan, porque ahora las notas van en tu DAW. Puedes volver atrás desde Más mientras no cierres el proyecto.")).withButton ("Pasarlo").withButton ("Cancelar").withAssociatedComponent (this), [yo] (int r) { if (r == 1 && yo != nullptr) { yo->viejo.reset(); yo->e.pasarARack(); yo->mirar(); } }); }
    Estudio& e;
};
inline std::unique_ptr<juce::AudioProcessor> crearOlimpo (const juce::File& vst3) { auto p = std::make_unique<Estudio> (true); p->cargador.carpeta = vst3; return p; }
inline juce::AudioProcessorEditor* Estudio::createEditor() { if (wrapperType == wrapperType_VST3 || interior) return new EditorPlugin (*this); return new Editor (*this); }
}
