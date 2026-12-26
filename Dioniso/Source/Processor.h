#pragma once
#include "Cortes.h"
#include <set>

namespace dioniso
{
struct Def { const char *id, *nombre; float min, max, def, centro; const char* ayuda; };
enum General { gVol, gTono, gFormante, gLargo, gAtaque, gFinal, gFiltro, gModo, gUno, gTempo, gVinilo, gMelodia, kGenerales };
inline const Def kGen[kGenerales] {
    { "vol", "Volumen", -40, 12, 0, 0, "Volumen de todo" }, { "tono", "Tono", -24, 24, 0, 0, "Sube o baja las notas sin cambiar la duración" }, { "formante", "Formante", -12, 12, 0, 0, "Voz más pequeña o más grande, sin cambiar la nota" }, { "largo", "Duración", 25, 400, 100, 100, "Alarga o acorta sin cambiar el tono" },
    { "ataque", "Ataque", 0.5f, 500, 1, 60, "Cuánto tarda en entrar" }, { "final", "Final", 5, 4000, 60, 300, "Cuánto tarda en apagarse al soltar la tecla" }, { "filtro", "Filtro", -100, 100, 0, 0, "A la izquierda quita agudos, a la derecha quita graves" },
    { "modo", "Al tocar", 0, 3, 0, 0, "" }, { "uno", "Uno a la vez", 0, 1, 1, 0, "Cada trozo corta al anterior" }, { "tempo", "Seguir el tempo", 0, 1, 1, 0, "Los trozos se ajustan al tempo de la canción sin cambiar el tono" }, { "vinilo", "Vinilo", 0, 1, 0, 0, "Como un disco: al bajar el tono, suena más lento" }, { "melodia", "Melodía", 0, 1, 0, 0, "Toca el trozo elegido con todas las notas del teclado" } };
inline const char* nombreModo (int m) { static const char* n[] { "Entero", "Mientras pulsas", "Alargar mientras pulsas", "Seguir hasta soltar" }; return n[juce::jlimit (0, 3, m)]; }
inline const char* ayudaModo (int m) { static const char* n[] { "Suena el trozo completo aunque sueltes la tecla", "Suena mientras tienes la tecla abajo", "La voz se sostiene todo lo que dure la nota", "Empieza en ese trozo y sigue con los siguientes" }; return n[juce::jlimit (0, 3, m)]; }
inline String textoGeneral (int g, float v)
{
    switch (g) { case gVol: return v < -39.8f ? String ("Mudo") : String (v, 1) + " dB"; case gTono: case gFormante: return (v > 0.04f ? "+" : "") + String (v, 1) + " st"; case gLargo: return String (juce::roundToInt (v)) + " %"; case gAtaque: case gFinal: return v < 1000 ? String (v, v < 10 ? 1 : 0) + " ms" : String (v / 1000, 2) + " s"; case gFiltro: return std::abs (v) < 0.5f ? String ("Abierto") : (v < 0 ? "Graves " : "Agudos ") + String (juce::roundToInt (std::abs (v))); case gModo: return tx (nombreModo ((int) v)); default: return v > 0.5f ? tx ("Sí") : String ("No"); }
}
struct Estilo { const char *nombre, *para; int corte; float sens; int division; float v[kGenerales]; int orden; };
inline const std::vector<Estilo>& estilos()
{   //                                                                        vol tono form largo ataq final filtro modo uno tempo vinilo melodia
    static const std::vector<Estilo> e {
        { "Hip-hop clásico", "Cortes por golpes, lento y oscuro como un vinilo", cGolpes, 60, 4, { 0, -3, 0, 100, 1, 60, -35, mGolpe, 1, 0, 1, 0 }, oAzar }, { "Boom bap limpio", "Cortes por golpes, al tempo de tu canción", cGolpes, 60, 4, { 0, 0, 0, 100, 1, 60, 0, mMantener, 1, 1, 0, 0 }, oSaltos },
        { "Voz cortada EDM", "Voz aguda en corcheas", cTempo, 60, 6, { 0, 12, 4, 100, 2, 80, 25, mMantener, 1, 1, 0, 0 }, oRepetir }, { "Voz sostenida", "Una sílaba que se queda sonando mientras tocas", cGolpes, 60, 4, { 0, 0, 0, 100, 8, 250, 10, mAlargar, 0, 1, 0, 1 }, oIgual },
        { "Future bass", "Voz aguda y corta, para melodías", cGolpes, 60, 6, { 0, 0, 5, 80, 3, 160, 20, mAlargar, 1, 1, 0, 1 }, oIgual }, { "Trap oscuro", "Voz grave y larga", cTempo, 60, 4, { 0, -5, -4, 100, 5, 300, -25, mMantener, 1, 1, 0, 0 }, oSaltos },
        { "Drum & bass", "Ritmo rápido con tartamudeo", cGolpes, 75, 8, { 0, 0, 0, 100, 0.5f, 30, 0, mGolpe, 1, 1, 0, 0 }, oTartamudeo }, { "House", "Trozos de un pulso, un poco filtrados", cTempo, 60, 4, { 0, 0, 0, 100, 1, 80, 20, mGolpe, 1, 1, 0, 0 }, oRepetir }, { "Limpio", "Tal como es el audio", cGolpes, 60, 4, { 0, 0, 0, 100, 1, 60, 0, mGolpe, 1, 1, 0, 0 }, oIgual } }; return e;
}

struct Juego { MuestraPtr m; std::vector<Trozo> t; int notaDe (int i) const { return t[(size_t) i].nota >= 0 ? t[(size_t) i].nota : kNotaTrozo + i; } int deNota (int n) const { for (int i = 0; i < (int) t.size(); ++i) if (t[(size_t) i].nota == n) return i; for (int i = 0; i < (int) t.size(); ++i) if (t[(size_t) i].nota < 0 && kNotaTrozo + i == n) return i; return -1; } };
using JuegoPtr = std::shared_ptr<const Juego>;

class Procesador : public juce::AudioProcessor
{
public:
    Procesador() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), arbol (*this, nullptr, "Dioniso", crear()) { for (int g = 0; g < kGenerales; ++g) crudo[(size_t) g] = arbol.getRawParameterValue (kGen[g].id); for (auto& c : cabezas) c = -1.f; Lector::uno(); publicar(); }
    static juce::AudioProcessorValueTreeState::ParameterLayout crear()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l; for (int g = 0; g < kGenerales; ++g) { const auto& d = kGen[g]; juce::NormalisableRange<float> r (d.min, d.max, g >= gModo ? 1.f : 0.f); if (d.centro != 0) r.setSkewForCentre (d.centro); l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID (d.id, 1), tx (d.nombre), r, d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([g] (float v, int) { return textoGeneral (g, v); }))); } return l;
    }
    float gen (int g) const { return crudo[(size_t) g]->load(); } bool si (int g) const { return gen (g) > 0.5f; }
    void poner (int g, float v) { if (auto* p = arbol.getParameter (kGen[g].id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }

    //==== Lo que hace la ventana
    MuestraPtr muestra; std::vector<Trozo> trozos; int corte = cGolpes, division = 4, partes = 8, elegido = 0, revision = 0; float sensibilidad = 60;
    std::function<void()> alCambiar, alCargar; std::function<void (int, float)> tocar; std::function<void (std::vector<olimpo::Nota>, double)> ponerNotas;
    void publicar()
    {
        auto j = std::make_shared<Juego>(); j->m = muestra; j->t = trozos; guardados.push_back (j); { const juce::SpinLock::ScopedLockType l (cerrojo); actual = j; } guardados.erase (std::remove_if (guardados.begin(), guardados.end(), [&] (auto& g) { return g != j && g.use_count() == 1; }), guardados.end());
        if (muestra != nullptr && std::find (vistas.begin(), vistas.end(), muestra) == vistas.end()) vistas.push_back (muestra); vistas.erase (std::remove_if (vistas.begin(), vistas.end(), [&] (auto& g) { return g != muestra && g.use_count() == 1; }), vistas.end()); // el hilo de audio nunca es el ultimo en soltar un audio
        elegido = juce::jlimit (0, juce::jmax (0, (int) trozos.size() - 1), elegido); cual = elegido; ++revision; if (alCambiar) alCambiar();
    }
    void anotar() { atras.push_back (trozos); if (atras.size() > 60) atras.erase (atras.begin()); }
    bool deshacer() { if (atras.empty()) return false; trozos = atras.back(); atras.pop_back(); corte = cMano; publicar(); return true; }
    static std::shared_ptr<Muestra> leer (const juce::File& f, String& error)
    {
        juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); if (r == nullptr || r->lengthInSamples < 256 || r->sampleRate < 1000) { error = "No se pudo leer " + f.getFileName(); return nullptr; }
        const int n = (int) juce::jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * 300)); if (n < r->lengthInSamples) error = "El audio es muy largo: se usan los primeros 5 minutos."; juce::AudioBuffer<float> b (juce::jlimit (1, 2, (int) r->numChannels), n); if (! r->read (&b, 0, n, 0, true, true)) { error = "No se pudo leer " + f.getFileName(); return nullptr; } auto x = std::make_shared<Muestra>(); x->poner (b, r->sampleRate); x->nombre = f.getFileNameWithoutExtension(); analizar (*x); return x;
    }
    void ponerMuestra (MuestraPtr m) { muestra = std::move (m); atras.clear(); elegido = 0; if (corte == cMano) corte = cGolpes; recortar (false); if (alCargar) alCargar(); }
    bool cargar (const juce::File& f, String& error) { auto m = leer (f, error); if (m == nullptr) return false; ponerMuestra (m); return true; }
    void recortar (bool anota = true) { if (muestra == nullptr) return; if (anota) anotar(); if (corte != cMano) trozos = cortar (*muestra, corte, sensibilidad, division, partes); if (trozos.empty()) { Trozo t; t.fin = muestra->n; trozos.push_back (t); } publicar(); }
    void ponerBpm (double b) { if (muestra == nullptr || b < 40 || b > 240) return; auto m = std::make_shared<Muestra> (*muestra); m->bpm = b; muestra = m; if (corte == cTempo) recortar(); else publicar(); }
    int enPosicion (double x) const { for (int i = 0; i < (int) trozos.size(); ++i) if (x >= trozos[(size_t) i].ini && x < trozos[(size_t) i].fin) return i; return -1; }
    bool partir (double x) { const int i = enPosicion (x); if (i < 0 || (int) trozos.size() >= kMaxTrozos || muestra == nullptr) return false; const double c = alCero (*muestra, x, juce::jmax (4, (int) (muestra->sr * 0.0015))); auto& t = trozos[(size_t) i]; if (c - t.ini < 256 || t.fin - c < 256) return false; anotar(); Trozo n = t; n.ini = c; n.nota = -1; n.tecla = 0; t.fin = c; trozos.insert (trozos.begin() + i + 1, n); corte = cMano; elegido = i + 1; publicar(); return true; }
    void juntar (int i) { if (i <= 0 || i >= (int) trozos.size()) return; anotar(); trozos[(size_t) i - 1].fin = trozos[(size_t) i].fin; trozos.erase (trozos.begin() + i); corte = cMano; elegido = i - 1; publicar(); }
    void moverBorde (int i, double x) // el principio del trozo i, y con el el final del anterior si estaban pegados
    {
        if (i < 0 || i >= (int) trozos.size() || muestra == nullptr) return; auto& t = trozos[(size_t) i]; const bool pegado = i > 0 && std::abs (trozos[(size_t) i - 1].fin - t.ini) < 1; const double lo = i > 0 ? (pegado ? trozos[(size_t) i - 1].ini + 256 : trozos[(size_t) i - 1].fin) : 0, hi = t.fin - 256; if (hi <= lo) return; const double c = juce::jlimit (lo, hi, x); if (pegado) trozos[(size_t) i - 1].fin = c; t.ini = c; corte = cMano; publicar();
    }
    template <class F> void cambiarTrozo (int i, F f, bool anota = true) { if (i < 0 || i >= (int) trozos.size()) return; if (anota) anotar(); f (trozos[(size_t) i]); publicar(); }
    void ponerEstilo (int k) { const auto& e = estilos()[(size_t) k]; for (int g = 0; g < kGenerales; ++g) poner (g, e.v[g]); corte = e.corte; sensibilidad = e.sens; division = e.division; recortar(); orden = e.orden; }
    int notaDe (int i) const { return i >= 0 && i < (int) trozos.size() ? (trozos[(size_t) i].nota >= 0 ? trozos[(size_t) i].nota : kNotaTrozo + i) : -1; }
    // Las teclas tocan los trozos en fila: A S D F G H J K L, luego Q W E R... Cada trozo puede tener la suya
    static const char* fila() { return "ASDFGHJKLQWERTYUIOPZXCVBNM"; }
    int teclaDe (int i) const { if (i < 0 || i >= (int) trozos.size()) return 0; if (trozos[(size_t) i].tecla != 0) return trozos[(size_t) i].tecla; if (i >= 26) return 0; for (auto& t : trozos) if (t.tecla == fila()[i]) return 0; return fila()[i]; }
    int notaDeTecla (char c) const { for (int i = 0; i < (int) trozos.size(); ++i) if (teclaDe (i) == c) return notaDe (i); return -1; }
    int orden = oIgual; std::vector<olimpo::Nota> notasDe (int o, double& largo, int semilla = 1) const { if (muestra == nullptr) return {}; return escribir (*muestra, trozos, o, largo, semilla); }
    std::atomic<int> aprender { -1 }, aprendida { -1 }; // asignar tocando una nota
    std::array<std::atomic<float>, kVoces> cabezas; std::atomic<float> nivel { 0 }; std::atomic<double> tempoLibre { 120 }, tempoVisto { 120 }; std::array<std::atomic<float>, kMaxTrozos> luz {};

    //==== Sonido
    void prepareToPlay (double sr, int) override { taller.preparar (sr); for (auto& v : voces) v.preparar (taller); for (auto& c : cabezas) c = -1.f; s1[0] = s1[1] = s2[0] = s2[1] = 0; volumen.reset (sr, 0.02); volumen.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gen (gVol), -39.9f)); corteYa = gen (gFiltro); }
    void releaseResources() override {} void reset() override { for (auto& v : voces) v.parar(); s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals sin; b.clear(); const int n = b.getNumSamples(); if (n <= 0 || b.getNumChannels() < 2) return; { const juce::SpinLock::ScopedTryLockType l (cerrojo); if (l.isLocked()) usado = actual; } if (usado == nullptr) return; double bpm = tempoLibre; if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) if (const auto t = p->getBpm(); t && *t > 10) bpm = *t; tempoVisto = bpm;
        Giro g; g.tono = std::pow (2.0, gen (gTono) / 12.0); g.formante = std::pow (2.0, gen (gFormante) / 12.0); g.vinilo = si (gVinilo); g.largo = gen (gLargo) * 0.01 * (si (gTempo) && usado->m != nullptr ? usado->m->bpm / bpm : 1.0); auto *L = b.getWritePointer (0), *R = b.getWritePointer (1); int hecho = 0; auto hasta = [&] (int k) { if (k > hecho) for (auto& v : voces) if (v.viva) v.sumar (taller, g, L + hecho, R + hecho, k - hecho); hecho = juce::jmax (hecho, k); };
        for (const auto e : midi) { const auto m = e.getMessage(); hasta (juce::jlimit (0, n, e.samplePosition)); if (m.isNoteOn()) nota (m.getNoteNumber(), m.getFloatVelocity()); else if (m.isNoteOff()) { for (auto& v : voces) if (v.viva && v.abajo && v.nota == m.getNoteNumber()) v.soltar (gen (gFinal), taller.sr); } else if (m.isAllNotesOff() || m.isAllSoundOff()) for (auto& v : voces) if (v.viva) v.callar (m.isAllSoundOff() ? 3.f : gen (gFinal), taller.sr); } hasta (n); midi.clear();
        filtrar (L, R, n); volumen.setTargetValue (juce::Decibels::decibelsToGain (gen (gVol), -39.9f)); volumen.applyGain (b, n); nivel = juce::jmax (nivel.load(), b.getMagnitude (0, n)); for (int i = 0; i < kVoces; ++i) cabezas[(size_t) i] = voces[(size_t) i].viva && usado->m != nullptr ? (float) (voces[(size_t) i].donde / usado->m->n) : -1.f;
    }
    const juce::String getName() const override { return "Dioniso"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4; } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Dioniso"; } void changeProgramName (int, const juce::String&) override {} bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& d) override
    {
        juce::ValueTree v ("DionisoEstado"); v.setProperty ("corte", corte, nullptr); v.setProperty ("division", division, nullptr); v.setProperty ("partes", partes, nullptr); v.setProperty ("sensibilidad", sensibilidad, nullptr); v.setProperty ("elegido", elegido, nullptr); v.setProperty ("orden", orden, nullptr); v.appendChild (arbol.copyState(), nullptr);
        for (auto& t : trozos) { juce::ValueTree k ("Trozo"); k.setProperty ("ini", t.ini, nullptr); k.setProperty ("fin", t.fin, nullptr); k.setProperty ("tono", t.tono, nullptr); k.setProperty ("formante", t.formante, nullptr); k.setProperty ("largo", t.largo, nullptr); k.setProperty ("vol", t.vol, nullptr); k.setProperty ("pan", t.pan, nullptr); k.setProperty ("reves", t.reves, nullptr); k.setProperty ("nota", t.nota, nullptr); k.setProperty ("tecla", t.tecla, nullptr); v.appendChild (k, nullptr); }
        if (muestra != nullptr)
        {
            auto& m = *muestra; if (m.guardada.isEmpty()) { juce::AudioBuffer<float> b (2, m.n); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, m.canal (c), m.n); if (const float p = b.getMagnitude (0, m.n); p > 0.9999f) b.applyGain (0.9999f / p); auto o = std::make_unique<juce::MemoryOutputStream> (m.guardada, false); std::unique_ptr<juce::AudioFormatWriter> w (juce::FlacAudioFormat().createWriterFor (o.get(), m.sr, 2, 24, {}, 5)); if (w != nullptr) { o.release(); w->writeFromAudioSampleBuffer (b, 0, m.n); } }
            juce::ValueTree k ("Audio"); k.setProperty ("nombre", m.nombre, nullptr); k.setProperty ("bpm", m.bpm, nullptr); k.setProperty ("flac", m.guardada, nullptr); v.appendChild (k, nullptr);
        }
        juce::MemoryOutputStream o (d, false); v.writeToStream (o);
    }
    void setStateInformation (const void* datos, int n) override
    {
        const auto v = juce::ValueTree::readFromData (datos, (size_t) juce::jmax (0, n)); if (! v.hasType ("DionisoEstado")) return; if (const auto a = v.getChildWithName ("Dioniso"); a.isValid()) arbol.replaceState (a.createCopy()); corte = juce::jlimit (0, (int) kCortes - 1, (int) v["corte"]); division = juce::jlimit (0, (int) divisiones().size() - 1, (int) v["division"]); partes = juce::jlimit (1, kMaxTrozos, (int) v["partes"]); sensibilidad = juce::jlimit (0.f, 100.f, (float) v["sensibilidad"]); elegido = v["elegido"]; orden = juce::jlimit (0, (int) kOrdenes - 1, (int) v["orden"]);
        MuestraPtr nueva; if (const auto k = v.getChildWithName ("Audio"); k.isValid()) if (auto* b = k["flac"].getBinaryData())
        {
            std::unique_ptr<juce::AudioFormatReader> r (juce::FlacAudioFormat().createReaderFor (new juce::MemoryInputStream (*b, false), true)); if (r != nullptr && r->lengthInSamples >= 256 && r->sampleRate >= 1000 && r->lengthInSamples < (juce::int64) (r->sampleRate * 400)) { juce::AudioBuffer<float> x (2, (int) r->lengthInSamples); if (r->read (&x, 0, x.getNumSamples(), 0, true, true)) { auto m = std::make_shared<Muestra>(); m->poner (x, r->sampleRate); m->nombre = k["nombre"].toString(); analizar (*m); m->bpm = juce::jlimit (20.0, 400.0, (double) k.getProperty ("bpm", 120)); m->guardada = *b; nueva = m; } }
        }
        muestra = nueva; trozos.clear(); if (muestra != nullptr) for (const auto& k : v) if (k.hasType ("Trozo") && (int) trozos.size() < kMaxTrozos) { Trozo t; t.ini = juce::jlimit (0.0, (double) muestra->n, (double) k["ini"]); t.fin = juce::jlimit (0.0, (double) muestra->n, (double) k["fin"]); auto num = [&] (const char* i, float lo, float hi, float def) { const auto x = (float) k.getProperty (i, def); return std::isfinite (x) ? juce::jlimit (lo, hi, x) : def; }; t.tono = num ("tono", -24, 24, 0); t.formante = num ("formante", -12, 12, 0); t.largo = num ("largo", 25, 400, 100); t.vol = num ("vol", -40, 12, 0); t.pan = num ("pan", -100, 100, 0); t.reves = k["reves"]; t.nota = juce::jlimit (-1, 127, (int) k["nota"]); t.tecla = k["tecla"]; if (t.fin - t.ini >= 32) trozos.push_back (t); }
        if (muestra != nullptr && trozos.empty()) { Trozo t; t.fin = muestra->n; trozos.push_back (t); } atras.clear(); publicar();
    }
    juce::AudioProcessorValueTreeState arbol;
private:
    void nota (int k, float vel)
    {
        if (aprender.load() >= 0) { aprendida = k; return; } if (usado == nullptr || usado->m == nullptr || usado->t.empty()) return; const bool mel = si (gMelodia); const int i = mel ? juce::jlimit (0, (int) usado->t.size() - 1, cual.load()) : usado->deNota (k); if (i < 0) return; const auto& t = usado->t[(size_t) i]; const int modo = (int) gen (gModo); if (si (gUno)) for (auto& v : voces) if (v.viva) v.callar (4.f, taller.sr);
        Voz* v = nullptr; for (auto& x : voces) if (! x.viva) { v = &x; break; } if (v == nullptr) { v = &voces[0]; for (auto& x : voces) if (x.orden < v->orden) v = &x; } v->orden = ++cuenta; v->empezar (usado->m, t, modo == mContinuar && ! t.reves ? usado->m->n : t.fin, modo, k, i, vel * vel * 0.6f + vel * 0.4f, mel ? k - kNotaMelodia : 0, gen (gAtaque), taller.sr); luz[(size_t) i] = 1.f;
    }
    void filtrar (float* L, float* R, int n) // un solo mando: graves a un lado, agudos al otro
    {
        const float meta = gen (gFiltro); if (std::abs (meta) < 0.5f && std::abs (corteYa) < 0.5f) { corteYa = 0; return; }
        for (int i = 0; i < n;)
        {
            const int k = juce::jmin (n - i, 32); corteYa += (meta - corteYa) * (float) (1 - std::exp (-k / (0.02 * taller.sr))); const double x = std::abs (corteYa) * 0.01, hz = juce::jmin (taller.sr * 0.45, corteYa < 0 ? 20000 * std::pow (0.008, x) : 20 * std::pow (300.0, x)), g = std::tan (kPi * hz / taller.sr), q = 1.1, a1 = 1 / (1 + g * (g + q)); const float mezcla = juce::jmin (1.f, std::abs (corteYa) * 0.2f);
            for (int c = 0; c < 2; ++c) { auto* y = (c == 0 ? L : R) + i; for (int j = 0; j < k; ++j) { const double v3 = y[j] - s2[c], v1 = a1 * s1[c] + a1 * g * v3, v2 = s2[c] + g * v1; s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c]; const double f = corteYa < 0 ? v2 : y[j] - q * v1 - v2; y[j] += mezcla * ((float) f - y[j]); } } i += k;
        }
    }
    std::array<std::atomic<float>*, kGenerales> crudo {}; Taller taller; std::array<Voz, kVoces> voces; JuegoPtr actual, usado; std::vector<JuegoPtr> guardados; std::vector<MuestraPtr> vistas; juce::SpinLock cerrojo; std::vector<std::vector<Trozo>> atras; std::atomic<int> cual { 0 }; juce::uint32 cuenta = 0; double s1[2] {}, s2[2] {}; float corteYa = 0; juce::SmoothedValue<float> volumen;
};
}
