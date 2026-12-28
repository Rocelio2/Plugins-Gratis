#pragma once
#include "Rollo.h"
#include "idioma/BotonIdioma.h"
#include <atomic>
#include <map>
#include <memory>

// Piano roll dentro de un instrumento: el cuaderno guarda las notas y las toca a tiempo con el DAW.
// Con<Instrumento> se lo anade a cualquier instrumento sin tocar su codigo
namespace olimpo
{
struct Pauta { std::vector<Nota> notas; double largo = 4; int raiz = 0, escala = 0; Compas compas; double tempo = 120; bool conDaw = true; };

class Cuaderno
{
public:
    Cuaderno() { publicar(); }
    virtual ~Cuaderno() = default;

    //==== Lo que pone cada instrumento
    std::function<std::unique_ptr<juce::AudioProcessor>()> copia; // otra instancia con el mismo sonido, para congelar sin molestar
    std::function<std::vector<Nota> (double& largo)> deFabrica;   // notas que ya tiene el instrumento (el secuenciador de Hefesto)
    String nombre; int bateria = -1; std::function<String (int)> nombreFila;
    std::function<String (std::vector<Nota>, double)> enCancion; // dentro de Olimpo de escritorio: pone estas notas en la pista y dice donde
    std::function<int (char)> teclaPropia; // ver Teclas::propia
    std::function<void()> tocarFuera; // dentro de Olimpo, espacio y Enter tocan la cancion entera

    //==== Ventana
    Pauta p; int revision = 0;
    template <class F> void cambiar (F f, bool deshacible = true) { if (deshacible) { atras.push_back (p.notas); if (atras.size() > 100) atras.erase (atras.begin()); adelante.clear(); } f(); publicar(); ++revision; }
    void deshacer (bool rehacer) { auto& de = rehacer ? adelante : atras; auto& a = rehacer ? atras : adelante; if (de.empty()) return; a.push_back (p.notas); p.notas = de.back(); de.pop_back(); publicar(); ++revision; }
    void publicar() { auto n = std::make_shared<Pauta> (p); std::sort (n->notas.begin(), n->notas.end(), [] (auto& a, auto& b) { return a.inicio < b.inicio; }); guardadas.push_back (n); { const juce::SpinLock::ScopedLockType l (cerrojo); actual = n; } guardadas.erase (std::remove_if (guardadas.begin(), guardadas.end(), [&] (auto& g) { return g != n && g.use_count() == 1; }), guardadas.end()); }
    void nota (int tono, float vel) { int a, na, b, nb; cola.prepareToWrite (1, a, na, b, nb); if (na > 0) { ordenes[(size_t) a] = { tono, vel }; cola.finishedWrite (1); } }
    double tempo() const { const double d = tempoDaw; return d > 0 ? d : p.tempo; }
    Compas compas() const { const int n = numDaw; return n > 0 ? Compas::valido (n, denDaw) : p.compas; }
    bool dawManda() const { return tempoDaw > 0; }
    std::atomic<bool> tocando { false }, grabando { false }, dawSuena { false }; std::atomic<double> posicion { 0 }, tempoDaw { 0 }; std::atomic<int> numDaw { 0 }, denDaw { 4 };
    struct Grabada { int tono; float vel; double beat; bool on; };
    template <class F> void recoger (F f) { int a, na, b, nb; colaGrabar.prepareToRead (colaGrabar.getNumReady(), a, na, b, nb); for (int i = 0; i < na + nb; ++i) f (grabadas[(size_t) (i < na ? a + i : b + i - na)]); colaGrabar.finishedRead (na + nb); }

    juce::ValueTree arbol() const
    {
        juce::ValueTree v ("Pauta"); String s; for (auto& n : p.notas) s << n.inicio << " " << n.largo << " " << n.tono << " " << n.vel << ";"; v.setProperty ("notas", s, nullptr); if (const auto a = guardarArpegios (p.notas); a.isNotEmpty()) v.setProperty ("arpegios", a, nullptr); v.setProperty ("largo", p.largo, nullptr); v.setProperty ("raiz", p.raiz, nullptr); v.setProperty ("escala", p.escala, nullptr); v.setProperty ("compas", p.compas.texto(), nullptr); v.setProperty ("tempo", p.tempo, nullptr); v.setProperty ("conDaw", p.conDaw, nullptr); return v;
    }
    void ponerArbol (const juce::ValueTree& v)
    {
        Pauta n; if (v.hasType ("Pauta")) { n.largo = juce::jlimit (1.0, 256.0, (double) v.getProperty ("largo", 4.0)); n.raiz = juce::jlimit (0, 11, (int) v["raiz"]); n.escala = juce::jlimit (0, (int) escalas().size() - 1, (int) v["escala"]); n.compas = Compas::leer (v.getProperty ("compas", "4/4").toString()); n.tempo = juce::jlimit (40.0, 240.0, (double) v.getProperty ("tempo", 120.0)); n.conDaw = v.getProperty ("conDaw", true);
            juce::StringArray l; l.addTokens (v["notas"].toString(), ";", ""); for (auto& s : l) { const auto x = juce::StringArray::fromTokens (s, " ", ""); if (x.size() == 4 && n.notas.size() < 20000) n.notas.push_back ({ juce::jlimit (0.0, 256.0, x[0].getDoubleValue()), juce::jlimit (0.01, 256.0, x[1].getDoubleValue()), juce::jlimit (0, 127, x[2].getIntValue()), juce::jlimit (0.01f, 1.f, x[3].getFloatValue()) }); } leerArpegios (v["arpegios"].toString(), n.notas); }
        p = n; atras.clear(); adelante.clear(); publicar(); ++revision;
    }

    //==== Sonido
    void preparar (double s) { sr = s; cuantas = 0; esperado = -1; mezcla.ensureSize (8192); }
    juce::MidiBuffer& mezclar (const juce::MidiBuffer& midi, int n, juce::AudioPlayHead* ph)
    {
        mezcla.clear(); double bpm = 0, beat = 0; bool daw = false; int num = 0, den = 4;
        if (ph != nullptr) if (const auto pos = ph->getPosition()) { if (const auto t = pos->getBpm(); t && *t > 10) bpm = *t; if (const auto c = pos->getTimeSignature(); c && c->numerator > 0) { num = c->numerator; den = c->denominator; } if (pos->getIsPlaying() && pos->getPpqPosition()) { daw = true; beat = *pos->getPpqPosition(); } }
        tempoDaw = bpm; numDaw = num; denDaw = den; dawSuena = daw; std::shared_ptr<Pauta> x; { const juce::SpinLock::ScopedTryLockType l (cerrojo); if (l.isLocked()) usada = actual; } x = usada; if (bpm <= 0) bpm = x != nullptr ? x->tempo : 120;
        const bool toca = x != nullptr && ((daw && x->conDaw) || (! daw && tocando.load())); const double porMuestra = bpm / 60.0 / sr; if (! daw) { if (! tocando.load()) propio = 0; beat = propio; }
        if (! toca || std::abs (beat - esperado) > 0.01) { for (int i = 0; i < cuantas; ++i) mezcla.addEvent (juce::MidiMessage::noteOff (1, vivas[(size_t) i].tono), 0); cuantas = 0; }
        for (int i = 0; i < cuantas;) { auto& v = vivas[(size_t) i]; if (v.quedan <= n) { mezcla.addEvent (juce::MidiMessage::noteOff (1, v.tono), juce::jlimit (0, n - 1, (int) v.quedan)); v = vivas[(size_t) --cuantas]; } else { v.quedan -= n; ++i; } }
        if (toca)
        {
            const double largo = x->largo, fin = beat + n * porMuestra; double local = std::fmod (beat, largo); if (local < 0) local += largo; posicion = local;
            // Los DAW redondean su posicion: se sigue justo donde acabo el bloque anterior, para no perder ni repetir una nota
            const double abre = std::abs (beat - esperado) <= 0.01 ? esperado : beat; for (double vuelta = beat - local - (local < 0.011 ? largo : 0.0); vuelta < fin; vuelta += largo) for (auto& k : x->notas)
            {
                const double t = vuelta + k.inicio; if (k.inicio >= largo || t >= fin - 1e-9) break; if (t < abre - 1e-9) continue; const int en = juce::jlimit (0, n - 1, (int) ((t - beat) / porMuestra + 0.5)); const double dura = juce::jmin (k.largo, largo - k.inicio) / porMuestra;
                for (int i = 0; i < cuantas; ++i) if (vivas[(size_t) i].tono == k.tono) { mezcla.addEvent (juce::MidiMessage::noteOff (1, k.tono), en); vivas[(size_t) i] = vivas[(size_t) --cuantas]; break; }
                mezcla.addEvent (juce::MidiMessage::noteOn (1, k.tono, k.vel), en); if (en + dura < n) mezcla.addEvent (juce::MidiMessage::noteOff (1, k.tono), juce::jmin (n - 1, (int) (en + dura))); else if (cuantas < 128) vivas[(size_t) cuantas++] = { k.tono, en + dura - n };
            }
            esperado = fin; if (! daw) propio = fin;
        }
        else esperado = -1;
        int a, na, b, nb; cola.prepareToRead (cola.getNumReady(), a, na, b, nb); for (int i = 0; i < na + nb; ++i) { const auto& o = ordenes[(size_t) (i < na ? a + i : b + i - na)]; mano (o.vel > 0 ? juce::MidiMessage::noteOn (1, o.tono, o.vel) : juce::MidiMessage::noteOff (1, o.tono), 0, toca, beat, porMuestra); } cola.finishedRead (na + nb);
        for (const auto m : midi) mano (m.getMessage(), m.samplePosition, toca, beat, porMuestra); return mezcla;
    }
    bool sonando() const { return cuantas > 0; }
    std::atomic<int> ventanas { 0 }; // con la ventana abierta no se duerme: su teclado de pantalla puede tocar en cualquier momento

private:
    void mano (const juce::MidiMessage& m, int en, bool toca, double beat, double porMuestra)
    {
        mezcla.addEvent (m, en); if (! toca || ! grabando.load() || ! m.isNoteOnOrOff()) return;
        int a, na, b, nb; colaGrabar.prepareToWrite (1, a, na, b, nb); if (na > 0) { grabadas[(size_t) a] = { m.getNoteNumber(), m.getFloatVelocity(), beat + en * porMuestra, m.isNoteOn() }; colaGrabar.finishedWrite (1); }
    }
    struct Viva { int tono; double quedan; }; std::array<Viva, 128> vivas {}; int cuantas = 0; double sr = 48000, propio = 0, esperado = -1; juce::MidiBuffer mezcla;
    std::shared_ptr<Pauta> actual, usada; std::vector<std::shared_ptr<Pauta>> guardadas; juce::SpinLock cerrojo; std::vector<std::vector<Nota>> atras, adelante;
    struct Orden { int tono; float vel; }; juce::AbstractFifo cola { 256 }, colaGrabar { 1024 }; std::array<Orden, 256> ordenes {}; std::array<Grabada, 1024> grabadas {};
};

//==== Congelar: el instrumento toca su cuaderno sin esperar al reloj y queda un WAV
struct RelojFijo : juce::AudioPlayHead { double bpm = 120; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setIsPlaying (false); return i; } };
inline bool rendirNotas (juce::AudioProcessor& p, std::vector<Nota> notas, double largo, double bpm, double sr, juce::AudioBuffer<float>& salida, std::function<bool()> parar = {})
{
    std::sort (notas.begin(), notas.end(), [] (auto& a, auto& b) { return a.inicio < b.inicio; }); constexpr int kBloque = 256; RelojFijo reloj; reloj.bpm = bpm; p.setPlayHead (&reloj); p.setNonRealtime (true); p.setRateAndBufferSizeDetails (sr, kBloque); p.prepareToPlay (sr, kBloque);
    const double porMuestra = bpm / 60.0 / sr; const int cuerpo = (int) std::ceil (largo / porMuestra), atraso = p.getLatencySamples(), todo = cuerpo + atraso + (int) (sr * 8); if (cuerpo <= 0 || cuerpo > (int) (sr * 1200)) { p.setPlayHead (nullptr); return false; }
    struct Ev { int en; juce::MidiMessage m; }; std::vector<Ev> ev; for (auto& n : notas) if (n.inicio < largo) { ev.push_back ({ (int) (n.inicio / porMuestra + 0.5), juce::MidiMessage::noteOn (1, n.tono, n.vel) }); ev.push_back ({ juce::jmax ((int) (n.inicio / porMuestra + 0.5) + 1, (int) (juce::jmin (largo, n.inicio + n.largo) / porMuestra) - 1), juce::MidiMessage::noteOff (1, n.tono) }); } std::stable_sort (ev.begin(), ev.end(), [] (auto& a, auto& b) { return a.en < b.en; });
    juce::AudioBuffer<float> t (2, todo); t.clear(); juce::AudioBuffer<float> b (juce::jmax (2, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), kBloque); juce::MidiBuffer m; size_t k = 0; int callado = 0, hecho = 0;
    for (; hecho < todo && ! (parar && parar()); hecho += kBloque)
    {
        const int n = juce::jmin (kBloque, todo - hecho); b.setSize (b.getNumChannels(), n, false, false, true); b.clear(); m.clear(); for (; k < ev.size() && ev[k].en < hecho + n; ++k) m.addEvent (ev[k].m, juce::jmax (0, ev[k].en - hecho)); p.processBlock (b, m); for (int c = 0; c < 2; ++c) t.copyFrom (c, hecho, b, c, 0, n);
        if (hecho > cuerpo + atraso) { callado = b.getMagnitude (0, n) < 3.0e-5f ? callado + n : 0; if (callado > sr * 0.4) { hecho += n; break; } }
    }
    p.setPlayHead (nullptr); hecho = juce::jmin (hecho, todo); if (parar && parar()) return false; int fin = hecho; while (fin > cuerpo + atraso && t.getMagnitude (fin - 1, 1) < 3.0e-5f) --fin; fin = juce::jmax (fin, juce::jmin (hecho, cuerpo + atraso)); salida.setSize (2, juce::jmax (1, fin - atraso)); for (int c = 0; c < 2; ++c) salida.copyFrom (c, 0, t, c, atraso, juce::jmax (1, fin - atraso));
    if (const float pico = salida.getMagnitude (0, salida.getNumSamples()); pico > 0.999f) salida.applyGain (0.999f / pico); return true;
}
inline bool guardarWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.getParentDirectory().createDirectory(); juce::TemporaryFile t (f); { auto o = std::make_unique<juce::FileOutputStream> (t.getFile()); if (! o->openedOk()) return false; std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (o.get(), sr, (unsigned) b.getNumChannels(), 24, {}, 0)); if (w == nullptr) return false; o.release(); if (! w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples())) return false; } return t.overwriteTargetFileWithTemporary();
}
inline bool guardarNotasMidi (const juce::File& f, const std::vector<Nota>& notas, double largo, double bpm, const Compas& c, const String& nombre)
{
    if (notas.empty()) return false; juce::MidiFile m; m.setTicksPerQuarterNote (960); juce::MidiMessageSequence t, s; t.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpm)), 0); t.addEvent (juce::MidiMessage::timeSignatureMetaEvent (c.num, c.den), 0); m.addTrack (t); s.addEvent (juce::MidiMessage::textMetaEvent (3, nombre), 0);
    for (auto& n : notas) if (n.inicio < largo) { const double a = n.inicio * 960; s.addEvent (juce::MidiMessage::noteOn (1, n.tono, n.vel), a); s.addEvent (juce::MidiMessage::noteOff (1, n.tono), juce::jmax (a + 1, juce::jmin (largo, n.inicio + n.largo) * 960)); } s.addEvent (juce::MidiMessage::endOfTrack(), largo * 960); /* el clip dura compases enteros */ s.sort(); s.updateMatchedPairs(); m.addTrack (s);
    f.getParentDirectory().createDirectory(); juce::TemporaryFile tmp (f); { juce::FileOutputStream o (tmp.getFile()); if (! o.openedOk() || ! m.writeTo (o)) return false; } return tmp.overwriteTargetFileWithTemporary();
}
inline juce::File carpetaCongelados() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Olimpo").getChildFile ("Congelados"); }

//==== La barra de abajo y el piano roll que se despliega
class PanelCuaderno : public juce::Component, private Dueno, private juce::Timer, private juce::Thread
{
public:
    static constexpr int kBarra = 34, kPanel = 318;
    PanelCuaderno (Cuaderno& x, juce::AudioProcessor& q) : Thread ("Congelar"), c (x), proc (q), panel (*this)
    {
        setLookAndFeel (&aspecto); auto boton = [this] (Boton& b, const char* t, const char* ayuda, std::function<void()> f) { b.setButtonText (tx (t)); b.setTooltip (tx (ayuda)); b.onClick = std::move (f); addAndMakeVisible (b); };
        boton (abrir, "Piano roll", "Escribe notas aquí mismo", [this] { ponerAbierto (! abierto); }); boton (tocar, "Play", "Escucha tus notas en bucle", [this] { c.tocando = ! c.tocando; if (! c.tocando) c.grabando = false; }); boton (grabar, "Grabar", "Apunta lo que toques con tu teclado mientras suena", [this] { c.grabando = ! c.grabando; if (c.grabando && ! c.dawSuena) c.tocando = true; });
        boton (conDaw, "Suena con la canción", "Enciéndelo para que estas notas suenen al darle a reproducir en tu DAW", [this] { c.cambiar ([&] { c.p.conDaw = ! c.p.conDaw; }, false); }); boton (congelar, "Congelar", "Convierte tus notas en un archivo de audio para arrastrarlo a una pista", [this] { empezar(); });
        tempo.onValueChange = [this] { if (! c.dawManda()) c.cambiar ([&] { c.p.tempo = tempo.getValue(); }, false); }; addAndMakeVisible (tempo);
        for (int i = 0; i < compases().size(); ++i) cp.addItem (compases()[i], i + 1); cp.setTooltip (tx ("Compás")); cp.onChange = [this] { if (cp.getSelectedId() > 0) c.cambiar ([&] { const double antes = c.p.largo / c.p.compas.negras(); c.p.compas = Compas::leer (cp.getText()); c.p.largo = juce::jlimit (1.0, 256.0, std::round (antes) * c.p.compas.negras()); }, false); }; addAndMakeVisible (cp);
        for (int n : { 1, 2, 4, 8, 16 }) largoCaja.addItem (String (n) + (n == 1 ? tx (" compás") : " compases"), n); largoCaja.setTooltip (tx ("Cuánto dura antes de repetirse")); largoCaja.onChange = [this] { if (const int n = largoCaja.getSelectedId(); n > 0) { c.cambiar ([&] { c.p.largo = n * c.compas().negras(); }, false); panel.rollo.centrar(); } }; addAndMakeVisible (largoCaja);
        addAndMakeVisible (audio); addAndMakeVisible (midi); audio.titulo = "Audio"; midi.titulo = "Notas"; midi.archivo = [this] { return hacerMidi(); }; audio.archivo = [this] { return listo; }; audio.alSoltar = midi.alSoltar = [this] { if (c.p.conDaw && ! c.p.notas.empty()) { c.cambiar ([&] { c.p.conDaw = false; }, false); decir (tx ("El piano roll queda callado para que no suene doble. Enciéndelo con «Suena con la canción».")); } };
        panel.teclas.propia = c.teclaPropia; panel.avisar = [this] (const String& s) { decir (s); }; addChildComponent (panel); addAndMakeVisible (idioma); vista = c.revision; startTimerHz (30); timerCallback();
    }
    ~PanelCuaderno() override { signalThreadShouldExit(); stopThread (15000); panel.teclas.soltarTodo(); setLookAndFeel (nullptr); }
    void ponerAbierto (bool s) { abierto = s; panel.setVisible (s); abrir.setToggleState (s, juce::dontSendNotification); if (alAbrir) alAbrir(); if (s) { panel.refrescar(); panel.rollo.centrar(); panel.rollo.grabKeyboardFocus(); } resized(); }
    std::vector<Nota> lasNotas (double& largo) const { largo = c.p.largo; if (! c.p.notas.empty() || ! c.deFabrica) return c.p.notas; return c.deFabrica (largo); }
    juce::File hacerMidi() { double l = 4; const auto n = lasNotas (l); const auto f = carpetaCongelados().getChildFile (juce::File::createLegalFileName (c.nombre + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")) + ".mid"); return guardarNotasMidi (f, n, l, c.tempo(), c.compas(), c.nombre) ? f : juce::File(); }
    void empezar()
    {
        if (isThreadRunning()) return; double l = 4; auto n = lasNotas (l); if (n.empty()) { decir (tx ("Escribe primero algunas notas en el piano roll.")); if (! abierto) ponerAbierto (true); return; }
        otra = c.copia ? c.copia() : nullptr; if (otra == nullptr) return; aRendir = n; rLargo = l; rTempo = c.tempo(); rSr = proc.getSampleRate() > 1000 ? proc.getSampleRate() : 48000; listo = juce::File(); hecho = 0; decir ("Congelando...", 100000); startThread();
    }
    bool congelando() const { return isThreadRunning() || hecho.load() != 0; }
    juce::File congelado() const { return listo; }
    void decir (const String& s, int vida_ = 210) { mensaje = s; vida = vida_; repaint(); }
    void resized() override
    {
        auto r = getLocalBounds(); auto b = r.removeFromTop (kBarra).reduced (6, 4); auto pon = [&] (juce::Component& k, int w) { k.setBounds (b.removeFromLeft (w)); b.removeFromLeft (5); }; pon (abrir, 86); pon (tocar, 62); pon (grabar, 62); pon (tempo, 80); pon (cp, 62); pon (largoCaja, 104); pon (conDaw, 150);
        idioma.setBounds (b.removeFromRight (34)); b.removeFromRight (5); audio.setBounds (b.removeFromRight (74)); b.removeFromRight (5); midi.setBounds (b.removeFromRight (74)); b.removeFromRight (5); congelar.setBounds (b.removeFromRight (78)); b.removeFromRight (5); zonaTexto = b; panel.setBounds (r);
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::fondo); g.setColour (col::crema); g.fillRect (0, 0, getWidth(), 1); rotulo (g, mensaje, zonaTexto, 12.f, col::luz); }
    void paintOverChildren (juce::Graphics&) override {}
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }
    bool keyPressed (const juce::KeyPress& k) override { if (c.tocarFuera && (k == juce::KeyPress::spaceKey || k == juce::KeyPress::returnKey)) { c.tocarFuera(); return true; } if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { c.deshacer (false); return true; } if (k == juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0)) { c.deshacer (true); return true; } if (k == juce::KeyPress::spaceKey && ! c.dawSuena) { tocar.onClick(); return true; } return false; }
    PanelRollo& elPanel() { return panel; } std::function<void()> alAbrir; bool abierto = false;

private:
    struct Ficha : juce::Component, juce::SettableTooltipClient // se arrastra a la pista del DAW
    {
        Ficha() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        void paint (juce::Graphics& g) override { const bool on = vale == nullptr || vale(); g.setColour (on ? col::crema : col::tenue.withAlpha (0.3f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.f); g.setColour (juce::Colour (0xff3f9c86).withAlpha (on ? 1.f : 0.3f)); for (int i = 0; i < 5; ++i) { const float h = 5.f + 10.f * std::abs (std::sin ((float) i * 1.4f + 0.6f)); g.fillRect (7.f + (float) i * 3.f, (float) getHeight() * 0.5f - h * 0.5f, 2.f, h); } rotulo (g, titulo, getLocalBounds().withTrimmedLeft (25), 12.5f, on ? col::tinta : col::tenue, true); }
        void mouseDrag (const juce::MouseEvent& m) override
        {
            if (yendo || m.getDistanceFromDragStart() < 6 || (vale && ! vale())) return; const auto f = archivo ? archivo() : juce::File(); if (! f.existsAsFile()) return; yendo = true; SafePointer<Ficha> yo (this);
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [yo] { if (yo == nullptr) return; yo->yendo = false; if (auto* t = yo->getTopLevelComponent(); t != nullptr && ! t->getScreenBounds().toFloat().contains (juce::Desktop::getInstance().getMainMouseSource().getScreenPosition()) && yo->alSoltar) yo->alSoltar(); });
        }
        void mouseUp (const juce::MouseEvent&) override { yendo = false; }
        String titulo; std::function<juce::File()> archivo; std::function<bool()> vale; std::function<void()> alSoltar; bool yendo = false;
    };
    void run() override { juce::AudioBuffer<float> b; const bool ok = rendirNotas (*otra, aRendir, rLargo, rTempo, rSr, b, [this] { return threadShouldExit(); }); if (threadShouldExit()) return; auto f = carpetaCongelados().getChildFile (juce::File::createLegalFileName (c.nombre + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")) + ".wav").getNonexistentSibling(); archivoNuevo = f; hecho = ok && guardarWav (f, b, rSr) ? 1 : -1; }
    void timerCallback() override
    {
        if (const int h = hecho.load(); h != 0 && ! isThreadRunning()) { hecho = 0; otra = nullptr; if (h > 0) { listo = archivoNuevo; decir (tx ("Listo: arrastra «Audio» a una pista."), 600); } else decir (tx ("No se pudo congelar.")); audio.repaint(); }
        if (vista != c.revision) { vista = c.revision; panel.refrescar(); } const bool daw = c.dawSuena; tocar.setButtonText (daw ? "Con el DAW" : c.tocando ? "Parar" : "Play"); tocar.setToggleState (c.tocando || daw, juce::dontSendNotification); tocar.setEnabled (! daw); grabar.setToggleState (c.grabando, juce::dontSendNotification); grabar.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb23a3a)); conDaw.setToggleState (c.p.conDaw, juce::dontSendNotification);
        if (! tempo.isMouseButtonDown() && ! tempo.hasKeyboardFocus (true)) tempo.setValue (c.tempo(), juce::dontSendNotification); tempo.setEnabled (! c.dawManda()); tempo.setTooltip (tx (c.dawManda() ? "Lo pone tu DAW" : "Tempo. Pon el ratón sobre los enteros o sobre los decimales y usa la rueda o arrastra. Doble clic para escribirlo")); cp.setEnabled (c.numDaw <= 0); if (! cp.isPopupActive()) cp.setText (c.compas().texto(), juce::dontSendNotification); const int n = juce::roundToInt (c.p.largo / c.compas().negras()); if (! largoCaja.isPopupActive()) largoCaja.setText (String (n) + (n == 1 ? tx (" compás") : String (" compases")), juce::dontSendNotification);
        if (vida > 0 && --vida == 0) { mensaje = {}; repaint(); } recogerGrabado(); if (abierto && (c.tocando || daw)) panel.rollo.repaint(); if (! panel.hasKeyboardFocus (true)) panel.teclas.mirar (false);
        if (audio.vale == nullptr) { audio.vale = [this] { return listo.existsAsFile(); }; midi.vale = [this] { double l; return ! lasNotas (l).empty(); }; audio.setTooltip (tx ("Congela primero y luego arrastra el audio a tu pista")); midi.setTooltip (tx ("Arrastra las notas (MIDI) a una pista de tu DAW o de Olimpo")); } if (++latido % 15 == 0) { audio.repaint(); midi.repaint(); }
    }
    void recogerGrabado()
    {
        c.recoger ([this] (const Cuaderno::Grabada& g) { if (g.on) { abiertas[g.tono] = g; return; } const auto i = abiertas.find (g.tono); if (i == abiertas.end()) return; const auto a = i->second; abiertas.erase (i); const double l = c.p.largo; c.cambiar ([&] { c.p.notas.push_back ({ std::fmod (juce::jmax (0.0, a.beat), l), juce::jlimit (0.05, l, g.beat - a.beat), a.tono, a.vel }); }); });
    }
    std::vector<Nota>* notas() override { return &c.p.notas; } double largo() override { return c.p.largo; } double posicion() override { return c.tocando || c.dawSuena ? c.posicion.load() : 0.0; } void cambiar (std::function<void()> f, bool d) override { c.cambiar (f, d); } void tocarNota (int t, float v) override { c.nota (t, v); }
    int raiz() override { return c.p.raiz; } int escala_() override { return c.p.escala; } void ponerEscala (int r, int s) override { c.cambiar ([&] { c.p.raiz = r; c.p.escala = s; }, false); } Compas compas() override { return c.compas(); } int padBateria() override { return c.bateria; } String nombreFila (int t) override { return c.nombreFila ? c.nombreFila (t) : String(); }
    Cuaderno& c; juce::AudioProcessor& proc; hefesto::Aspecto aspecto; PanelRollo panel; Boton abrir, tocar, grabar, conDaw, congelar; juce::BotonIdioma idioma { true }; BarraTempo tempo; juce::ComboBox cp, largoCaja; Ficha audio, midi; juce::Rectangle<int> zonaTexto; String mensaje; int vida = 0, vista = 0, latido = 0; juce::File listo, archivoNuevo; std::atomic<int> hecho { 0 };
    std::unique_ptr<juce::AudioProcessor> otra; std::vector<Nota> aRendir; double rLargo = 4, rTempo = 120, rSr = 48000; std::map<int, Cuaderno::Grabada> abiertas;
};

//==== La ventana del instrumento con la barra debajo. Si no cabe en pantalla, el piano roll tapa la parte de abajo del instrumento
class EditorCon : public juce::AudioProcessorEditor
{
public:
    EditorCon (juce::AudioProcessor& p, Cuaderno& c, juce::AudioProcessorEditor* dentro_) : AudioProcessorEditor (p), cuaderno (c), dentro (dentro_), panel (c, p)
    {
        ++cuaderno.ventanas; const int w = dentro->getWidth(), h = dentro->getHeight(); proporcion = (double) h / juce::jmax (1, w); dentro->setResizable (false, false); addAndMakeVisible (*dentro); addAndMakeVisible (panel); limite.dueno = this; limite.setSizeLimits (720, 300, 2640, 2400); setConstrainer (&limite); setResizable (true, true);
        panel.alAbrir = [this] { aplicar (getWidth()); resized(); }; aplicar (w);
    }
    ~EditorCon() override { setConstrainer (nullptr); --cuaderno.ventanas; }
    int extra() const { return PanelCuaderno::kBarra + (panel.abierto && ! tapa ? PanelCuaderno::kPanel : 0); }
    void aplicar (int w)
    {
        int alto = 1080; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) alto = d->userArea.getHeight() - 90; tapa = juce::roundToInt (w * proporcion) + PanelCuaderno::kBarra + PanelCuaderno::kPanel > alto; setSize (w, juce::roundToInt (w * proporcion) + extra());
    }
    void resized() override { const int h = juce::jmax (1, getHeight() - extra()); dentro->setBounds (0, 0, getWidth(), h); const int p = PanelCuaderno::kBarra + (panel.abierto ? PanelCuaderno::kPanel : 0); panel.setBounds (0, getHeight() - p, getWidth(), p); panel.toFront (false); }
    void paint (juce::Graphics& g) override { g.fillAll (col::fondo); }
    Cuaderno& cuaderno; std::unique_ptr<juce::AudioProcessorEditor> dentro; PanelCuaderno panel;
private:
    struct Limite : juce::ComponentBoundsConstrainer { EditorCon* dueno = nullptr; void checkBounds (juce::Rectangle<int>& b, const juce::Rectangle<int>& a, const juce::Rectangle<int>& l, bool t, bool i, bool ab, bool d) override { ComponentBoundsConstrainer::checkBounds (b, a, l, t, i, ab, d); if (dueno != nullptr) b.setHeight (juce::roundToInt (b.getWidth() * dueno->proporcion) + dueno->extra()); } };
    Limite limite; double proporcion = 0.6; bool tapa = false; juce::TooltipWindow ayuda { this };
};

// Cualquier instrumento con su cuaderno. El sonido guardado por versiones anteriores se sigue abriendo
template <class P> class Con : public P, public Cuaderno
{
public:
    Con() { Cuaderno::nombre = P::getName(); Cuaderno::copia = [this] { std::unique_ptr<juce::AudioProcessor> n = std::make_unique<P>(); juce::MemoryBlock m; P::getStateInformation (m); n->setStateInformation (m.getData(), (int) m.getSize()); return n; }; }
    bool siempreDespierto = false; // Hefesto toca solo, sin que le lleguen notas

    void prepareToPlay (double sr, int n) override { P::prepareToPlay (sr, n); Cuaderno::preparar (sr); callado = 0; dormido = false; }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override
    {
        const int n = b.getNumSamples(); if (n <= 0) return; auto& x = Cuaderno::mezclar (m, n, this->getPlayHead()); m.clear();
        // Sin notas y en silencio no se calcula nada
        if (dormido && x.isEmpty() && Cuaderno::ventanas == 0) { b.clear(); return; } dormido = false; const bool notas = ! x.isEmpty(); P::processBlock (b, x);
        if (notas || Cuaderno::sonando() || siempreDespierto || Cuaderno::ventanas > 0 || b.getMagnitude (0, n) > 1.0e-5f) callado = 0; else if ((callado += n) > this->getSampleRate() * 3) dormido = true;
    }
    using P::processBlock;
    bool durmiendo() const { return dormido; }
    void getStateInformation (juce::MemoryBlock& d) override
    {
        juce::MemoryBlock base; P::getStateInformation (base); juce::MemoryOutputStream o (d, false); o.write ("OlC1", 4); o.writeInt ((int) base.getSize()); o.write (base.getData(), base.getSize()); Cuaderno::arbol().writeToStream (o);
    }
    void setStateInformation (const void* x, int n) override
    {
        const auto* c = static_cast<const char*> (x); if (n < 8 || std::memcmp (c, "OlC1", 4) != 0) { P::setStateInformation (x, n); return; }
        const int t = (int) juce::ByteOrder::littleEndianInt (c + 4); if (t < 0 || t > n - 8) return; dormido = false; P::setStateInformation (c + 8, t); if (n - 8 - t > 0) Cuaderno::ponerArbol (juce::ValueTree::readFromData (c + 8 + t, (size_t) (n - 8 - t)));
    }
    juce::AudioProcessorEditor* createEditor() override { return new EditorCon (*this, *this, P::createEditor()); }
private:
    std::atomic<bool> dormido { false }; double callado = 0;
};
}
