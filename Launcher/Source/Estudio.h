#pragma once
#include "../../Hermes/Source/Exportar.h"
#include "Midi.h"
#include "Motor.h"
#include "Sonidos.h"
#include "Toques.h"
#include "Biblioteca.h"
#include "../../Comun/Teoria.h"

namespace olimpo
{
// Exportar y congelar: la cancion suena entera sin esperar al reloj, en otro hilo
class Render : public juce::Thread
{
public:
    Render() : Thread ("Olimpo render") {}
    std::function<void (Render&)> trabajo; std::atomic<float> avance { 0 };
    void run() override { trabajo (*this); }
};

// Lo que solo tiene el programa de escritorio
struct Sistema { std::function<void()> ajustes, pantalla; std::function<double()> latenciaSalida; };
inline Sistema sistema;

struct Exportado { juce::File archivo; String nombre; };

class Estudio : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    const bool interior; // es el plugin Olimpo puesto en una pista del Olimpo de escritorio
    explicit Estudio (bool dentro = false) : AudioProcessor (salidas (deEscritorio())), interior (dentro)
    {
        for (int i = 0; i < kToques; ++i) addParameter (mandos[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID (String ("toque_") + toque (i).id, 1), tx (toque (i).nombre), { 0.f, 1.f }, toque (i).parte)); toques.preparar (48000);
        catalogo = Catalogo::leer (archivoCatalogo().loadFileAsString()); motor.preparar (48000, 512); motor.publicar (c); leerGrabar();
        if (propios::raiz() != juce::File() && ! interior) { carpeta = std::make_unique<Carpeta>(); carpeta->empezar (propios::raiz(), archivoCatalogo().getSiblingFile ("propios.xml"), propios::tipicas()); }
    }
    // El plugin puede recibir la voz de la pista, para Hermes. El programa de escritorio usa sus microfonos
    static BusesProperties salidas (bool escritorio) { auto b = BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true); return escritorio ? b : b.withInput ("Voz", juce::AudioChannelSet::stereo(), false); }
    ~Estudio() override { cancelPendingUpdate(); motor.mic.cerrar(); motor.tomando = false; motor.ponerEscritor (nullptr); escritor.reset(); render.stopThread (20000); *vivo = false; }

    static juce::File archivoCatalogo() { return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("Olimpo").getChildFile ("catalogo.json"); }
    bool esPrograma() const { return wrapperType == wrapperType_Standalone; }

    //==== Sonido
    void prepareToPlay (double sr, int n) override
    {
        if (render.isThreadRunning()) render.stopThread (20000);
        const juce::ScopedLock l (datos); motor.esperarQuieto(); motor.preparar (sr, n); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u); }); motor.publicar (c); preparado = true; toques.preparar (sr); motor.pausa = false; ajustarLatencia();
    }
    void releaseResources() override {}
    void setNonRealtime (bool n) noexcept override { AudioProcessor::setNonRealtime (n); if (interior) { const juce::ScopedLock l (datos); cadaUnidad ([n] (Unidad& u) { if (u.p != nullptr) u.p->setNonRealtime (n); }); } }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto in = l.getMainInputChannelSet(); return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (in.isDisabled() || in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo()); }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { juce::ScopedNoDenormals s; motor.recibirVoz (b, getTotalNumInputChannels()); motor.procesar (b, m, getPlayHead()); m.clear(); std::array<float, kToques> v; for (int i = 0; i < kToques; ++i) v[(size_t) i] = mandos[(size_t) i]->get(); const double t = motor.bpmDaw.load(); toques.procesar (b, v, t > 10 ? t : 120.0); }

    // Lo que se oye va detras de lo que se calcula: los efectos y la tarjeta de sonido tardan. bloques: cuantos bloques mas se suman
    double atraso (double bloques) const { return (motor.latencia() / motor.frecuencia() + (sistema.latenciaSalida ? sistema.latenciaSalida() + bloques * motor.tamano() / motor.frecuencia() : 0.0)) * (motor.sigueDaw && motor.bpmDaw > 10 ? motor.bpmDaw.load() : c.tempo) / 60.0; }
    double oida() const { const double p = motor.posicion.load(); if (! motor.tocando && ! motor.sigueDaw) return p; const double q = p - atraso (0.5), d = c.bucleDesde; return c.bucle && p >= d && q < d ? d : q; }
    template <class F> void cadaUnidad (F f) { for (auto& p : c.pistas) { for (auto& u : p->instrumentos) f (*u); for (auto& u : p->efectos) f (*u); } for (auto& k : c.canales) for (auto& u : k->efectos) f (*u); for (auto& u : c.master) f (*u); }

    //==== Cambios. Todos pasan por aqui y ocurren en el hilo de la ventana
    template <class F> void cambiar (F f, bool deshacible = true)
    {
        if (render.isThreadRunning()) return;
        { const juce::ScopedLock l (datos); if (deshacible) recordar(); f(); motor.publicar (c); }
        ajustarLatencia(); ++revision; ++sinGuardar; ++cuantosCambios; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }
    void recordar() { atras.push_back (foto()); if (atras.size() > 100) atras.erase (atras.begin()); adelante.clear(); }
    //==== Copiar pistas enteras. La copia guarda su sonido, asi que sirve aunque luego se borre la pista o se cambie de proyecto
    PistaPtr pistaCopiada;
    static UnidadPtr copiaUnidad (Unidad& u) { auto n = std::make_shared<Unidad>(); n->tipo = u.tipo; n->nombre = u.nombre; if (u.p != nullptr) u.p->getStateInformation (n->estado); else n->estado = u.estado; igualar (u, *n); return n; }
    static void igualar (const Unidad& u, Unidad& n) { n.activa = u.activa.load(); n.bajo = u.bajo; n.alto = u.alto; n.sube = u.sube; n.midi = u.midi; n.sonido = u.sonido; n.vol = u.vol.load(); n.pan = u.pan.load(); }
    static PistaPtr sinUnidades (const Pista& p) { auto n = std::make_shared<Pista>(); n->nombre = p.nombre; n->color = p.color; n->audio = p.audio; n->automatica = p.automatica; n->destinos = p.destinos; n->clips = p.clips; n->fuente = p.fuente; n->genero = p.genero; n->mujer = p.mujer; auto& a = *p.mandos; auto& b = *n->mandos; b.vol = a.vol.load(); b.pan = a.pan.load(); b.mudo = a.mudo.load(); return n; }
    void copiarPista (PistaPtr p) { auto n = sinUnidades (*p); for (auto& u : p->instrumentos) n->instrumentos.push_back (copiaUnidad (*u)); for (auto& u : p->efectos) n->efectos.push_back (copiaUnidad (*u)); pistaCopiada = n; aviso = "Pista " + p->nombre + tx (" copiada, con sus plugins y sus notas."); }
    void quitarPista (PistaPtr p) { cambiar ([&] { auto& v = c.pistas; v.erase (std::remove (v.begin(), v.end(), p), v.end()); }, false); }
    PistaPtr pegarPista (PistaPtr tras) // debajo de esa, o al final
    {
        if (pistaCopiada == nullptr || render.isThreadRunning()) { if (pistaCopiada == nullptr) aviso = tx ("Copia primero una pista."); return nullptr; } auto n = sinUnidades (*pistaCopiada); n->canal = n->automatica ? 0 : c.canalLibre(); auto trae = [&] (const std::vector<UnidadPtr>& de, std::vector<UnidadPtr>& a) { for (auto& u : de) { auto x = nuevaUnidad (u->tipo, u->estado); x->nombre = u->nombre; igualar (*u, *x); a.push_back (x); } }; trae (pistaCopiada->instrumentos, n->instrumentos); trae (pistaCopiada->efectos, n->efectos);
        const auto base = n->nombre; int k = 1; for (bool otra = true; otra;) { otra = false; for (auto& q : c.pistas) if (q->nombre == n->nombre) { n->nombre = base + " " + String (++k); otra = true; } } cambiar ([&] { auto& v = c.pistas; const auto i = std::find (v.begin(), v.end(), tras); v.insert (i == v.end() ? i : i + 1, n); }, false); return n;
    }
    PistaPtr duplicarPista (PistaPtr p) { const auto antes = pistaCopiada; copiarPista (p); auto n = pegarPista (p); pistaCopiada = antes; if (n != nullptr) aviso = "Pista duplicada."; return n; }

    // Quita un instrumento o un efecto, este donde este. Deshacer lo devuelve con sus mandos como estaban
    struct Quitada { UnidadPtr u; PistaPtr p; int canal = 0, cancion = 0, en = -1; bool inst = false; size_t i = 0; } quitada; int cuantosCambios = 0;
    std::vector<UnidadPtr>* listaDe (const PistaPtr& p, int canal, bool inst) { if (p != nullptr) return std::find (c.pistas.begin(), c.pistas.end(), p) == c.pistas.end() ? nullptr : inst ? &p->instrumentos : &p->efectos; if (canal == 0) return &c.master; auto* k = c.canal (canal); return k != nullptr ? &k->efectos : nullptr; }
    bool quitarUnidad (UnidadPtr u)
    {
        auto prueba = [&] (PistaPtr p, int canal, bool inst) { auto* l = listaDe (p, canal, inst); if (l == nullptr) return false; const auto it = std::find (l->begin(), l->end(), u); if (it == l->end()) return false; if (p != nullptr && congelada (p)) return true; Quitada q; q.u = u; q.p = p; q.canal = canal; q.inst = inst; q.i = (size_t) (it - l->begin()); q.cancion = cambioCancion; cambiar ([&] { l->erase (it); }, false); q.en = cuantosCambios; quitada = q; aviso = u->nombre + tx (" quitado. Ctrl+Z lo devuelve."); return true; };
        const auto pistas = c.pistas; for (auto& p : pistas) if (prueba (p, 0, true) || prueba (p, 0, false)) return true; for (int i = 0; i <= kCanales; ++i) if (prueba (nullptr, i, false)) return true; return false;
    }
    void deshacer (bool rehacer = false)
    {
        if (! rehacer && quitada.u != nullptr && quitada.en == cuantosCambios && quitada.cancion == cambioCancion) { const auto q = quitada; quitada = {}; if (auto* l = listaDe (q.p, q.canal, q.inst)) { cambiar ([&] { l->insert (l->begin() + (int) juce::jmin (q.i, l->size()), q.u); }, false); aviso = q.u->nombre + " ha vuelto."; return; } }
        auto& de = rehacer ? adelante : atras; auto& a = rehacer ? atras : adelante; if (de.empty() || render.isThreadRunning()) return;
        const auto f = de.back(); de.pop_back(); a.push_back (foto());
        cambiar ([&] { for (auto& p : c.pistas) if (p->congelada == nullptr) for (auto& x : f) if (x.first == p->id) p->clips = x.second; }, false);
    }

    static Producto elMismo() { Producto p; p.id = "olimpo"; p.nombre = tx ("Biblioteca de sonidos"); p.codigo = "4f6c6939"; p.descripcion = tx ("Todos los sonidos de Olimpo en una pista: varios instrumentos a la vez, con sus efectos."); p.color = 0xffb8862b; return p; }
    // La lista de siempre y, en el escritorio, lo que hay en la carpeta del usuario
    std::vector<Producto> todos (bool conMalos = false) const { auto v = catalogo.plugins; if (deEscritorio() && ! interior) v.insert (v.begin(), elMismo()); if (carpeta != nullptr) for (auto& p : carpeta->lista) if (conMalos || ! p.malo) v.push_back (p); return v; }
    Producto producto (const String& id) const
    {
        for (auto& p : todos (true)) if (p.id == id) return p;
        Producto p; if (const auto f = propios::archivo (id); f.exists()) { p.id = id; p.nombre = f.getFileNameWithoutExtension(); p.propio = true; p.color = 0xff5a63a8; } return p; // aun no se ha leido la carpeta
    }

    UnidadPtr nuevaUnidad (const String& tipo, const juce::MemoryBlock& estado = {})
    {
        const auto prod = producto (tipo);
        if (prod.id.isEmpty()) { auto u = std::make_shared<Unidad>(); u->tipo = tipo; u->nombre = tipo; u->estado = estado; return u; }
        String error; auto u = cargador.crear (prod, motor.frecuencia(), motor.tamano(), error); if (error.isNotEmpty()) aviso = error;
        if (u->falta()) { u->estado = estado; return u; }
        if (estado.getSize() > 0) { const auto m = Cargador::instrumento (tipo) ? sinEnvoltorio (estado) : estado; u->p->setStateInformation (m.getData(), (int) m.getSize()); }
        if (tipo == "hefesto" && deEscritorio() && ! interior) if (auto* k = dynamic_cast<Cuaderno*> (u->p.get())) k->enCancion = [this, w = std::weak_ptr<Unidad> (u)] (std::vector<Nota> n, double largo) { const auto x = w.lock(); return x != nullptr ? ponerRitmo (*x, std::move (n), largo) : String(); };
        motor.prepararUnidad (*u); return u;
    }
    // El boton de Hefesto: su ritmo escrito en la pista, donde este el cursor o detras de lo que ya haya
    String ponerRitmo (const Unidad& u, std::vector<Nota> n, double largo)
    {
        PistaPtr p; for (auto& x : c.pistas) for (auto& i : x->instrumentos) if (i.get() == &u) p = x; if (p == nullptr) return tx ("Ponlo antes en una pista"); if (congelada (p)) return tx ("Pista congelada"); const double cp = c.compas.negras(); double en = std::floor (motor.posicion.load() / cp + 1e-6) * cp; largo = juce::jmax (1.0, std::ceil (largo / cp - 1e-6)) * cp;
        for (auto& k : p->clips) if (k.inicio < en + largo - 1e-6 && k.inicio + k.largo > en + 1e-6) { double fin = 0; for (auto& q : p->clips) fin = juce::jmax (fin, q.inicio + q.largo); en = std::ceil (fin / cp - 1e-6) * cp; break; }
        Clip k; k.inicio = en; k.largo = largo; k.nombre = "Ritmo"; k.notas = std::move (n); cambiar ([&] { p->clips.push_back (k); }); return tx ("Puesto en el compás ") + String (juce::roundToInt (en / cp) + 1);
    }
    static juce::Colour colorDe (int i) { return hefesto::colorPad (i * 3 + 4); }

    //==== En el escritorio cada cancion tiene su carpeta en Exportaciones, con todo lo suyo dentro
    static bool deEscritorio() { return propios::raiz() != juce::File(); }
    static juce::File exportaciones() { return propios::raiz().getChildFile ("Exportaciones"); } static juce::File proyectos() { return propios::raiz().getChildFile ("Proyectos"); }
    juce::File carpetaCancion()
    {
        if (! deEscritorio()) return carpetaOlimpo();
        if (proyecto == juce::File()) proyecto = proyectos().getChildFile (juce::File::createLegalFileName (nombre.isEmpty() ? tx ("Canción ") + juce::Time::getCurrentTime().formatted ("%Y-%m-%d") : nombre)).getNonexistentSibling();
        proyecto.createDirectory(); return proyecto;
    }
    void soltarCarpeta() { if (deEscritorio() && proyecto.isDirectory() && proyecto.getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0) { proyecto.deleteFile(); proyecto = juce::File(); } } // si al final no se uso
    // La cancion se guarda junto a lo exportado. La version anterior no se pierde
    void guardarProyecto()
    {
        if (! deEscritorio()) return; const auto d = carpetaCancion(), f = d.getChildFile (juce::File::createLegalFileName (nombre.isEmpty() ? d.getFileName() : nombre) + ".olimpo");
        if (f.existsAsFile()) { const auto v = d.getChildFile ("Versiones anteriores"); v.createDirectory(); f.copyFileTo (v.getChildFile (f.getFileNameWithoutExtension() + " " + f.getLastModificationTime().formatted ("%Y-%m-%d %H-%M-%S") + ".olimpo")); } if (guardar (f)) { sinGuardar = 0; proyecto.getChildFile ("Autoguardado.olimpo").deleteFile(); }
    }
    // Ponerle nombre lleva sus archivos a la carpeta con ese nombre. Con otro nombre se hace una copia y la anterior queda igual
    bool guardarComo (const String& n)
    {
        const auto legal = juce::File::createLegalFileName (n).trim(); if (legal.isEmpty() || ! deEscritorio()) return false; const auto antes = proyecto; if (antes == juce::File() || antes.getFileName() != legal)
        {
            const auto d = proyectos().getChildFile (legal).getNonexistentSibling(); if (antes.isDirectory()) { if (! (nombre.isEmpty() && antes.isAChildOf (proyectos()) ? antes.moveFileTo (d) : antes.copyDirectoryTo (d))) { aviso = tx ("No se pudo guardar con ese nombre."); return false; } auto muda = [&] (const AudioPtr& a) { if (a != nullptr && a->archivo.isAChildOf (antes)) a->archivo = d.getChildFile (a->archivo.getRelativePathFrom (antes)); }; for (auto& p : c.pistas) { muda (p->congelada); for (auto& k : p->clips) muda (k.audio); } } proyecto = d;
        }
        nombre = n.trim(); guardarProyecto(); const bool ok = sinGuardar == 0; aviso = ok ? "Proyecto guardado en " + proyecto.getFileName() + "." : tx ("No se pudo guardar ahí."); ++revision; return ok;
    }
    // Cada pocos minutos, por si se va la luz. No toca lo que el usuario guardo
    void autoguardar() { if (! deEscritorio() || sinGuardar == 0 || sinGuardar == autoGuardado || ocupado || escritor != nullptr || motor.tocando || (c.pistas.empty() && proyecto == juce::File())) return; autoGuardado = sinGuardar; guardar (carpetaCancion().getChildFile ("Autoguardado.olimpo")); }
    // Si la carpeta de la cancion se movio, sus archivos se buscan dentro de ella
    juce::File hallar (const String& ruta) const
    {
        if (! juce::File::isAbsolutePath (ruta)) return {}; const juce::File f (ruta); if (f.existsAsFile() || proyecto == juce::File()) return f; for (auto* s : { "Grabaciones", "Samples", "Congeladas" }) if (const auto g = proyecto.getChildFile (s).getChildFile (f.getFileName()); g.existsAsFile()) return g; return f;
    }

    //==== El plugin: una sola pista con varios instrumentos a la vez y sin nada escrito. Lo demas es un proyecto de los de antes
    bool esRack() const
    {
        if (c.pistas.empty()) return c.master.empty(); if (c.pistas.size() != 1 || ! c.master.empty()) return false; const auto& p = *c.pistas[0];
        if (p.audio || p.automatica || p.congelada != nullptr || ! p.clips.empty() || p.mandos->mudo.load()) return false; for (auto& k : c.canales) if (! k->efectos.empty() || k->mandos->mudo.load()) return false; return true;
    }
    PistaPtr rack()
    {
        if (c.pistas.empty()) { auto p = std::make_shared<Pista>(); p->nombre = "Olimpo"; p->color = juce::Colour (0xffe0b04b); cambiar ([&] { c.pistas.push_back (p); }, false); motor.armada = 0; } return c.pistas[0];
    }
    // El sonido se busca por su nombre: una version mas nueva del instrumento puede tenerlo en otro sitio de la lista
    static int programaDe (juce::AudioProcessor& p, const Timbre& t)
    {
        auto es = [&] (int i) { const auto n = p.getProgramName (i); return n == t.nombre || n.endsWith (": " + t.nombre); }; const int n = p.getNumPrograms(); if (t.indice < n && es (t.indice)) return t.indice; for (int i = 0; i < n; ++i) if (es (i)) return i; return -1;
    }
    bool aplicar (Unidad& u, const Timbre& t)
    {
        if (u.p == nullptr) return false; u.sonido = t.nombre;
        if (auto* h = dynamic_cast<hefesto::Procesador*> (u.p.get())) { h->ponerKit (t.indice); h->poner ("modo", 1); return true; } if (t.clase == cMio) return true;
        if (t.inst == "hermes") { const auto l = presetsHermes(); for (int k = 0; k < l.size(); ++k) if (l[k].fromFirstOccurrenceOf ("|", false, false) == t.nombre) return ponerPresetHermes (*u.p, k); return false; }
        const int i = programaDe (*u.p, t); if (i < 0) { aviso = u.nombre + tx (" no tiene ese sonido. Actualízalo."); return false; }
        if (u.p->getCurrentProgram() == i) u.p->setCurrentProgram (i > 0 ? i - 1 : i + 1); u.p->setCurrentProgram (i); return true; // al volver a elegirlo se quitan los cambios hechos a mano
    }
    // en: que parte cambia. nueva: suma otra encima de las que hay. Devuelve en que parte quedo, o -1
    static constexpr int kPartes = 8;
    int ponerTimbre (const Timbre& t, int en, bool nueva)
    {
        if (ocupado || ! esRack()) return -1; auto p = rack(); auto& v = p->instrumentos; nueva = nueva || en < 0 || en >= (int) v.size(); if (nueva && (int) v.size() >= kPartes) { aviso = tx ("Caben ocho instrumentos a la vez. Quita uno antes."); return -1; }
        if (! nueva && v[(size_t) en]->tipo == t.inst && ! v[(size_t) en]->falta()) { const bool ok = aplicar (*v[(size_t) en], t); cambiar ([] {}, false); return ok ? en : -1; }
        auto u = nuevaUnidad (t.inst); if (u->falta()) { if (aviso.isEmpty()) aviso = tx ("No se pudo abrir ese instrumento."); return -1; } aplicar (*u, t);
        if (! nueva) { auto& q = *v[(size_t) en]; u->bajo = q.bajo; u->alto = q.alto; u->sube = q.sube; u->midi = q.midi; u->vol = q.vol.load(); u->pan = q.pan.load(); } cambiar ([&] { if (nueva) v.push_back (u); else v[(size_t) en] = u; }, false); return nueva ? (int) v.size() - 1 : en;
    }
    bool ponerCombo (const Combo& k)
    {
        if (ocupado || ! esRack()) return false; std::vector<UnidadPtr> l; for (auto& x : k.partes)
        {
            const auto* t = buscarTimbre (x.inst, tx (x.nombre)); if (t == nullptr) return false; auto u = nuevaUnidad (t->inst); if (u->falta()) return false; aplicar (*u, *t); u->bajo = x.bajo; u->alto = x.alto; u->sube = x.sube; u->vol = x.vol; u->pan = x.pan; l.push_back (u);
        }
        auto p = rack(); cambiar ([&] { p->instrumentos = l; }, false); for (int i = 0; i < kToques; ++i) *mandos[(size_t) i] = k.toques[i]; return true;
    }
    // Junta los instrumentos de un proyecto de los de antes. Lo escrito en las pistas se guarda en "previo" por si se quiere volver
    void pasarARack()
    {
        if (ocupado || esRack()) return; terminarToma(); motor.tocando = false; previo = arbol(); std::vector<UnidadPtr> l, ef; const bool una = c.pistas.size() == 1; for (auto& p : c.pistas) { for (auto& u : p->instrumentos) if ((int) l.size() < kPartes) { auto x = u->falta() ? despertar (*u) : u; x->vol = juce::jlimit (-60.f, 6.f, x->vol.load() + p->mandos->vol.load()); x->pan = juce::jlimit (-1.f, 1.f, x->pan.load() + p->mandos->pan.load()); l.push_back (x); } if (una) for (auto& u : p->efectos) ef.push_back (u); }
        auto p = std::make_shared<Pista>(); p->nombre = "Olimpo"; p->color = juce::Colour (0xffe0b04b); p->instrumentos = l; p->efectos = ef; Cancion n; n.tempo = c.tempo; n.compas = c.compas; n.pistas.push_back (p); atras.clear(); adelante.clear(); cambiar ([&] { std::swap (c, n); }, false); motor.armada = 0; ++cambioCancion;
    }
    void deshacerRack() { if (! previo.isValid()) return; const auto v = previo; previo = {}; ponerArbol (v); }

    // Pone un instrumento o un efecto en una lista. cambiarlo: ocupa el sitio de los que hubiera
    bool sumarUnidad (std::vector<UnidadPtr>& v, const String& tipo, bool cambiarlo = false)
    {
        auto u = nuevaUnidad (tipo); if (u->falta()) { if (aviso.isEmpty()) aviso = tx ("No se pudo abrir ese plugin."); return false; } if (auto* h = dynamic_cast<hefesto::Procesador*> (u->p.get())) h->poner ("modo", 1); cambiar ([&] { if (cambiarlo) v.clear(); v.push_back (u); }, false); return true;
    }
    PistaPtr nuevaPista (const String& tipo) // vacio: pista de audio
    {
        auto p = std::make_shared<Pista>(); p->color = juce::Colour (colorDe ((int) c.pistas.size())); p->audio = tipo.isEmpty(); p->canal = c.canalLibre(); p->nombre = p->audio ? String ("Audio") : String();
        if (! p->audio)
        {
            auto u = nuevaUnidad (tipo); if (u->falta()) return nullptr;
            p->nombre = u->nombre; if (const auto prod = producto (tipo); prod.id.isNotEmpty() && ! prod.propio) p->color = juce::Colour (prod.color);
            if (auto* h = dynamic_cast<hefesto::Procesador*> (u->p.get()))
            {
                h->poner ("modo", 1); if (c.pistas.empty()) ponerTempo (h->gen (hefesto::gTempo));
                Clip k; k.largo = 4 * c.compas.negras(); k.nombre = "Ritmo A"; k.notas.push_back ({ 0, k.largo, hefesto::kNotaPatron, 0.8f }); p->clips.push_back (k); // suena el patron A
            }
            p->instrumentos.push_back (u);
        }
        int igual = 1; const auto base = p->nombre; for (bool otra = true; otra;) { otra = false; for (auto& q : c.pistas) if (q->nombre == p->nombre) { p->nombre = base + " " + String (++igual); otra = true; } }
        cambiar ([&] { c.pistas.push_back (p); }); return p;
    }
    // Donde escribir las primeras notas de una pista. Devuelve cual es
    int clipInicial (PistaPtr p, double en) { Clip k; k.inicio = juce::jmax (0.0, en); k.largo = 4 * c.compas.negras(); if (p->soloRitmo()) { k.nombre = "Ritmo A"; k.notas.push_back ({ 0, k.largo, hefesto::kNotaPatron, 0.8f }); } cambiar ([&] { p->clips.push_back (k); }, false); return (int) p->clips.size() - 1; }
    // Una pista vacia con su nombre y su color, para las plantillas
    PistaPtr pistaVacia (const String& n, juce::Colour color, bool audio) { auto p = std::make_shared<Pista>(); p->nombre = n; p->color = color; p->audio = audio; p->canal = c.canalLibre(); c.pistas.push_back (p); return p; }

    //==== Automatizaciones: una pista aparte cuyos clips son curvas
    String nombreDestino (const Destino& d) const
    {
        if (d.que == Destino::volMaster) return "Volumen general"; const auto n = d.que == Destino::mando ? d.nombre : tx (nombreQue (d.que)); String de = d.que == Destino::volCanal || d.que == Destino::panCanal ? "Canal " + String (d.canal) : String ("(ya no existe)");
        for (auto& p : c.pistas) { if (p->id == d.de) de = p->nombre; for (auto* l : { &p->instrumentos, &p->efectos }) for (auto& u : *l) if (u->id == d.de) de = p->nombre + (u->nombre == p->nombre ? String() : ", " + u->nombre); } for (int i = 1; i <= kCanales; ++i) for (auto& u : c.canal (i)->efectos) if (u->id == d.de) de = nombreCanal (i) + ", " + u->nombre; for (auto& u : c.master) if (u->id == d.de) de = "Master, " + u->nombre; return de + ": " + n;
    }
    String nombreCanal (int i) const { if (i < 1) return "Master"; if (auto* k = c.canal (i); k != nullptr && k->nombre.isNotEmpty()) return k->nombre; String s; for (auto& p : c.pistas) if (! p->automatica && p->canal == i) s << (s.isEmpty() ? "" : ", ") << p->nombre; return s.isEmpty() ? "Canal " + String (i) : s; }
    juce::Colour colorCanal (int i) const { for (auto& p : c.pistas) if (! p->automatica && p->canal == i) return p->color; return col::tenue; }
    float valorDe (const Destino& d) { if (d.que == Destino::mando) { float v = 0.5f; cadaUnidad ([&] (Unidad& u) { if (u.id == d.de && u.p != nullptr) if (auto* m = mandoDe (*u.p, d)) v = m->getValue(); }); return v; } if (d.que == Destino::volMaster) return faderDeDb (motor.volumen.load()); std::shared_ptr<Mandos> m; for (auto& p : c.pistas) if (p->id == d.de) m = p->mandos; if (d.canal > 0) m = c.canal (d.canal)->mandos; if (m == nullptr) return 0.5f; return d.que == Destino::volPista || d.que == Destino::volCanal ? faderDeDb (m->vol.load()) : m->pan.load() * 0.5f + 0.5f; }
    PistaPtr nuevaAutomatizacion (const Destino& d)
    {
        auto p = std::make_shared<Pista>(); p->automatica = true; p->color = juce::Colour (0xffb8862b); p->nombre = d.que == Destino::mando ? d.nombre : nombreDestino (d); p->destinos.push_back (d); const float v = valorDe (d); Clip k; k.nombre = p->nombre; const double cp = c.compas.negras(); k.inicio = std::floor (juce::jmax (0.0, motor.posicion.load()) / cp + 1e-6) * cp; k.largo = 4 * cp; k.puntos = { { 0, v, 0 }, { k.largo, v, 0 } }; p->clips.push_back (k); cambiar ([&] { c.pistas.push_back (p); }, false); return p;
    }
    void sumarDestino (PistaPtr p, const Destino& d) { for (auto& x : p->destinos) if (x.igual (d)) { aviso = tx ("Esa automatización ya mueve ese mando."); return; } cambiar ([&] { p->destinos.push_back (d); }, false); }
    // El ultimo mando que se movio en cualquier plugin
    bool ultimoMando (Destino& d) { juce::int64 t = 0; cadaUnidad ([&] (Unidad& u) { if (u.p == nullptr || u.oido.cual.load() < 0 || u.oido.cuando.load() <= t) return; const auto& l = u.p->getParameters(); const int i = u.oido.cual.load(); if (i >= l.size()) return; t = u.oido.cuando.load(); d = {}; d.de = u.id; d.indice = i; d.clave = claveDe (l[i]); d.nombre = l[i]->getName (60); }); return t > 0; }
    void ponerSalida (int de, int a) { auto* k = c.canal (de); if (k == nullptr || a == k->salida) return; if (a > 0 && c.llega (a, de)) { aviso = tx ("Así el sonido daría vueltas sin salir. Elige otro canal."); return; } cambiar ([&] { k->salida = juce::jlimit (0, kCanales, a); }, false); }
    void ponerCompas (Compas x) { if (x != c.compas) cambiar ([&] { c.compas = x; }, false); }

    bool congelada (const PistaPtr& p) { if (p->congelada == nullptr) return false; aviso = tx ("Esta pista está congelada. Descongélala para cambiarla."); return true; }

    // Un audio cortado en trozos, listo para tocarlo: queda sonando en su orden
    PistaPtr trocear (const juce::File& f, double beat)
    {
        auto p = nuevaPista ("dioniso"); if (p == nullptr) return nullptr; auto& d = *p->instrumentos[0]->p; std::vector<Nota> n; double l = 4; if (! dionisoPonerAudio (d, f) || ! dionisoNotas (d, n, l)) { aviso = "No se pudo leer " + f.getFileName(); cambiar ([&] { c.pistas.erase (std::remove (c.pistas.begin(), c.pistas.end(), p), c.pistas.end()); }, false); return nullptr; }
        cambiar ([&] { Clip k; k.inicio = beat; k.largo = l; k.notas = n; k.nombre = f.getFileNameWithoutExtension(); p->clips.push_back (k); }); return p;
    }
    bool ponerSample (const juce::File& f, PistaPtr p, double beat)
    {
        auto a = leerAudio (f); if (a != nullptr) igualarFrecuencia (*a, motor.frecuencia()); if (a == nullptr) { aviso = "No se pudo leer " + f.getFileName(); return false; }
        if (! f.isAChildOf (carpetaCancion())) // copia propia, para que la cancion no se quede sin el si se mueve el original
        {
            const auto dir = carpetaCancion().getChildFile ("Samples"); dir.createDirectory(); auto d = dir.getChildFile (f.getFileName());
            if (! (d.existsAsFile() && d.hasIdenticalContentTo (f))) { d = d.getNonexistentSibling(); if (! f.copyFileTo (d)) d = f; }
            a->archivo = d;
        }
        if (p == nullptr || ! p->audio) p = nuevaPista ({}); if (congelada (p)) return false;
        Clip k; k.inicio = beat; k.audio = a; k.nombre = a->nombre; k.largo = juce::jmax (0.05, a->segundos() * c.tempo / 60.0); cambiar ([&] { p->clips.push_back (k); }); return true;
    }
    void ponerTempo (double t)
    {
        t = juce::jlimit (40.0, 240.0, t); if (std::abs (t - c.tempo) < 0.005) return;
        std::vector<PistaPtr> frias; for (auto& p : c.pistas) if (p->congelada != nullptr) frias.push_back (p);
        cambiar ([&] { const double r = t / c.tempo; c.tempo = t; for (auto& p : c.pistas) for (auto& k : p->clips) if (k.audio != nullptr) k.largo *= r; }, false); // los samples duran lo mismo en segundos
        for (auto& p : frias) descongelar (p); if (! frias.empty()) aviso = tx ("Al cambiar el tempo se descongelaron las pistas congeladas.");
    }

    //==== Grabar
    String microfono; int ajuste = 0; bool conCuenta = true, midiAlGrabar = false; // ajuste: milisegundos que se adelanta cada toma
    static juce::File archivoGrabar() { return archivoCatalogo().getSiblingFile ("grabar.txt"); }
    void leerGrabar() { const auto l = juce::StringArray::fromLines (archivoGrabar().loadFileAsString()); if (l.size() < 5) { motor.metronomo = true; return; } microfono = l[0]; ajuste = juce::jlimit (-300, 300, l[1].getIntValue()); motor.metronomo = l[2] == "1"; motor.escuchar = l[3] == "1"; conCuenta = l[4] == "1"; }
    void guardarGrabar() const { archivoGrabar().getParentDirectory().createDirectory(); archivoGrabar().replaceWithText (microfono + "\n" + String (ajuste) + "\n" + (motor.metronomo ? "1" : "0") + "\n" + (motor.escuchar ? "1" : "0") + "\n" + (conCuenta ? "1" : "0") + "\n"); }

    // Se deja sonar la cancion un compas antes para entrar a tiempo
    void arrancar() { const bool daw = motor.sigueDaw; const double d = juce::jmax (0.0, motor.posicion.load()); motor.grabaDesde = daw ? Motor::kNada : d; if (! daw) { motor.saltar = conCuenta ? d - c.compas.negras() : d; motor.tocando = true; } }
    void grabarMidi() { arrancar(); motor.grabando = true; }
    bool grabarMicro (PistaPtr p, bool mono, String& error)
    {
        if (ocupado || escritor != nullptr || p == nullptr || p->congelada != nullptr) return false;
        if (! micSimulado) { error = motor.mic.abrir (microfono, motor.frecuencia()); if (error.isNotEmpty()) return false; }
        const auto dir = carpetaCancion().getChildFile ("Grabaciones"); dir.createDirectory(); toma = dir.getChildFile (juce::File::createLegalFileName (p->nombre + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")) + ".wav").getNonexistentSibling();
        auto o = std::make_unique<juce::FileOutputStream> (toma); if (! o->openedOk()) { error = tx ("No se pudo crear el archivo de la grabación."); return false; }
        std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (o.get(), motor.frecuencia(), 2, 24, {}, 0)); if (w == nullptr) { error = tx ("No se pudo crear el archivo de la grabación."); return false; } o.release();
        if (! disco.isThreadRunning()) disco.startThread(); escritor = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (w.release(), disco, 1 << 17); tomaPista = p; tomaMono = mono;
        motor.tomaInicio = Motor::kNada; motor.tomadas = 0; motor.cortada = false; motor.micPista = p.get(); motor.ponerEscritor (escritor.get()); arrancar(); motor.tomando = true; return true;
    }
    bool grabandoMicro() const { return escritor != nullptr; }
    void vigilarToma() { if (escritor == nullptr) { esperaToma = 0; return; } const bool suena = motor.tocando || motor.sigueDaw; if (motor.cortada || (! suena && ++esperaToma > 3)) terminarToma(); else if (suena) esperaToma = 0; }
    void terminarToma()
    {
        if (escritor == nullptr) return; motor.tomando = false; motor.ponerEscritor (nullptr); escritor.reset(); motor.tocando = false; motor.micPista = nullptr; if (! micSimulado) motor.mic.cerrar(); auto p = tomaPista; tomaPista = nullptr;
        const double retraso = juce::jlimit (0.0, 1.5, motor.tomaRetraso.load() + (sistema.latenciaSalida ? sistema.latenciaSalida() : 2.0 * motor.tamano() / motor.frecuencia()) + motor.latencia() / motor.frecuencia() + ajuste / 1000.0);
        auto a = motor.tomadas > 0 ? leerAudio (toma) : nullptr; if (a == nullptr || a->segundos() < retraso + 0.1) { toma.deleteFile(); aviso = tx ("La grabación fue demasiado corta y no se guardó."); return; }
        const int n = a->datos.getNumSamples(); const float i = a->datos.getMagnitude (0, 0, n), d = a->datos.getMagnitude (1, 0, n);
        // Una interfaz con el micro en una sola entrada grabaria solo por un lado: se lleva al centro
        if (juce::jmin (i, d) < 0.01f * juce::jmax (i, d)) a->datos.copyFrom (i > d ? 1 : 0, 0, a->datos, i > d ? 0 : 1, 0, n); else if (tomaMono) { a->datos.applyGain (1, 0, n, 0.5f); a->datos.addFrom (1, 0, a->datos, 0, 0, n, 0.5f); a->datos.copyFrom (0, 0, a->datos, 1, 0, n); }
        escribirWav (toma, a->datos, a->sr, 24); a->dibujar(); Clip k; k.inicio = juce::jmax (0.0, motor.tomaInicio.load()); k.audio = a; k.nombre = "Toma " + String (++numeroToma); k.salto = retraso; k.largo = (a->segundos() - retraso) * c.tempo / 60.0;
        cambiar ([&] { p->clips.push_back (k); }); motor.posicion = k.inicio;
        aviso = juce::jmax (i, d) < 0.002f ? tx ("No llegó sonido. Revisa el micrófono elegido y el permiso de micrófono en la configuración de privacidad de Windows.") : juce::jmax (i, d) > 0.999f ? tx ("Toma guardada, pero entró demasiado fuerte y se saturó. Baja la entrada y repítela.") : tx ("Toma guardada. Pulsa Play para escucharla.");
    }
    // Pone la cadena del genero en la pista. tono: -1 no se sabe, 0 a 11 mayores, 12 a 23 menores
    bool ponerSonido (PistaPtr p, int f, int g, bool mujer, int tono)
    {
        if (p == nullptr || congelada (p) || f <= fGeneral || g < 0) return false; UnidadPtr u; for (auto& x : p->efectos) if (x->tipo == "polytheist" && ! x->falta()) { u = x; break; }
        const bool nueva = u == nullptr; if (nueva) u = nuevaUnidad ("polytheist"); if (u->falta()) return false; const auto r = receta (f, g, mujer);
        if (! polytheist::poner (*u->p, r.activos.c_str(), r.orden.c_str(), r.valores.c_str(), r.volumen, tx (fuente (f).nombre) + " " + tx (genero (g)), tono < 0 ? 0 : tono % 12, tono < 0 ? 0 : tono < 12 ? 1 : 2)) return false;
        cambiar ([&] { if (nueva) p->efectos.insert (p->efectos.begin(), u); p->fuente = f; p->genero = g; p->mujer = mujer; }, false); return true;
    }
    int tonoCancion() const // -1 si no se ha elegido, para que el afinador no corrija a notas que no son
    {
        if (c.raiz == 0 && c.escala == 0) return -1; const auto& e = escala (c.escala).pasos; for (int k : { 0, 3, 5, 7, 10, 2, 8, 9, 1, 4, 6, 11 }) { bool cabe = true; for (int n : e) { const int q = (n - k + 12) % 12; cabe = cabe && (q == 0 || q == 2 || q == 4 || q == 5 || q == 7 || q == 9 || q == 11); } if (cabe) return k == 3 ? 12 + c.raiz : (c.raiz + k) % 12; } return -1;
    }

    //==== Archivos MIDI
    bool ponerMidi (const juce::File& f, const String& instrumento, double beat)
    {
        double t = 0; const auto partes = leerMidi (f, t); if (partes.empty()) { aviso = tx ("Ese archivo MIDI no tiene notas."); return false; } const bool vacia = c.final_() <= 0; bool algo = false;
        for (auto& x : partes)
        {
            auto p = nuevaPista (x.bateria ? String ("hefesto") : instrumento); if (p == nullptr) continue; double fin = 1; Clip k; k.inicio = beat; k.nombre = x.nombre; k.notas = x.notas; for (auto& n : k.notas) { if (x.bateria) n.tono = golpeHefesto (n.tono); fin = juce::jmax (fin, n.inicio + n.largo); }
            k.largo = std::ceil (fin / c.compas.negras() - 1e-6) * c.compas.negras(); cambiar ([&] { p->clips.clear(); p->clips.push_back (k); p->nombre = x.nombre; }, false); algo = true;
        }
        if (algo && vacia && t >= 40 && t <= 240) ponerTempo (t); if (algo) aviso = f.getFileName() + tx (" abierto en ") + String (partes.size()) + (partes.size() == 1 ? " pista." : " pistas."); return algo;
    }
    // Un .mid soltado encima de una pista con instrumento: sus notas entran ahi, sin preguntar
    bool ponerMidiEn (const juce::File& f, PistaPtr p, double beat)
    {
        if (p == nullptr || p->audio || p->automatica || congelada (p)) return false; double t = 0; const auto partes = leerMidi (f, t); if (partes.empty()) { aviso = tx ("Ese archivo MIDI no tiene notas."); return false; } Clip k; k.inicio = beat; k.nombre = partes[0].nombre.startsWith ("MIDI ") ? f.getFileNameWithoutExtension() : partes[0].nombre; double fin = 0.25; const bool pads = p->soloRitmo(); for (auto& x : partes) for (auto n : x.notas) { if (pads && x.bateria) n.tono = golpeHefesto (n.tono); fin = juce::jmax (fin, n.inicio + n.largo); k.notas.push_back (n); }
        const double cp = c.compas.negras(); k.largo = juce::jmax (1.0, std::ceil (fin / cp - 1e-3)) * cp; cambiar ([&] { p->clips.push_back (k); }); return true;
    }
    bool exportarMidi (const juce::File& f, PistaPtr p) { if (! escribirMidi (f, c, p)) { aviso = tx ("No hay notas que guardar o no se pudo escribir ahí."); return false; } exportados = { { f, f.getFileName() } }; guardarProyecto(); aviso = tx ("MIDI listo. Arrástralo a tu DAW o abre su carpeta."); ++revision; return true; }

    //==== Congelar: guarda el sonido de la pista y saca sus plugins de la memoria
    void congelar (PistaPtr p)
    {
        double fin = 0; for (auto& k : p->clips) fin = juce::jmax (fin, k.inicio + k.largo);
        if (fin <= 0 || p->congelada != nullptr) { aviso = tx ("La pista está vacía: no hay nada que congelar."); return; }
        int i = 0; while (c.pistas[(size_t) i] != p) ++i;
        auto b = std::make_shared<juce::AudioBuffer<float>>(); auto ok = std::make_shared<bool> (false); const auto f = carpetaCancion().getChildFile ("Congeladas").getChildFile (p->id.toString() + "-" + String::toHexString (juce::Random::getSystemRandom().nextInt()) + ".wav");
        empezar (tx ("Congelando ") + p->nombre, [this, b, ok, i, fin, f] (Render& r) { *ok = motor.renderizar (c, i, 0, fin, 8, *b, [&r] (float v) { r.avance = v; return ! r.threadShouldExit(); }) && escribirWav (f, *b, motor.frecuencia(), 32); },
            [this, b, ok, p, f]
            {
                if (! *ok) { aviso = "No se pudo congelar la pista."; return; }
                auto a = std::make_shared<Audio>(); a->datos = std::move (*b); a->sr = motor.frecuencia(); a->archivo = f; a->nombre = p->nombre; a->dibujar();
                cambiar ([&] { p->congelada = a; for (auto* v : { &p->instrumentos, &p->efectos }) for (auto& u : *v) u = dormida (*u); }, false);
                aviso = p->nombre + tx (" congelada: sus plugins ya no ocupan memoria.");
            });
    }
    static UnidadPtr dormida (Unidad& u)
    {
        auto n = std::make_shared<Unidad>(); n->id = u.id; n->tipo = u.tipo; n->nombre = u.nombre; n->activa = u.activa.load(); n->bajo = u.bajo; n->alto = u.alto; n->sube = u.sube; n->vol = u.vol.load(); n->pan = u.pan.load();
        if (u.p != nullptr) u.p->getStateInformation (n->estado); else n->estado = u.estado; return n;
    }
    void descongelar (PistaPtr p)
    {
        std::vector<UnidadPtr> a, b; for (auto& u : p->instrumentos) a.push_back (despertar (*u)); for (auto& u : p->efectos) b.push_back (despertar (*u));
        cambiar ([&] { p->instrumentos = a; p->efectos = b; p->congelada = nullptr; }, false);
    }
    UnidadPtr despertar (Unidad& u) { auto n = nuevaUnidad (u.tipo, u.estado); n->id = u.id; n->activa = u.activa.load(); n->bajo = u.bajo; n->alto = u.alto; n->sube = u.sube; n->midi = u.midi; n->sonido = u.sonido; n->vol = u.vol.load(); n->pan = u.pan.load(); return n; }

    //==== Exportar a WAV
    // Todo lo que se puede elegir en la ventana de exportar
    struct Pedido { bool mezcla = true, pistas = false, canales = false, midi = false; enum Rango { todo, bucle, trozo }; int rango = todo; double desde = 0, hasta = 16; String tipo = "wav"; ::exportar::Calidad calidad; double frecuencia = 0; bool porMaster = false, normalizar = false; double cola = 8; juce::File carpeta; String nombre; };
    struct Parte { int cual = -1, modo = Motor::cruda; String nombre; };
    std::vector<Parte> partesDe (const Pedido& q) const
    {
        std::vector<Parte> l; const auto b = q.nombre.isNotEmpty() ? q.nombre : nombre.isEmpty() ? tx ("Canción") : nombre; if (q.mezcla) l.push_back ({ -1, Motor::cruda, b });
        if (q.pistas) for (int i = 0; i < (int) c.pistas.size(); ++i) if (auto& p = *c.pistas[(size_t) i]; ! p.automatica && ! p.clips.empty()) l.push_back ({ i, Motor::conCanal, b + " - " + p.nombre });
        if (q.canales) for (int i = 1; i <= kCanales; ++i) { bool suena = false; for (auto& p : c.pistas) suena = suena || (! p->automatica && ! p->clips.empty() && c.llega (p->canal, i) && p->canal > 0); if (suena) l.push_back ({ i, Motor::delCanal, b + " - Canal " + String (i) + " " + nombreCanal (i) }); } return l;
    }
    void exportar (const Pedido& q, std::function<void()> alTerminar = {})
    {
        const double a = q.rango == Pedido::bucle ? c.bucleDesde : q.rango == Pedido::trozo ? q.desde : 0, z = q.rango == Pedido::bucle ? c.bucleHasta : q.rango == Pedido::trozo ? q.hasta : c.final_(); if (z <= a) { aviso = tx ("No hay nada que exportar en ese trozo."); return; }
        const auto lista = partesDe (q); if (lista.empty() && ! q.midi) { aviso = tx ("Elige qué quieres exportar."); return; } const auto dir = q.carpeta != juce::File() ? q.carpeta : carpetaExportar(); if (! dir.createDirectory().wasOk()) { aviso = tx ("No se pudo guardar ahí. Prueba con otra carpeta."); return; }
        auto hechos = std::make_shared<std::vector<Exportado>>(); auto error = std::make_shared<String>(); auto falta = std::make_shared<bool> (false); const double sr = q.frecuencia > 0 ? q.frecuencia : motor.frecuencia(); if (q.midi) { const auto f = dir.getChildFile (juce::File::createLegalFileName (q.nombre.isNotEmpty() ? q.nombre : nombre.isEmpty() ? tx ("Canción") : nombre) + ".mid").getNonexistentSibling(); if (escribirMidi (f, c, nullptr)) hechos->push_back ({ f, f.getFileName() }); }
        empezar ("Exportando", [this, lista, hechos, error, falta, dir, a, z, q, sr] (Render& r)
        {
            float hecho = 0; for (auto& u : lista)
            {
                juce::AudioBuffer<float> b; *falta = true; if (! motor.renderizar (c, u.cual, a, z, q.cola, b, [&] (float v) { r.avance = (hecho + v) / (float) lista.size(); return ! r.threadShouldExit(); }, u.modo, q.porMaster)) return; ++hecho; const float pico = b.getMagnitude (0, b.getNumSamples());
                if (pico > 0.999f || (q.normalizar && pico > 1.0e-4f)) b.applyGain (0.999f / pico); const auto f = dir.getChildFile (juce::File::createLegalFileName (u.nombre) + "." + q.tipo).getNonexistentSibling(); if (! ::exportar::guardar (f, b, sr, *error, q.calidad)) return; hechos->push_back ({ f, u.nombre }); *falta = false;
            }
        }, [this, hechos, error, falta, alTerminar] { exportados = *hechos; if (! hechos->empty()) guardarProyecto(); aviso = ! *falta && ! hechos->empty() ? (hechos->size() == 1 ? tx ("Archivo listo. Arrástralo a tu pista o abre su carpeta.") : String (hechos->size()) + " archivos listos.") : error->isNotEmpty() ? *error : tx ("La exportación no se completó."); ++revision; if (alTerminar) alTerminar(); }, sr);
    }

    enum Que { todaLaCancion, soloBucle, unaPista, cadaPista };
    // La ultima carpeta elegida se recuerda para la proxima vez
    static juce::File archivoDestino() { return archivoCatalogo().getSiblingFile ("exportar.txt"); }
    juce::File carpetaExportar() { if (deEscritorio()) return exportaciones().getChildFile (juce::File::createLegalFileName (nombre.isEmpty() ? tx ("Canción") : nombre)); const auto s = archivoDestino().loadFileAsString().trim(); if (juce::File::isAbsolutePath (s) && juce::File (s).isDirectory()) return juce::File (s); return carpetaOlimpo().getChildFile ("Exportados"); }
    static void recordarCarpeta (const juce::File& d) { archivoDestino().getParentDirectory().createDirectory(); archivoDestino().replaceWithText (d.getFullPathName()); }
    String nombreExportar (Que que, PistaPtr p) const { const auto b = nombre.isEmpty() ? tx ("Canción") : nombre; return juce::File::createLegalFileName (que == unaPista && p != nullptr ? b + " - " + p->nombre : que == soloBucle ? b + " (bucle)" : b); }

    // destino: el archivo, que decide el formato por su extension, o la carpeta si son varias pistas
    void exportar (Que que, PistaPtr p, juce::File destino, std::function<void()> alTerminar = {}, String tipo = "wav")
    {
        const double a = que == soloBucle ? c.bucleDesde : 0, z = que == soloBucle ? c.bucleHasta : c.final_(); if (z <= a) { aviso = tx ("La canción está vacía: añade algo antes de exportar."); return; }
        struct Uno { int via; String nombre; }; std::vector<Uno> lista; const auto base = nombre.isEmpty() ? tx ("Canción") : nombre;
        if (que == unaPista || que == cadaPista) { for (int i = 0; i < (int) c.pistas.size(); ++i) if ((que == cadaPista || c.pistas[(size_t) i] == p) && ! c.pistas[(size_t) i]->automatica && ! c.pistas[(size_t) i]->clips.empty()) lista.push_back ({ i, base + " - " + c.pistas[(size_t) i]->nombre }); }
        else lista.push_back ({ -1, base + (que == soloBucle ? " (bucle)" : "") });
        if (lista.empty()) { aviso = tx ("Esa pista está vacía."); return; }
        auto hechos = std::make_shared<std::vector<Exportado>>(); auto error = std::make_shared<String>(); empezar ("Exportando", [this, lista, hechos, destino, que, a, z, tipo, error] (Render& r)
        {
            float hecho = 0; for (auto& u : lista)
            {
                juce::AudioBuffer<float> b; if (! motor.renderizar (c, u.via, a, z, 8, b, [&] (float v) { r.avance = (hecho + v) / (float) lista.size(); return ! r.threadShouldExit(); }, Motor::conCanal)) return; ++hecho; // cada pista sale con su volumen, su paneo y su canal
                if (const float pico = b.getMagnitude (0, b.getNumSamples()); pico > 0.999f) b.applyGain (0.999f / pico); // nunca se satura el archivo
                const auto f = que == cadaPista ? destino.getChildFile (juce::File::createLegalFileName (u.nombre) + "." + tipo).getNonexistentSibling() : destino; if (::exportar::guardar (f, b, motor.frecuencia(), *error)) hechos->push_back ({ f, u.nombre });
            }
        }, [this, hechos, error, alTerminar, cuantos = lista.size()] { exportados = *hechos; if (! hechos->empty()) guardarProyecto(); aviso = hechos->size() == cuantos ? tx ("Archivo listo. Arrástralo a tu pista o abre su carpeta.") : error->isNotEmpty() ? *error : tx ("No se pudo exportar. Prueba con otra carpeta."); ++revision; if (alTerminar) alTerminar(); });
    }
    bool trabajando() const { return ocupado; }

    //==== Guardar y abrir
    juce::ValueTree arbol()
    {
        const juce::ScopedLock l (datos); juce::ValueTree v ("Olimpo"); auto pon = [] (juce::ValueTree& t, const char* k, const juce::var& x) { t.setProperty (k, x, nullptr); };
        pon (v, "formato", 2); pon (v, "compas", c.compas.texto()); if (proyecto != juce::File()) pon (v, "proyecto", proyecto.getFileName()); pon (v, "nombre", nombre); pon (v, "tempo", c.tempo); pon (v, "raiz", c.raiz); pon (v, "escala", c.escala); pon (v, "bucle", c.bucle); pon (v, "desde", c.bucleDesde); pon (v, "hasta", c.bucleHasta); pon (v, "vol", motor.volumen.load()); { String s; for (auto* m : mandos) s << m->get() << " "; pon (v, "toques", s.trim()); }
        auto unidad = [&] (const char* clase, Unidad& u) { juce::ValueTree t (clase); pon (t, "uid", u.id.toString()); pon (t, "tipo", u.tipo); pon (t, "nombre", u.nombre); pon (t, "activa", u.activa.load()); pon (t, "bajo", u.bajo); pon (t, "alto", u.alto); pon (t, "sube", u.sube); pon (t, "vol", u.vol.load()); pon (t, "pan", u.pan.load()); if (u.midi > 0) pon (t, "midi", u.midi); if (u.sonido.isNotEmpty()) pon (t, "sonido", u.sonido);
            juce::MemoryBlock m; if (u.p != nullptr) u.p->getStateInformation (m); else m = u.estado; pon (t, "estado", m); return t; };
        for (auto& p : c.pistas)
        {
            juce::ValueTree t ("Pista"); pon (t, "id", p->id.toString()); pon (t, "nombre", p->nombre); pon (t, "color", p->color.toString()); pon (t, "audio", p->audio); pon (t, "vol", p->mandos->vol.load()); pon (t, "pan", p->mandos->pan.load()); pon (t, "mudo", p->mandos->mudo.load()); pon (t, "solo", p->mandos->solo.load()); pon (t, "canal", p->canal); if (p->automatica) pon (t, "automatica", true); pon (t, "fuente", p->fuente); pon (t, "genero", p->genero); pon (t, "mujer", p->mujer);
            if (p->congelada != nullptr) pon (t, "congelada", p->congelada->archivo.getFullPathName());
            for (auto& u : p->instrumentos) t.appendChild (unidad ("Instrumento", *u), nullptr); for (auto& u : p->efectos) t.appendChild (unidad ("Efecto", *u), nullptr);
            for (auto& d : p->destinos) { juce::ValueTree q ("Destino"); pon (q, "que", d.que); pon (q, "de", d.de.toString()); pon (q, "canal", d.canal); pon (q, "indice", d.indice); pon (q, "clave", d.clave); pon (q, "nombre", d.nombre); pon (q, "min", d.min); pon (q, "max", d.max); t.appendChild (q, nullptr); }
            for (auto& k : p->clips)
            {
                juce::ValueTree q ("Clip"); if (! k.puntos.empty()) { String s; for (auto& x : k.puntos) s << x.t << " " << x.v << " " << x.curva << ";"; pon (q, "puntos", s); } pon (q, "inicio", k.inicio); pon (q, "largo", k.largo); pon (q, "nombre", k.nombre); if (k.audio != nullptr) { pon (q, "sample", k.audio->archivo.getFullPathName()); pon (q, "ganancia", k.ganancia); pon (q, "salto", k.salto); }
                String s; for (auto& n : k.notas) s << n.inicio << " " << n.largo << " " << n.tono << " " << n.vel << ";"; if (s.isNotEmpty()) pon (q, "notas", s); if (const auto a = guardarArpegios (k.notas); a.isNotEmpty()) pon (q, "arpegios", a); t.appendChild (q, nullptr);
            }
            v.appendChild (t, nullptr);
        }
        for (int i = 1; i <= kCanales; ++i) if (auto& k = *c.canal (i); k.nombre.isNotEmpty() || ! k.efectos.empty() || k.salida > 0 || k.mandos->vol.load() != 0 || k.mandos->pan.load() != 0 || k.mandos->mudo.load() || k.mandos->solo.load()) { juce::ValueTree t ("Canal"); pon (t, "n", i); pon (t, "nombre", k.nombre); pon (t, "salida", k.salida); pon (t, "vol", k.mandos->vol.load()); pon (t, "pan", k.mandos->pan.load()); pon (t, "mudo", k.mandos->mudo.load()); pon (t, "solo", k.mandos->solo.load()); for (auto& u : k.efectos) t.appendChild (unidad ("Efecto", *u), nullptr); v.appendChild (t, nullptr); }
        for (auto& u : c.master) v.appendChild (unidad ("Master", *u), nullptr); return v;
    }
    bool ponerArbol (const juce::ValueTree& v)
    {
        if (! v.hasType ("Olimpo") || ocupado) return false; terminarToma();
        Cancion n; if (v.hasProperty ("compas")) n.compas = Compas::leer (v["compas"].toString()); n.tempo = juce::jlimit (40.0, 240.0, (double) v.getProperty ("tempo", 120.0)); n.raiz = juce::jlimit (0, 11, (int) v["raiz"]); n.escala = juce::jmax (0, (int) v["escala"]); n.bucle = v["bucle"]; n.bucleDesde = juce::jmax (0.0, (double) v["desde"]); n.bucleHasta = juce::jmax (n.bucleDesde + 0.25, (double) v.getProperty ("hasta", 16.0));
        StringArrayUnico perdidos; proyecto = juce::File(); if (deEscritorio()) { if (abriendo.isDirectory()) proyecto = abriendo; else if (const auto s = v["proyecto"].toString(); s.isNotEmpty() && ! s.containsAnyOf ("\\/:")) for (auto& base : { proyectos(), exportaciones() }) if (const auto d = base.getChildFile (s); proyecto == juce::File() && d.isDirectory() && d.isAChildOf (base)) proyecto = d; }
        auto unidad = [&] (const juce::ValueTree& t, bool dormir)
        {
            juce::MemoryBlock m; if (auto* b = t["estado"].getBinaryData()) m = *b; UnidadPtr u;
            if (dormir) { u = std::make_shared<Unidad>(); u->tipo = t["tipo"].toString(); u->estado = m; } else { u = nuevaUnidad (t["tipo"].toString(), m); if (u->falta()) perdidos.addIfNotAlreadyThere (t["nombre"].toString()); }
            if (const auto s = t["uid"].toString(); s.isNotEmpty()) u->id = juce::Uuid (s); u->nombre = t["nombre"].toString(); u->activa = (bool) t.getProperty ("activa", true); u->bajo = juce::jlimit (0, 127, (int) t.getProperty ("bajo", 0)); u->alto = juce::jlimit (0, 127, (int) t.getProperty ("alto", 127)); u->sube = juce::jlimit (-48, 48, (int) t["sube"]); u->midi = juce::jlimit (0, 16, (int) t["midi"]); u->sonido = t["sonido"].toString(); u->vol = (float) t["vol"]; u->pan = juce::jlimit (-1.f, 1.f, (float) t["pan"]); return u;
        };
        for (const auto& t : v)
        {
            if (t.hasType ("Master")) { n.master.push_back (unidad (t, false)); continue; }
            if (t.hasType ("Canal")) { if (auto* k = n.canal ((int) t["n"])) { k->nombre = t["nombre"].toString(); k->salida = juce::jlimit (0, kCanales, (int) t["salida"]); k->mandos->vol = (float) t["vol"]; k->mandos->pan = juce::jlimit (-1.f, 1.f, (float) t["pan"]); k->mandos->mudo = (bool) t["mudo"]; k->mandos->solo = (bool) t["solo"]; for (const auto& q : t) if (q.hasType ("Efecto")) k->efectos.push_back (unidad (q, false)); } continue; }
            if (! t.hasType ("Pista")) continue;
            auto p = std::make_shared<Pista>(); p->id = juce::Uuid (t["id"].toString()); p->nombre = t["nombre"].toString(); p->color = juce::Colour::fromString (t["color"].toString()); p->audio = t["audio"]; p->automatica = (bool) t["automatica"]; p->canal = juce::jlimit (0, kCanales, (int) t.getProperty ("canal", -1)); if (! t.hasProperty ("canal")) p->canal = juce::jmin (kCanales, (int) n.pistas.size() + 1); // las canciones de antes no tenian mixer
            p->mandos->vol = (float) t["vol"]; p->mandos->pan = juce::jlimit (-1.f, 1.f, (float) t["pan"]); p->mandos->mudo = (bool) t["mudo"]; p->mandos->solo = (bool) t["solo"]; p->fuente = juce::jlimit (-1, (int) kFuentes - 1, (int) t.getProperty ("fuente", -1)); p->genero = juce::jlimit (-1, kGeneros - 1, (int) t.getProperty ("genero", -1)); p->mujer = (bool) t["mujer"];
            if (const auto f = t["congelada"].toString(); juce::File::isAbsolutePath (f)) p->congelada = leerAudio (hallar (f));
            for (const auto& q : t)
            {
                if (q.hasType ("Instrumento")) p->instrumentos.push_back (unidad (q, p->congelada != nullptr)); else if (q.hasType ("Efecto")) p->efectos.push_back (unidad (q, p->congelada != nullptr));
                else if (q.hasType ("Destino")) { Destino d; d.que = juce::jlimit (0, Destino::kQue - 1, (int) q["que"]); d.de = juce::Uuid (q["de"].toString()); d.canal = juce::jlimit (0, kCanales, (int) q["canal"]); d.indice = (int) q["indice"]; d.clave = q["clave"].toString(); d.nombre = q["nombre"].toString(); d.min = juce::jlimit (0.f, 1.f, (float) q["min"]); d.max = juce::jlimit (0.f, 1.f, (float) q.getProperty ("max", 1.f)); p->destinos.push_back (d); }
                else if (q.hasType ("Clip"))
                {
                    Clip k; k.inicio = juce::jmax (0.0, (double) q["inicio"]); k.largo = juce::jmax (0.05, (double) q["largo"]); k.nombre = q["nombre"].toString(); k.ganancia = (float) q.getProperty ("ganancia", 1.f); k.salto = juce::jmax (0.0, (double) q["salto"]);
                    if (const auto f = q["sample"].toString(); f.isNotEmpty()) { if (juce::File::isAbsolutePath (f)) k.audio = leerAudio (hallar (f)); if (k.audio != nullptr) igualarFrecuencia (*k.audio, motor.frecuencia()); if (k.audio == nullptr) { perdidos.addIfNotAlreadyThere ("sample " + k.nombre); k.audio = std::make_shared<Audio>(); k.audio->datos.setSize (2, 2); k.audio->datos.clear(); k.audio->archivo = juce::File::isAbsolutePath (f) ? juce::File (f) : juce::File(); k.audio->nombre = k.nombre; } }
                    juce::StringArray notas; notas.addTokens (q["notas"].toString(), ";", ""); for (auto& s : notas) { const auto x = juce::StringArray::fromTokens (s, " ", ""); if (x.size() == 4) k.notas.push_back ({ x[0].getDoubleValue(), juce::jmax (0.01, x[1].getDoubleValue()), juce::jlimit (0, 127, x[2].getIntValue()), juce::jlimit (0.01f, 1.f, x[3].getFloatValue()) }); } leerArpegios (q["arpegios"].toString(), k.notas);
                    juce::StringArray curva; curva.addTokens (q["puntos"].toString(), ";", ""); for (auto& s : curva) { const auto x = juce::StringArray::fromTokens (s, " ", ""); if (x.size() == 3) k.puntos.push_back ({ juce::jmax (0.0, x[0].getDoubleValue()), juce::jlimit (0.f, 1.f, x[1].getFloatValue()), juce::jlimit (-1.f, 1.f, x[2].getFloatValue()) }); } std::stable_sort (k.puntos.begin(), k.puntos.end(), [] (auto& x, auto& y) { return x.t < y.t; });
                    p->clips.push_back (std::move (k));
                }
            }
            n.pistas.push_back (p);
        }
        for (int i = 1; i <= kCanales; ++i) if (n.llega (n.canal (i)->salida, i) && n.canal (i)->salida > 0) n.canal (i)->salida = 0; // nunca en circulo
        atras.clear(); adelante.clear(); nombre = v["nombre"].toString(); motor.volumen = (float) v["vol"]; leerToques (v); motor.armada = n.pistas.empty() ? -1 : 0; ++cambioCancion;
        cambiar ([&] { std::swap (c, n); }, false); if (perdidos.size() > 0) aviso = tx ("Falta: ") + perdidos.joinIntoString (", ") + tx (". Lo demás sí se abrió."); sinGuardar = autoGuardado = 0; return true;
    }
    //==== Varios proyectos abiertos. Solo el que se ve ocupa memoria con sus plugins; los demas esperan guardados aqui
    struct Abierto { String nombre; juce::MemoryBlock estado; juce::File proyecto; int sinGuardar = 0; }; std::vector<Abierto> abiertos { Abierto() }; int proyectoActual = 0;
    String nombreAbierto (int i) const { const auto n = i == proyectoActual ? nombre : abiertos[(size_t) i].nombre; return n.isEmpty() ? tx ("Sin nombre") : n; }
    bool irAProyecto (int i)
    {
        if (ocupado || i < 0 || i >= (int) abiertos.size() || i == proyectoActual) return false; terminarToma(); motor.tocando = false; motor.grabando = false; guardarEnEspera(); return traer (i);
    }
    bool nuevoProyecto() { if (ocupado) return false; terminarToma(); motor.tocando = false; motor.grabando = false; guardarEnEspera(); abiertos.push_back ({}); return traer ((int) abiertos.size() - 1); }
    bool cerrarProyecto (int i)
    {
        if (ocupado || i < 0 || i >= (int) abiertos.size()) return false; if (abiertos.size() == 1) { motor.tocando = false; vaciar(); return true; } if (i != proyectoActual) { abiertos.erase (abiertos.begin() + i); if (i < proyectoActual) --proyectoActual; ++revision; return true; } terminarToma(); motor.tocando = false; abiertos.erase (abiertos.begin() + i); return traer (juce::jmin (i, (int) abiertos.size() - 1));
    }
    void guardarEnEspera() { auto& a = abiertos[(size_t) proyectoActual]; a.nombre = nombre; a.proyecto = proyecto; a.sinGuardar = sinGuardar; a.estado.reset(); juce::MemoryOutputStream o (a.estado, false); arbol().writeToStream (o); }
    bool traer (int i) { proyectoActual = i; auto a = abiertos[(size_t) i]; abiertos[(size_t) i].estado.reset(); abriendo = a.proyecto; const bool ok = ponerArbol (a.estado.getSize() > 0 ? juce::ValueTree::readFromData (a.estado.getData(), a.estado.getSize()) : juce::ValueTree ("Olimpo")); abriendo = juce::File(); nombre = a.nombre; proyecto = a.proyecto; sinGuardar = a.sinGuardar; motor.posicion = 0; ++revision; return ok; }
    void vaciar() { juce::ValueTree v ("Olimpo"); ponerArbol (v); }
    bool guardar (const juce::File& f) { juce::MemoryBlock m; { juce::MemoryOutputStream o (m, false); juce::GZIPCompressorOutputStream z (o); arbol().writeToStream (z); } return f.replaceWithData (m.getData(), m.getSize()); }
    bool abrir (const juce::File& f) { juce::MemoryBlock m; if (! f.loadFileAsData (m)) return false; const auto d = f.getParentDirectory(); abriendo = deEscritorio() && (d.isAChildOf (proyectos()) || d.isAChildOf (exportaciones())) ? d : juce::File(); const bool ok = ponerArbol (juce::ValueTree::readFromGZIPData (m.getData(), m.getSize())); abriendo = juce::File(); return ok; }

    //==== El programa empieza siempre en blanco. Lo de la ultima vez se guarda aparte y vuelve solo si se pide
    juce::MemoryBlock anterior; bool arrancado = false;
    void seguir() { if (anterior.getSize() == 0) return; const auto m = anterior; anterior.reset(); arrancado = true; setStateInformation (m.getData(), (int) m.getSize()); }
    // Al cerrar no se pierde nada: lo que no se guardo queda como autoguardado en su carpeta
    void guardarAlCerrar()
    {
        if (! deEscritorio() || ocupado) return; terminarToma(); if (sinGuardar > 0 && ! c.pistas.empty()) guardar (carpetaCancion().getChildFile ("Autoguardado.olimpo"));
        for (int i = 0; i < (int) abiertos.size(); ++i) { auto& a = abiertos[(size_t) i]; if (i == proyectoActual || a.sinGuardar == 0 || a.estado.getSize() == 0) continue; if (a.proyecto == juce::File()) a.proyecto = proyectos().getChildFile (juce::File::createLegalFileName (a.nombre.isEmpty() ? tx ("Canción ") + juce::Time::getCurrentTime().formatted ("%Y-%m-%d") : a.nombre)).getNonexistentSibling(); a.proyecto.createDirectory(); juce::MemoryBlock m; { juce::MemoryOutputStream o (m, false); juce::GZIPCompressorOutputStream z (o); z.write (a.estado.getData(), a.estado.getSize()); } a.proyecto.getChildFile ("Autoguardado.olimpo").replaceWithData (m.getData(), m.getSize()); }
    }
    void getStateInformation (juce::MemoryBlock& d) override
    {
        if (anterior.getSize() > 0 && c.pistas.empty() && abiertos.size() == 1) { d = anterior; return; }
        { const juce::ScopedLock l (esperaLock); if (enEspera.getSize() > 0) { d = enEspera; return; } }
        juce::MemoryOutputStream o (d, false); auto v = arbol(); if (abiertos.size() > 1) for (int i = 0; i < (int) abiertos.size(); ++i) { juce::ValueTree t ("Abierto"); auto& a = abiertos[(size_t) i]; t.setProperty ("nombre", a.nombre, nullptr); t.setProperty ("proyecto", a.proyecto.getFullPathName(), nullptr); t.setProperty ("este", i == proyectoActual, nullptr); t.setProperty ("sin", a.sinGuardar, nullptr); if (i != proyectoActual) t.setProperty ("estado", a.estado, nullptr); v.appendChild (t, nullptr); } v.writeToStream (o);
    }
    void setStateInformation (const void* x, int n) override
    {
        if (esPrograma() && ! arrancado) { arrancado = true; const auto v = juce::ValueTree::readFromData (x, (size_t) n); if (v.getNumChildren() > 0) anterior.replaceAll (x, (size_t) n); return; }
        if (! esPrograma()) leerToques (juce::ValueTree::readFromData (x, (size_t) n)); // los mandos, al momento; los instrumentos, en cuanto se pueda
        { const juce::ScopedLock l (esperaLock); enEspera.replaceAll (x, (size_t) n); }
        if (juce::MessageManager::existsAndIsCurrentThread()) handleAsyncUpdate(); else triggerAsyncUpdate(); // los plugins solo se pueden crear en el hilo de la ventana
    }

    const String getName() const override { return "Olimpo"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return "Olimpo"; } void changeProgramName (int, const String&) override {}
    std::vector<juce::Uuid> hojasAbiertas; int hojaVista = -1; // las pestañas de instrumentos, por si se cierra y se vuelve a abrir la ventana
    bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override;

    std::shared_ptr<bool> vivoSiempre() const { return vivo; }
    void ajustarLatencia() { const int l = motor.latencia(); if (l != getLatencySamples()) setLatencySamples (l); }
    void vigilarLatencia() // un efecto puede cambiar la suya mientras suena
    {
        int s = 0; const juce::ScopedLock l (datos); cadaUnidad ([&] (Unidad& u) { if (u.p != nullptr) s = s * 31 + u.p->getLatencySamples(); }); if (s != latencias) { latencias = s; if (! ocupado) { motor.publicar (c); ajustarLatencia(); } }
    }

    std::array<juce::AudioParameterFloat*, kToques> mandos {}; Toques toques; juce::ValueTree previo; Cancion c; Motor motor; Cargador cargador; Catalogo catalogo; Render render; String aviso, nombre, tarea; std::vector<Exportado> exportados; int revision = 0, cambioCancion = 0, sinGuardar = 0, autoGuardado = 0; std::unique_ptr<Carpeta> carpeta; juce::File proyecto, abriendo; bool micSimulado = false; // las pruebas no tienen microfono

private:
    void leerToques (const juce::ValueTree& v) { const auto x = juce::StringArray::fromTokens (v["toques"].toString(), " ", {}); for (int i = 0; i < kToques; ++i) { const float n = x.size() == kToques ? juce::jlimit (0.f, 1.f, x[i].getFloatValue()) : toque (i).parte; if (std::abs (mandos[(size_t) i]->get() - n) > 1.0e-5f) *mandos[(size_t) i] = n; } }
    using StringArrayUnico = juce::StringArray; using Foto = std::vector<std::pair<juce::Uuid, std::vector<Clip>>>;
    Foto foto() const { Foto f; for (auto& p : c.pistas) f.push_back ({ p->id, p->clips }); return f; }
    void handleAsyncUpdate() override
    {
        juce::MemoryBlock m; { const juce::ScopedLock l (esperaLock); m = enEspera; } if (m.getSize() == 0) return;
        if (ocupado) { juce::Timer::callAfterDelay (500, [this, v = vivo] { if (*v) triggerAsyncUpdate(); }); return; }
        const auto v = juce::ValueTree::readFromData (m.getData(), m.getSize()); std::vector<Abierto> l; int este = 0; for (const auto& t : v) if (t.hasType ("Abierto")) { Abierto a; a.nombre = t["nombre"].toString(); if (const auto r = t["proyecto"].toString(); juce::File::isAbsolutePath (r)) a.proyecto = juce::File (r); a.sinGuardar = (int) t["sin"]; if (auto* b = t["estado"].getBinaryData()) a.estado = *b; if ((bool) t["este"]) este = (int) l.size(); l.push_back (a); }
        if (l.empty()) l.push_back ({}); abiertos = l; proyectoActual = este; ponerArbol (v); const juce::ScopedLock candado (esperaLock); enEspera.reset();
    }
    void empezar (const String& que, std::function<void (Render&)> f, std::function<void()> fin, double sr = 0)
    {
        if (ocupado) return; const double antes = motor.frecuencia(); if (sr <= 0) sr = antes; terminarToma(); ocupado = true; tarea = que; motor.tocando = false; motor.grabando = false; motor.esperarQuieto(); if (sr != antes) motor.preparar (sr, motor.tamano()); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u, true); }); render.avance = 0;
        render.trabajo = [this, f, fin, sr, antes, v = vivo] (Render& r) { f (r); juce::MessageManager::callAsync ([this, fin, sr, antes, v]
        {
            if (! *v) return; render.stopThread (5000); if (sr != antes) motor.preparar (antes, motor.tamano()); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u); }); motor.publicar (c); motor.pausa = false; ocupado = false; tarea = {}; fin(); ++revision;
        }); };
        render.startThread();
    }
    juce::CriticalSection datos, esperaLock; juce::MemoryBlock enEspera; std::vector<Foto> atras, adelante; bool preparado = false, ocupado = false; int latencias = 0, esperaToma = 0, numeroToma = 0; bool tomaMono = true; juce::File toma; PistaPtr tomaPista; juce::TimeSliceThread disco { "Olimpo grabar" }; std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> escritor; std::shared_ptr<bool> vivo = std::make_shared<bool> (true);
};
}
