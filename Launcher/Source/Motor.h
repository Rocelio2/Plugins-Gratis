#pragma once
#include "Modelo.h"
#include "Captura.h"

namespace olimpo
{
// Copia de la cancion que usa el sonido. La ventana hace una nueva en cada cambio y el sonido la recoge entera
struct Plan
{
    struct Ev { double inicio, fin; int tono; float vel; };
    struct Onda { double inicio, fin; AudioPtr audio; float ganancia; double salto; };
    struct Capa { UnidadPtr u; int bajo, alto, sube; };
    struct Via
    {
        PistaPtr pista; std::shared_ptr<Mandos> mandos; std::vector<Capa> capas; std::vector<UnidadPtr> efectos;
        std::vector<Ev> notas; std::vector<Onda> ondas; AudioPtr congelada; int latencia = 0, estado = -1;
    };
    std::vector<Via> vias; std::vector<UnidadPtr> master; double tempo = 120; bool bucle = false; double desde = 0, hasta = 16; int latencia = 0;
};

// Lo que cada pista recuerda entre bloques. Vive mientras viva la pista
struct Memoria
{
    juce::Uuid id; struct Sonando { int tono; double fin; }; std::array<Sonando, 128> notas {}; int cuantas = 0;
    juce::AudioBuffer<float> linea { 2, 65536 }; int escribe = 0;
};

// Sonido propio y sencillo para escuchar escalas y acordes aunque no haya ningun instrumento
struct Previa
{
    struct Orden { int tono; float vel; double espera, largo; }; struct Voz { bool on = false; double fase = 0, hz = 0, t = 0, espera = 0, largo = 0; float vel = 0; };
    std::array<Voz, 32> voces {}; juce::AbstractFifo cola { 128 }; std::array<Orden, 128> ordenes {}; std::atomic<bool> callar { false };
    void tocar (int tono, double espera, double largo, float vel = 0.7f) { int a, na, b, nb; cola.prepareToWrite (1, a, na, b, nb); if (na > 0) { ordenes[(size_t) a] = { tono, vel, espera, largo }; cola.finishedWrite (1); } }
    void render (juce::AudioBuffer<float>& s, double sr)
    {
        if (callar.exchange (false)) for (auto& v : voces) if (v.on) { if (v.espera > 0) v.on = false; else v.largo = juce::jmin (v.largo, v.t); }
        int a, na, b, nb; cola.prepareToRead (cola.getNumReady(), a, na, b, nb);
        for (int i = 0; i < na + nb; ++i) { const auto& o = ordenes[(size_t) (i < na ? a + i : b + i - na)]; for (auto& v : voces) if (! v.on) { v = {}; v.on = true; v.hz = juce::MidiMessage::getMidiNoteInHertz (o.tono); v.espera = o.espera; v.largo = o.largo; v.vel = o.vel; break; } }
        cola.finishedRead (na + nb);
        for (auto& v : voces) if (v.on) for (int i = 0; i < s.getNumSamples(); ++i)
        {
            if (v.espera > 0) { v.espera -= 1.0 / sr; continue; }
            const double e = juce::jmin (1.0, v.t / 0.004) * std::exp (-v.t * 1.6) * (v.t > v.largo ? std::exp (-(v.t - v.largo) * 18.0) : 1.0); if (v.t > 0.05 && e < 1.0e-4) { v.on = false; break; }
            v.fase += v.hz / sr; v.fase -= std::floor (v.fase); const double w = v.fase * juce::MathConstants<double>::twoPi; v.t += 1.0 / sr;
            const float x = (float) ((std::sin (w) + 0.35 * std::sin (2 * w) * std::exp (-v.t * 4) + 0.18 * std::sin (3 * w) * std::exp (-v.t * 7)) * e) * v.vel * 0.13f; for (int c = 0; c < s.getNumChannels(); ++c) s.addSample (c, i, x);
        }
    }
};

class Motor : private juce::AudioPlayHead
{
public:
    static constexpr double kNada = -1.0e9;
    // Grabar con microfono: se escribe tal como entra, sin efectos. micPista: la pista que lo lleva
    Captura mic; std::atomic<Pista*> micPista { nullptr }; std::atomic<bool> escuchar { false }, metronomo { false }, tomando { false }, cortada { false }; std::atomic<double> grabaDesde { kNada }, tomaInicio { kNada }, tomaRetraso { 0 }; std::atomic<juce::int64> tomadas { 0 };
    void ponerEscritor (juce::AudioFormatWriter::ThreadedWriter* w) { const juce::SpinLock::ScopedLockType l (cerrojoToma); escritor = w; }
    std::atomic<bool> tocando { false }, grabando { false }, sigueDaw { false }; std::atomic<double> posicion { 0 }, saltar { kNada };
    std::atomic<int> armada { -1 }; std::atomic<float> volumen { 0.f }, picoI { 0 }, picoD { 0 }; std::atomic<bool> pausa { false };
    juce::MidiMessageCollector teclado; Previa previa; std::atomic<double> bpmDaw { 0 };
    struct Grabada { int tono; float vel; double beat; bool on; };

    void preparar (double s, int n)
    {
        sr = s; bloque = juce::jmax (16, n); teclado.reset (s); suma.setSize (2, bloque); via.setSize (2, bloque); capa.setSize (2, bloque); entrada.setSize (2, bloque); if (tomando.load()) cortada = true; eventos.ensureSize (8192); parte.ensureSize (8192); vivo.ensureSize (8192);
    }
    double frecuencia() const { return sr; } int tamano() const { return bloque; }

    void prepararUnidad (Unidad& u, bool offline = false)
    {
        if (u.p == nullptr) return;
        u.p->setPlayHead (this); u.p->setNonRealtime (offline);
        u.p->setRateAndBufferSizeDetails (sr, bloque); u.p->prepareToPlay (sr, bloque);
    }

    // Desde la ventana, tras cualquier cambio en la cancion
    void publicar (const Cancion& c)
    {
        auto p = std::make_shared<Plan>(); p->tempo = c.tempo; p->bucle = c.bucle && c.bucleHasta > c.bucleDesde + 0.24; p->desde = c.bucleDesde; p->hasta = c.bucleHasta;
        std::vector<std::shared_ptr<Memoria>> m;
        for (auto& t : c.pistas)
        {
            Plan::Via v; v.pista = t; v.mandos = t->mandos; v.congelada = t->congelada; v.estado = (int) m.size();
            if (v.congelada == nullptr)
            {
                int l = 0; for (auto& u : t->instrumentos) if (! u->falta()) { v.capas.push_back ({ u, u->bajo, u->alto, u->sube }); l = juce::jmax (l, u->p->getLatencySamples()); }
                for (auto& u : t->efectos) if (! u->falta()) { v.efectos.push_back (u); l += u->p->getLatencySamples(); }
                v.latencia = l;
                for (auto& k : t->clips)
                {
                    if (k.audio != nullptr) v.ondas.push_back ({ k.inicio, k.inicio + k.largo, k.audio, k.ganancia, k.salto });
                    for (auto& n : k.notas) if (n.inicio >= 0 && n.inicio < k.largo) v.notas.push_back ({ k.inicio + n.inicio, k.inicio + juce::jmin (k.largo, n.inicio + n.largo), n.tono, n.vel });
                }
                std::sort (v.notas.begin(), v.notas.end(), [] (auto& a, auto& b) { return a.inicio < b.inicio; });
            }
            p->latencia = juce::jmax (p->latencia, v.latencia);
            std::shared_ptr<Memoria> x; for (auto& q : memorias) if (q->id == t->id) x = q;
            if (x == nullptr) { x = std::make_shared<Memoria>(); x->id = t->id; x->linea.clear(); }
            m.push_back (x); p->vias.push_back (std::move (v));
        }
        for (auto& u : c.master) if (! u->falta()) p->master.push_back (u);
        memorias = m; auto paquete = std::make_shared<Paquete>(); paquete->plan = p; paquete->memorias = m;
        guardados.push_back (paquete);
        { const juce::SpinLock::ScopedLockType l (cerrojo); actual = paquete; }
        // Los planes viejos se sueltan aqui, nunca en el hilo de audio
        guardados.erase (std::remove_if (guardados.begin(), guardados.end(), [&] (auto& g) { return g != paquete && g.use_count() == 1; }), guardados.end());
    }
    int latencia() const { const juce::SpinLock::ScopedLockType l (cerrojo); return actual ? actual->plan->latencia : 0; }

    void procesar (juce::AudioBuffer<float>& salida, const juce::MidiBuffer& midi, juce::AudioPlayHead* daw)
    {
        salida.clear(); if (pausa.load()) { ocupado = false; return; }
        ocupado = true; if (pausa.load()) { ocupado = false; return; }
        std::shared_ptr<Paquete> x; { const juce::SpinLock::ScopedLockType l (cerrojo); x = actual; }
        const int total = salida.getNumSamples();
        for (int desde = 0; x != nullptr && desde < total;)
        {
            const int n = juce::jmin (bloque, total - desde); vivo.clear();
            for (const auto m : midi) if (m.samplePosition >= desde && m.samplePosition < desde + n) vivo.addEvent (m.getMessage(), m.samplePosition - desde);
            { tecladoTemp.clear(); teclado.removeNextBlockOfMessages (tecladoTemp, n); vivo.addEvents (tecladoTemp, 0, n, 0); }
            mic.leer (entrada, n, sr); enEntrada = desde; trozo (*x->plan, x->memorias, salida, desde, n, daw, true); desde += n;
        }
        previa.render (salida, sr); ocupado = false;
    }

    // Suena la cancion sin esperar al reloj, para exportar o congelar. Fuera del hilo de audio y con "pausa" puesta.
    // via < 0: todo. via >= 0: solo esa pista, sin su volumen ni el master
    bool renderizar (const Cancion& c, int cual, double desdeBeat, double hastaBeat, double cola, juce::AudioBuffer<float>& salida, std::function<bool (float)> avance)
    {
        publicar (c); std::shared_ptr<Paquete> x; { const juce::SpinLock::ScopedLockType l (cerrojo); x = actual; }
        const double bpm = c.tempo; const auto cuerpo = (juce::int64) ((hastaBeat - desdeBeat) * 60.0 / bpm * sr); const int salto = cual < 0 ? x->plan->latencia : x->plan->vias[(size_t) cual].latencia;
        const auto todo = cuerpo + (juce::int64) (cola * sr) + salto; if (cuerpo <= 0 || todo > 0x7fffffff / 8) return false;
        juce::AudioBuffer<float> b (2, (int) todo); b.clear(); soloVia = cual; bool bien = true; const bool bucle = x->plan->bucle; x->plan->bucle = false;
        apagarTodo (*x->plan, x->memorias); forzada = desdeBeat; rendir = true;
        for (juce::int64 i = 0; i < todo && bien; i += bloque)
        {
            const int n = (int) juce::jmin ((juce::int64) bloque, todo - i); vivo.clear(); rendirToca = i < cuerpo;
            trozo (*x->plan, x->memorias, b, (int) i, n, nullptr, false);
            if (avance && ! avance ((float) i / (float) todo)) bien = false;
        }
        rendir = false; soloVia = -1; x->plan->bucle = bucle; apagarTodo (*x->plan, x->memorias);
        // Quita el retraso de los efectos y el silencio del final
        int n = (int) todo - salto; while (n > (int) cuerpo && b.getMagnitude (salto + n - 1, 1) < 3.0e-5f) --n;
        n = juce::jmin ((int) todo - salto, juce::jmax (n, (int) cuerpo)); salida.setSize (2, n); for (int k = 0; k < 2; ++k) salida.copyFrom (k, 0, b, k, salto, n);
        return bien;
    }
    void esperarQuieto() { pausa = true; for (int i = 0; i < 400 && ocupado.load(); ++i) juce::Thread::sleep (2); }

    // Notas tocadas mientras se graba, para la ventana
    template <class F> void recoger (F f) { int a, na, b, nb; cola.prepareToRead (cola.getNumReady(), a, na, b, nb); for (int i = 0; i < na; ++i) f (grabadas[(size_t) (a + i)]); for (int i = 0; i < nb; ++i) f (grabadas[(size_t) (b + i)]); cola.finishedRead (na + nb); }

private:
    struct Paquete { std::shared_ptr<Plan> plan; std::vector<std::shared_ptr<Memoria>> memorias; };

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (rBpm); i.setPpqPosition (rBeat); i.setIsPlaying (rToca); i.setTimeInSamples ((juce::int64) (rBeat * 60.0 / rBpm * sr)); i.setTimeInSeconds (rBeat * 60.0 / rBpm);
        i.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 }); i.setPpqPositionOfLastBarStart (std::floor (rBeat / 4) * 4); i.setIsRecording (false); return i;
    }

    void apagarTodo (Plan& p, std::vector<std::shared_ptr<Memoria>>& m)
    {
        for (auto& v : p.vias) { for (auto& c : v.capas) c.u->p->reset(); for (auto& e : v.efectos) e->p->reset(); auto& x = *m[(size_t) v.estado]; x.cuantas = 0; x.linea.clear(); }
        for (auto& e : p.master) e->p->reset();
    }

    void trozo (Plan& p, std::vector<std::shared_ptr<Memoria>>& mem, juce::AudioBuffer<float>& salida, int en, int n, juce::AudioPlayHead* daw, bool directo)
    {
        double bpm = p.tempo, beat = rendir ? forzada : posicion.load(); bool toca = rendir ? rendirToca : tocando.load(), deDaw = false;
        if (daw != nullptr) if (const auto pos = daw->getPosition())
        {
            if (const auto t = pos->getBpm(); t && *t > 10) bpm = *t;
            if (pos->getIsPlaying() && pos->getPpqPosition()) { toca = deDaw = true; beat = *pos->getPpqPosition() + en * bpm / 60.0 / sr; }
        }
        if (directo) { sigueDaw = deDaw; if (daw != nullptr) bpmDaw = bpm; if (const double s = saltar.exchange (kNada); s > kNada * 0.5 && ! deDaw) beat = s; }
        const double paso = bpm / 60.0 / sr;
        const bool vueltas = p.bucle && ! tomando.load(); if (! deDaw && toca && vueltas && ! rendir && beat >= p.hasta - 1e-9) beat = p.desde + std::fmod (beat - p.desde, p.hasta - p.desde);
        // Si el bucle termina a mitad del bloque, el bloque se parte ahi
        if (! deDaw && toca && vueltas && ! rendir && beat < p.hasta && beat + n * paso > p.hasta + 1e-9)
            if (const int corte = (int) std::ceil ((p.hasta - beat) / paso - 1e-6); corte > 0 && corte < n)
            {
                juce::MidiBuffer a, b; for (const auto m : vivo) (m.samplePosition < corte ? a : b).addEvent (m.getMessage(), m.samplePosition < corte ? m.samplePosition : m.samplePosition - corte);
                vivo.swapWith (a); tramo (p, mem, salida, en, corte, beat, bpm, toca, directo); vivo.swapWith (b); tramo (p, mem, salida, en + corte, n - corte, p.desde, bpm, toca, directo); return;
            }
        tramo (p, mem, salida, en, n, beat, bpm, toca, directo);
    }

    void tramo (Plan& p, std::vector<std::shared_ptr<Memoria>>& mem, juce::AudioBuffer<float>& salida, int en, int n, double beat, double bpm, bool toca, bool directo)
    {
        const double paso = bpm / 60.0 / sr, fin = beat + n * paso; const bool salto = toca != tocaba || (toca && std::abs (beat - espera) > 0.002); tocaba = toca; espera = fin;
        rBpm = bpm; rBeat = beat; rToca = toca; suma.clear (0, n);
        bool haySolo = false; for (auto& v : p.vias) haySolo = haySolo || v.mandos->solo.load();
        const int arm = armada.load(); auto* conMic = directo ? micPista.load() : nullptr;
        if (directo && tomando.load() && ! cortada.load())
        {
            const bool ya = tomaInicio.load() > kNada * 0.5; if (ya && (salto || ! toca)) cortada = true;
            else if (toca)
            {
                const int a = ya ? 0 : juce::jlimit (0, n, (int) std::ceil ((grabaDesde.load() - beat) / paso - 1e-6));
                if (a < n) { const juce::SpinLock::ScopedTryLockType l (cerrojoToma); if (l.isLocked() && escritor != nullptr) { if (! ya) { tomaRetraso = mic.latencia(); tomaInicio = beat + a * paso; } const float* q[2] { entrada.getReadPointer (0, en - enEntrada + a), entrada.getReadPointer (1, en - enEntrada + a) }; if (! escritor->write (q, n - a)) cortada = true; else tomadas += n - a; } }
            }
        }
        if (directo && toca && grabando.load()) for (const auto m : vivo) { const auto e = m.getMessage(); if (e.isNoteOnOrOff()) { int a, na, b, nb; cola.prepareToWrite (1, a, na, b, nb); if (na > 0) { grabadas[(size_t) a] = { e.getNoteNumber(), e.getFloatVelocity(), beat + m.samplePosition * paso, e.isNoteOn() }; cola.finishedWrite (1); } } }

        for (size_t t = 0; t < p.vias.size(); ++t)
        {
            auto& v = p.vias[t]; auto& m = *mem[(size_t) v.estado]; if (soloVia >= 0 && (int) t != soloVia) continue;
            via.clear (0, n);
            const bool calla = soloVia < 0 && (v.mandos->mudo.load() || (haySolo && ! v.mandos->solo.load()));
            if (v.congelada != nullptr) { if (toca) onda (*v.congelada, beat * 60.0 / bpm, 1.f, n, 0, n, bpm); }
            else
            {
                eventos.clear();
                if (salto) { for (int i = 0; i < m.cuantas; ++i) eventos.addEvent (juce::MidiMessage::noteOff (1, m.notas[(size_t) i].tono), 0); m.cuantas = 0; }
                if (toca)
                {
                    auto it = std::lower_bound (v.notas.begin(), v.notas.end(), beat - 1e-9, [] (auto& a, double b) { return a.inicio < b; });
                    // Las notas largas que ya habian empezado antes de este punto tambien entran
                    if (salto) for (auto k = v.notas.begin(); k != it; ++k) if (k->fin > beat + 0.05) nueva (m, *k, 0);
                    for (; it != v.notas.end() && it->inicio < fin - 1e-9; ++it) nueva (m, *it, juce::jlimit (0, n - 1, (int) ((it->inicio - beat) / paso + 0.5)));
                    for (int i = 0; i < m.cuantas;) if (m.notas[(size_t) i].fin <= fin + 1e-9) { eventos.addEvent (juce::MidiMessage::noteOff (1, m.notas[(size_t) i].tono), juce::jlimit (0, n - 1, (int) ((m.notas[(size_t) i].fin - beat) / paso))); m.notas[(size_t) i] = m.notas[(size_t) --m.cuantas]; } else ++i;
                    for (auto& o : v.ondas) if (o.fin > beat && o.inicio < fin)
                    {
                        const int a = juce::jlimit (0, n, (int) ((o.inicio - beat) / paso)), z = juce::jlimit (0, n, (int) std::ceil ((o.fin - beat) / paso));
                        onda (*o.audio, (beat - o.inicio) * 60.0 / bpm + o.salto, o.ganancia, n, a, z, bpm);
                    }
                }
                if (directo && (int) t == arm) eventos.addEvents (vivo, 0, n, 0);
                for (auto& c : v.capas)
                {
                    parte.clear();
                    for (const auto e : eventos)
                    {
                        auto x = e.getMessage();
                        if (x.isNoteOnOrOff()) { const int nota = x.getNoteNumber(); if (nota < c.bajo || nota > c.alto || nota + c.sube < 0 || nota + c.sube > 127) continue; x.setNoteNumber (nota + c.sube); }
                        parte.addEvent (x, e.samplePosition);
                    }
                    if (! c.u->activa.load()) { if (salto) c.u->p->reset(); continue; }
                    unidad (*c.u, capa, n, parte, true); const float g = juce::Decibels::decibelsToGain (c.u->vol.load(), -59.f); const float lado = c.u->pan.load(); for (int k = 0; k < 2; ++k) via.addFrom (k, 0, capa, k, 0, n, g * ladoPan (lado, k));
                }
                if (conMic != nullptr && conMic == v.pista.get() && escuchar.load()) for (int k = 0; k < 2; ++k) via.addFrom (k, 0, entrada, k, en - enEntrada, n);
                for (auto& e : v.efectos) if (e->activa.load()) { parte.clear(); if (e->tipo == "hermes") parte.addEvents (eventos, 0, n, 0); unidad (*e, via, n, parte, false); } // el vocoder de Hermes canta las notas de la pista
            }
            // Todas las pistas esperan a la que mas tarda, para que no se desfasen
            if (const int espera_ = soloVia < 0 ? juce::jlimit (0, m.linea.getNumSamples() - 1, p.latencia - v.latencia) : 0; espera_ > 0 || soloVia < 0)
            {
                const int mascara = m.linea.getNumSamples() - 1;
                for (int k = 0; k < 2; ++k) { auto* l = m.linea.getWritePointer (k); auto* x = via.getWritePointer (k); for (int i = 0; i < n; ++i) { const int w = (m.escribe + i) & mascara; l[w] = x[i]; x[i] = l[(w - espera_) & mascara]; } }
                m.escribe = (m.escribe + n) & mascara;
            }
            const float g = soloVia >= 0 ? 1.f : calla ? 0.f : juce::Decibels::decibelsToGain (v.mandos->vol.load(), -59.f), pan = soloVia >= 0 ? 0.f : v.mandos->pan.load();
            const float gi = g * ladoPan (pan, 0), gd = g * ladoPan (pan, 1);
            suma.addFrom (0, 0, via, 0, 0, n, gi); suma.addFrom (1, 0, via, 1, 0, n, gd);
            pico (v.mandos->picoI, via.getMagnitude (0, 0, n) * gi); pico (v.mandos->picoD, via.getMagnitude (1, 0, n) * gd);
        }
        if (soloVia < 0)
        {
            for (auto& e : p.master) if (e->activa.load()) { parte.clear(); unidad (*e, suma, n, parte, false); }
            suma.applyGain (0, n, juce::Decibels::decibelsToGain (volumen.load(), -59.f)); pico (picoI, suma.getMagnitude (0, 0, n)); pico (picoD, suma.getMagnitude (1, 0, n));
        }
        for (int k = 0; k < juce::jmin (2, salida.getNumChannels()); ++k) salida.copyFrom (k, en, suma, k, 0, n);
        if (directo && ((toca && metronomo.load() && (grabando.load() || tomando.load())) || clic >= 0)) marcar (salida, en, n, beat - p.latencia * paso, paso, toca && metronomo.load() && (grabando.load() || tomando.load()));
        if (rendir) forzada = fin; else if (toca) posicion = fin; else posicion = beat;
    }

    // El metronomo: va directo a la salida y nunca entra en lo que se exporta
    void marcar (juce::AudioBuffer<float>& s, int en, int n, double beat, double paso, bool nuevos)
    {
        const double k = std::ceil (beat - 1e-6); const int cuando = nuevos ? (int) ((k - beat) / paso) : n;
        for (int i = 0; i < n; ++i)
        {
            if (i == cuando) { clic = 0; fuerte = std::abs (std::remainder (k, 4.0)) < 0.01; } if (clic < 0) continue; const double t = clic / sr; if (t > 0.05) { clic = -1; continue; }
            const float x = (float) (std::sin (juce::MathConstants<double>::twoPi * (fuerte ? 1760.0 : 1175.0) * t) * std::exp (-t * 90.0) * 0.32); for (int c = 0; c < juce::jmin (2, s.getNumChannels()); ++c) s.addSample (c, en + i, x); ++clic;
        }
    }
    void nueva (Memoria& m, const Plan::Ev& e, int cuando)
    {
        for (int i = 0; i < m.cuantas; ++i) if (m.notas[(size_t) i].tono == e.tono) { eventos.addEvent (juce::MidiMessage::noteOff (1, e.tono), cuando); m.notas[(size_t) i] = m.notas[(size_t) --m.cuantas]; break; }
        if (m.cuantas >= 128) return;
        eventos.addEvent (juce::MidiMessage::noteOn (1, e.tono, juce::jlimit (0.01f, 1.f, e.vel)), cuando); m.notas[(size_t) m.cuantas++] = { e.tono, e.fin };
    }
    void onda (const Audio& a, double seg, float g, int, int desde, int hasta, double)
    {
        const double r = a.sr / sr; const int largo = a.datos.getNumSamples(); const auto* i0 = a.datos.getReadPointer (0); const auto* d0 = a.datos.getReadPointer (1); auto* I = via.getWritePointer (0); auto* D = via.getWritePointer (1);
        double base = seg * a.sr; if (std::abs (r - 1.0) < 1e-9) base = std::round (base); // misma frecuencia: copia exacta
        for (int i = desde; i < hasta; ++i)
        {
            const double x = base + i * r; const int k = (int) std::floor (x); if (k < 0 || k >= largo) continue;
            const float q = (float) (x - k); auto uno = [&] (const float* s) { if (q == 0.f) return s[k]; const float y0 = k > 0 ? s[k - 1] : 0, y1 = s[k], y2 = k + 1 < largo ? s[k + 1] : 0, y3 = k + 2 < largo ? s[k + 2] : 0; const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * q + c2) * q + c1) * q + y1; };
            I[i] += g * uno (i0); D[i] += g * uno (d0);
        }
    }
    void unidad (Unidad& u, juce::AudioBuffer<float>& b, int n, juce::MidiBuffer& m, bool limpiar)
    {
        if (limpiar) b.clear (0, n);
        const int canales = juce::jmax (2, u.p->getTotalNumInputChannels(), u.p->getTotalNumOutputChannels()); if (ancho.getNumSamples() < bloque) ancho.setSize (8, bloque);
        std::array<float*, 8> c {}; for (int k = 0; k < 8; ++k) { c[(size_t) k] = k < 2 ? b.getWritePointer (k) : ancho.getWritePointer (k); if (k >= 2) juce::FloatVectorOperations::clear (c[(size_t) k], n); }
        juce::AudioBuffer<float> x (c.data(), juce::jmin (8, canales), n); const juce::ScopedLock l (u.p->getCallbackLock()); if (! u.p->isSuspended()) u.p->processBlock (x, m);
    }
    static void pico (std::atomic<float>& a, float v) { if (v > a.load()) a = v; }

    double sr = 48000; int bloque = 512; juce::AudioBuffer<float> suma, via, capa, ancho, entrada; int enEntrada = 0, clic = -1; bool fuerte = false; juce::SpinLock cerrojoToma; juce::AudioFormatWriter::ThreadedWriter* escritor = nullptr; juce::MidiBuffer eventos, parte, vivo, tecladoTemp;
    std::shared_ptr<Paquete> actual; mutable juce::SpinLock cerrojo; std::vector<std::shared_ptr<Paquete>> guardados; std::vector<std::shared_ptr<Memoria>> memorias;
    std::atomic<bool> ocupado { false }; bool tocaba = false, rendir = false, rendirToca = true, rToca = false; double espera = 0, forzada = 0, rBpm = 120, rBeat = 0; int soloVia = -1;
    juce::AbstractFifo cola { 2048 }; std::array<Grabada, 2048> grabadas {};
};
}
