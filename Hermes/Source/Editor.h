#pragma once
#include "Processor.h"
#include "../../Hefesto/Source/Editor.h"

namespace hermes
{
namespace col = hefesto::col;
inline juce::Colour colorHoja (int h) { static const juce::uint32 c[] { 0xffc9861c, 0xff3f9c86, 0xffb23a3a, 0xff4a6cae, 0xff80559b, 0xffc8622e, 0xffc8622e, 0xff2f7f9c, 0xff6d9440 }; return juce::Colour (c[juce::jlimit (0, 8, h)]); }

// Cada parte de Hermes es una tarjeta: su nombre, su boton de encendido, sus mandos y su mezcla
struct Tarjeta { Hoja hoja; const char* nombre; int on, mezcla; std::vector<int> mandos; std::vector<std::pair<int, float>> tipico; int extra = 0; }; // tipico: lo que se pone al encenderla si estaba a cero
inline const std::vector<Tarjeta>& tarjetas()
{
    static const std::vector<Tarjeta> l {
        { hVoz, "Voz", oVoz, iMVoz, { iTono, iFino, iFormante, iEnto, iModo, iRobotNota, iVibr, iVibv }, {} },
        { hVoz, "Velocidad", -1, -1, { iVeloc, iCinta }, {} },
        { hVoz, "Afinar", oAfina, -1, { iAfina, iAfinaV, iMotor }, { { iAfina, 80.f } } },
        { hVoz, "Limpiar ruido", oLimpia, iLimpiaM, { iLimpiaT, iLimpia, iLimpiaA }, { { iLimpia, 60.f } }, 120 },
        { hVoces, "Doble voz", oDoble, -1, { iDoble }, { { iDoble, 50.f } } },
        { hVoces, "Coro", oCoro, -1, { iCNivel, iCVoces, iCTipo, iCSep, iCAncho }, { { iCNivel, 60.f } } },
        { hVoces, "Octavas", oOct, -1, { iAbajo, iArriba }, { { iAbajo, 40.f }, { iArriba, 0.f } } },
        { hVocoder, "Vocoder", oLVoc, iMVoc, { iVFuerza, iVAire, iVBandas, iVNitidez, iVAtaque, iVSoltar, iVFormante, iVCongela }, { { iLVoc, 0.f } } },
        { hVocoder, "Voces", -1, -1, { iVDoble, iVCoro, iVAncho }, {} },
        { hVocoder, "Sonido del teclado", -1, -1, { iVOnda, iVUnison, iVDet, iVSub, iVRuido, iVGlide, iVVib }, {} },
        { hTalk, "Talk box", oLTalk, iMTalk, { iTCons, iTBoca, iTFormante, iTTubo, iTBocina }, { { iLTalk, 0.f } } },
        { hTalk, "Voces", -1, -1, { iTDoble, iTCoro, iTAncho }, {} },
        { hTalk, "Sonido del teclado", -1, -1, { iTOnda, iTPoli, iTGlide, iTVib, iTVibv, iTOctava }, {} },
        { hEfectos, "Metálico", oRobot, iMRobot, { iRobot, iRobotHz }, { { iRobot, 50.f } } },
        { hEfectos, "Megáfono", oRadio, iMRadio, { iRadio }, { { iRadio, 60.f } } },
        { hEfectos, "Saturación", oSat, iMSat, { iSat }, { { iSat, 30.f } } },
        { hEfectos, "Graves y agudos", oEq, iMEq, { iGraves, iAgudos }, { { iGraves, 2.f }, { iAgudos, 2.f } } },
        { hEfectos, "Compresor", oComp, iMComp, { iComp }, { { iComp, 40.f } } },
        { hEfectos, "Trémolo", oTemb, iMTemb, { iTemb, iTembV }, { { iTemb, 50.f } } },
        { hEfectos, "Puerta", oPuerta, iMPuerta, { iPuerta }, { { iPuerta, 40.f } } },
        { hEfectos, "Suavizar eses", oEses, iMEses, { iEses }, { { iEses, 40.f } } },
        { hEfectos, "Filtro", oFiltro, iMFiltro, { iFiltro, iFiltroM }, { { iFiltro, -40.f } } },
        { hEfectos, "Lo-fi", oBits, iMBits, { iBits }, { { iBits, 40.f } } },
        { hEfectos, "Tartamudeo", oTarta, iMTarta, { iTarta, iTartaV }, { { iTarta, 40.f } } },
        { hEspacio, "Reverb", oReverb, -1, { iRMix, iRTipo, iRTam, iRBrillo, iRPre, iRBrilla, iRAparta }, { { iRMix, 30.f } } },
        { hEspacio, "Delay", oDelay, -1, { iDMix, iDt, iDfb, iPing }, { { iDMix, 25.f } } },
        { hEspacio, "Chorus", oChorus, iMChorus, { iChorus }, { { iChorus, 40.f } } },
        { hEspacio, "Flanger", oFlanger, iMFlanger, { iFlanger }, { { iFlanger, 50.f } } },
        { hEspacio, "Phaser", oPhaser, iMPhaser, { iPhaser }, { { iPhaser, 50.f } } },
        { hEspacio, "Ancho total", oAncho, -1, { iAnchoE }, { { iAnchoE, 140.f } } },
        { hPulir, "Ecualizador", oPEq, iPEqM, { iPCorte, iPCuerpo, iPCaja, iPPres, iPAire }, { { iPCorte, 80.f }, { iPCuerpo, 0.f }, { iPCaja, -1.5f }, { iPPres, 1.f }, { iPAire, 1.f } } },
        { hPulir, "Compresor", oPComp, iPCompM, { iPComp, iPCompV, iPCompG }, { { iPComp, 35.f } }, 60 },
        // Los canales de la derecha
        { hMezcla, "", oLVoz, -1, {}, { { iLVoz, 0.f } } }, { hMezcla, "", oLVoc, -1, {}, { { iLVoc, 0.f } } }, { hMezcla, "", oLTalk, -1, {}, { { iLTalk, 0.f } } }, { hMezcla, "", oLSeca, -1, {}, { { iLSeca, 0.f } } },
    };
    return l;
}
inline bool aCero (const Procesador& p, const Tarjeta& t) { for (auto& x : t.tipico) if (std::abs (p.valor (x.first) - (x.first == iLVoz ? -60.f : kDefs[x.first].def)) > 0.05f) return false; return ! t.tipico.empty(); }
inline bool encendida (const Procesador& p, const Tarjeta& t) { return (t.on < 0 || p.on (t.on)) && ! aCero (p, t); }
inline bool cambiaAlgo (const Procesador& p, const Tarjeta& t) { if (t.on < 0) { for (int i : t.mandos) if ((t.hoja == hVoz) && std::abs (p.valor (i) - kDefs[i].def) > 0.05f) return true; return false; } if (! encendida (p, t)) return false; if (! t.tipico.empty()) return true; for (int i : t.mandos) if (std::abs (p.valor (i) - kDefs[i].def) > 0.05f) return true; return false; }
inline void pulsar (Procesador& p, const Tarjeta& t) { if (encendida (p, t)) { p.poner (t.on, 0); return; } if (aCero (p, t)) for (auto& x : t.tipico) p.poner (x.first, x.second); p.poner (t.on, 1); }

class Encendido : public juce::Button // Con luz: suena. Sin luz: no hace nada
{
public:
    Encendido (Procesador& x, const Tarjeta& y, juce::Colour c) : Button ("Encender"), t (y), p (x), color (c) { setTooltip (tx ("Con luz: se está usando. Sin luz: no hace nada. Pulsa para encender o apagar")); setMouseCursor (juce::MouseCursor::PointingHandCursor); setWantsKeyboardFocus (false); onClick = [this] { pulsar (p, t); mirar(); }; mirar(); }
    void mirar() { const bool v = encendida (p, t); if (v != luz) { luz = v; repaint(); } }
    void paintButton (juce::Graphics& g, bool encima, bool) override { const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (20, 20); g.setColour (luz ? color : col::fondo); g.fillEllipse (r); g.setColour (luz ? col::crema : encima ? col::cremaOscura : col::tenue); juce::Path q; q.addCentredArc (r.getCentreX(), r.getCentreY() + 0.5f, 5, 5, 0, 0.7f, 5.58f, true); q.startNewSubPath (r.getCentreX(), r.getY() + 4.5f); q.lineTo (r.getCentreX(), r.getCentreY()); g.strokePath (q, juce::PathStrokeType (1.8f)); }
    const Tarjeta& t; bool luz = false;
private: Procesador& p; juce::Colour color;
};

class Mando : public juce::Component // Una perilla, una lista o un boton, segun el ajuste
{
public:
    Mando (Procesador& p, int i, bool plano = false) : cual (i)
    {
        const auto& d = kDefs[i]; const auto ayuda = tx (d.ayuda); if (d.u == uOn) return;
        if (d.u == uMezcla) { barra.setSliderStyle (juce::Slider::LinearBar); barra.setTooltip (ayuda); barra.setColour (juce::Slider::trackColourId, colorHoja (d.hoja).withAlpha (0.55f)); addAndMakeVisible (barra); unionBarra = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.arbol, d.id, barra); barra.setDoubleClickReturnValue (true, 100); barra.textFromValueFunction = [] (double v) { return "Mezcla " + juce::String (juce::roundToInt (v)) + " %"; }; barra.updateText(); return; }
        if (d.u == uLista) { for (int k = 0; k < opciones (i).size(); ++k) lista.addItem (opciones (i)[k], k + 1); lista.setTooltip (ayuda); addAndMakeVisible (lista); unionLista = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.arbol, d.id, lista); titulo (d); }
        else if (d.u == uSiNo) { boton.setButtonText (tx (d.nombre)); boton.setClickingTogglesState (true); boton.setTooltip (ayuda); boton.setColour (juce::TextButton::buttonOnColourId, colorHoja (d.hoja)); boton.setWantsKeyboardFocus (false); addAndMakeVisible (boton); unionBoton = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.arbol, d.id, boton); }
        else if (plano) { barra.setSliderStyle (juce::Slider::LinearBar); barra.setTooltip (ayuda); barra.setColour (juce::Slider::trackColourId, d.u == uPan ? juce::Colours::transparentBlack : colorHoja (i == iLVoc ? hVocoder : i == iLTalk ? hTalk : i == iLSeca ? hNotas : i == iVol ? hEfectos : hVoz).withAlpha (0.75f)); addAndMakeVisible (barra); unionBarra = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.arbol, d.id, barra); if (auto* q = p.arbol.getParameter (d.id)) barra.setDoubleClickReturnValue (true, i == iLVoc || i == iLTalk || i == iLSeca ? 0.0 : (double) q->convertFrom0to1 (q->getDefaultValue())); }
        else { perilla.unir (p.arbol, d.id, tx (d.nombre), colorHoja (d.hoja)); perilla.s.setTooltip (ayuda); addAndMakeVisible (perilla); }
    }
    void resized() override
    {
        auto r = getLocalBounds(); const auto u = kDefs[cual].u; if (u == uLista) { if (r.getHeight() > 46) r = r.withSizeKeepingCentre (r.getWidth(), 48); nombre.setBounds (r.removeFromTop (18)); lista.setBounds (r.removeFromTop (28).reduced (2, 0)); }
        else if (u == uSiNo) boton.setBounds (r.getHeight() > 46 ? r.withSizeKeepingCentre (r.getWidth() - 6, 30).translated (0, 8) : r.removeFromBottom (28).reduced (2, 0)); else if (barra.getParentComponent() != nullptr) barra.setBounds (r); else perilla.setBounds (r);
    }
    void paintOverChildren (juce::Graphics& g) override { if (kDefs[cual].u != uPan) return; const float m = (float) getWidth() * 0.5f, x = m + (float) barra.getValue() * 0.01f * (m - 2.f), y = (float) getHeight() - 4.f; g.setColour (col::tenue); g.fillRect (m - 0.5f, y - 1.f, 1.f, 4.f); g.setColour (col::luz); g.fillRect (juce::jmin (m, x), y, std::abs (x - m), 2.f); }
    void titular (const juce::String& s) { perilla.l.setText (s, juce::dontSendNotification); } const int cual;
private:
    void titulo (const Def& d) { nombre.setText (tx (d.nombre), juce::dontSendNotification); nombre.setJustificationType (juce::Justification::centred); nombre.setFont (juce::FontOptions (12.f)); addAndMakeVisible (nombre); }
    hefesto::Perilla perilla; juce::ComboBox lista; juce::TextButton boton; juce::Slider barra; juce::Label nombre;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> unionLista; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> unionBoton; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> unionBarra;
};

class Onda : public juce::Component // La voz grabada, con el punto por donde va
{
public:
    explicit Onda (Procesador& x) : p (x) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat(); g.setColour (col::panel); g.fillRoundedRectangle (r, 8.f); const float m = r.getCentreY(); g.setFont (juce::FontOptions (14.f));
        if (p.grabando) { const double s = p.tomado.load() / p.srToma; g.setColour (juce::Colour (0xffb23a3a)); g.fillRoundedRectangle (r.reduced (3).withWidth (juce::jmax (6.f, (r.getWidth() - 6) * juce::jlimit (0.f, 1.f, nivel))), 6.f); g.setColour (col::crema); g.drawText ("Grabando  " + juce::String (s, 1) + " s", getLocalBounds(), juce::Justification::centred); return; }
        const auto c = p.grabacion(); if (c == nullptr) { g.setColour (col::tenue); g.drawFittedText (p.programa ? tx ("Pulsa Grabar y habla, o suelta aquí un audio") : tx ("Habla por la pista del DAW, o graba o suelta aquí un audio"), getLocalBounds().reduced (10), juce::Justification::centred, 2); return; }
        const int n = (int) c->dibujo.size(); g.setColour (colorHoja (hVoz)); for (int x = 4; x < getWidth() - 4; ++x) { const int i = (int) ((float) (x - 4) / (float) (getWidth() - 8) * (float) n); const float h = juce::jmax (0.5f, (n > 0 ? c->dibujo[(size_t) juce::jlimit (0, n - 1, i)] : 0.f) * (r.getHeight() * 0.44f)); g.fillRect ((float) x, m - h, 1.f, 2 * h); }
        const double dura = juce::jmax (0.01, c->segundos()); auto ex = [&] (double s) { return 4.f + (float) (s / dura) * (r.getWidth() - 8.f); }; std::array<double, 128> desde; desde.fill (-1); g.setColour (col::luz);
        for (auto& e : p.notasGrabadas()) { auto& d = desde[(size_t) e.nota]; if (e.vel > 0) d = e.seg; else if (d >= 0) { g.fillRoundedRectangle (ex (d), r.getBottom() - 6.f - juce::jlimit (0.f, 1.f, (float) (e.nota - 36) / 60.f) * (r.getHeight() - 14.f), juce::jmax (2.f, ex (e.seg) - ex (d)), 3.f, 1.5f); d = -1; } }
        g.setColour (col::crema); g.fillRect (ex (juce::jmin (dura, p.pos.load())), 2.f, 2.f, r.getHeight() - 4.f); g.setFont (juce::FontOptions (12.f)); g.setColour (col::cremaOscura); g.drawText (c->nombre, 10, 4, getWidth() / 2, 16, juce::Justification::topLeft); g.drawText (juce::String (p.pos.load(), 1) + " / " + juce::String (dura, 1) + " s", getWidth() - 130, 4, 120, 16, juce::Justification::topRight);
    }
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (const auto c = p.grabacion(); c != nullptr && ! p.grabando) { p.irA (c->segundos() * juce::jlimit (0.0, 1.0, (e.position.x - 4.0) / juce::jmax (1.0, getWidth() - 8.0))); repaint(); } }
    float nivel = 0;
private: Procesador& p;
};

class Ficha : public juce::Component, public juce::SettableTooltipClient // El archivo exportado: se arrastra a donde haga falta
{
public:
    void poner (const juce::File& f) { archivo = f; setVisible (f.existsAsFile()); repaint(); } juce::File archivo;
    void paint (juce::Graphics& g) override { g.setColour (colorHoja (hVocoder)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 5.f); g.setColour (col::crema); g.setFont (juce::FontOptions (12.f, juce::Font::bold)); g.drawFittedText (archivo.getFileName(), getLocalBounds().reduced (8, 0), juce::Justification::centred, 1, 0.7f); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! yendo && e.getDistanceFromDragStart() > 6) { yendo = true; juce::DragAndDropContainer::performExternalDragDropOfFiles ({ archivo.getFullPathName() }, false, this); } }
    void mouseUp (const juce::MouseEvent& e) override { if (! yendo && ! e.mouseWasDraggedSinceMouseDown()) archivo.revealToUser(); yendo = false; } bool yendo = false;
};

class Exportador : public juce::Thread
{
public:
    Exportador (std::unique_ptr<Procesador> c, juce::File f) : Thread ("Exportar"), copia (std::move (c)), destino (std::move (f)) { startThread(); }
    ~Exportador() override { stopThread (30000); }
    void run() override { juce::AudioBuffer<float> b; if (copia->rendir (b, [this] (float v) { avance = v; return ! threadShouldExit(); })) bien = exportar::guardar (destino, b, copia->sr, error); listo = true; }
    std::atomic<float> avance { 0 }; std::atomic<bool> listo { false }, bien { false }; std::unique_ptr<Procesador> copia; juce::File destino; juce::String error;
};

class Contenido : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    enum { kAncho = 1120, kAlto = 806 };
    explicit Contenido (Procesador& x) : p (x), onda (x), piano (x.teclado, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&aspecto); auto b = [this] (juce::TextButton& t, const char* n, const char* ayuda, std::function<void()> f) { t.setButtonText (tx (n)); t.setTooltip (tx (ayuda)); t.onClick = std::move (f); t.setWantsKeyboardFocus (false); addAndMakeVisible (t); };
        b (grabar, "Grabar", "Graba tu voz. Pulsa otra vez para terminar", [this] { alternarGrabar(); }); grabar.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffb23a3a)); grabar.setColour (juce::TextButton::textColourOffId, col::crema);
        b (tocar, "Play", "Escucha la grabación. También con la barra espaciadora", [this] { p.tocar (! p.tocando); }); b (bucle, "Bucle", "Repite la grabación sin parar", [this] { p.bucle = ! p.bucle; }); b (abrir, "Cargar audio", "Abre un WAV, MP3, FLAC u OGG", [this] { elegirAudio(); });
        b (oirme, p.programa ? "Escucharme" : "Oír entrada", "Tu voz suena cambiada mientras hablas. Usa auriculares para que no se acople", [this] { if (! p.oirme && ! abrirMicro()) return; p.oirme = ! p.oirme; }); b (guardar, "Exportar", "Guarda la voz en MP3, WAV, FLAC u OGG", [this] { menuExportar(); });
        b (sigue, "Seguir la canción", "La grabación suena junto con tu DAW, desde el principio de la canción", [this] { p.sigue = ! p.sigue; }); sigue.setVisible (! p.programa);
        b (notas, "Grabar notas", "Lo que toques en el teclado mientras suena la voz se queda guardado y sale al exportar", [this] { p.grabaNotas = ! p.grabaNotas; if (p.grabaNotas) { p.poner (iNModo, 0); if (! p.tocando) { p.irA (0); p.tocar (true); } } }); b (sinNotas, "Borrar notas", "Quita las notas grabadas", [this] { p.borrarNotas(); });
        b (mujer, "De hombre a mujer", "Mide tu voz y la sube lo justo", [this] { genero (true); }); b (hombre, "De mujer a hombre", "Mide tu voz y la baja lo justo", [this] { genero (false); }); b (normal, "Quitar cambios", "Deja la voz como estaba", [this] { for (int i = 0; i < kParams; ++i) if (i != iNTono && i != iNEscala) p.poner (i, kDefs[i].def); p.elegido = -1; p.mio = {}; });
        addAndMakeVisible (idioma); b (apagar, "Apagar todo", "Se oye tu voz tal cual, sin nada. Pulsa otra vez y todo vuelve a como estaba", [this] { p.poner (iApaga, p.on (iApaga) ? 0.f : 1.f); }); apagar.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a)); b (quitado, "Oír lo que quita", "Escucha solo el ruido que se está quitando. Si oyes tu voz ahí, baja Limpiar", [this] { p.oirRuido = ! p.oirRuido; }); quitado.setColour (juce::TextButton::buttonOnColourId, colorHoja (hVoz)); b (solo, "", "Apaga los otros sonidos de la mezcla", [this] { const int este = kHojas[hoja] == hVocoder ? (int) oLVoc : (int) oLTalk; for (auto& t : tarjetas()) if (t.hoja == hMezcla) { if (t.on == este) { if (! encendida (p, t)) pulsar (p, t); } else p.poner (t.on, 0); } });
        static const char* n[] { "Voz", "Voces", "Vocoder", "Talk box", "Efectos", "Espacio", "Pulir" }; for (int i = 0; i < kCuantas; ++i) { b (hojas[(size_t) i], n[i], "", [this, i] { ver (i); }); hojas[(size_t) i].setColour (juce::TextButton::buttonOnColourId, colorHoja (kHojas[i])); }
        { for (auto* x : { "Dioses", "Demonios", "Robots", "Cambiar la voz", "Personajes", "Más personajes", "Cantar", "Limpiar", "Vocoder para hombre", "Vocoder para mujer", "Vocoder", "Más vocoder", "Talk box para hombre", "Talk box para mujer", "Talk box", "Más talk box", "Reverb y espacio", "Aparatos" }) grupos.add (tx (x)); for (auto& q : presets()) grupos.addIfNotAlreadyThere (tx (q.grupo)); llenarLista(); }
        b (atras, "<", "Voz anterior", [this] { pasar (-1); }); b (delante, ">", "Voz siguiente", [this] { pasar (1); }); { static const char* nombres[] { "Dioses", "Demonios", "Robots", "Personajes", "Más", "Mis presets" }; static const char* ayudas_[] { "Voces de dioses", "Voces de demonios", "Voces de robots", "Gigantes, hadas, ardillas y otros", "Cantar, vocoder, talk box, limpiar y más", "Los que has guardado tú y los que añadas de otras personas" }; for (int i = 0; i < kFamilias; ++i) { b (familias[(size_t) i], nombres[i], ayudas_[i], [this, i] { menuFamilia (i); }); familias[(size_t) i].setColour (juce::TextButton::buttonOnColourId, colorHoja (hVoz)); } } b (guardaMio, "Guardar preset", "Guarda la voz como está ahora, con todos sus ajustes", [this] { pedirNombre(); });
        auto otra = [this] (juce::ComboBox& c, const std::vector<Preset>& l, const char* ayuda) { for (int i = 0; i < (int) l.size(); ++i) c.addItem (tx (l[(size_t) i].nombre), i + 1); c.setTextWhenNothingSelected ("Elegir"); c.setTooltip (tx (ayuda)); c.onChange = [this, &c, &l] { if (const int i = c.getSelectedId(); i > 0 && ! p.esta (l[(size_t) i - 1])) p.ponerSolo (l[(size_t) i - 1]); }; addAndMakeVisible (c); }; otra (listaEq, presetsEq(), "Ajustes hechos para el ecualizador"); otra (listaComp, presetsComp(), "Ajustes hechos para el compresor"); lista.setTextWhenNothingSelected ("Elegir una voz"); lista.onChange = [this] { const int i = lista.getSelectedId(); if (i > kMio) { if (const auto n = susMios[i - kMio - 1]; n != p.mio) elegirMio (n); } else if (i > 0 && i - 1 != p.elegido) elegir (i - 1); }; addAndMakeVisible (lista);
        micro.setTextWhenNothingSelected ("Micrófono"); micro.setTextWhenNoChoicesAvailable (tx ("No hay micrófono")); micro.setTooltip (tx ("Micrófono que se graba")); micro.onChange = [this] { if (p.mic.abierta()) { p.mic.cerrar(); abrirMicro(); } }; addAndMakeVisible (micro); micro.setVisible (p.programa); if (p.programa) listarMicros();
        for (int i = 0; i < kParams; ++i) { const bool plano = kDefs[i].hoja == hMezcla; mandos.add (new Mando (p, i, plano)); addChildComponent (mandos.getLast()); mandos.getLast()->setVisible ((plano || kDefs[i].hoja == hNotas) && kDefs[i].u != uOn && i != iApaga); }
        for (auto& t : tarjetas()) { if (t.on >= 0) { static const int canal[] { hVoz, hVocoder, hTalk, hNotas }; luces.add (new Encendido (p, t, colorHoja (t.hoja == hMezcla ? canal[juce::jlimit (0, 3, t.on - (int) oLVoz)] : t.hoja))); addChildComponent (luces.getLast()); } for (int i : t.mandos) if (std::strcmp (kDefs[i].nombre, t.nombre) == 0) mandos[i]->titular (i == iRMix || i == iDMix ? "Mezcla" : "Cantidad"); }
        addAndMakeVisible (onda); addChildComponent (ficha); ficha.setTooltip (tx ("Arrástralo a tu DAW o a una carpeta. Un clic abre dónde está")); piano.setAvailableRange (24, 96); piano.setKeyWidth (24.f); piano.setLowestVisibleKey (36); piano.setKeyPressBaseOctave (5); piano.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, col::crema); piano.setColour (juce::MidiKeyboardComponent::blackNoteColourId, col::tinta); piano.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, colorHoja (hNotas)); piano.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, colorHoja (hNotas).withAlpha (0.4f)); addAndMakeVisible (piano);
        setWantsKeyboardFocus (true); setSize (kAncho, kAlto); ver (0); startTimerHz (30); timerCallback();
    }
    ~Contenido() override { p.oirRuido = false; setLookAndFeel (nullptr); }

    void ver (int i) { hoja = i; for (int k = 0; k < kCuantas; ++k) hojas[(size_t) k].setToggleState (k == i, juce::dontSendNotification); resized(); repaint(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::spaceKey) { p.tocar (! p.tocando); return true; } return false; }
    //==== Los presets: los de Hermes y los de cada persona
    void elegir (int k) { p.ponerPreset (k); const auto de = tx (presets()[(size_t) k].grupo); ver (de == "Limpiar" ? 0 : de.containsIgnoreCase ("vocoder") ? 2 : de.containsIgnoreCase ("talk box") ? 3 : de == "Reverb y espacio" ? 5 : hoja); }
    bool elegirMio (const juce::String& n) { const bool bien = p.ponerMio (n); if (! bien) { aviso = tx ("Ese archivo no es un preset de Hermes."); llenarLista(); } repaint(); return bien; }
    bool guardarMio (const juce::String& n) { const bool bien = p.guardarMio (n); aviso = bien ? tx ("Preset guardado en Mis presets.") : mios::limpio (n).isEmpty() ? tx ("Escribe un nombre para guardarlo.") : tx ("No se pudo guardar el preset."); llenarLista(); repaint(); return bien; }
    bool traerMio (const juce::File& f) { const auto n = mios::traer (f); llenarLista(); const bool bien = n.isNotEmpty() && elegirMio (n); aviso = bien ? tx ("Preset añadido a Mis presets.") : tx ("Ese archivo no es un preset de Hermes."); repaint(); return bien; }
    void llenarLista()
    {
        lista.clear (juce::dontSendNotification); susMios = mios::lista(); if (! susMios.isEmpty()) { lista.addSectionHeading ("Mis presets"); for (int i = 0; i < susMios.size(); ++i) lista.addItem (susMios[i], kMio + 1 + i); }
        for (auto& x : grupos) { lista.addSectionHeading (x); for (int i = 0; i < (int) presets().size(); ++i) if (tx (presets()[(size_t) i].grupo) == x) lista.addItem (tx (presets()[(size_t) i].nombre), i + 1); }
    }
    // Las flechas pasan por la lista en el orden en que se ve
    void pasar (int d) { std::vector<int> ids; for (int i = 0; i < lista.getNumItems(); ++i) ids.push_back (lista.getItemId (i)); if (ids.empty()) return; const int n = (int) ids.size(), en = lista.getSelectedItemIndex(); lista.setSelectedId (ids[(size_t) (en < 0 ? (d > 0 ? 0 : n - 1) : (en + d + n) % n)], juce::sendNotificationSync); }
    static int familiaDe (const juce::String& g) { return g == "Dioses" ? 0 : g == "Demonios" ? 1 : g == "Robots" ? 2 : g == "Personajes" || g == tx ("Más personajes") || g == "Cambiar la voz" ? 3 : 4; }
    juce::PopupMenu menuDe (int fam)
    {
        juce::PopupMenu m; juce::Component::SafePointer<Contenido> yo (this);
        if (fam == kFamilias - 1)
        {
            llenarLista(); m.addItem (tx ("Guardar la voz de ahora..."), [yo] { if (yo != nullptr) yo->pedirNombre(); }); m.addItem (tx ("Añadir un preset de un archivo..."), [yo] { if (yo != nullptr) yo->buscarPreset(); }); m.addItem ("Abrir la carpeta de mis presets", [] { mios::carpeta().createDirectory(); mios::carpeta().startAsProcess(); }); m.addSeparator();
            if (susMios.isEmpty()) m.addItem (tx ("Todavía no has guardado ninguno"), false, false, nullptr); else { juce::PopupMenu q; for (auto& n : susMios) { m.addItem (n, true, n == p.mio, [yo, n] { if (yo != nullptr) yo->elegirMio (n); }); q.addItem (n, [yo, n] { if (yo != nullptr) yo->borrarMio (n); }); } m.addSeparator(); m.addSubMenu ("Borrar", q); }
            return m;
        }
        for (auto& x : grupos) { if (familiaDe (x) != fam) continue; juce::PopupMenu q; auto& en = fam == 4 ? q : m; if (fam == 3) m.addSectionHeader (x); for (int i = 0; i < (int) presets().size(); ++i) if (tx (presets()[(size_t) i].grupo) == x) en.addItem (tx (presets()[(size_t) i].nombre), true, i == p.elegido, [yo, i] { if (yo != nullptr) yo->elegir (i); }); if (fam == 4) m.addSubMenu (x, q); }
        return m;
    }
    void menuFamilia (int i) { menuDe (i).showMenuAsync (juce::PopupMenu::Options().withTargetComponent (familias[(size_t) i]).withMinimumWidth (180)); }
    void borrarMio (const juce::String& n) { const bool bien = mios::archivo (n).moveToTrash(); aviso = bien ? tx ("Preset enviado a la papelera.") : tx ("No se pudo borrar el preset."); if (bien && p.mio == n) p.mio = {}; llenarLista(); repaint(); }
    void buscarPreset() { selector = std::make_unique<juce::FileChooser> (tx ("Añadir un preset"), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), juce::String ("*") + mios::extension()); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f.existsAsFile()) traerMio (f); }); }
    void pedirNombre()
    {
        auto w = std::make_shared<juce::AlertWindow> ("Guardar esta voz", "Se guarda con todos sus ajustes y sale en Mis presets.", juce::MessageBoxIconType::NoIcon, this); w->setLookAndFeel (&aspecto); w->addTextEditor ("n", p.mio.isNotEmpty() ? p.mio : juce::String ("Mi voz")); w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey)); juce::Component::SafePointer<Contenido> yo (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([w, yo] (int r) { const auto n = w->getTextEditorContents ("n"); w->setVisible (false); w->setLookAndFeel (nullptr); if (r != 1 || yo == nullptr) return; if (mios::limpio (n).isEmpty() || ! mios::archivo (n).existsAsFile()) { yo->guardarMio (n); return; }
            juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon).withTitle ("Ya tienes un preset con ese nombre").withMessage (tx ("¿Quieres cambiarlo por la voz de ahora?")).withButton ("Cambiar").withButton ("Cancelar").withAssociatedComponent (yo.getComponent()), [yo, n] (int q) { if (q == 1 && yo != nullptr) yo->guardarMio (n); }); }), false);
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() == 1; }
    void filesDropped (const juce::StringArray& f, int, int) override { const juce::File x (f[0]); if (x.hasFileExtension (mios::extension())) traerMio (x); else cargar (x); }
    void cargar (const juce::File& f) { aviso = p.cargar (f) ? juce::String() : tx ("No se pudo abrir ese audio."); repaint(); }
    // Para las pruebas: nada se pisa ni se sale
    juce::String encajes() { juce::String mal; for (int h = 0; h < kCuantas; ++h) { ver (h); for (int i = 0; i < kParams; ++i) if (kDefs[i].hoja == kHojas[h] && kDefs[i].u != uOn) { const auto q = mandos[i]->getBounds(); if (! mandos[i]->isVisible() || q.getWidth() < 40 || q.getHeight() < 14 || q.getRight() > mezcla.getX() - 10 || q.getBottom() > abajo.getY() || q.getRight() > mezcla.getX() || (h == 0 && (q.intersects (mujer.getBounds()) || q.intersects (hombre.getBounds())))) mal << kDefs[i].id << " "; } } ver (0); return mal; }
    void paintOverChildren (juce::Graphics& g) override { for (int h = 0; h < kCuantas; ++h) { bool algo = false; for (auto& t : tarjetas()) algo = algo || (t.hoja == kHojas[h] && cambiaAlgo (p, t)); if (algo) { const auto r = hojas[(size_t) h].getBounds(); g.setColour (h == hoja ? col::crema : colorHoja (kHojas[h])); g.fillEllipse ((float) r.getRight() - 14, (float) r.getCentreY() - 3.5f, 7, 7); } } }
    juce::String loQueSuena() const { if (p.on (iApaga)) return tx ("Ahora suena: solo tu voz original"); juce::StringArray l; static const char* n[] { "voz", "vocoder", "talk box", "original" }; for (auto& t : tarjetas()) if (t.hoja == hMezcla && encendida (p, t)) l.add (n[t.on - oLVoz]); return l.isEmpty() ? tx ("Ahora no suena nada: todo está apagado") : "Ahora suena: " + l.joinIntoString (" + "); }
    void probarExportar (const juce::File& f) { exporta (f); } bool exportando() const { return trabajo != nullptr; }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::fondo); g.setColour (col::crema); g.fillRect (0, 0, getWidth(), 58); for (int i = 0; i < 8; ++i) { g.setColour (hefesto::colorPad (i)); g.fillRect (i * getWidth() / 8, 58, getWidth() / 8 + 1, 5); }
        g.setColour (col::tinta); g.setFont (juce::FontOptions (22.f, juce::Font::bold)); g.drawText ("HERMES", 20, 8, 180, 28, juce::Justification::centredLeft); g.setFont (juce::FontOptions (12.f)); g.drawText ("la voz de los dioses", 21, 34, 180, 16, juce::Justification::centredLeft);
        g.setColour (col::panel); g.fillRoundedRectangle (tira.toFloat(), 8.f); g.setColour (colorHoja (hVoz)); g.setFont (juce::FontOptions (14.f, juce::Font::bold)); g.drawText ("Presets", tira.withTrimmedLeft (12).withWidth (62), juce::Justification::centredLeft);
        for (auto& c : cajas) { g.setColour (col::panel); g.fillRoundedRectangle (c.r.toFloat(), 8.f); g.setColour (colorHoja (kHojas[hoja])); g.setFont (juce::FontOptions (13.f, juce::Font::bold)); g.drawFittedText (c.nombre, c.r.withHeight (26).withTrimmedLeft (10).withTrimmedRight (c.luz ? 28 : 6), juce::Justification::centredLeft, 1, 0.75f); }
        if (! consejo.isEmpty()) { static const char* textos[] { "", "Cada tarjeta suma copias de tu voz.\nEl punto de color en una pestaña avisa de que ahí hay algo encendido.", "Tu voz pone las palabras y el teclado de abajo pone las notas.\nPara que se entienda: más Claridad y Eses, y Soltar bajo. Habla claro.", "Tu voz mueve la boca y el teclado sopla por el tubo.\nPara que se entienda: más Consonantes. Suena mejor con una nota a la vez.", "", "", "El último paso, después de todos los efectos. Solo sirve para que la voz quede más bonita.\nEl compresor es suave a propósito: nunca aprieta más de 6 dB." };
            g.setColour (col::cremaOscura); g.setFont (juce::FontOptions (13.f)); auto c = consejo; if (kHojas[hoja] == hVocoder || kHojas[hoja] == hTalk) c.removeFromBottom (66); g.drawFittedText (tx (textos[hoja]), c, juce::Justification::topLeft, 7, 1.f); if (kHojas[hoja] == hVocoder || kHojas[hoja] == hTalk) { g.setColour (col::luz); g.drawFittedText (loQueSuena(), consejo.withTop (consejo.getBottom() - 64).withHeight (24), juce::Justification::centredLeft, 1, 0.7f); }
            if (kHojas[hoja] == hPulir) { const float db = p.pulir.baja; auto m = consejo.withTop (consejo.getY() + 62).withHeight (18); g.drawText ("Aprieta ahora  " + juce::String (db, 1) + " dB", m.removeFromLeft (170), juce::Justification::centredLeft); m = m.withWidth (240).withSizeKeepingCentre (240, 8); g.setColour (col::panel); g.fillRect (m); g.setColour (colorHoja (hPulir)); g.fillRect (m.withWidth (juce::roundToInt (240.f * juce::jlimit (0.f, 1.f, db / 6.f)))); } }
        g.setColour (col::panel); g.fillRoundedRectangle (mezcla.toFloat(), 8.f); g.fillRoundedRectangle (abajo.toFloat(), 8.f); g.setColour (col::crema); g.setFont (juce::FontOptions (13.f, juce::Font::bold)); g.drawText ("Volumen y paneo", mezcla.withHeight (24).withTrimmedLeft (12), juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (12.f)); static const char* n[] { "Voz", "Vocoder", "Talk box", "Original", "Salida" }; for (int i = 0; i < 5; ++i) { g.setColour (col::cremaOscura); g.drawText (n[i], mezcla.getX() + 12, mezcla.getY() + 26 + i * 57, 150, 16, juce::Justification::centredLeft); }
        for (int c = 0; c < 2; ++c) { const juce::Rectangle<int> m (mezcla.getX() + 12, mezcla.getBottom() - 22 + c * 8, mezcla.getWidth() - 24, 5); g.setColour (col::fondo); g.fillRect (m); const float v = c ? verD : verI; g.setColour (v > 0.95f ? juce::Colour (0xffb23a3a) : colorHoja (hVocoder)); g.fillRect (m.withWidth ((int) ((float) m.getWidth() * juce::jlimit (0.f, 1.f, juce::jmap (juce::Decibels::gainToDecibels (v, -60.f), -50.f, 0.f, 0.f, 1.f))))); }
        if (p.programa) { const auto m = micro.getBounds().withY (micro.getBottom() + 2).withHeight (4); g.setColour (col::panel); g.fillRect (m); g.setColour (colorHoja (hVocoder)); g.fillRect (m.withWidth ((int) ((float) m.getWidth() * juce::jlimit (0.f, 1.f, std::sqrt (onda.nivel))))); }
        g.setColour (aviso.isEmpty() ? col::tenue : col::luz); g.setFont (juce::FontOptions (12.f)); g.drawText (trabajo != nullptr ? "Exportando  " + juce::String (juce::roundToInt (trabajo->avance.load() * 100)) + " %" : p.trabajandoLimpia() ? tx ("Limpiando el ruido. Mientras tanto se oye sin limpiar.") : aviso.isNotEmpty() ? aviso : tx ("Barra espaciadora: play o parar. Doble clic en una perilla: vuelve a su sitio."), 16, getHeight() - 22, getWidth() - 32, 18, juce::Justification::centredLeft);
    }
    void resized() override
    {
        if (mandos.size() < kParams) return; auto r = getLocalBounds(); auto alto = r.removeFromTop (58).reduced (14, 14); guardar.setBounds (alto.removeFromRight (120)); alto.removeFromRight (8); ficha.setBounds (alto.removeFromRight (200)); alto.removeFromRight (8); alto.removeFromLeft (190); normal.setBounds (alto.removeFromLeft (120)); alto.removeFromLeft (8); apagar.setBounds (alto.removeFromLeft (124)); alto.removeFromLeft (8); idioma.setBounds (alto.removeFromLeft (76));
        r.removeFromTop (11); r.reduce (14, 0); r.removeFromBottom (26); tira = r.removeFromTop (40); r.removeFromTop (8);
        { auto z = tira.reduced (8, 5); z.removeFromLeft (66); atras.setBounds (z.removeFromLeft (30)); z.removeFromLeft (4); lista.setBounds (z.removeFromLeft (226)); z.removeFromLeft (4); delante.setBounds (z.removeFromLeft (30)); z.removeFromLeft (12); guardaMio.setBounds (z.removeFromRight (124)); z.removeFromRight (6); static const int an[] { 82, 92, 82, 102, 62, 108 }; for (int i = 0; i < kFamilias; ++i) { familias[(size_t) i].setBounds (z.removeFromLeft (an[i])); z.removeFromLeft (5); } } auto t = r.removeFromTop (30); auto pone = [&t] (juce::Component& c, int w) { if (! c.isVisible()) return; c.setBounds (t.removeFromLeft (w)); t.removeFromLeft (6); }; pone (micro, 230); pone (grabar, 110); pone (tocar, 100); pone (bucle, 74); pone (abrir, 110); pone (oirme, 110); pone (sigue, 140); sinNotas.setBounds (t.removeFromRight (104)); t.removeFromRight (6); notas.setBounds (t.removeFromRight (110));
        r.removeFromTop (12); onda.setBounds (r.removeFromTop (72)); r.removeFromTop (10); abajo = r.removeFromBottom (132); r.removeFromBottom (10); mezcla = r.removeFromRight (222); r.removeFromRight (10); auto h = r.removeFromTop (30); for (auto& x : hojas) { x.setBounds (h.removeFromLeft (117)); h.removeFromLeft (6); } r.removeFromTop (8);
        // Volumen y paneo
        const int vol_[] { iLVoz, iLVoc, iLTalk, iLSeca, iVol }, pan_[] { iPVoz, iPVoc, iPTalk, iPSeca, -1 }; for (int i = 0; i < 5; ++i) { const int y = mezcla.getY() + 44 + i * 57; mandos[vol_[i]]->setBounds (mezcla.getX() + 12, y, pan_[i] < 0 ? mezcla.getWidth() - 24 : 120, 26); if (pan_[i] >= 0) mandos[pan_[i]]->setBounds (mezcla.getX() + 138, y, mezcla.getWidth() - 150, 26); }
        // Notas y teclado
        auto a = abajo.reduced (10, 6); auto fila = a.removeFromTop (48); for (int i : { (int) iNModo, (int) iNAcorde, (int) iNTono, (int) iNEscala }) { mandos[i]->setBounds (fila.removeFromLeft (i == iNTono ? 90 : 160)); fila.removeFromLeft (8); } mandos[iNOct]->setBounds (0, 0, 0, 0); mandos[iNSost]->setBounds (fila.removeFromLeft (110).withTrimmedTop (18)); fila.removeFromLeft (8); octB.setBounds (fila.removeFromLeft (46).withTrimmedTop (18)); fila.removeFromLeft (4); octA.setBounds (fila.removeFromLeft (46).withTrimmedTop (18)); fila.removeFromLeft (8); octN.setBounds (fila.withTrimmedTop (18)); a.removeFromTop (6); piano.setBounds (a); piano.setKeyWidth ((float) a.getWidth() / 43.f);
        // Las tarjetas de la hoja elegida: cada una entra en la primera fila donde cabe
        cajas.clear(); enum { w = 75 }; const Hoja esta = (Hoja) kHojas[hoja]; for (int k = 0; k < kParams; ++k) if (kDefs[k].hoja != hMezcla && kDefs[k].hoja != hNotas) mandos[k]->setVisible (false); auto ancho = [] (int k) { return kDefs[k].u == uLista ? (int) w + 34 : (int) w; };
        struct Sitio { const Tarjeta* t; int ancho, fila, x; }; std::vector<Sitio> gs; std::vector<int> filas; for (auto& t : tarjetas()) { if (t.hoja != esta) continue; int an = 10 + t.extra; for (int k : t.mandos) an += ancho (k); an = juce::jmax (112, an); size_t f = 0; while (f < filas.size() && filas[f] + an > r.getWidth()) ++f; if (f == filas.size()) filas.push_back (0); gs.push_back ({ &t, an, (int) f, filas[f] }); filas[f] += an + 8; }
        const int altoCaja = juce::jmin (172, (r.getHeight() - 8) / 2); quitado.setVisible (esta == hVoz); listaEq.setVisible (esta == hPulir); listaComp.setVisible (esta == hPulir); for (auto* x : luces) x->setVisible (x->t.hoja == esta || x->t.hoja == hMezcla);
        for (auto& q : gs)
        {
            const juce::Rectangle<int> c (r.getX() + q.x, r.getY() + q.fila * (altoCaja + 8), q.ancho, altoCaja); cajas.push_back ({ c, tx (q.t->nombre), q.t->on >= 0 }); int usado = 0; for (int k : q.t->mandos) usado += ancho (k); int cx = c.getX() + (q.t->extra > 0 ? 5 : (c.getWidth() - usado) / 2); for (int k : q.t->mandos) { mandos[k]->setVisible (true); mandos[k]->setBounds (cx, c.getY() + 28, ancho (k), juce::jmin (112, altoCaja - 56)); cx += ancho (k); }
            if (q.t->mezcla >= 0) { mandos[q.t->mezcla]->setVisible (true); mandos[q.t->mezcla]->setBounds (c.getX() + 8, c.getBottom() - 25, c.getWidth() - 16, 18); } for (auto* x : luces) if (&x->t == q.t) x->setBounds (c.getRight() - 28, c.getY() + 2, 24, 24);
            if (q.t->on == oLimpia) quitado.setBounds (cx + 2, c.getY() + 62, c.getRight() - cx - 10, 34); if (q.t->on == oPEq) listaEq.setBounds (c.getX() + 110, c.getY() + 3, 200, 23); if (q.t->on == oPComp) listaComp.setBounds (c.getX() + 100, c.getY() + 3, c.getWidth() - 134, 23);
        }
        for (auto* x : luces) if (x->t.hoja == hMezcla) x->setBounds (mezcla.getRight() - 36, mezcla.getY() + 21 + (x->t.on - oLVoz) * 57, 24, 24);
        const bool v = hoja == 0; mujer.setVisible (v); hombre.setVisible (v); const int cy = r.getY() + altoCaja + 8; if (v) { const int bx = r.getX() + filas.back(); mujer.setBounds (bx, cy + 36, 200, 32); hombre.setBounds (bx, cy + 78, 200, 32); }
        const int dx = filas.size() > 1 ? filas[1] + 6 : 4; consejo = esta == hEfectos || esta == hEspacio || v ? juce::Rectangle<int>() : juce::Rectangle<int> (r.getX() + dx, cy + 8, r.getWidth() - dx - 4, altoCaja - 12); solo.setVisible (esta == hVocoder || esta == hTalk); if (solo.isVisible()) { solo.setButtonText (tx (esta == hVocoder ? "Oír solo el vocoder" : "Oír solo el talk box")); solo.setBounds (consejo.getX(), consejo.getBottom() - 34, juce::jmin (200, consejo.getWidth()), 32); }
    }
private:
    enum { kCuantas = 7 }; static constexpr int kHojas[kCuantas] { hVoz, hVoces, hVocoder, hTalk, hEfectos, hEspacio, hPulir }; struct Caja { juce::Rectangle<int> r; juce::String nombre; bool luz = false; };
    void listarMicros() { micro.clear (juce::dontSendNotification); int i = 0; for (auto& n : p.mic.lista()) micro.addItem (n, ++i); if (i > 0) micro.setSelectedId (1, juce::dontSendNotification); }
    bool abrirMicro()
    {
        if (! p.programa || p.mic.abierta()) return true; if (micro.getNumItems() == 0) listarMicros(); const auto e = p.mic.abrir (micro.getText(), p.sr); if (e.isEmpty()) return true; aviso = e; repaint(); return false;
    }
    void alternarGrabar()
    {
        if (p.grabando) { aviso = p.terminarToma() ? tx ("Listo. Pulsa Play y prueba las voces de la lista.") : tx ("No llegó sonido. Revisa el micrófono y el permiso de micrófono de Windows."); if (p.programa && ! p.oirme) p.mic.cerrar(); if (p.grabacion() != nullptr) { p.irA (0); p.tocar (true); } }
        else { if (! abrirMicro()) return; p.empezarToma(); aviso.clear(); } repaint();
    }
    void genero (bool aMujer)
    {
        const auto g = p.grabacion(); const double m = g != nullptr ? g->media : aMujer ? 120.0 : 205.0, st = 12.0 * std::log2 ((aMujer ? 208.0 : 112.0) / m); p.poner (iTono, (float) juce::jlimit (aMujer ? 3.0 : -13.0, aMujer ? 13.0 : -3.0, st)); p.poner (iFormante, aMujer ? 2.8f : -2.8f); p.poner (iEnto, aMujer ? 118.f : 88.f); p.poner (iFino, 0); p.poner (iModo, 0); p.elegido = -1; p.mio = {};
    }
    void elegirAudio() { selector = std::make_unique<juce::FileChooser> ("Elige un audio", juce::File(), "*.wav;*.mp3;*.flac;*.ogg;*.aif;*.aiff"); selector->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) cargar (c.getResult()); }); }
    static juce::File recuerdo() { return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("Hermes/exportar.txt"); }
    void menuExportar()
    {
        if (trabajo != nullptr) return; if (p.grabacion() == nullptr) { aviso = tx ("Primero graba tu voz o carga un audio."); repaint(); return; }
        juce::PopupMenu m; static const char* n[] { "MP3 (320 kbps)", "WAV (24 bits)", "FLAC", "OGG" }; static const char* e[] { "mp3", "wav", "flac", "ogg" }; for (int i = 0; i < 4; ++i) m.addItem (i + 1, n[i]); juce::Component::SafePointer<Contenido> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (guardar), [yo] (int i) { if (yo != nullptr && i > 0) yo->elegirDestino (e[i - 1]); });
    }
    void elegirDestino (const juce::String& tipo)
    {
        juce::File d (juce::File::isAbsolutePath (recuerdo().loadFileAsString().trim()) ? recuerdo().loadFileAsString().trim() : juce::String()); if (! d.isDirectory()) { d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Hermes"); d.createDirectory(); }
        juce::String n = "Voz"; if (const int i = p.elegido; i >= 0) n = tx (presets()[(size_t) i].nombre); else if (p.mio.isNotEmpty()) n = p.mio; selector = std::make_unique<juce::FileChooser> ("Exportar", d.getChildFile (n + "." + tipo).getNonexistentSibling(), "*." + tipo);
        selector->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, tipo] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) return; f = f.withFileExtension (tipo); recuerdo().getParentDirectory().createDirectory(); recuerdo().replaceWithText (f.getParentDirectory().getFullPathName()); exporta (f); });
    }
    void exporta (const juce::File& f) { if (trabajo == nullptr && p.grabacion() != nullptr) trabajo = std::make_unique<Exportador> (p.copia(), f); }
    void timerCallback() override
    {
        if (trabajo != nullptr && trabajo->listo) { if (trabajo->bien) { ficha.poner (trabajo->destino); aviso = tx ("Exportado. Arrastra la ficha de arriba a donde quieras, o haz clic para ver el archivo."); } else aviso = trabajo->error; trabajo.reset(); }
        const float e = p.picoEntra.exchange (0.f), i = p.picoI.exchange (0.f), d = p.picoD.exchange (0.f); onda.nivel = juce::jmax (e, onda.nivel * 0.85f); verI = juce::jmax (i, verI * 0.86f); verD = juce::jmax (d, verD * 0.86f);
        grabar.setButtonText (p.grabando ? "Terminar" : "Grabar"); tocar.setButtonText (p.tocando ? "Parar" : "Play"); auto on = [] (juce::TextButton& b, bool v) { b.setToggleState (v, juce::dontSendNotification); }; on (tocar, p.tocando); on (bucle, p.bucle); on (oirme, p.oirme); on (sigue, p.sigue); on (notas, p.grabaNotas); const bool hay = p.grabacion() != nullptr; tocar.setEnabled (hay); bucle.setEnabled (hay); notas.setEnabled (hay); sinNotas.setEnabled (hay); guardar.setEnabled (trabajo == nullptr);
        if (! lista.isPopupActive()) lista.setSelectedId (p.elegido >= 0 ? p.elegido + 1 : p.mio.isNotEmpty() && susMios.contains (p.mio) ? kMio + 1 + susMios.indexOf (p.mio) : 0, juce::dontSendNotification); { const int fam = p.elegido >= 0 ? familiaDe (tx (presets()[(size_t) p.elegido].grupo)) : p.mio.isNotEmpty() ? kFamilias - 1 : -1; for (int k = 0; k < kFamilias; ++k) familias[(size_t) k].setToggleState (k == fam, juce::dontSendNotification); } if (p.grabaNotas && ! p.tocando) p.grabaNotas = false; const int modo = (int) p.valor (iNModo); std::array<float, kParams> alfa; alfa.fill (1.f); auto claro = [&alfa] (int k, bool v) { alfa[(size_t) k] = v ? 1.f : 0.35f; }; claro (iNAcorde, modo != 0); const bool afina = p.valor (iAfina) > 0; claro (iNTono, modo != 0 || afina); claro (iNEscala, modo == 1 || afina || (int) p.valor (iNAcorde) == 8); claro (iAfinaV, afina); claro (iNSost, modo == 0); claro (iLimpiaA, ! p.conIa()); claro (iRobotNota, (int) p.valor (iModo) == 1); claro (iVeloc, hay); for (auto& t : tarjetas()) if (t.on >= 0 && (! p.on (t.on) || (t.hoja == hMezcla && ! encendida (p, t)))) { for (int k : t.mandos) alfa[(size_t) k] = 0.35f; if (t.mezcla >= 0) alfa[(size_t) t.mezcla] = 0.35f; } for (int k = 0; k < kParams; ++k) mandos[k]->setAlpha (alfa[(size_t) k]); for (auto* x : luces) x->mirar();
        const bool nada = p.on (iApaga); if (nada != apagado) { apagado = nada; for (auto* m : mandos) m->setEnabled (! nada); } on (apagar, nada); apagar.setButtonText (nada ? "Todo apagado" : "Apagar todo"); on (quitado, p.oirRuido); quitado.setEnabled (p.limpiando()); if (! p.limpiando()) p.oirRuido = false;
        auto mira = [this] (juce::ComboBox& c, const std::vector<Preset>& l) { if (c.isPopupActive()) return; int en = 0; for (int i = 0; i < (int) l.size(); ++i) if (p.esta (l[(size_t) i])) en = i + 1; c.setSelectedId (en, juce::dontSendNotification); }; mira (listaEq, presetsEq()); mira (listaComp, presetsComp()); if (++vuelta % 6 == 0) for (auto& h : hojas) repaint (h.getBounds()); if (vuelta % 3 == 0 && ! consejo.isEmpty()) repaint (consejo); const int o = juce::roundToInt (p.valor (iNOct)); octN.setText (o == 0 ? juce::String ("Octava normal") : "Octava " + juce::String (o > 0 ? "+" : "") + juce::String (o), juce::dontSendNotification);
        if (p.programa && p.grabando && p.tomado > (int) (p.srToma * 599)) alternarGrabar(); onda.repaint(); repaint (0, getHeight() - 26, getWidth(), 26); repaint (mezcla.withTop (mezcla.getBottom() - 26)); if (p.programa) repaint (micro.getBounds().withY (micro.getBottom()).withHeight (8));
    }

    enum { kFamilias = 6, kMio = 10000 }; std::array<juce::TextButton, kFamilias> familias; juce::TextButton atras, delante, guardaMio; juce::StringArray grupos, susMios; juce::Rectangle<int> tira;
    Procesador& p; hefesto::Aspecto aspecto; Onda onda; juce::MidiKeyboardComponent piano; juce::TooltipWindow ayudas { this }; juce::BotonIdioma idioma; juce::TextButton grabar, tocar, bucle, abrir, oirme, guardar, sigue, notas, sinNotas, mujer, hombre, normal, apagar, quitado, solo; std::array<juce::TextButton, kCuantas> hojas; juce::ComboBox lista, micro, listaEq, listaComp; juce::OwnedArray<Encendido> luces; juce::Rectangle<int> consejo; bool apagado = false; int vuelta = 0; juce::OwnedArray<Mando> mandos; Ficha ficha; std::vector<Caja> cajas; juce::Rectangle<int> mezcla, abajo; int hoja = 0; juce::String aviso; float verI = 0, verD = 0; std::unique_ptr<juce::FileChooser> selector; std::unique_ptr<Exportador> trabajo;
    struct Paso : juce::TextButton { Paso (Contenido& c, const char* t, int d) : TextButton (tx (t)) { c.addAndMakeVisible (*this); setWantsKeyboardFocus (false); setTooltip (tx ("Sube o baja las notas una octava")); onClick = [&c, d] { c.p.poner (iNOct, juce::jlimit (-2.f, 2.f, c.p.valor (iNOct) + (float) d)); }; } } octB { *this, "−", -1 }, octA { *this, "+", 1 }; struct Texto : juce::Label { explicit Texto (Contenido& c) { c.addAndMakeVisible (*this); setFont (juce::FontOptions (12.f)); } } octN { *this };
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Procesador& p) : AudioProcessorEditor (p), contenido (p) { addAndMakeVisible (contenido); setResizable (true, true); setResizeLimits (840, 605, 2240, 1612); getConstrainer()->setFixedAspectRatio ((double) Contenido::kAncho / Contenido::kAlto); setSize (Contenido::kAncho, Contenido::kAlto); }
    void resized() override { contenido.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) Contenido::kAncho)); contenido.setTopLeftPosition (0, 0); }
    Contenido contenido;
};
inline juce::AudioProcessorEditor* Procesador::createEditor() { return new Editor (*this); }
}
