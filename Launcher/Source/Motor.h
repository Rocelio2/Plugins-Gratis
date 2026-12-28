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
    struct Capa { UnidadPtr u; int bajo, alto, sube, midi; };
    struct Via
    {
        PistaPtr pista; std::shared_ptr<Mandos> mandos; std::vector<Capa> capas; std::vector<UnidadPtr> efectos;
        std::vector<Ev> notas; std::vector<Onda> ondas; AudioPtr congelada; int latencia = 0, estado = -1, canal = 0, camino = 0; // camino: lo que tardan los efectos de sus canales
    };
    struct Grupo { std::shared_ptr<Mandos> mandos; std::vector<UnidadPtr> efectos; int salida = 0; bool usado = false; };
    struct Tramo { double inicio, fin; std::vector<Punto> puntos; }; struct Hilo { UnidadPtr u; juce::AudioProcessorParameter* mando = nullptr; std::shared_ptr<Mandos> de; std::atomic<float>* valor = nullptr; bool pan = false; float min = 0, max = 1, ultimo = -1; }; struct Auto { std::vector<Tramo> tramos; std::vector<Hilo> hilos; };
    std::vector<Via> vias; std::vector<Grupo> grupos; std::vector<int> orden; std::vector<Auto> autos; std::vector<UnidadPtr> master; Compas compas; double tempo = 120; bool bucle = false; double desde = 0, hasta = 16; int latencia = 0, latMaster = 0;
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
    juce::MidiMessageCollector teclado; Previa previa; std::atomic<double> bpmDaw { 0 }; std::atomic<int> numDaw { 0 }, denDaw { 4 }; std::atomic<bool> clicSiempre { false }; // clicSiempre: el boton de metronomo de arriba
    std::array<std::atomic<bool>, 128> pulsada {}; // las teclas que estan sonando en vivo, para dibujarlas
    struct Grabada { int tono; float vel; double beat; bool on; };

    void preparar (double s, int n)
    {
        sr = s; bloque = juce::jmax (16, n); teclado.reset (s); suma.setSize (2, bloque); via.setSize (2, bloque); capa.setSize (2, bloque); entrada.setSize (2, bloque); voz.setSize (2, bloque); vozHay = 0; if (tomando.load()) cortada = true; eventos.ensureSize (8192); parte.ensureSize (8192); vivo.ensureSize (8192); vivoTodo.ensureSize (8192); buses.resize (kCanales + 1); for (auto& b : buses) b.setSize (2, bloque);
    }
    double frecuencia() const { return sr; } int tamano() const { return bloque; }

    void prepararUnidad (Unidad& u, bool offline = false)
    {
        if (u.p == nullptr) return; u.callado = 0; u.p->addListener (&u.oido);
        u.p->setPlayHead (this); u.p->setNonRealtime (offline);
        u.p->setRateAndBufferSizeDetails (sr, bloque); u.p->prepareToPlay (sr, bloque);
    }

    // Desde la ventana, tras cualquier cambio en la cancion
    void publicar (const Cancion& c)
    {
        auto p = std::make_shared<Plan>(); p->tempo = c.tempo; p->bucle = c.bucle && c.bucleHasta > c.bucleDesde + 0.24; p->desde = c.bucleDesde; p->hasta = c.bucleHasta; p->compas = c.compas; p->grupos.resize (kCanales + 1);
        for (int i = 1; i <= kCanales; ++i) { auto& k = *c.canal (i); auto& g = p->grupos[(size_t) i]; g.mandos = k.mandos; g.salida = c.llega (k.salida, i) ? 0 : k.salida; for (auto& u : k.efectos) if (! u->falta()) g.efectos.push_back (u); }
        std::vector<std::shared_ptr<Memoria>> m;
        for (auto& t : c.pistas)
        {
            if (t->automatica) { ponerAuto (*p, c, *t); continue; }
            Plan::Via v; v.canal = juce::jlimit (0, kCanales, t->canal); for (int k = v.canal, q = 0; k > 0 && q <= kCanales; k = p->grupos[(size_t) k].salida, ++q) { auto& g = p->grupos[(size_t) k]; g.usado = true; for (auto& u : g.efectos) v.camino += u->p->getLatencySamples(); } v.pista = t; v.mandos = t->mandos; v.congelada = t->congelada; v.estado = (int) m.size();
            if (v.congelada == nullptr)
            {
                int l = 0; for (auto& u : t->instrumentos) if (! u->falta()) { v.capas.push_back ({ u, u->bajo, u->alto, u->sube, u->midi }); l = juce::jmax (l, u->p->getLatencySamples()); }
                for (auto& u : t->efectos) if (! u->falta()) { v.efectos.push_back (u); l += u->p->getLatencySamples(); }
                v.latencia = l;
                for (auto& k : t->clips)
                {
                    if (k.audio != nullptr) v.ondas.push_back ({ k.inicio, k.inicio + k.largo, k.audio, k.ganancia, k.salto });
                    for (auto& n : k.notas) if (n.inicio >= 0 && n.inicio < k.largo) v.notas.push_back ({ k.inicio + n.inicio, k.inicio + juce::jmin (k.largo, n.inicio + n.largo), n.tono, n.vel });
                }
                std::sort (v.notas.begin(), v.notas.end(), [] (auto& a, auto& b) { return a.inicio < b.inicio; });
            }
            p->latencia = juce::jmax (p->latencia, v.latencia + v.camino);
            std::shared_ptr<Memoria> x; for (auto& q : memorias) if (q->id == t->id) x = q;
            if (x == nullptr) { x = std::make_shared<Memoria>(); x->id = t->id; x->linea.clear(); }
            m.push_back (x); p->vias.push_back (std::move (v));
        }
        // Primero los canales que mandan a otros, para que cada uno reciba todo antes de sonar
        auto lejos = [&] (int k) { int n = 0; while (k > 0 && n <= kCanales) { k = p->grupos[(size_t) k].salida; ++n; } return n; }; for (int i = 1; i <= kCanales; ++i) if (p->grupos[(size_t) i].usado) p->orden.push_back (i); std::stable_sort (p->orden.begin(), p->orden.end(), [&] (int a, int b) { return lejos (a) > lejos (b); });
        for (auto& u : c.master) if (! u->falta()) { p->master.push_back (u); p->latMaster += u->p->getLatencySamples(); }
        memorias = m; auto paquete = std::make_shared<Paquete>(); paquete->plan = p; paquete->memorias = m;
        guardados.push_back (paquete);
        { const juce::SpinLock::ScopedLockType l (cerrojo); actual = paquete; }
        // Los planes viejos se sueltan aqui, nunca en el hilo de audio
        guardados.erase (std::remove_if (guardados.begin(), guardados.end(), [&] (auto& g) { return g != paquete && g.use_count() == 1; }), guardados.end());
    }
    int latencia() const { const juce::SpinLock::ScopedLockType l (cerrojo); return actual ? actual->plan->latencia + actual->plan->latMaster : 0; }

    // En el plugin, lo que llega por la pista: es la voz que cambia Hermes
    void recibirVoz (const juce::AudioBuffer<float>& b, int canales) { vozHay = canales > 0 ? juce::jmin (b.getNumSamples(), voz.getNumSamples()) : 0; for (int k = 0; k < 2 && vozHay > 0; ++k) voz.copyFrom (k, 0, b, juce::jmin (k, canales - 1), 0, vozHay); }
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
            { const juce::SpinLock::ScopedTryLockType l (cerrojoFrase); if (l.isLocked() && enFrase < frase.size()) { for (; enFrase < frase.size() && frase[enFrase].seg * sr < van + n; ++enFrase) vivo.addEvent (frase[enFrase].m, juce::jlimit (0, n - 1, (int) (frase[enFrase].seg * sr - van))); van += n; } }
            for (const auto m : vivo) { const auto e = m.getMessage(); if (e.isNoteOnOrOff()) pulsada[(size_t) e.getNoteNumber()] = e.isNoteOn(); else if (e.isAllNotesOff() || e.isAllSoundOff()) for (auto& p : pulsada) p = false; }
            mic.leer (entrada, n, sr); enEntrada = desde; trozo (*x->plan, x->memorias, salida, desde, n, daw, true); desde += n;
        }
        previa.render (salida, sr); oirMuestra (salida); ocupado = false;
    }

    // Suena la cancion sin esperar al reloj, para exportar o congelar. Fuera del hilo de audio y con "pausa" puesta.
    // cual < 0: todo. cual >= 0: solo esa pista (su lugar en la cancion). modo cruda: sin su volumen, su canal ni el master. modo pista: con su volumen y sus canales, sin el master. modo canal: cual es el canal
    enum Modo { cruda, conCanal, delCanal };
    bool renderizar (const Cancion& c, int cual, double desdeBeat, double hastaBeat, double cola, juce::AudioBuffer<float>& salida, std::function<bool (float)> avance, int modo = cruda, bool master = false)
    {
        if (cual >= 0 && modo != delCanal) { int v = 0; for (int i = 0; i < cual; ++i) v += ! c.pistas[(size_t) i]->automatica; cual = v; }
        publicar (c); std::shared_ptr<Paquete> x; { const juce::SpinLock::ScopedLockType l (cerrojo); x = actual; }
        const double bpm = c.tempo; const auto cuerpo = (juce::int64) ((hastaBeat - desdeBeat) * 60.0 / bpm * sr); conMaster = cual < 0 || (master && modo != cruda); const int salto = (cual < 0 || modo != cruda ? x->plan->latencia : x->plan->vias[(size_t) cual].latencia) + (conMaster ? x->plan->latMaster : 0);
        const auto todo = cuerpo + (juce::int64) (cola * sr) + salto; if (cuerpo <= 0 || todo > 0x7fffffff / 8) return false;
        juce::AudioBuffer<float> b (2, (int) todo); b.clear(); soloVia = modo == delCanal ? -1 : cual; soloCanal = modo == delCanal ? cual : 0; porCanales = modo == conCanal; bool bien = true; const bool bucle = x->plan->bucle; x->plan->bucle = false;
        apagarTodo (*x->plan, x->memorias); forzada = desdeBeat; rendir = true;
        for (juce::int64 i = 0; i < todo && bien; i += bloque)
        {
            const int n = (int) juce::jmin ((juce::int64) bloque, todo - i); vivo.clear(); rendirToca = i < cuerpo;
            trozo (*x->plan, x->memorias, b, (int) i, n, nullptr, false);
            if (avance && ! avance ((float) i / (float) todo)) bien = false;
        }
        rendir = false; soloVia = -1; soloCanal = 0; porCanales = false; conMaster = true; x->plan->bucle = bucle; apagarTodo (*x->plan, x->memorias);
        // Quita el retraso de los efectos y el silencio del final
        int n = (int) todo - salto; while (n > (int) cuerpo && b.getMagnitude (salto + n - 1, 1) < 3.0e-5f) --n;
        n = juce::jmin ((int) todo - salto, juce::jmax (n, (int) cuerpo)); salida.setSize (2, n); for (int k = 0; k < 2; ++k) salida.copyFrom (k, 0, b, k, salto, n);
        return bien;
    }
    void esperarQuieto() { pausa = true; for (int i = 0; i < 400 && ocupado.load(); ++i) juce::Thread::sleep (2); }

    // Escuchar un audio del explorador, aparte de la cancion
    void oir (AudioPtr a) { oidas.erase (std::remove_if (oidas.begin(), oidas.end(), [] (auto& x) { return x.use_count() == 1; }), oidas.end()); if (a != nullptr) oidas.push_back (a); const juce::SpinLock::ScopedLockType l (cerrojoOir); muestra = std::move (a); oirEn = 0; } std::atomic<double> oirEn { 0 }; bool oyendo() const { const juce::SpinLock::ScopedLockType l (cerrojoOir); return muestra != nullptr; }

    // Unas notas para probar un sonido, cada una en su muestra exacta. Vacia: callar
    struct Suceso { double seg; juce::MidiMessage m; }; void tocarFrase (std::vector<Suceso> f) { const juce::SpinLock::ScopedLockType l (cerrojoFrase); frase.swap (f); enFrase = 0; van = 0; } bool conFrase() const { const juce::SpinLock::ScopedLockType l (cerrojoFrase); return enFrase < frase.size(); }

    // Notas tocadas mientras se graba, para la ventana
    template <class F> void recoger (F f) { int a, na, b, nb; cola.prepareToRead (cola.getNumReady(), a, na, b, nb); for (int i = 0; i < na; ++i) f (grabadas[(size_t) (a + i)]); for (int i = 0; i < nb; ++i) f (grabadas[(size_t) (b + i)]); cola.finishedRead (na + nb); }

private:
    void oirMuestra (juce::AudioBuffer<float>& s)
    {
        const juce::SpinLock::ScopedTryLockType l (cerrojoOir); if (! l.isLocked() || muestra == nullptr) return; const auto& a = *muestra; const double r = a.sr / sr; double x = oirEn.load(); const int n = a.datos.getNumSamples();
        for (int i = 0; i < s.getNumSamples() && (int) x + 1 < n; ++i, x += r) { const int k = (int) x; const float q = (float) (x - k); for (int c = 0; c < juce::jmin (2, s.getNumChannels()); ++c) s.addSample (c, i, 0.8f * (a.datos.getSample (c, k) * (1 - q) + a.datos.getSample (c, k + 1) * q)); } oirEn = x; if ((int) x + 1 >= n) muestra = nullptr; // sigue vivo en "oidas"
    }
    std::vector<Suceso> frase; size_t enFrase = 0; double van = 0; mutable juce::SpinLock cerrojoFrase; AudioPtr muestra; std::vector<AudioPtr> oidas; mutable juce::SpinLock cerrojoOir;
    struct Paquete { std::shared_ptr<Plan> plan; std::vector<std::shared_ptr<Memoria>> memorias; };

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (rBpm); i.setPpqPosition (rBeat); i.setIsPlaying (rToca); i.setTimeInSamples ((juce::int64) (rBeat * 60.0 / rBpm * sr)); i.setTimeInSeconds (rBeat * 60.0 / rBpm);
        i.setTimeSignature (juce::AudioPlayHead::TimeSignature { rCompas.num, rCompas.den }); i.setPpqPositionOfLastBarStart (std::floor (rBeat / rCompas.negras()) * rCompas.negras()); i.setIsRecording (false); return i;
    }

    void apagarTodo (Plan& p, std::vector<std::shared_ptr<Memoria>>& m)
    {
        for (auto& v : p.vias) { for (auto& c : v.capas) { c.u->p->reset(); c.u->callado = 0; } for (auto& e : v.efectos) { e->p->reset(); e->callado = 0; } auto& x = *m[(size_t) v.estado]; x.cuantas = 0; x.linea.clear(); }
        for (auto& g : p.grupos) for (auto& e : g.efectos) { e->p->reset(); e->callado = 0; } for (auto& e : p.master) { e->p->reset(); e->callado = 0; }
    }

    void trozo (Plan& p, std::vector<std::shared_ptr<Memoria>>& mem, juce::AudioBuffer<float>& salida, int en, int n, juce::AudioPlayHead* daw, bool directo)
    {
        double bpm = p.tempo, beat = rendir ? forzada : posicion.load(); bool toca = rendir ? rendirToca : tocando.load(), deDaw = false;
        if (daw != nullptr) if (const auto pos = daw->getPosition())
        {
            if (const auto t = pos->getBpm(); t && *t > 10) bpm = *t; if (const auto t = pos->getTimeSignature(); t && t->numerator > 0) { numDaw = t->numerator; denDaw = t->denominator; }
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
                vivo.swapWith (a); porPartes (p, mem, salida, en, corte, beat, bpm, toca, directo); vivo.swapWith (b); porPartes (p, mem, salida, en + corte, n - corte, p.desde, bpm, toca, directo); return;
            }
        porPartes (p, mem, salida, en, n, beat, bpm, toca, directo);
    }

    // Con automatizaciones se avanza en trozos cortos, para que las curvas se oigan suaves
    void porPartes (Plan& p, std::vector<std::shared_ptr<Memoria>>& mem, juce::AudioBuffer<float>& salida, int en, int n, double beat, double bpm, bool toca, bool directo)
    {
        constexpr int kParte = 256; rCompas = p.compas; if (p.autos.empty() || ! toca) { tramo (p, mem, salida, en, n, beat, bpm, toca, directo); return; } if (n <= kParte) { mover (p, beat); tramo (p, mem, salida, en, n, beat, bpm, toca, directo); return; }
        vivoTodo.swapWith (vivo); const double paso = bpm / 60.0 / sr; for (int i = 0; i < n; i += kParte) { const int k = juce::jmin (kParte, n - i); vivo.clear(); vivo.addEvents (vivoTodo, i, k, -i); mover (p, beat + i * paso); tramo (p, mem, salida, en + i, k, beat + i * paso, bpm, toca, directo); }
    }
    static void mover (Plan& p, double beat)
    {
        for (auto& a : p.autos)
        {
            const Plan::Tramo* t = nullptr; for (auto& x : a.tramos) { if (x.inicio > beat + 1e-9) break; t = &x; } if (t == nullptr) continue; const float v = valorEn (t->puntos, juce::jmin (beat, t->fin) - t->inicio);
            for (auto& h : a.hilos) { const float x = h.min + (h.max - h.min) * v; if (std::abs (x - h.ultimo) < 1.0e-5f) continue; h.ultimo = x; if (h.mando != nullptr) h.mando->setValueNotifyingHost (juce::jlimit (0.f, 1.f, x)); else if (h.valor != nullptr) h.valor->store (h.pan ? x * 2.f - 1.f : dbDeFader (x)); }
        }
    }
    void ponerAuto (Plan& p, const Cancion& c, const Pista& t)
    {
        Plan::Auto a; if (t.mandos->mudo.load()) return; for (auto& k : t.clips) if (! k.puntos.empty()) a.tramos.push_back ({ k.inicio, k.inicio + k.largo, k.puntos }); std::sort (a.tramos.begin(), a.tramos.end(), [] (auto& x, auto& y) { return x.inicio < y.inicio; }); if (a.tramos.empty()) return;
        for (auto& d : t.destinos)
        {
            Plan::Hilo h; h.min = d.min; h.max = d.max; auto mira = [&] (const std::vector<UnidadPtr>& l) { for (auto& u : l) if (u->id == d.de && ! u->falta()) { h.u = u; h.mando = mandoDe (*u->p, d); } };
            if (d.que == Destino::mando) { for (auto& q : c.pistas) { mira (q->instrumentos); mira (q->efectos); } for (auto& q : c.canales) mira (q->efectos); mira (c.master); }
            else if (d.que == Destino::volMaster) h.valor = &volumen; else { if (d.que == Destino::volPista || d.que == Destino::panPista) { for (auto& q : c.pistas) if (q->id == d.de) h.de = q->mandos; } else if (auto* k = c.canal (d.canal)) h.de = k->mandos; h.pan = d.que == Destino::panPista || d.que == Destino::panCanal; if (h.de != nullptr) h.valor = h.pan ? &h.de->pan : &h.de->vol; }
            if (h.mando != nullptr || h.valor != nullptr) a.hilos.push_back (std::move (h));
        }
        if (! a.hilos.empty()) p.autos.push_back (std::move (a));
    }

    void tramo (Plan& p, std::vector<std::shared_ptr<Memoria>>& mem, juce::AudioBuffer<float>& salida, int en, int n, double beat, double bpm, bool toca, bool directo)
    {
        const double paso = bpm / 60.0 / sr, fin = beat + n * paso; const bool salto = toca != tocaba || (toca && std::abs (beat - espera) > 0.002); const double abre = toca && ! salto ? espera : beat; /* los DAW redondean su posicion: se sigue donde acabo el bloque anterior */ tocaba = toca; espera = fin;
        rBpm = bpm; rBeat = beat; rToca = toca; suma.clear (0, n);
        bool haySolo = false; for (auto& v : p.vias) haySolo = haySolo || v.mandos->solo.load();
        const bool mezcla = soloVia < 0 || porCanales; if (mezcla) for (int k : p.orden) buses[(size_t) k].clear (0, n);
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
            auto& v = p.vias[t]; auto& m = *mem[(size_t) v.estado]; if (soloVia >= 0 && (int) t != soloVia) continue; if (soloCanal > 0 && ! pasaPor (p, v.canal, soloCanal)) continue;
            via.clear (0, n);
            const bool calla = soloVia < 0 && (v.mandos->mudo.load() || (haySolo && ! v.mandos->solo.load()));
            if (v.congelada != nullptr) { if (toca) onda (*v.congelada, beat * 60.0 / bpm, 1.f, n, 0, n, bpm); }
            else
            {
                eventos.clear();
                if (salto) { for (int i = 0; i < m.cuantas; ++i) eventos.addEvent (juce::MidiMessage::noteOff (1, m.notas[(size_t) i].tono), 0); m.cuantas = 0; }
                if (toca)
                {
                    auto it = std::lower_bound (v.notas.begin(), v.notas.end(), abre - 1e-9, [] (auto& a, double b) { return a.inicio < b; });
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
                        auto x = e.getMessage(); if (c.midi > 0 && x.getChannel() > 0 && x.getChannel() != c.midi) continue;
                        if (x.isNoteOnOrOff()) { const int nota = x.getNoteNumber(); if ((x.isNoteOn() && (nota < c.bajo || nota > c.alto)) || nota + c.sube < 0 || nota + c.sube > 127) continue; x.setNoteNumber (nota + c.sube); }
                        parte.addEvent (x, e.samplePosition);
                    }
                    if (! c.u->activa.load()) { if (salto) c.u->p->reset(); continue; }
                    const bool canta = c.u->tipo == "hermes"; float entra = 0; if (canta) { capa.clear (0, n); if (! rendir && en + n <= vozHay) for (int k = 0; k < 2; ++k) capa.copyFrom (k, 0, voz, k, en, n); entra = capa.getMagnitude (0, n); }
                    if (! toca && duerme (*c.u, parte, entra)) continue; // parado y en silencio: no se calcula
                    unidad (*c.u, capa, n, parte, ! canta); contar (*c.u, capa.getMagnitude (0, n), parte.isEmpty() && ! toca && entra < 1.0e-6f, n); const float g = juce::Decibels::decibelsToGain (c.u->vol.load(), -59.f); const float lado = c.u->pan.load(); for (int k = 0; k < 2; ++k) via.addFrom (k, 0, capa, k, 0, n, g * ladoPan (lado, k));
                }
                if (conMic != nullptr && conMic == v.pista.get() && escuchar.load()) for (int k = 0; k < 2; ++k) via.addFrom (k, 0, entrada, k, en - enEntrada, n);
                for (auto& e : v.efectos) if (e->activa.load()) { parte.clear(); if (e->tipo == "hermes") parte.addEvents (eventos, 0, n, 0); efecto (*e, via, n); } // el vocoder de Hermes canta las notas de la pista
            }
            // Todas las pistas esperan a la que mas tarda, para que no se desfasen
            if (const int espera_ = mezcla ? juce::jlimit (0, m.linea.getNumSamples() - 1, p.latencia - v.latencia - v.camino) : 0; espera_ > 0 || mezcla)
            {
                const int mascara = m.linea.getNumSamples() - 1;
                for (int k = 0; k < 2; ++k) { auto* l = m.linea.getWritePointer (k); auto* x = via.getWritePointer (k); for (int i = 0; i < n; ++i) { const int w = (m.escribe + i) & mascara; l[w] = x[i]; x[i] = l[(w - espera_) & mascara]; } }
                m.escribe = (m.escribe + n) & mascara;
            }
            const float g = ! mezcla ? 1.f : calla ? 0.f : juce::Decibels::decibelsToGain (v.mandos->vol.load(), -59.f), pan = ! mezcla ? 0.f : v.mandos->pan.load();
            const float gi = g * ladoPan (pan, 0), gd = g * ladoPan (pan, 1);
            auto& bus = mezcla && v.canal > 0 ? buses[(size_t) v.canal] : suma; bus.addFrom (0, 0, via, 0, 0, n, gi); bus.addFrom (1, 0, via, 1, 0, n, gd);
            pico (v.mandos->picoI, via.getMagnitude (0, 0, n) * gi); pico (v.mandos->picoD, via.getMagnitude (1, 0, n) * gd);
        }
        if (mezcla)
        {
            bool soloC = false; for (int k : p.orden) soloC = soloC || p.grupos[(size_t) k].mandos->solo.load(); if (soloVia >= 0 || soloCanal > 0) soloC = false;
            for (int k : p.orden)
            {
                auto& g = p.grupos[(size_t) k]; auto& b = buses[(size_t) k]; for (auto& e : g.efectos) if (e->activa.load()) { parte.clear(); efecto (*e, b, n); }
                bool suena = ! g.mandos->mudo.load() || soloVia >= 0 || soloCanal > 0; if (soloC) { bool si = false; for (int q : p.orden) si = si || (p.grupos[(size_t) q].mandos->solo.load() && (pasaPor (p, k, q) || pasaPor (p, q, k))); suena = suena && si; }
                const float v = suena ? juce::Decibels::decibelsToGain (g.mandos->vol.load(), -59.f) : 0.f, lado = g.mandos->pan.load(), gi = v * ladoPan (lado, 0), gd = v * ladoPan (lado, 1); pico (g.mandos->picoI, b.getMagnitude (0, 0, n) * gi); pico (g.mandos->picoD, b.getMagnitude (1, 0, n) * gd);
                auto& a = g.salida > 0 && k != soloCanal ? buses[(size_t) g.salida] : suma; if (soloCanal > 0 && k != soloCanal && ! pasaPor (p, k, soloCanal)) continue; a.addFrom (0, 0, b, 0, 0, n, gi); a.addFrom (1, 0, b, 1, 0, n, gd);
            }
        }
        if (conMaster)
        {
            for (auto& e : p.master) if (e->activa.load()) { parte.clear(); efecto (*e, suma, n); }
            suma.applyGain (0, n, juce::Decibels::decibelsToGain (volumen.load(), -59.f)); pico (picoI, suma.getMagnitude (0, 0, n)); pico (picoD, suma.getMagnitude (1, 0, n));
        }
        for (int k = 0; k < juce::jmin (2, salida.getNumChannels()); ++k) salida.copyFrom (k, en, suma, k, 0, n);
        const bool clics = toca && (clicSiempre.load() || (metronomo.load() && (grabando.load() || tomando.load()))); if (directo && (clics || clic >= 0)) marcar (salida, en, n, beat - (p.latencia + p.latMaster) * paso, paso, clics);
        if (rendir) forzada = fin; else if (toca) posicion = fin; else posicion = beat;
    }

    // El metronomo: va directo a la salida y nunca entra en lo que se exporta
    void marcar (juce::AudioBuffer<float>& s, int en, int n, double beat, double paso, bool nuevos)
    {
        const double pulso = rCompas.pulso(), k = std::ceil (beat / pulso - 1e-6) * pulso; const int cuando = nuevos ? (int) ((k - beat) / paso) : n;
        for (int i = 0; i < n; ++i)
        {
            if (i == cuando) { clic = 0; fuerte = std::abs (std::remainder (k, rCompas.negras())) < 0.01; } if (clic < 0) continue; const double t = clic / sr; if (t > 0.05) { clic = -1; continue; }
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
    static bool pasaPor (const Plan& p, int de, int a) { for (int v = 0; de > 0 && v <= kCanales; ++v) { if (de == a) return true; de = p.grupos[(size_t) de].salida; } return false; }
    // Un plugin que lleva tres segundos en silencio y no recibe nada descansa hasta que le llegue algo
    bool duerme (const Unidad& u, const juce::MidiBuffer& m, float entra) const { return ! rendir && m.isEmpty() && entra < 1.0e-6f && u.ventanas.load() == 0 && u.callado > sr * 3; }
    static void contar (Unidad& u, float sale, bool quieto, int n) { if (! quieto || sale > 1.0e-5f) u.callado = 0; else if (u.callado < 0x3fffffff) u.callado += n; }
    void efecto (Unidad& e, juce::AudioBuffer<float>& b, int n) { const float entra = b.getMagnitude (0, n); if (duerme (e, parte, entra)) { b.clear (0, n); return; } const bool nada = parte.isEmpty() && entra < 1.0e-6f; unidad (e, b, n, parte, false); contar (e, b.getMagnitude (0, n), nada, n); }
    static void pico (std::atomic<float>& a, float v) { if (v > a.load()) a = v; }

    double sr = 48000; int bloque = 512; juce::AudioBuffer<float> suma, via, capa, ancho, entrada, voz; int enEntrada = 0, vozHay = 0, clic = -1; bool fuerte = false; juce::SpinLock cerrojoToma; juce::AudioFormatWriter::ThreadedWriter* escritor = nullptr; juce::MidiBuffer eventos, parte, vivo, vivoTodo, tecladoTemp; std::vector<juce::AudioBuffer<float>> buses; Compas rCompas; int soloCanal = 0; bool porCanales = false, conMaster = true;
    std::shared_ptr<Paquete> actual; mutable juce::SpinLock cerrojo; std::vector<std::shared_ptr<Paquete>> guardados; std::vector<std::shared_ptr<Memoria>> memorias;
    std::atomic<bool> ocupado { false }; bool tocaba = false, rendir = false, rendirToca = true, rToca = false; double espera = 0, forzada = 0, rBpm = 120, rBeat = 0; int soloVia = -1;
    juce::AbstractFifo cola { 2048 }; std::array<Grabada, 2048> grabadas {};
};
}
