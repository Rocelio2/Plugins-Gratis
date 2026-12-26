#pragma once
#include "Mixer.h"

namespace olimpo
{
// Puntos de partida: solo pistas con su nombre y su color, el tempo y la escala. Cada uno elige los sonidos
struct Plantilla { const char* nombre; const char* para; double tempo; Compas compas; int raiz; const char* escala; struct P { const char* nombre; int color; bool audio; }; std::vector<P> pistas; };
inline const std::vector<Plantilla>& plantillas()
{
    static const std::vector<Plantilla> l {
        { "Reguetón", "Ritmo de baile lento con bajo profundo", 95, { 4, 4 }, 9, "Menor natural", { { "Batería", 0, false }, { "Percusión", 1, false }, { "Bajo", 5, false }, { "Acordes", 4, false }, { "Melodía", 2, false }, { "Voz", 7, true }, { "Coros", 6, true }, { "Efectos", 3, true } } },
        { "Trap", "Graves largos y platillos rápidos", 140, { 4, 4 }, 1, "Menor natural", { { "Batería", 0, false }, { "Platillos", 1, false }, { "Bajo 808", 5, false }, { "Melodía", 4, false }, { "Contramelodía", 2, false }, { "Voz", 7, true }, { "Voces de apoyo", 6, true } } },
        { "Hip-hop con samples", "Un sample troceado y batería", 90, { 4, 4 }, 0, "Menor natural", { { "Batería", 0, false }, { "Sample troceado", 2, false }, { "Bajo", 5, false }, { "Teclado", 4, false }, { "Voz", 7, true }, { "Scratch y efectos", 3, true } } },
        { "Pop", "Estrofa y estribillo claros", 118, { 4, 4 }, 0, "Mayor", { { "Batería", 0, false }, { "Bajo", 5, false }, { "Piano", 4, false }, { "Guitarra", 1, true }, { "Sintetizador", 2, false }, { "Voz principal", 7, true }, { "Coros", 6, true } } },
        { "Rock", "Guitarras, bajo y batería", 125, { 4, 4 }, 4, "Menor natural", { { "Batería", 0, false }, { "Bajo", 5, true }, { "Guitarra izquierda", 1, true }, { "Guitarra derecha", 2, true }, { "Guitarra solista", 4, true }, { "Voz", 7, true } } },
        { "House", "Cuatro bombos por compás", 124, { 4, 4 }, 9, "Menor natural", { { "Bombo", 0, false }, { "Palmas y platillos", 1, false }, { "Bajo", 5, false }, { "Acordes", 4, false }, { "Voz cortada", 7, false }, { "Subidas", 3, true } } },
        { "EDM", "Subida y golpe final", 128, { 4, 4 }, 5, "Menor natural", { { "Bombo", 0, false }, { "Percusión", 1, false }, { "Bajo", 5, false }, { "Melodía principal", 2, false }, { "Acordes", 4, false }, { "Voz cortada", 7, false }, { "Subidas y golpes", 3, true } } },
        { "Funk", "Bajo con ritmo y guitarra cortada", 106, { 4, 4 }, 4, "Dórica", { { "Batería", 0, false }, { "Bajo", 5, false }, { "Guitarra", 1, true }, { "Teclado", 4, false }, { "Metales", 2, false }, { "Voz", 7, true } } },
        { "Videojuego de acción", "Tensión y golpes grandes", 150, { 4, 4 }, 2, "Menor armónica", { { "Tambores", 0, false }, { "Percusión rápida", 1, false }, { "Bajo", 5, false }, { "Cuerdas rápidas", 4, false }, { "Metales", 2, false }, { "Coro", 7, false }, { "Sintetizador", 6, false }, { "Impactos", 3, true } } },
        { "Videojuego 8 bits", "Como las consolas antiguas", 140, { 4, 4 }, 0, "Mayor", { { "Melodía", 2, false }, { "Segunda voz", 1, false }, { "Bajo", 5, false }, { "Ruido y golpes", 0, false } } },
        { "Relajada", "Para estudiar o dormir", 72, { 4, 4 }, 5, "Mayor", { { "Piano", 4, false }, { "Colchón", 6, false }, { "Bajo suave", 5, false }, { "Batería suave", 0, false }, { "Ambiente", 3, true } } },
        { "Lo-fi", "Batería sucia y acordes de jazz", 80, { 4, 4 }, 2, "Dórica", { { "Batería", 0, false }, { "Teclado", 4, false }, { "Bajo", 5, false }, { "Guitarra", 1, true }, { "Vinilo y lluvia", 3, true } } },
        { "Balada", "Lenta y con mucho espacio", 70, { 6, 8 }, 0, "Mayor", { { "Piano", 4, false }, { "Cuerdas", 6, false }, { "Bajo", 5, false }, { "Batería", 0, false }, { "Voz principal", 7, true }, { "Coros", 2, true } } },
        { "Orquesta", "Las familias de la orquesta", 90, { 4, 4 }, 2, "Menor natural", { { "Violines", 2, false }, { "Violas y chelos", 1, false }, { "Contrabajos", 5, false }, { "Maderas", 3, false }, { "Metales", 0, false }, { "Percusión", 6, false }, { "Arpa y piano", 4, false } } },
        { "Podcast", "Voces y música de fondo", 100, { 4, 4 }, 0, "Mayor", { { "Voz 1", 7, true }, { "Voz 2", 6, true }, { "Música", 4, true }, { "Efectos", 3, true } } } };
    return l;
}
inline void ponerPlantilla (Estudio& e, int i)
{
    const auto& p = plantillas()[(size_t) i]; e.ponerTempo (p.tempo); e.cambiar ([&] { e.c.compas = p.compas; e.c.raiz = p.raiz; for (int q = 0; q < (int) escalas().size(); ++q) if (std::strcmp (escalas()[(size_t) q].nombre, p.escala) == 0) e.c.escala = q; e.c.bucleHasta = 4 * p.compas.negras(); for (auto& x : p.pistas) e.pistaVacia (tx (x.nombre), hefesto::colorPad (x.color), x.audio); }, false); ++e.cambioCancion;
}

// La portada de un proyecto vacio: plantillas y los ultimos proyectos
class Portada : public juce::Component
{
public:
    explicit Portada (Estudio& x) : e (x)
    {
        for (int i = 0; i < (int) plantillas().size(); ++i) { auto* b = botones.add (new Boton (tx (plantillas()[(size_t) i].nombre))); b->setTooltip (tx (plantillas()[(size_t) i].para) + ". " + String ((int) plantillas()[(size_t) i].tempo) + " BPM"); b->onClick = [this, i] { ponerPlantilla (e, i); }; b->setColour (juce::TextButton::buttonColourId, hefesto::colorPad (i).withMultipliedBrightness (0.8f)); b->setColour (juce::TextButton::textColourOffId, col::crema); addAndMakeVisible (b); }
        vacio.onClick = [this] { oculta = true; setVisible (false); }; addAndMakeVisible (vacio); seguir.setTooltip (tx ("Abre lo que tenías la última vez que cerraste Olimpo")); seguir.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3f9c86)); seguir.setColour (juce::TextButton::textColourOffId, col::crema); seguir.onClick = [this] { seguir.setVisible (false); e.seguir(); }; addChildComponent (seguir); refrescar();
    }
    void refrescar()
    {
        ultimos.clear(); seguir.setVisible (e.anterior.getSize() > 0); if (! Estudio::deEscritorio()) { resized(); return; } juce::Array<juce::File> v; for (const auto& x : juce::RangedDirectoryIterator (Estudio::proyectos(), false, "*", juce::File::findDirectories)) { juce::File mejor; for (const auto& y : juce::RangedDirectoryIterator (x.getFile(), false, "*.olimpo")) if (mejor == juce::File() || y.getFile().getLastModificationTime() > mejor.getLastModificationTime()) mejor = y.getFile(); if (mejor != juce::File()) v.add (mejor); }
        std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.getLastModificationTime() > b.getLastModificationTime(); }); for (int i = 0; i < juce::jmin (6, v.size()); ++i) { const auto f = v[i]; auto* b = ultimos.add (new Boton (f.getParentDirectory().getFileName())); b->setTooltip (f.getLastModificationTime().formatted ("%d/%m/%Y %H:%M")); b->onClick = [this, f] { if (abrir) abrir (f); }; addAndMakeVisible (b); } resized();
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::fondo); const auto r = caja(); rotulo (g, "Empieza con una plantilla", { r.getX(), r.getY(), r.getWidth(), 30 }, 20.f, col::crema, true); rotulo (g, tx ("Pone las pistas con su nombre y su color. Tú eliges los sonidos."), { r.getX(), r.getY() + 28, r.getWidth(), 20 }, 13.f, col::tenue); if (! ultimos.isEmpty()) rotulo (g, tx ("Últimos proyectos"), { r.getX(), ultimos[0]->getY() - 26, r.getWidth(), 22 }, 15.f, col::crema, true); }
    juce::Rectangle<int> caja() const { return getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 30, 780), juce::jmin (getHeight() - 8, 300)); }
    void resized() override { const auto r = caja(); const int n = r.getWidth() > 640 ? 5 : r.getWidth() > 460 ? 4 : 3, w = (r.getWidth() - (n - 1) * 6) / n; int y = r.getY() + 54, i = 0; for (auto* b : botones) { b->setBounds (r.getX() + (i % n) * (w + 6), y + (i / n) * 38, w, 32); ++i; } y += (botones.size() + n - 1) / n * 38 + 6; vacio.setBounds (r.getX(), y, 170, 26); seguir.setBounds (r.getX() + 178, y, 210, 26); y += 58; const int m = juce::jmax (1, ultimos.size()), u = juce::jmin (170, (r.getWidth() - (m - 1) * 6) / m); for (int k = 0; k < ultimos.size(); ++k) ultimos[k]->setBounds (r.getX() + k * (u + 6), y, u, 26); }
    std::function<void (juce::File)> abrir; bool oculta = false;
private:
    Estudio& e; juce::OwnedArray<Boton> botones, ultimos; Boton vacio { tx ("Empezar sin plantilla") }, seguir { tx ("Seguir donde lo dejaste") };
};

// La ventana de exportar: que, de donde a donde, en que formato y con que calidad
class VistaExportar : public juce::Component
{
public:
    explicit VistaExportar (Estudio& x) : e (x)
    {
        auto marca = [this] (juce::ToggleButton& b, const char* t, bool v) { b.setButtonText (tx (t)); b.setToggleState (v, juce::dontSendNotification); b.setColour (juce::ToggleButton::textColourId, col::tinta); b.setColour (juce::ToggleButton::tickColourId, col::tinta); b.setColour (juce::ToggleButton::tickDisabledColourId, col::tenue); b.setWantsKeyboardFocus (false); b.onClick = [this] { refrescar(); }; addAndMakeVisible (b); };
        marca (mezcla, "La canción completa en un archivo", true); marca (pistas, "Cada pista en su archivo", false); marca (canales, "Cada canal de la mixer en su archivo", false); marca (midi, "Las notas en MIDI", false); marca (master, "Pistas y canales con los efectos del master", false); marca (tope, "Subir al volumen máximo sin saturar", false); marca (cola, "Dejar que el final se apague solo", true);
        auto lista = [this] (juce::ComboBox& c, std::initializer_list<const char*> l, int cual) { int i = 0; for (auto* t : l) c.addItem (tx (t), ++i); c.setSelectedId (cual, juce::dontSendNotification); c.onChange = [this] { refrescar(); }; addAndMakeVisible (c); };
        lista (rango, { "Toda la canción", "Solo el bucle", "De un compás a otro" }, 1); lista (tipo, { "WAV", "MP3", "FLAC", "OGG", "AIFF" }, 1); lista (bits, { "16 bits (CD)", "24 bits (estudio)", "32 bits (sin límite)" }, 2); lista (kbps, { "128 kbps", "192 kbps", "256 kbps", "320 kbps (la mejor)" }, 4); lista (sr, { "La del proyecto", "44 100 Hz", "48 000 Hz", "88 200 Hz", "96 000 Hz" }, 1);
        for (auto* t : { &desde, &hasta, &nombre }) { t->setJustification (juce::Justification::centredLeft); t->onTextChange = [this] { refrescar(); }; t->onReturnKey = [this] { aceptar(); }; t->onEscapeKey = [this] { setVisible (false); }; addAndMakeVisible (t); } desde.setInputRestrictions (5, "0123456789"); hasta.setInputRestrictions (5, "0123456789");
        carpeta.setTooltip ("Cambiar la carpeta"); carpeta.onClick = [this] { selector = std::make_unique<juce::FileChooser> (tx ("¿Dónde lo guardo?"), dir); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c) { if (c.getResult().isDirectory()) { dir = c.getResult(); Estudio::recordarCarpeta (dir); refrescar(); } }); }; addAndMakeVisible (carpeta);
        cerrar.onClick = [this] { setVisible (false); }; addAndMakeVisible (cerrar); listo.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3f9c86)); listo.setColour (juce::TextButton::textColourOffId, col::crema); listo.onClick = [this] { aceptar(); }; addAndMakeVisible (listo);
    }
    void abrir()
    {
        dir = Estudio::deEscritorio() ? Estudio::exportaciones().getChildFile (juce::File::createLegalFileName (e.nombre.isEmpty() ? tx ("Canción") : e.nombre)) : e.carpetaExportar(); nombre.setText (e.nombre.isEmpty() ? tx ("Canción") : e.nombre, juce::dontSendNotification); const double cp = e.c.compas.negras(); desde.setText ("1", juce::dontSendNotification); hasta.setText (String (juce::jmax (1, (int) std::ceil (e.c.final_() / cp - 1e-6))), juce::dontSendNotification); rango.setItemEnabled (2, e.c.bucle); if (! e.c.bucle && rango.getSelectedId() == 2) rango.setSelectedId (1, juce::dontSendNotification); setVisible (true); toFront (true); refrescar();
    }
    Estudio::Pedido pedido() const
    {
        Estudio::Pedido q; q.mezcla = mezcla.getToggleState(); q.pistas = pistas.getToggleState(); q.canales = canales.getToggleState(); q.midi = midi.getToggleState(); q.porMaster = master.getToggleState(); q.normalizar = tope.getToggleState(); q.cola = cola.getToggleState() ? 12 : 0; q.rango = rango.getSelectedId() - 1; const double cp = e.c.compas.negras(); q.desde = juce::jmax (0, desde.getText().getIntValue() - 1) * cp; q.hasta = hasta.getText().getIntValue() * cp;
        static const char* t[] { "wav", "mp3", "flac", "ogg", "aiff" }; q.tipo = t[juce::jlimit (0, 4, tipo.getSelectedId() - 1)]; static const int b[] { 16, 24, 32 }, k[] { 128, 192, 256, 320 }; q.calidad.bits = b[juce::jlimit (0, 2, bits.getSelectedId() - 1)]; q.calidad.kbps = k[juce::jlimit (0, 3, kbps.getSelectedId() - 1)]; static const double f[] { 0, 44100, 48000, 88200, 96000 }; q.frecuencia = f[juce::jlimit (0, 4, sr.getSelectedId() - 1)]; q.nombre = nombre.getText().trim(); q.carpeta = dir; return q;
    }
    void aceptar() { const auto q = pedido(); if (e.trabajando()) return; setVisible (false); e.exportar (q); }
    void refrescar()
    {
        const int t = tipo.getSelectedId(); const bool conKbps = t == 2 || t == 4; bits.setVisible (! conKbps); kbps.setVisible (conKbps); bits.setItemEnabled (3, t == 1); if (t != 1 && bits.getSelectedId() == 3) bits.setSelectedId (2, juce::dontSendNotification); sr.setItemEnabled (4, t != 2); sr.setItemEnabled (5, t != 2); if (t == 2 && sr.getSelectedId() > 3) sr.setSelectedId (3, juce::dontSendNotification);
        desde.setVisible (rango.getSelectedId() == 3); hasta.setVisible (desde.isVisible()); master.setEnabled (pistas.getToggleState() || canales.getToggleState()); carpeta.setButtonText (dir.getFullPathName()); const auto q = pedido(); const auto n = (int) e.partesDe (q).size() + (q.midi ? 1 : 0); listo.setButtonText (n == 0 ? String ("Exportar") : n == 1 ? String ("Exportar 1 archivo") : "Exportar " + String (n) + " archivos"); listo.setEnabled (n > 0 && e.c.final_() > 0); repaint();
    }
    juce::Rectangle<int> caja() const { return juce::Rectangle<int> (640, 456).withCentre (getLocalBounds().getCentre()); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo.withAlpha (0.82f)); const auto r = caja(); g.setColour (col::crema); g.fillRoundedRectangle (r.toFloat(), 12.f); for (int i = 0; i < 8; ++i) { g.setColour (hefesto::colorPad (i)); g.fillRect (r.getX() + i * r.getWidth() / 8, r.getY() + 46, r.getWidth() / 8 + 1, 4); } rotulo (g, "Exportar", r.withHeight (46).reduced (20, 0), 21.f, col::tinta, true);
        auto t = [&] (const char* s, int x, int y) { rotulo (g, tx (s), { r.getX() + x, r.getY() + y, 260, 20 }, 13.f, col::tinta, true); }; t ("Qué exportar", 22, 62); t ("Parte de la canción", 352, 62); t ("Formato", 352, 150); t ("Calidad", 352, 206); t ("Frecuencia", 352, 262); t ("Nombre", 22, 296); t ("Carpeta", 22, 348); if (desde.isVisible()) { rotulo (g, tx ("Del compás"), { r.getX() + 352, r.getY() + 114, 80, 24 }, 13.f, col::tinta); rotulo (g, "al", { r.getX() + 484, r.getY() + 114, 24, 24 }, 13.f, col::tinta, false, juce::Justification::centred); }
        if (e.c.final_() <= 0) rotulo (g, tx ("La canción está vacía."), { r.getX() + 22, r.getBottom() - 46, 300, 30 }, 13.f, juce::Colour (0xffb23a3a), true);
    }
    void resized() override
    {
        const auto r = caja(); int y = r.getY() + 84; for (auto* b : { &mezcla, &pistas, &canales, &midi, &master, &tope, &cola }) { b->setBounds (r.getX() + 18, y, 320, 26); y += b == &midi ? 36 : 28; } auto en = [&] (juce::Component& c, int x, int yy, int w, int h = 26) { c.setBounds (r.getX() + x, r.getY() + yy, w, h); }; en (rango, 352, 84, 266); en (desde, 432, 114, 50, 24); en (hasta, 510, 114, 50, 24); en (tipo, 352, 172, 266); en (bits, 352, 228, 266); en (kbps, 352, 228, 266); en (sr, 352, 284, 266); en (nombre, 22, 318, 300); en (carpeta, 22, 370, 596); en (cerrar, 392, 414, 90, 30); en (listo, 490, 414, 128, 30);
    }
    juce::ToggleButton mezcla, pistas, canales, midi, master, tope, cola; juce::ComboBox rango, tipo, bits, kbps, sr; juce::TextEditor desde, hasta, nombre;
private:
    Estudio& e; juce::File dir; Boton carpeta, cerrar { "Cancelar" }, listo; std::unique_ptr<juce::FileChooser> selector;
};
}
