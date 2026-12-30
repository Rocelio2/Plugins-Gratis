#pragma once
#include "Presets.h"

namespace hefesto
{
inline juce::String nombreTipo (int t)
{
    static const char* n[kTipos] { "Kick", "Caja", "Clap", "Hat cerrado", "Hat abierto", "Tom", "Subida", "Subida invertida", "Sample" };
    return tx (n[juce::jlimit (0, (int) kTipos - 1, t)]);
}
inline juce::String textoAjuste (int a, float v)
{
    using S = juce::String;
    switch (a)
    {
        case aTipo: return nombreTipo ((int) v);
        case aTono: return (v > 0.04f ? "+" : "") + S (v, 1) + " st";
        case aCaida: return v < 1.f ? S (juce::roundToInt (v * 1000)) + " ms" : S (v, 2) + " s";
        case aCaeArm: case aCaeRuido: case aCaeCola: return v < 1.f ? S (juce::roundToInt (v * 1000)) + " ms" : S (v, 2) + " s";
        case aGraveRuido: case aBrilloCola: case aEqHz: return v < 1000 ? S (juce::roundToInt (v)) + " Hz" : S (v / 1000, 1) + " kHz";
        case aArm2: case aArm3: return "x" + S (v, 2); case aGolpes: return S (juce::roundToInt (v)); case aPulso: return S (v, 1); case aOctava: return (v > 0.5f ? "+" : "") + S (juce::roundToInt (v)); case aEq: return S (v, 1) + " dB"; case aDetalle: return v > 0.5f ? tx ("Sí") : S ("No");
        case aTGolpe2: case aEntre: case aLargoClic: case aSube: case aTiempoGolpe: case aAguante: return S (juce::roundToInt (v)) + " ms";
        case aBrillo: return v < 1000 ? S (juce::roundToInt (v)) + " Hz" : S (v / 1000, 1) + " kHz";
        case aClicTono: return v < 1000 ? S (juce::roundToInt (v)) + " Hz" : S (v / 1000, 1) + " kHz"; case aSinGrave: return v < 21 ? S ("Nada") : S (juce::roundToInt (v)) + " Hz";
        case aVol: case aNivel: return v < -39.8f ? S ("Mudo") : S (v, 1) + " dB";
        case aPan: return std::abs (v) < 0.5f ? S ("Centro") : S (juce::roundToInt (std::abs (v))) + (v < 0 ? " I" : " D");
        case aLargo: { static const char* n[] { "1/2 compás", "1 compás", "2 compases", "4 compases", "8 compases" }; return tx (n[juce::jlimit (0, 4, (int) v)]); }
        default: return S (juce::roundToInt (v)) + " %";
    }
}
inline juce::String textoGeneral (int a, float v)
{
    using S = juce::String;
    switch (a)
    {
        case gTempo: return S (v, 1) + " BPM";
        case gCorte: return v > 1450.f ? S ("Natural") : S (juce::roundToInt (v)) + " ms";
        case gModo: return v < 0.5f ? S ("Suena siempre") : S ("Con notas");
        case gVol: return S (v, 1) + " dB";
        default: return S (juce::roundToInt (v)) + " %";
    }
}

class Procesador : public juce::AudioProcessor
{
public:
    Procesador() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)), arbol (*this, nullptr, "Hefesto", crear())
    {
        for (int p = 0; p < kPads; ++p) for (int a = 0; a < kAjustes; ++a) crudo[(size_t) p][(size_t) a] = arbol.getRawParameterValue (id (p, a));
        for (int g = 0; g < kGenerales; ++g) general[(size_t) g] = arbol.getRawParameterValue (kGen[g].id);
        for (auto& l : largos) l = 16;
        ponerKit (0);
    }
    static juce::String id (int pad, int a) { return "p" + juce::String (pad + 1) + kDefs[a].id; }
    static juce::AudioProcessorValueTreeState::ParameterLayout crear()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        auto uno = [] (const juce::String& clave, const juce::String& nombre, const Def& d, bool entero, std::function<juce::String (float)> texto)
        {
            juce::NormalisableRange<float> r (d.min, d.max, entero ? 1.f : 0.f);
            if (d.centro != 0) r.setSkewForCentre (d.centro);
            return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID (clave, 1), nombre, r, d.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([texto] (float v, int) { return texto (v); }));
        };
        for (int p = 0; p < kPads; ++p) for (int a = 0; a < kAjustes; ++a)
            l.add (uno (id (p, a), juce::String (p + 1) + " " + tx (kDefs[a].nombre), kDefs[a], a == aTipo || a == aLargo || a == aDetalle || a == aOctava || a == aGolpes, [a] (float v) { return textoAjuste (a, v); }));
        for (int g = 0; g < kGenerales; ++g) l.add (uno (kGen[g].id, tx (kGen[g].nombre), kGen[g], g == gModo, [g] (float v) { return textoGeneral (g, v); }));
        return l;
    }

    float valor (int pad, int a) const { return crudo[(size_t) pad][(size_t) a]->load(); }
    float gen (int g) const { return general[(size_t) g]->load(); }
    void poner (const juce::String& clave, float v)
    {
        if (auto* p = arbol.getParameter (clave)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
    }
    void ponerSonido (int pad, const Sonido& s)
    {
        poner (id (pad, aTipo), (float) s.tipo);
        for (int i = 0; i < 13; ++i) poner (id (pad, i + 1), s.v[i]); for (int i = 0; i < 5; ++i) poner (id (pad, aCuerpo + i), s.x[i]); for (int i = 0; i < kDetalles; ++i) poner (id (pad, aDetalle + i), s.detalle (i));
        const juce::ScopedLock l (nombresLock); nombres[(size_t) pad] = nombreSonido (s);
    }
    void ponerSonido (int pad, const juce::String& nombre) { for (auto& s : sonidos()) if (nombreSonido (s) == nombre || claveSonido (s) == nombre) { ponerSonido (pad, s); return; } }
    void ponerKit (int k, bool conRitmo = true)
    {
        const auto& kit = kits()[(size_t) k];
        for (int p = 0; p < kPads; ++p) ponerSonido (p, juce::String::fromUTF8 (kit.pads[p]));
        if (! conRitmo) return;
        poner ("tempo", kit.tempo); poner ("swing", kit.swing);
        const int q = patron; int largo = 16; for (auto* s : kit.pasos) if (std::strlen (s) > 16) largo = kPasos; largos[(size_t) q] = largo;
        for (int p = 0; p < kPads; ++p) for (int i = 0; i < kPasos; ++i)
        {
            const int n = (int) std::strlen (kit.pasos[p]), j = n > 0 && i < largo ? i % n : kPasos; const char c = j < n ? kit.pasos[p][j] : '.'; // los de un compas se repiten en un patron de dos
            pasos[(size_t) q][(size_t) p][(size_t) i] = (juce::uint8) (c == 'x' ? 110 : c == 'o' ? 60 : 0);
        }
    }
    void ponerTransicion (int t)
    {
        const auto& x = transiciones()[(size_t) t]; const auto q = (size_t) patron.load(); int largo = 16; for (auto* s : x.pasos) if (std::strlen (s) > 16) largo = kPasos; largos[q] = largo;
        ponerSonido (kPads - 1, juce::String::fromUTF8 (x.sonido)); if (esBarrido ((int) valor (kPads - 1, aTipo))) poner (id (kPads - 1, aLargo), largo > 16 ? 2.f : 1.f); // la subida dura lo mismo que el patron
        for (int p = 0; p < kPads; ++p) for (int i = 0; i < kPasos; ++i)
        {
            const char* s = p < kPads - 1 ? x.pasos[p] : "x"; const int n = (int) std::strlen (s), j = p == kPads - 1 ? i : n > 0 ? i % n : 0; const char c = i < largo && j < n ? s[j] : '.';
            pasos[q][(size_t) p][(size_t) i] = (juce::uint8) (c == 'x' ? 110 : c == 'o' ? 60 : c >= '1' && c <= '9' ? 15 + 11 * (c - '0') : 0);
        }
    }
    juce::String nombre (int pad) const { const juce::ScopedLock l (nombresLock); return nombres[(size_t) pad]; }

    bool cargarSample (int pad, const juce::File& f)
    {
        juce::AudioFormatManager m; m.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f));
        if (r == nullptr || r->lengthInSamples < 2 || r->sampleRate < 1000) return false;
        auto s = std::make_shared<Muestra>();
        const int n = (int) juce::jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * 10));
        s->audio.setSize (juce::jlimit (1, 2, (int) r->numChannels), n); s->sr = r->sampleRate; s->nombre = f.getFileNameWithoutExtension();
        if (! r->read (&s->audio, 0, n, 0, true, true)) return false;
        cambiarMuestra (pad, s);
        poner (id (pad, aTipo), (float) tSample); poner (id (pad, aCaida), juce::jmin (4.f, (float) (n / s->sr))); poner (id (pad, aBrillo), 16000.f); poner (id (pad, aSinGrave), 20.f); poner (id (pad, aTono), 0.f);
        const juce::ScopedLock l (nombresLock); nombres[(size_t) pad] = s->nombre;
        return true;
    }
    void cambiarMuestra (int pad, std::shared_ptr<Muestra> s)
    {
        guardadas.add (new std::shared_ptr<Muestra> (s)); // el hilo de audio nunca es el ultimo en soltarla
        const juce::SpinLock::ScopedLockType l (muestrasLock); muestras[(size_t) pad] = std::move (s);
    }
    // Mueve un poco los mandos del sonido, al azar: sale uno nuevo de la misma familia
    void variar (int pad)
    {
        auto& r = juce::Random::getSystemRandom(); for (int a : { aTono, aCaida, aGolpe, aTiempoGolpe, aAtaque, aRuido, aBrillo, aSat, aCuerpo, aAguante, aClicTono, aMadera }) if (auto* p = arbol.getParameter (id (pad, a))) { const float v = p->getValue() + (r.nextFloat() - 0.5f) * (a == aTono ? 0.14f : 0.28f); p->beginChangeGesture(); p->setValueNotifyingHost (juce::jlimit (0.f, 1.f, v)); p->endChangeGesture(); }
        const juce::ScopedLock l (nombresLock); auto& n = nombres[(size_t) pad]; if (! n.endsWith (" variado")) n << " variado";
    }
    void escuchar (int cual) { oirSonido = cual; } // suena uno de la lista sin tocar los que hay puestos
    void probar (int pad) { prueba[(size_t) pad].store (true); }

    void prepareToPlay (double sr, int bloque) override { motor.preparar (sr, bloque); propio = 0; notaPatron = -1; }
    void releaseResources() override {}
    void reset() override { motor.parar(); }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals sinDenormales;
        b.clear();
        const int total = b.getNumSamples();
        for (int desde = 0; desde < total;) // por si llega un bloque mayor de lo avisado
        {
            const int n = juce::jmin (total - desde, motor.envio.getNumSamples());
            if (n <= 0) break;
            trozo (b, midi, desde, n, total); desde += n;
        }
        const float g = juce::Decibels::decibelsToGain (gen (gVol));
        for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); for (int i = 0; i < total; ++i) { const float y = x[i] * g, a = std::abs (y); x[i] = a < 0.8f ? y : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.f), y); } }
        midi.clear();
    }

    const juce::String getName() const override { return "Hefesto"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Hefesto"; } void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& d) override
    {
        juce::ValueTree v ("HefestoEstado"); v.setProperty ("patron", patron.load(), nullptr);
        v.appendChild (arbol.copyState(), nullptr);
        for (int q = 0; q < kPatrones; ++q)
        {
            juce::ValueTree t ("Patron"); t.setProperty ("largo", largos[(size_t) q].load(), nullptr);
            for (int p = 0; p < kPads; ++p) { juce::String s; for (auto& x : pasos[(size_t) q][(size_t) p]) s << juce::String::toHexString ((int) x.load()).paddedLeft ('0', 2); t.setProperty ("s" + juce::String (p), s, nullptr); }
            v.appendChild (t, nullptr);
        }
        for (int p = 0; p < kPads; ++p)
        {
            juce::ValueTree t ("Sonido"); t.setProperty ("nombre", nombre (p), nullptr);
            std::shared_ptr<Muestra> m; { const juce::SpinLock::ScopedLockType l (muestrasLock); m = muestras[(size_t) p]; }
            if (m != nullptr)
            {
                juce::MemoryOutputStream o; const int nc = m->audio.getNumChannels(), n = m->audio.getNumSamples();
                for (int i = 0; i < n; ++i) for (int c = 0; c < nc; ++c) o.writeShort ((short) juce::roundToInt (juce::jlimit (-1.f, 1.f, m->audio.getSample (c, i)) * 32767.f));
                t.setProperty ("sr", m->sr, nullptr); t.setProperty ("canales", nc, nullptr); t.setProperty ("nombreSample", m->nombre, nullptr); t.setProperty ("audio", o.getMemoryBlock(), nullptr);
            }
            v.appendChild (t, nullptr);
        }
        juce::MemoryOutputStream o (d, false); v.writeToStream (o);
    }
    void setStateInformation (const void* datos, int n) override
    {
        const auto v = juce::ValueTree::readFromData (datos, (size_t) n);
        if (! v.hasType ("HefestoEstado")) return;
        if (const auto a = v.getChildWithName ("Hefesto"); a.isValid())
        {
            auto c = a.createCopy(); for (int p = 0; p < kPads; ++p) for (int i = aCuerpo; i < kAjustes; ++i) if (! c.getChildWithProperty ("id", id (p, i)).isValid()) { juce::ValueTree x ("PARAM"); x.setProperty ("id", id (p, i), nullptr); x.setProperty ("value", kDefs[i].def, nullptr); c.appendChild (x, nullptr); } // guardado antes de que existieran
            arbol.replaceState (c);
        }
        patron = juce::jlimit (0, kPatrones - 1, (int) v["patron"]);
        int q = 0, s = 0;
        for (const auto& t : v)
        {
            if (t.hasType ("Patron") && q < kPatrones)
            {
                largos[(size_t) q] = (int) t["largo"] == 32 ? 32 : 16;
                for (int p = 0; p < kPads; ++p) { const auto x = t["s" + juce::String (p)].toString(); for (int i = 0; i < kPasos; ++i) pasos[(size_t) q][(size_t) p][(size_t) i] = (juce::uint8) juce::jlimit (0, 127, x.substring (i * 2, i * 2 + 2).getHexValue32()); }
                ++q;
            }
            else if (t.hasType ("Sonido") && s < kPads)
            {
                { const juce::ScopedLock l (nombresLock); nombres[(size_t) s] = t["nombre"].toString(); }
                std::shared_ptr<Muestra> m;
                if (auto* b = t["audio"].getBinaryData())
                {
                    const int nc = juce::jlimit (1, 2, (int) t["canales"]), largo = (int) (b->getSize() / 2) / nc;
                    if (largo > 1 && (double) t["sr"] > 1000)
                    {
                        m = std::make_shared<Muestra>(); m->sr = t["sr"]; m->nombre = t["nombreSample"].toString(); m->audio.setSize (nc, largo);
                        juce::MemoryInputStream in (*b, false);
                        for (int i = 0; i < largo; ++i) for (int c = 0; c < nc; ++c) m->audio.setSample (c, i, (float) in.readShort() / 32767.f);
                    }
                }
                cambiarMuestra (s++, m);
            }
        }
    }

    juce::AudioProcessorValueTreeState arbol;
    std::array<Patron, kPatrones> pasos {}; std::array<std::atomic<int>, kPatrones> largos;
    std::atomic<int> patron { 0 }, pasoActual { -1 }, patronSonando { 0 };
    std::atomic<bool> tocando { false }, dawTocando { false };
    Motor motor;

private:
    struct Golpe { int en, pad; float vel; };
    void trozo (juce::AudioBuffer<float>& b, const juce::MidiBuffer& midi, int desde, int n, int)
    {
        std::array<Golpe, 128> golpes; int cuantos = 0;
        auto anadir = [&] (int en, int pad, float vel) { if (cuantos < 128) golpes[(size_t) cuantos++] = { juce::jlimit (0, n - 1, en), pad, vel }; };
        for (const auto m : midi)
        {
            if (m.samplePosition < desde || m.samplePosition >= desde + n) continue;
            const auto e = m.getMessage(); const int nota = e.getNoteNumber();
            if (e.isNoteOn() && nota >= kNotaPad && nota < kNotaPad + kPads) anadir (m.samplePosition - desde, nota - kNotaPad, e.getFloatVelocity());
            if (e.isNoteOn() && nota >= kNotaPatron && nota < kNotaPatron + kPatrones) { notaPatron = nota - kNotaPatron; desdeNota = m.samplePosition - desde; }
            if ((e.isNoteOff() && nota == kNotaPatron + notaPatron) || e.isAllNotesOff() || e.isAllSoundOff()) hastaNota = m.samplePosition - desde;
        }
        for (int p = 0; p < kPads; ++p) if (prueba[(size_t) p].exchange (false)) anadir (0, p, 0.9f);

        double bpm = gen (gTempo), ppq = propio; bool corre = tocando.load(); bool daw = false;
        if (auto* ph = getPlayHead()) if (const auto pos = ph->getPosition())
        {
            if (const auto t = pos->getBpm(); t && *t > 10) bpm = *t;
            if (pos->getIsPlaying() && pos->getPpqPosition()) { corre = daw = true; ppq = *pos->getPpqPosition() + desde * bpm / 60.0 / motor.sr; }
        }
        dawTocando = daw;
        const double porMuestra = bpm / 60.0 / motor.sr;
        const bool conNotas = daw && gen (gModo) > 0.5f; const int q = conNotas ? notaPatron : patron.load();
        if (corre && q >= 0)
        {
            const double fin = ppq + n * porMuestra, abre = std::abs (ppq - esperado) < 0.002 ? esperado : ppq, retraso = 0.25 * 0.5 * gen (gSwing) * 0.01; const int largo = largos[(size_t) q];
            for (auto k = (juce::int64) std::floor (ppq * 4) - 1; k <= (juce::int64) std::floor (fin * 4) + 1; ++k)
            {
                const double t = k * 0.25 + (k & 1 ? retraso : 0.0);
                if (t < abre - 1e-9 || t >= fin - 1e-9) continue;
                const int en = juce::jlimit (0, n - 1, (int) ((t - ppq) / porMuestra + 0.5)), i = (int) (((k % largo) + largo) % largo);
                if (conNotas && (en < desdeNota || (hastaNota >= 0 && en >= hastaNota && hastaNota > desdeNota))) continue;
                pasoActual = i; patronSonando = q;
                for (int p = 0; p < kPads; ++p) if (const int vel = pasos[(size_t) q][(size_t) p][(size_t) i]) anadir (en, p, (float) vel / 127.f);
            }
        }
        else pasoActual = -1;
        esperado = corre ? ppq + n * porMuestra : -1.0;
        if (corre && ! daw) propio += n * porMuestra; else propio = 0;
        if (hastaNota >= desdeNota && hastaNota >= 0) notaPatron = -1;
        desdeNota = 0; hastaNota = -1;

        std::sort (golpes.begin(), golpes.begin() + cuantos, [] (const Golpe& x, const Golpe& y) { return x.en < y.en; });
        for (int p = 0; p < kPads; ++p) motor.nivel[(size_t) p] = juce::Decibels::decibelsToGain (valor (p, aNivel), -39.9f);
        int hecho = 0; const float corte = gen (gCorte), sala = gen (gReverb);
        if (const int i = oirSonido.exchange (-1); i >= 0 && i < (int) sonidos().size()) { const auto& x = sonidos()[(size_t) i]; std::array<float, kAjustes> a {}; a[aTipo] = (float) x.tipo; for (size_t k = 0; k < 13; ++k) a[k + 1] = x.v[k]; for (size_t k = 0; k < 5; ++k) a[(size_t) aCuerpo + k] = x.x[k]; for (int k = 0; k < kDetalles; ++k) a[(size_t) (aDetalle + k)] = x.detalle (k); motor.tocar (kPads, a, 0.9f, bpm, corte, nullptr); }
        for (int g = 0; g <= cuantos; ++g)
        {
            const int hasta = g < cuantos ? golpes[(size_t) g].en : n;
            if (hasta > hecho) { motor.render (b.getWritePointer (0, desde + hecho), b.getWritePointer (1, desde + hecho), hasta - hecho, sala, corte); hecho = hasta; }
            if (g == cuantos) break;
            const auto& x = golpes[(size_t) g]; std::array<float, kAjustes> a;
            for (int i = 0; i < kAjustes; ++i) a[(size_t) i] = valor (x.pad, i);
            std::shared_ptr<Muestra> m; { const juce::SpinLock::ScopedTryLockType l (muestrasLock); if (l.isLocked()) m = muestras[(size_t) x.pad]; }
            motor.tocar (x.pad, a, x.vel, bpm, corte, std::move (m));
        }
    }

    std::array<std::array<std::atomic<float>*, kAjustes>, kPads> crudo; std::array<std::atomic<float>*, kGenerales> general;
    std::array<juce::String, kPads> nombres; juce::CriticalSection nombresLock;
    std::array<std::shared_ptr<Muestra>, kPads> muestras; mutable juce::SpinLock muestrasLock; juce::OwnedArray<std::shared_ptr<Muestra>> guardadas;
    std::array<std::atomic<bool>, kPads> prueba {}; std::atomic<int> oirSonido { -1 };
    double propio = 0, esperado = -1; int notaPatron = -1, desdeNota = 0, hastaNota = -1;
};
}
