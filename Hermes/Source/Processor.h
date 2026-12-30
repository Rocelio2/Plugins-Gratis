#pragma once
#include "Params.h"
#include "Mios.h"
#include "Garganta.h"
#include "Limpia.h"
#include "LimpiaIa.h"
#include "Exportar.h"
#include "../../Launcher/Source/Captura.h"

namespace hermes
{
// true solo en el programa de escritorio: usa su propio microfono y no el del DAW
inline bool& esPrograma() { static bool b = false; return b; }

// Notas de una cinta entera, su nota media y si lleva algo mas que una voz sola
inline void analizar (Cinta& cinta, double fs, double& media, bool& conMusica)
{
    Analizador a; a.preparar (fs); a.avanzar (cinta, true); double s = 0; int n = 0; for (juce::int64 k = 0; k < cinta.cuantas; ++k) if (const auto& m = cinta.marca (k); m.sonora) { s += std::log (fs / m.periodo); ++n; } media = n > 0 ? std::exp (s / n) : 150;
    // En una voz sola, casi todo lo fuerte tiene una nota clara. En una cancion, no
    std::vector<float> fuerza ((size_t) cinta.cuantas); float mas = 0; for (juce::int64 k = 0; k < cinta.cuantas; ++k) { const auto c = (juce::int64) cinta.marca (k).pos; float e = 0; for (int i = -240; i < 240; i += 6) { const float q = cinta.mono (c + i); e += q * q; } fuerza[(size_t) k] = e; mas = juce::jmax (mas, e); }
    double con = 0, sin = 0; for (juce::int64 k = 0; k < cinta.cuantas; ++k) if (fuerza[(size_t) k] > mas * 0.01f) (cinta.marca (k).sonora ? con : sin) += cinta.marca (k).despues; conMusica = sin > con * 1.2;
}

struct Grabacion // Una voz grabada o cargada, ya analizada
{
    juce::AudioBuffer<float> audio; double sr = 48000, srCinta = 0; Cinta cinta; double media = 150; juce::String nombre; std::vector<float> dibujo; juce::MemoryBlock flac; int serie = 0; // cual es, aunque se copie
    double segundos() const { return audio.getNumSamples() / sr; } bool conMusica = false; // hay mas que una voz sola
    void preparar (double fs)
    {
        srCinta = fs; if (std::abs (fs - sr) < 0.5) cinta.entera (audio);
        else
        {
            juce::AudioBuffer<float> o (2, (int) (audio.getNumSamples() * fs / sr)); juce::MemoryAudioSource m (audio, false, false); juce::ResamplingAudioSource r (&m, false, 2); r.setResamplingRatio (sr / fs); r.prepareToPlay (4096, fs);
            for (int i = 0; i < o.getNumSamples(); i += 4096) r.getNextAudioBlock ({ &o, i, juce::jmin (4096, o.getNumSamples() - i) }); cinta.entera (o);
        }
        analizar (cinta, fs, media, conMusica);
    }
    void dibujar() { const int n = audio.getNumSamples(), q = juce::jlimit (1, 2000, n / 64); dibujo.assign ((size_t) q, 0.f); for (int i = 0; i < q; ++i) { const int a = (int) ((juce::int64) i * n / q), z = juce::jmax (a + 1, (int) ((juce::int64) (i + 1) * n / q)); dibujo[(size_t) i] = audio.getMagnitude (a, juce::jmin (z, n) - a); } }
    void comprimir() { juce::MemoryBlock m; if (std::unique_ptr<juce::AudioFormatWriter> w (juce::FlacAudioFormat().createWriterFor (new juce::MemoryOutputStream (m, false), sr, 2, 16, {}, 5)); w != nullptr) { w->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples()); w.reset(); flac = m; } }
    static std::shared_ptr<Grabacion> leer (juce::AudioFormatReader* q, const juce::String& nombre)
    {
        std::unique_ptr<juce::AudioFormatReader> r (q); if (r == nullptr || r->lengthInSamples < 64 || r->sampleRate < 4000 || r->lengthInSamples > (juce::int64) (r->sampleRate * 1200)) return nullptr;
        auto g = std::make_shared<Grabacion>(); const int n = (int) r->lengthInSamples; g->audio.setSize (2, n); g->sr = r->sampleRate; g->nombre = nombre; if (! r->read (&g->audio, 0, n, 0, true, true)) return nullptr; if (r->numChannels == 1) g->audio.copyFrom (1, 0, g->audio, 0, 0, n); g->dibujar(); return g;
    }
};
using GrabacionPtr = std::shared_ptr<Grabacion>;

struct Limpia // La misma grabacion sin ruido
{
    Cinta cinta; double media = 150, sr = 0; bool conMusica = false; int serie = -1; float fuerza = -1, agudos = -1; bool ia = false; std::shared_ptr<Perfil> perfil; std::shared_ptr<juce::AudioBuffer<float>> deIa;
    bool sirve (const Grabacion& g) const { return serie == g.serie && sr == g.srCinta; } bool es (const Grabacion& g, float f, float a, bool conIa) const { return sirve (g) && fuerza == f && ia == conIa && (ia || agudos == a); }
    static std::shared_ptr<Limpia> hacer (const Grabacion& g, std::shared_ptr<Limpia> antes, float f, float a, bool ia, const std::function<bool()>& sigue)
    {
        auto l = std::make_shared<Limpia>(); l->serie = g.serie; l->sr = g.srCinta; l->fuerza = f; l->agudos = a; l->ia = ia; juce::AudioBuffer<float> o; if (antes != nullptr && antes->sirve (g)) { l->perfil = antes->perfil; l->deIa = antes->deIa; }
        if (ia && l->deIa == nullptr) l->deIa = limpiarIa (g.cinta, g.srCinta, sigue); if (! sigue()) return nullptr;
        if (ia && l->deIa != nullptr) { o.makeCopyOf (*l->deIa); const float resto = restoIa (f * 0.01f); for (int c = 0; c < 2; ++c) { auto* w = o.getWritePointer (c); for (int i = 0; i < o.getNumSamples(); ++i) w[i] += resto * (g.cinta.en (c, i) - w[i]); } l->cinta.entera (o); analizar (l->cinta, l->sr, l->media, l->conMusica); return l; }
        auto& perfil = l->perfil; if (perfil == nullptr) { // la normal, y tambien si la IA fallara
            perfil = std::make_shared<Perfil>(); if (! perfil->medir (g.cinta, g.srCinta, sigue)) return nullptr; }
        if (! limpiar (g.cinta, *perfil, g.srCinta, f * 0.01f, a * 0.01f, o, sigue)) return nullptr; l->cinta.entera (o); analizar (l->cinta, l->sr, l->media, l->conMusica); return l;
    }
};
using LimpiaPtr = std::shared_ptr<Limpia>;
struct Evento { double seg; int nota; float vel; }; // vel 0: soltar

class Procesador : public juce::AudioProcessor, private juce::Timer
{
public:
    Procesador() : AudioProcessor (BusesProperties().withInput ("Voz", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), arbol (*this, nullptr, "Hermes", crear())
    {
        for (int i = 0; i < kParams; ++i) crudo[(size_t) i] = arbol.getRawParameterValue (kDefs[i].id); programa = esPrograma(); oirme = ! programa; startTimer (100);
    }
    ~Procesador() override { stopTimer(); obra.reset(); }
    static juce::AudioProcessorValueTreeState::ParameterLayout crear()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (int i = 0; i < kParams; ++i)
        {
            const auto& d = kDefs[i]; juce::NormalisableRange<float> r (d.min, d.max, esEntero (d.u) ? 1.f : 0.f); if (d.centro != 0) r.setSkewForCentre (d.centro); auto nombre = tx (d.nombre); if (d.hoja == hVocoder) nombre = "Vocoder: " + nombre; if (d.hoja == hTalk) nombre = "Talk box: " + nombre;
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID (d.id, 1), nombre, r, d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return texto (i, v); })));
        }
        return l;
    }
    float valor (int i) const { return crudo[(size_t) i]->load(); } bool on (int i) const { return valor (i) > 0.5f; }
    void poner (int i, float v) { if (auto* p = arbol.getParameter (kDefs[i].id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    void ponerPreset (int k)
    {
        if (k < 0 || k >= (int) presets().size()) return; const auto& q = presets()[(size_t) k]; std::array<float, kParams> v; for (int i = 0; i < kParams; ++i) v[(size_t) i] = kDefs[i].def;
        // El limpiador y el repaso final son de tu voz: se quedan como estaban si el preset no dice otra cosa
        for (int i = 0; i < kParams; ++i) if (tuyo (i)) v[(size_t) i] = valor (i); for (auto& t : juce::StringArray::fromTokens (juce::String (q.valores), " ", {})) if (const int i = buscarParam (t.upToFirstOccurrenceOf ("=", false, false)); i >= 0) v[(size_t) i] = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
        // El tono y la escala son de tu cancion: se quedan como estaban
        v[iNTono] = valor (iNTono); v[iNEscala] = valor (iNEscala); for (int i = 0; i < kParams; ++i) if (std::abs (valor (i) - v[(size_t) i]) > 1e-4f) poner (i, v[(size_t) i]); elegido = k; mio = {};
    }
    // Los de cada persona guardan todo menos el tono y la escala de la cancion y el boton de apagar
    static bool deLaCancion (int i) { return i == iNTono || i == iNEscala || i == iApaga; }
    bool guardarMio (const juce::String& n) { juce::StringArray s; for (int i = 0; i < kParams; ++i) if (! deLaCancion (i)) s.add (juce::String (kDefs[i].id) + "=" + juce::String (valor (i), 4)); if (! mios::guardar (n, s.joinIntoString (" "))) return false; elegido = -1; mio = mios::limpio (n); return true; }
    bool ponerMio (const juce::String& n)
    {
        const auto s = mios::leer (mios::archivo (n)); if (s.isEmpty()) return false; std::array<float, kParams> v; for (int i = 0; i < kParams; ++i) v[(size_t) i] = kDefs[i].def;
        for (auto& t : juce::StringArray::fromTokens (s, " ", {})) if (const int i = buscarParam (t.upToFirstOccurrenceOf ("=", false, false)); i >= 0) if (const float x = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue(); std::isfinite (x)) v[(size_t) i] = juce::jlimit (kDefs[i].min, kDefs[i].max, x);
        v[iApaga] = 0; for (int i = 0; i < kParams; ++i) if (i != iNTono && i != iNEscala && std::abs (valor (i) - v[(size_t) i]) > 1e-4f) poner (i, v[(size_t) i]); elegido = -1; mio = mios::limpio (n); return true;
    }
    juce::String mio; // el preset propio elegido. Solo desde la ventana y al cargar
    static bool tuyo (int i) { return i == iLimpia || i == iLimpiaT || i == iLimpiaA || i == iLimpiaM || i == oLimpia || (i >= iPCorte && i <= iPCompM); }
    void ponerSolo (const Preset& q) { for (auto& t : juce::StringArray::fromTokens (juce::String (q.valores), " ", {})) if (const int i = buscarParam (t.upToFirstOccurrenceOf ("=", false, false)); i >= 0) poner (i, t.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); }
    bool esta (const Preset& q) const { for (auto& t : juce::StringArray::fromTokens (juce::String (q.valores), " ", {})) if (const int i = buscarParam (t.upToFirstOccurrenceOf ("=", false, false)); i >= 0 && std::abs (valor (i) - t.fromFirstOccurrenceOf ("=", false, false).getFloatValue()) > 0.06f) return false; return true; }

    //==== El limpiador de ruido. La grabacion se limpia entera aparte y mientras tanto se oye sin limpiar
    bool limpiando() const { return on (oLimpia) && valor (iLimpia) >= 0.5f; } bool trabajandoLimpia() const { return obra != nullptr; }
    float fuerzaLimpia() const { return (float) juce::roundToInt (valor (iLimpia)); } bool conIa() const { return valor (iLimpiaT) > 0.5f; } float agudosLimpia() const { return (float) juce::roundToInt (valor (iLimpiaA)); }
    void limpiarYa() { const auto g = grabacion(); if (g == nullptr || ! limpiando() || g->srCinta <= 0) return; LimpiaPtr antes_; { const juce::SpinLock::ScopedLockType l (cerrojo); antes_ = limpio; } const float f = fuerzaLimpia(), a = agudosLimpia(); if (antes_ != nullptr && antes_->es (*g, f, a, conIa())) return; ponerLimpia (Limpia::hacer (*g, antes_, f, a, conIa(), [] { return true; })); }
    std::atomic<bool> oirRuido { false }; // para escuchar solo lo que se esta quitando

    //==== La voz grabada. Todo esto, desde la ventana
    GrabacionPtr grabacion() const { const juce::SpinLock::ScopedLockType l (cerrojo); return clip; }
    void ponerGrabacion (GrabacionPtr g)
    {
        if (g != nullptr && std::abs (g->srCinta - sr) > 0.5) g->preparar (sr); if (g != nullptr) { static std::atomic<int> cuenta { 0 }; if (g->serie == 0) g->serie = ++cuenta; guardadas.push_back (g); } { const juce::SpinLock::ScopedLockType l (cerrojo); clip = g; pos = 0; } saltarA = 0; tocando = false;
        guardadas.erase (std::remove_if (guardadas.begin(), guardadas.end(), [] (auto& x) { return x.use_count() == 1; }), guardadas.end()); ++cambios;
    }
    bool cargar (const juce::File& f) { juce::AudioFormatManager m; m.registerBasicFormats(); auto g = Grabacion::leer (m.createReaderFor (f), f.getFileNameWithoutExtension()); if (g == nullptr) return false; g->comprimir(); borrarNotas(); ponerGrabacion (g); return true; }
    bool empezarToma()
    {
        if (grabando) return false; toma.setSize (1, (int) (sr * 600), false, false, true); tomado = 0; tocando = false; srToma = sr; grabando = true; return true;
    }
    bool terminarToma()
    {
        if (! grabando) return false; { const juce::ScopedLock l (getCallbackLock()); grabando = false; } int n = tomado; const float pico = n > 0 ? toma.getMagnitude (0, 0, n) : 0.f; if (n < (int) (srToma * 0.15) || pico < 0.0008f) { toma.setSize (0, 0); return false; }
        auto g = std::make_shared<Grabacion>(); g->sr = srToma; g->audio.setSize (2, n); const float sube = pico < 0.25f ? juce::jmin (12.f, 0.5f / pico) : 1.f; for (int c = 0; c < 2; ++c) { g->audio.copyFrom (c, 0, toma, 0, 0, n); g->audio.applyGain (c, 0, n, sube); }
        toma.setSize (0, 0); g->nombre = tx ("Grabación ") + juce::Time::getCurrentTime().formatted ("%H-%M-%S"); g->dibujar(); g->comprimir(); borrarNotas(); ponerGrabacion (g); return true;
    }
    void tocar (bool si) { if (si && grabacion() == nullptr) return; if (si) { if (const auto g = grabacion(); pos.load() >= g->segundos() - 0.02) saltarA = 0; } tocando = si; }
    void irA (double seg) { saltarA = juce::jmax (0.0, seg); pos = juce::jmax (0.0, seg); }
    void borrarNotas() { const juce::SpinLock::ScopedLockType l (cerrojoNotas); melodia.clear(); ++cambios; }
    std::vector<Evento> notasGrabadas() const { const juce::SpinLock::ScopedLockType l (cerrojoNotas); return melodia; }
    // Copia de este Hermes para exportar sin parar el que suena. Crearla desde la ventana
    std::unique_ptr<Procesador> copia() const
    {
        auto p = std::make_unique<Procesador>(); for (int i = 0; i < kParams; ++i) if (auto* q = p->arbol.getParameter (kDefs[i].id)) q->setValueNotifyingHost (q->convertTo0to1 (valor (i))); p->melodia = notasGrabadas(); p->clip = grabacion(); { const juce::SpinLock::ScopedLockType l (cerrojo); p->limpio = limpio; } p->programa = false; p->sr = p->clip != nullptr ? p->clip->srCinta : sr; p->copiado = true; return p;
    }
    // Hace todo el sonido de la grabacion, con su cola. Va en otro hilo, sobre una copia
    bool rendir (juce::AudioBuffer<float>& o, std::function<bool (float)> avance)
    {
        if (clip == nullptr) return false; setNonRealtime (true); prepareToPlay (clip->srCinta, 512); limpiarYa(); const double v = velocidad(), dura = clip->segundos() / v; const int maximo = (int) ((dura + 14) * sr) + 1024; o.setSize (2, maximo); o.clear(); juce::MidiBuffer m; tocando = true; if (fijaPrueba >= 0) m.addEvent (juce::MidiMessage::noteOn (1, fijaPrueba, 0.8f), 0); int hecho = 0, callado = 0; juce::AudioBuffer<float> b (2, 512);
        while (hecho + 512 <= maximo) { b.clear(); processBlock (b, m); m.clear(); for (int c = 0; c < 2; ++c) o.copyFrom (c, hecho, b, c, 0, 512); hecho += 512; if (! tocando) { callado = b.getMagnitude (0, 512) < 0.0004f ? callado + 512 : 0; if (callado > sr * 0.4) break; } if ((hecho & 16383) == 0 && avance && ! avance ((float) juce::jmin (1.0, hecho / sr / juce::jmax (0.1, dura)))) return false; }
        o.setSize (2, juce::jmax (1, hecho - callado), true, false, true); return true;
    }
    void tecladoFijo (int nota) { fijaPrueba = nota; } // solo para las pruebas: una tecla pulsada todo el rato
    static double justo (double v) { return std::abs (v - 1) < 2.0e-4 ? 1.0 : v; } // las perillas redondean: 100 % tiene que ser exactamente sin cambios
    double velocidad() const { return justo (juce::jlimit (0.0625, 16.0, (double) valor (iVeloc) * valor (iCinta) * 1.0e-4)); }

    void vaciar()
    {
        viva.sinFin (1 << 17); oido.preparar (sr); for (auto& c : cabezas) c.preparar (sr); for (auto& c : espectros) { if (c == nullptr) c = std::make_unique<Espectro>(); c->preparar (sr); } corrige = 0; for (auto* p : { &portaV, &portaT }) p->preparar (sr); for (auto& q : gargantas) q.preparar (sr); vacias = { true, true }; vivo.preparar (sr); limpiabaVivo = false; pulir.preparar (sr); for (auto& g : grupos) g.preparar (sr); efectos.preparar (sr); callar(); ranura.fill (-1); antes = 0; siguiendo = -1; candidata = -1; ultimaTecla = -1; reloj = 0; mediaViva = 150;
    }
    void prepareToPlay (double fs, int bloque) override
    {
        sr = fs; vivoIa.preparar (fs, juce::jmax (128, bloque)); if (limpiando() && conIa()) vivoIa.arrancar(); retraso = (int) (fs * 0.09); orden.reserve (128); vaciar(); for (auto* b : { &voz, &voc, &tal, &seca, &modulador, &entrada, &micro }) b->setSize (2, kTrozo);
        if (! copiado) if (const auto g = grabacion(); g != nullptr && std::abs (g->srCinta - fs) > 0.5) { auto n = std::make_shared<Grabacion> (*g); n->preparar (fs); const juce::SpinLock::ScopedLockType l (cerrojo); guardadas.push_back (n); clip = n; }
        setLatencySamples (tarda());
    }
    int tarda() const { return programa ? 0 : retraso + (! limpiando() ? 0 : conIa() ? vivoIa.retraso() : marcoPara (sr, 1024)); } // lo que se avisa al DAW
    void releaseResources() override {}
    void reset() override { vaciar(); } // sin restos de lo anterior
    bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto i = l.getMainInputChannelSet(); return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (i == juce::AudioChannelSet::stereo() || i == juce::AudioChannelSet::mono() || i.isDisabled()); }
    const juce::String getName() const override { return "Hermes"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Hermes"; } void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override;

    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals nd; const int total = b.getNumSamples(), canales = getTotalNumInputChannels(); teclado.processNextMidiBuffer (midi, 0, total, true); if (isNonRealtime() && limpiando()) limpiarYa(); GrabacionPtr g; LimpiaPtr q; { const juce::SpinLock::ScopedTryLockType l (cerrojo); if (l.isLocked()) { g = clip; q = limpio; } else { g = ultimo; q = ultimaLimpia; } } ultimo = g; ultimaLimpia = q; if (g != nullptr && q != nullptr && ! q->sirve (*g)) q = nullptr;
        bool host = false; double hostSeg = 0; if (auto* ph = getPlayHead()) if (const auto z = ph->getPosition()) if (z->getIsPlaying()) if (const auto s = z->getTimeInSeconds()) { host = true; hostSeg = *s; }
        for (int desde = 0; desde < total;)
        {
            const int n = juce::jmin ((int) kTrozo, total - desde); entrada.clear();
            if (programa) mic.leer (entrada, n, sr); else for (int c = 0; c < 2; ++c) if (canales > 0) entrada.copyFrom (c, 0, b, juce::jmin (c, canales - 1), desde, n);
            for (int c = 0; c < 2; ++c) picoEntra = juce::jmax (picoEntra.load(), entrada.getMagnitude (c, 0, n)); if (grabando) { const int cabe = juce::jmin (n, toma.getNumSamples() - tomado.load()); if (cabe > 0) { toma.copyFrom (0, tomado, entrada, 0, 0, cabe); toma.applyGain (0, tomado, cabe, 0.5f); toma.addFrom (0, tomado, entrada, 1, 0, cabe, 0.5f); tomado += cabe; } }
            trozo (b, midi, desde, n, g.get(), q.get(), host && sigue.load(), hostSeg + desde / sr); desde += n;
        }
        midi.clear(); for (int c = b.getNumChannels(); --c >= 2;) b.clear (c, 0, total);
    }

    void getStateInformation (juce::MemoryBlock& d) override
    {
        juce::ValueTree v ("HermesEstado"); v.setProperty ("elegido", elegido.load(), nullptr); v.setProperty ("mio", mio, nullptr); v.setProperty ("sigue", sigue.load(), nullptr); v.setProperty ("bucle", bucle.load(), nullptr); v.appendChild (arbol.copyState(), nullptr); juce::String m; for (auto& e : notasGrabadas()) m << juce::String (e.seg, 4) << "," << e.nota << "," << juce::String (e.vel, 2) << ";"; v.setProperty ("notas", m, nullptr);
        if (const auto g = grabacion()) { v.setProperty ("nombre", g->nombre, nullptr); v.setProperty ("voz", g->flac, nullptr); } juce::MemoryOutputStream o (d, false); v.writeToStream (o);
    }
    void setStateInformation (const void* x, int n) override
    {
        const auto v = juce::ValueTree::readFromData (x, (size_t) n); if (! v.hasType ("HermesEstado")) return; if (const auto a = v.getChildWithName ("Hermes"); a.isValid()) arbol.replaceState (a.createCopy()); elegido = juce::jlimit (-1, (int) presets().size() - 1, (int) v.getProperty ("elegido", -1)); mio = elegido < 0 ? v["mio"].toString() : juce::String(); sigue = (bool) v["sigue"]; bucle = (bool) v["bucle"];
        std::vector<Evento> m; for (auto& t : juce::StringArray::fromTokens (v["notas"].toString(), ";", {})) { const auto p = juce::StringArray::fromTokens (t, ",", {}); if (p.size() == 3 && m.size() < 20000) m.push_back ({ juce::jlimit (0.0, 3600.0, p[0].getDoubleValue()), juce::jlimit (0, 127, p[1].getIntValue()), juce::jlimit (0.f, 1.f, p[2].getFloatValue()) }); } std::sort (m.begin(), m.end(), [] (auto& a, auto& b) { return a.seg < b.seg; }); { const juce::SpinLock::ScopedLockType l (cerrojoNotas); melodia = m; }
        GrabacionPtr g; if (auto* f = v["voz"].getBinaryData(); f != nullptr && f->getSize() > 64) { g = Grabacion::leer (juce::FlacAudioFormat().createReaderFor (new juce::MemoryInputStream (*f, false), true), v["nombre"].toString()); if (g != nullptr) g->flac = *f; } ponerGrabacion (g);
    }

    Pulir pulir; juce::AudioProcessorValueTreeState arbol; juce::MidiKeyboardState teclado; olimpo::Captura mic;
    std::atomic<bool> tocando { false }, grabando { false }, oirme { true }, bucle { false }, sigue { false }, grabaNotas { false }; std::atomic<int> tomado { 0 }, cambios { 0 }, elegido { -1 }; std::atomic<double> pos { 0 }, saltarA { -1 };
    std::atomic<float> picoEntra { 0 }, picoI { 0 }, picoD { 0 }, notaVoz { 0 }; std::array<std::atomic<bool>, 128> suenan {}; bool programa = false; double sr = 48000, srToma = 48000;

private:
    enum { kTrozo = 128, cPrincipal = 0, cDoble1, cDoble2, cAbajo, cArriba, cModV, cModT, cSeca, cCoro, kCabezas = cCoro + 8 };
    static float azarDe (int k, int s) { std::uint32_t r = (std::uint32_t) (k * 7919 + s * 104729 + 12345); for (int i = 0; i < 3; ++i) r = r * 1664525u + 1013904223u; return (float) (r >> 8) / 8388608.f - 1.f; }
    float nivel (int i) const { const float v = valor (i); return v <= -59.5f ? 0.f : juce::Decibels::decibelsToGain (v); }

    void tecla (int nota, float vel)
    {
        auto& t = teclas[(size_t) nota]; auto fuera = [this] (int k) { orden.erase (std::remove (orden.begin(), orden.end(), k), orden.end()); suenan[(size_t) k] = false; };
        if (vel > 0) { bool alguna = false; for (auto x : teclas) alguna = alguna || x > 0; if (! alguna && valor (iNSost) > 0.5f) while (! orden.empty()) fuera (orden.back()); ++t; fuera (nota); orden.push_back (nota); suenan[(size_t) nota] = true; }
        else { t = juce::jmax (0, t - 1); if (t == 0 && valor (iNSost) < 0.5f) fuera (nota); }
    }
    void ponerLimpia (LimpiaPtr n) { if (n != nullptr) limpias.push_back (n); { const juce::SpinLock::ScopedLockType l (cerrojo); limpio = n; } limpias.erase (std::remove_if (limpias.begin(), limpias.end(), [] (auto& x) { return x.use_count() == 1; }), limpias.end()); }
    struct Obra : juce::Thread
    {
        Obra (GrabacionPtr x, LimpiaPtr y, float f, float a, bool i) : Thread ("Limpiar"), g (std::move (x)), previa (std::move (y)), fuerza (f), agudos (a), ia (i) { startThread (Priority::low); } ~Obra() override { stopThread (20000); }
        void run() override { sale = Limpia::hacer (*g, previa, fuerza, agudos, ia, [this] { return ! threadShouldExit(); }); listo = true; } GrabacionPtr g; LimpiaPtr previa; float fuerza, agudos; bool ia; LimpiaPtr sale; std::atomic<bool> listo { false };
    };
    void timerCallback() override
    {
        if (copiado || isNonRealtime()) return; if (limpiando() && conIa()) vivoIa.arrancar(); if (sr > 0 && getLatencySamples() != tarda() && vivo.retraso() > 0) setLatencySamples (tarda()); if (obra != nullptr) { if (! obra->listo) return; if (obra->sale != nullptr) ponerLimpia (obra->sale); obra.reset(); }
        const auto g = grabacion(); if (g == nullptr || ! limpiando() || g->srCinta <= 0) return; const float f = fuerzaLimpia(), a = agudosLimpia(); if (f != fPedida || a != aPedida) { fPedida = f; aPedida = a; return; } // se espera a soltar la perilla
        if (limpio == nullptr || ! limpio->es (*g, f, a, conIa())) obra = std::make_unique<Obra> (g, limpio, f, a, conIa());
    }
    void soltarCabezas() { vacias = { true, true }; for (auto& k : cabezas) k.reiniciar(); for (auto& k : espectros) if (k != nullptr) k->reiniciar(); }
    void callar() { for (int k : orden) suenan[(size_t) k] = false; teclas = {}; orden.clear(); }

    int aEscala (double nota) const
    {
        const int e = (int) valor (iNEscala), t = (int) valor (iNTono); if (e == 0) return juce::roundToInt (nota); static const int pasos[2][7] { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 } }; int mejor = juce::roundToInt (nota); double d = 99;
        for (int k = (int) nota - 3; k <= (int) nota + 4; ++k) { const int g = ((k - t) % 12 + 12) % 12; for (int p : pasos[e - 1]) if (p == g && std::abs (k - nota) < d) { d = std::abs (k - nota); mejor = k; } } return mejor;
    }
    int subirEscala (int nota, int grados) const { int k = nota; for (int g = 0; g < grados;) { ++k; if (aEscala (k) == k) ++g; if (k > nota + 24) break; } return (int) valor (iNEscala) == 0 ? nota + (grados == 2 ? 4 : 7) : k; }
    Notas acordeDe (int raiz) const
    {
        static const std::vector<int> a[10] { { 0 }, { 0, 12, -12 }, { 0, 7, 12 }, { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 4, 7, 11, 14 }, { 0, 3, 7, 10, 14 }, { 0, 5, 7, 12 }, {}, { 0, 1, 6, 7, 13 } }; const int q = juce::jlimit (0, 9, (int) valor (iNAcorde)); Notas n; int k = 0;
        if (q == 8) for (int g : { 0, 2, 4 }) { n.hz[(size_t) k] = aHz (g == 0 ? raiz : subirEscala (raiz, g)); n.vol[(size_t) k++] = 1; } else for (int s : a[q]) { n.hz[(size_t) k] = aHz (raiz + s); n.vol[(size_t) k++] = 1; } return n;
    }
    // Que notas tocan ahora el vocoder (varias) y el talk box
    void repartirNotas (double f0, int n, Notas& v, Notas& t)
    {
        const int modo = (int) valor (iNModo), sube = 12 * juce::roundToInt (valor (iNOct)); const bool varias = valor (iTPoli) > 0.5f; int raiz = -1;
        if (modo == 0)
        {
            // Cada tecla se queda en su sitio mientras suena
            for (size_t k = 0; k < 8; ++k) if (ranura[k] >= 0 && std::find (orden.begin(), orden.end(), ranura[k]) == orden.end()) { v.hz[k] = aHz (ranura[k] + sube); ranura[k] = -1; }
            for (int q : orden) if (std::find (ranura.begin(), ranura.end(), q) == ranura.end()) for (auto& r : ranura) if (r < 0) { r = q; break; }
            for (size_t k = 0; k < 8; ++k) if (ranura[k] >= 0) { v.hz[k] = aHz (ranura[k] + sube); v.vol[k] = 1; } if (varias) t = v; else if (! orden.empty()) { t.hz[0] = aHz (orden.back() + sube); t.vol[0] = 1; } return;
        }
        ranura.fill (-1); if (modo == 2) raiz = 48 + (int) valor (iNTono);
        else
        {
            if (f0 > 0) { const double nota = 69 + 12 * std::log2 (f0 / 440.0); const int k = aEscala (nota); if (siguiendo < 0) siguiendo = k; if (k == siguiendo || std::abs (nota - siguiendo) < 0.7) aguanta = 0; else { if (k != candidata) { candidata = k; aguanta = 0; } aguanta += n; if (aguanta > sr * 0.04) { siguiendo = k; aguanta = 0; } } } raiz = siguiendo; if (raiz < 0) return;
        }
        v = acordeDe (raiz + sube); if (varias) t = v; else { t.hz[0] = aHz (raiz + sube + (modo == 2 ? 12 : 0)); t.vol[0] = 1; }
    }

    void trozo (juce::AudioBuffer<float>& b, const juce::MidiBuffer& midi, int desde, int n, const Grabacion* g, const Limpia* q_, bool daw, double hostSeg)
    {
        // De donde sale la voz: la grabacion o lo que entra
        const double velo = velocidad(), cin = justo (valor (iCinta) * 0.01); const bool suena = g != nullptr && g->srCinta > 0 && (daw || tocando.load()); const int fuente = suena ? 2 : oirme.load() ? 1 : 0; double p0, v = 1; Fuente fu; const Fuente* c = &fu; fu.poner (viva); const bool limpiar_ = limpiando(), ruido = limpiar_ && oirRuido, apagado = on (iApaga), pelado = apagado || ruido; const float ml = ruido ? -1.f : apagado ? 0.f : valor (iLimpiaM) * 0.01f, ms = ruido ? 1.f : 1.f - ml; double salta = saltarA.exchange (-1.0);
        if (fuente != antes) { soltarCabezas(); if (antes == 2) callar(); if (fuente == 2 && ! daw && salta < 0) leePos = pos.load() * sr; antes = fuente; }
        const auto escritasAntes = viva.escritas; for (int i = 0; i < 2; ++i) if (fuente == 1) micro.copyFrom (i, 0, entrada, i, 0, n); else micro.clear (i, 0, n);
        if (const bool si = limpiar_ && fuente == 1; si || limpiabaVivo) { const bool ia = conIa(); if (si && (! limpiabaVivo || ia != eraIa)) { vivo.reiniciar(); vivoIa.reiniciar(); } limpiabaVivo = si; eraIa = ia; if (si && ia) vivoIa.pasar (micro.getWritePointer (0), micro.getWritePointer (1), n, fuerzaLimpia() * 0.01f, ml, ms, isNonRealtime()); else if (si) vivo.pasar (micro.getWritePointer (0), micro.getWritePointer (1), n, fuerzaLimpia() * 0.01f, agudosLimpia() * 0.01f, ml, ms); }
        for (int i = 0; i < n; ++i) viva.escribir (micro.getSample (0, i), micro.getSample (1, i)); fu.escritas = viva.escritas; oido.avanzar (viva, false);
        if (salta >= 0) { leePos = salta * sr; soltarCabezas(); callar(); if (! suena) pos = salta; }
        if (suena)
        {
            if (limpiar_ && q_ != nullptr && ! apagado) fu.poner (q_->cinta, g->cinta, ml, ms); else { fu.poner (g->cinta); q_ = nullptr; } v = velo; if (daw) { const double debe = hostSeg * sr * v - tarda() * v; if (std::abs (debe - leePos) > 1500 * juce::jmax (1.0, v)) { leePos = debe; soltarCabezas(); callar(); } } p0 = leePos;
        }
        else p0 = (double) (escritasAntes - retraso);

        // Notas: teclado, MIDI y las que se grabaron con la voz
        for (const auto m : midi) { if (m.samplePosition < desde || m.samplePosition >= desde + n) continue; const auto e = m.getMessage(); if (e.isNoteOnOrOff()) { const float vel = e.isNoteOn() ? juce::jmax (0.01f, e.getFloatVelocity()) : 0.f; tecla (e.getNoteNumber(), vel); if (grabaNotas && suena) { const juce::SpinLock::ScopedTryLockType l (cerrojoNotas); if (l.isLocked() && melodia.size() < 20000) { const Evento x { leePos / sr, e.getNoteNumber(), vel }; melodia.insert (std::upper_bound (melodia.begin(), melodia.end(), x, [] (auto& p, auto& q) { return p.seg < q.seg; }), x); } } } else if (e.isAllNotesOff() || e.isAllSoundOff()) callar(); }
        if (suena && ! grabaNotas) { const juce::SpinLock::ScopedTryLockType l (cerrojoNotas); if (l.isLocked() && ! melodia.empty()) { const double a = leePos / sr, z = (leePos + n * v) / sr; for (auto i = std::lower_bound (melodia.begin(), melodia.end(), a, [] (auto& p, double q) { return p.seg < q; }); i != melodia.end() && i->seg < z; ++i) tecla (i->nota, i->vel); } }

        double f0 = 0; if (const auto* m = c->cercana (p0); m != nullptr && std::abs (m->pos - p0) < sr * 0.03 && m->sonora) { f0 = sr / m->periodo; if (! suena) mediaViva += 0.004 * (f0 - mediaViva); } notaVoz = (float) f0; const double media = ! suena ? mediaViva : q_ != nullptr ? q_->media : g->media; reloj += n / sr; if (reloj > 1000) reloj -= 1000;

        for (auto* x : { &voz, &voc, &tal, &seca, &modulador }) x->clear(); const float lv = pelado || ! on (oLVoz) ? 0.f : nivel (iLVoz), lo = pelado || ! on (oLVoc) ? 0.f : nivel (iLVoc), lt = pelado || ! on (oLTalk) ? 0.f : nivel (iLTalk), ls = pelado ? 1.f : ! on (oLSeca) ? 0.f : nivel (iLSeca); if (lo <= 0) vacias[0] = true; if (lt <= 0) vacias[1] = true;
        const float mv = on (oVoz) ? valor (iMVoz) * 0.01f : 1.f, mo = valor (iMVoc) * 0.01f, mt = valor (iMTalk) * 0.01f;
        if (fuente != 0)
        {
            const bool cambia = on (oVoz); Orden o; o.media = media; o.entonacion = cambia ? justo (valor (iEnto) * 0.01) : 1.0; const double vib = cambia ? valor (iVibr) * 0.01 : 0.0; const double onda = vib > 0 ? vib * 1.6 * (std::sin (2 * kPi * reloj * valor (iVibv)) + 0.35 * std::sin (2 * kPi * reloj * valor (iVibv) * 0.37)) : 0.0; const int modo = cambia ? (int) valor (iModo) : 0; if (modo == 1) o.fijo = aHz (valor (iRobotNota)); else if (modo == 2) { if (! orden.empty()) ultimaTecla = orden.back(); if (ultimaTecla >= 0) o.fijo = aHz (ultimaTecla); }
            double tono = justo (std::pow (2.0, ((cambia ? valor (iTono) + valor (iFino) * 0.01 : 0.0) + onda) / 12.0) * cin), forma = justo (std::pow (2.0, (cambia ? valor (iFormante) : 0.f) / 12.0) * cin); auto* L = voz.getWritePointer (0); auto* R = voz.getWritePointer (1);
            if (const double af = on (oAfina) ? valor (iAfina) * 0.01 : 0.0; af > 0 && o.fijo <= 0) // la nota que saldria, y lo que le falta para la de la escala
            {
                if (f0 > 0) { const double nota = 69 + 12 * std::log2 (f0 * tono / 440.0) + 12 * (o.entonacion - 1) * std::log2 (f0 / media); double falta = aEscala (nota) - nota; if (const double otra = afinando - nota; std::abs (otra) < 0.6 && aEscala (afinando) == afinando) falta = otra; else afinando = aEscala (nota); const double tarda = valor (iAfinaV) * 0.001; corrige += (tarda < 0.002 ? 1.0 : 1.0 - std::exp (-n / (tarda * sr))) * (falta - corrige); } tono *= std::pow (2.0, corrige * af / 12.0);
            }
            else corrige = 0;
            const int tipo_ = (int) valor (iMotor); const bool musica = o.fijo <= 0 && (tipo_ == 2 || (tipo_ == 0 && suena && g->conMusica && (q_ == nullptr || q_->conMusica))); if (musica != antesMusica) { antesMusica = musica; soltarCabezas(); } if (musica && o.entonacion != 1.0 && f0 > 0) o.tono = std::pow (f0 / media, o.entonacion - 1.0); const double extra = musica ? o.tono : 1.0;
            auto dar = [&] (int k, double st, double fst, float gan, float pan, double ms, float* l, float* r) { if (gan < 0.001f) return; Orden q = o; q.tono = std::abs (st) < 1e-9 ? tono : tono * std::pow (2.0, st / 12.0); q.formante = std::abs (fst) < 1e-9 ? forma : forma * std::pow (2.0, fst / 12.0); q.ganancia = gan; q.izq = juce::jmin (1.f, 1.f - pan); q.der = juce::jmin (1.f, 1.f + pan); q.retraso = ms * sr * 0.001; if (musica) { q.tono *= extra; espectros[(size_t) k]->sumar (*c, p0, v, q, l, r, n); } else cabezas[(size_t) k].sumar (*c, p0, v, q, l, r, n, azar); };
            if (lv > 0)
            {
                const float doble = on (oDoble) ? valor (iDoble) * 0.01f : 0.f, coro = on (oCoro) ? valor (iCNivel) * 0.01f : 0.f, sep = valor (iCSep) * 0.01f, ancho = valor (iCAncho) * 0.01f, abajo = on (oOct) ? valor (iAbajo) * 0.01f : 0.f, arriba = on (oOct) ? valor (iArriba) * 0.01f : 0.f; auto lenta = [this] (double hz, double f) { return std::sin (2 * kPi * (reloj * hz + f)); };
                dar (cPrincipal, 0, 0, 1, 0, 0, L, R); dar (cDoble1, 0.09 + 0.05 * lenta (0.27, 0.1), 0.15, doble * 0.8f, -0.85f, 13, L, R); dar (cDoble2, -0.10 + 0.05 * lenta (0.21, 0.6), -0.2, doble * 0.8f, 0.85f, 24, L, R); dar (cAbajo, -12, -1.5, abajo, 0, 3, L, R); dar (cArriba, 12, 1, arriba * 0.7f, 0, 5, L, R);
                static const float que[8][8] { { 0, 0, 0, 0, 0, 0, 0, 0 }, { -12, 12, 0, -12, 12, 0, -12, 12 }, { 7, -5, 0, 12, 7, -5, -12, 0 }, { 4, 7, -5, 12, -8, 4, 7, -12 }, { 3, 7, -5, 12, -9, 3, 7, -12 }, { 0, 0, 0, 0, 0, 0, 0, 0 }, { -12, 7, 0, -5, 12, -12, 0, 7 }, { -12, -19, -7, -24, -12, -5, -19, -12 } };
                const int cuantas = juce::jlimit (1, 8, (int) valor (iCVoces)), tipo = juce::jlimit (0, 7, (int) valor (iCTipo)); const float gc = coro * 1.1f / std::sqrt ((float) cuantas);
                for (int k = 0; k < cuantas; ++k) { double st = que[tipo][k] + sep * (0.32 * azarDe (k, 1) + 0.12 * lenta (0.13 + 0.05 * k, 0.17 * k)), fst = sep * 1.3 * azarDe (k, 2) + (tipo == 7 ? -2.5 : 0.0); if (tipo == 5) { st += 5.5 * azarDe (k, 4); fst += 3.2 * azarDe (k, 5); } const float pan = cuantas == 1 ? 0.f : ancho * (2.f * (float) ((k * 5) % cuantas) / (float) (cuantas - 1) - 1.f); dar (cCoro + k, st, fst, gc, juce::jlimit (-1.f, 1.f, pan), 6 + sep * (tipo == 5 ? 190 : 42) * (0.5 + 0.5 * azarDe (k, 3)), L, R); }
            }
            Orden limpia; limpia.media = media; const bool original = ls > 0 || (lv > 0 && mv < 0.999f) || (lo > 0 && mo < 0.999f) || (lt > 0 && mt < 0.999f); if (original) cabezas[cSeca].sumar (*c, p0, v, limpia, seca.getWritePointer (0), seca.getWritePointer (1), n, azar);
            Notas nv, nt; repartirNotas (f0, n, nv, nt);
            // La voz que mueve la boca del vocoder o del talk box: tiene que ir un poco adelantada
            auto hablar = [&] (size_t cual, int cabeza, juce::AudioBuffer<float>& destino, const Garganta::Ajuste& a)
            {
                auto& q = gargantas[cual]; const int N = q.retraso(); auto* w = modulador.getWritePointer (0); if (vacias[cual]) { vacias[cual] = false; q.reiniciar(); for (int i = 0; i < N; ++i) q.adelantar (c->mono (p0 + i * v), i); }
                if (v == 1.0) for (int i = 0; i < n; ++i) w[i] = c->mono (p0 + N + i); else { modulador.clear(); Orden m = limpia; m.retraso = -N; cabezas[(size_t) cabeza].sumar (*c, p0, v, m, w, modulador.getWritePointer (1), n, azar); for (int i = 0; i < n; ++i) w[i] = 0.5f * (w[i] + modulador.getSample (1, i)); }
                q.pasar (w, destino.getWritePointer (0), destino.getWritePointer (1), n, a);
            };
            auto mezclar = [&] (juce::AudioBuffer<float>& x, float m) { if (m < 0.999f) for (int k = 0; k < 2; ++k) { x.applyGain (k, 0, n, m); x.addFrom (k, 0, seca, k, 0, n, 1.f - m); } }; auto masGrave = [] (const Notas& q) { double h = 1e9; for (size_t k = 0; k < 8; ++k) if (q.vol[k] > 0) h = juce::jmin (h, q.hz[k]); return (float) (h > 1e8 ? 100.0 : h); };
            if (lv > 0) mezclar (voz, mv);
            if (lo > 0)
            {
                float* l = voc.getWritePointer (0); float* r = voc.getWritePointer (1); Timbre t; t.onda = (int) valor (iVOnda); t.unison = juce::roundToInt (valor (iVUnison)); t.detune = valor (iVDet) * 0.01f; t.sub = valor (iVSub) * 0.01f; t.ruido = 0; t.glide = valor (iVGlide) * 0.001f; t.vibrato = valor (iVVib) * 0.01f; portaV.sonar (nv, t, l, r, n);
                const float aire = valor (iVRuido) * 0.01f; float hay = 0; for (float q : nv.vol) hay = juce::jmax (hay, q); // sin teclas, el vocoder calla; todo aire es un susurro y no las necesita
                if (aire > 0.9f) hay = 1; hayNota += (float) (1.0 - std::exp (-n / (0.04 * sr))) * (hay - hayNota); const float soplo = 0.4f * aire * hayNota; if (aire > 0) for (int i = 0; i < n; ++i) { l[i] = l[i] * (1.f - aire) + soplo * (azar.nextFloat() * 2 - 1); r[i] = r[i] * (1.f - aire) + soplo * (azar.nextFloat() * 2 - 1); }
                Garganta::Ajuste a; a.bandas = valor (iVBandas); a.atacar = valor (iVAtaque) * 0.001f; a.soltar = valor (iVSoltar) * 0.001f; a.realce = valor (iVNitidez) * 0.006f; a.aire = juce::jmin (1.4f, valor (iVAire) / 70.f); a.letra = juce::jmin (0.45f, 0.3f * a.aire); a.plano = juce::jmin (1.f, 0.4f + valor (iVFuerza) * 0.007f); a.ancho = valor (iVAncho) * 0.01f; a.congela = on (iVCongela); a.formante = std::pow (2.f, valor (iVFormante) / 12.f); a.graveHz = masGrave (nv); a.vozHz = (float) (f0 > 0 ? f0 : media);
                hablar (0, cModV, voc, a); grupos[0].pasar (l, r, n, valor (iVDoble) * 0.01f, valor (iVCoro) * 0.01f); mezclar (voc, mo);
            }
            if (lt > 0)
            {
                float* l = tal.getWritePointer (0); float* r = tal.getWritePointer (1); Timbre t; t.onda = (int) valor (iTOnda); t.sub = valor (iTOctava) * 0.01f; t.glide = valor (iTGlide) * 0.001f; t.vibrato = valor (iTVib) * 0.01f; t.velVib = valor (iTVibv); portaT.sonar (nt, t, l, r, n);
                const float empuja = 0.7f + 2.6f * valor (iTBocina) * 0.01f; for (int i = 0; i < n; ++i) l[i] = r[i] = std::tanh (l[i] * empuja + 0.05f) * 0.77f - 0.0385f; // la bocina aprieta el sonido antes del tubo
                Garganta::Ajuste a; a.realce = valor (iTBoca) * 0.0045f; a.soltar = 0.004f; a.plano = 0.97f; const float cons = valor (iTCons) * 0.01f; a.aire = juce::jmin (1.3f, 0.55f + cons * 1.3f); a.letra = juce::jmin (0.9f, cons * 1.29f); a.tubo = valor (iTTubo) * 0.004f; a.formante = std::pow (2.f, valor (iTFormante) / 12.f); a.graveHz = masGrave (nt); a.vozHz = (float) (f0 > 0 ? f0 : media);
                hablar (1, cModT, tal, a); const float an = valor (iTAncho) * 0.01f; grupos[1].pasar (l, r, n, juce::jmax (valor (iTDoble) * 0.01f, an * 0.25f), valor (iTCoro) * 0.01f); mezclar (tal, mt);
            }
        }
        // Mezcla y efectos
        auto* L = b.getWritePointer (0, desde); auto* R = b.getWritePointer (1, desde); std::fill (L, L + n, 0.f); std::fill (R, R + n, 0.f); auto suma = [&] (juce::AudioBuffer<float>& x, float gan, int pan) { const float q = pelado ? 0.f : valor (pan) * 0.01f, gi = gan * juce::jmin (1.f, 1.f - q), gd = gan * juce::jmin (1.f, 1.f + q); for (int i = 0; i < n; ++i) { L[i] += x.getSample (0, i) * gi; R[i] += x.getSample (1, i) * gd; } }; if (lv > 0) suma (voz, lv, iPVoz); if (lo > 0) suma (voc, lo, iPVoc); if (lt > 0) suma (tal, lt, iPTalk); if (ls > 0) suma (seca, ls, iPSeca);
        Efectos::Ajuste e; Pulir::Ajuste f; if (! pelado)
        {
            auto va = [this] (int o, int i, float k = 0.01f) { return on (o) ? valor (i) * k : 0.f; }; auto mz = [this] (int i) { return valor (i) * 0.01f; };
            e.robot = va (oRobot, iRobot); e.robotHz = valor (iRobotHz); e.radio = va (oRadio, iRadio); e.sat = va (oSat, iSat); e.graves = va (oEq, iGraves, 1); e.agudos = va (oEq, iAgudos, 1); e.comp = va (oComp, iComp); e.temblor = va (oTemb, iTemb); e.temblorHz = valor (iTembV);
            e.dt = valor (iDt) * 0.001f; e.dfb = mz (iDfb); e.dmix = va (oDelay, iDMix); e.ping = on (iPing); e.rtam = mz (iRTam); e.rbrillo = mz (iRBrillo); e.rmix = va (oReverb, iRMix); e.rtipo = juce::roundToInt (valor (iRTipo)); e.rpre = valor (iRPre); e.brilla = mz (iRBrilla); e.aparta = mz (iRAparta);
            e.puerta = va (oPuerta, iPuerta); e.eses = va (oEses, iEses); e.filtro = va (oFiltro, iFiltro); e.filtroMueve = mz (iFiltroM); e.bits = va (oBits, iBits); e.tarta = va (oTarta, iTarta); e.tartaSeg = valor (iTartaV) * 0.001f; e.chorus = va (oChorus, iChorus); e.flanger = va (oFlanger, iFlanger); e.phaser = va (oPhaser, iPhaser); if (on (oAncho)) e.ancho = mz (iAnchoE);
            e.mRobot = mz (iMRobot); e.mRadio = mz (iMRadio); e.mSat = mz (iMSat); e.mEq = mz (iMEq); e.mComp = mz (iMComp); e.mTemblor = mz (iMTemb); e.mPuerta = mz (iMPuerta); e.mEses = mz (iMEses); e.mFiltro = mz (iMFiltro); e.mBits = mz (iMBits); e.mTarta = mz (iMTarta); e.mChorus = mz (iMChorus); e.mFlanger = mz (iMFlanger); e.mPhaser = mz (iMPhaser);
            f.eq = on (oPEq); f.corte = valor (iPCorte); f.cuerpo = valor (iPCuerpo); f.caja = valor (iPCaja); f.presencia = valor (iPPres); f.aire = valor (iPAire); f.mEq = mz (iPEqM); f.comp = on (oPComp); f.cuanto = mz (iPComp); f.rapido = mz (iPCompV); f.sube = valor (iPCompG); f.mComp = mz (iPCompM);
        }
        efectos.pasar (L, R, n, e); pulir.pasar (L, R, n, f);
        const float gf = juce::Decibels::decibelsToGain (valor (iVol)); auto techo = [] (float y) { const float a = std::abs (y); return a < 0.8f ? y : std::copysign (0.8f + 0.19f * std::tanh ((a - 0.8f) * 4.f), y); }; float mi = 0, md = 0; for (int i = 0; i < n; ++i) { L[i] = techo (L[i] * gf); R[i] = techo (R[i] * gf); if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) { L[i] = R[i] = 0; } mi = juce::jmax (mi, std::abs (L[i])); md = juce::jmax (md, std::abs (R[i])); } picoI = juce::jmax (picoI.load(), mi); picoD = juce::jmax (picoD.load(), md);
        if (suena) { leePos += n * v; pos = juce::jmax (0.0, leePos / sr); if (! daw && leePos >= (double) g->cinta.escritas + (bucle ? 0.0 : 0.3 * sr * v)) { if (bucle) { leePos = 0; soltarCabezas(); callar(); } else { tocando = false; leePos = 0; pos = 0; } } }
    }

    std::array<std::atomic<float>*, kParams> crudo {}; GrabacionPtr clip, ultimo; std::vector<GrabacionPtr> guardadas; mutable juce::SpinLock cerrojo, cerrojoNotas; std::vector<Evento> melodia; juce::AudioBuffer<float> toma, voz, voc, tal, seca, modulador, entrada; bool copiado = false; int fijaPrueba = -1;
    Cinta viva; Analizador oido; std::array<Cabeza, kCabezas> cabezas; std::array<std::unique_ptr<Espectro>, kCabezas> espectros; double corrige = 0, afinando = -99; bool antesMusica = false; float hayNota = 0; Portador portaV, portaT; std::array<Garganta, 2> gargantas; std::array<bool, 2> vacias { true, true }; LimpiaVivo vivo; IaVivo vivoIa; bool limpiabaVivo = false, eraIa = false; juce::AudioBuffer<float> micro; LimpiaPtr limpio, ultimaLimpia; std::vector<LimpiaPtr> limpias; std::unique_ptr<Obra> obra; float fPedida = -1, aPedida = -1; std::array<Grupo, 2> grupos; Efectos efectos; juce::Random azar { 5 }; int retraso = 3600, antes = 0, siguiendo = -1, candidata = -1, aguanta = 0, ultimaTecla = -1; double leePos = 0, reloj = 0, mediaViva = 150; std::array<int, 128> teclas {}; std::vector<int> orden; std::array<int, 8> ranura { -1, -1, -1, -1, -1, -1, -1, -1 };
};
}
