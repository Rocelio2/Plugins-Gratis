#pragma once
#include "../../Hermes/Source/Exportar.h"
#include "Midi.h"
#include "Motor.h"
#include "Sonidos.h"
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
struct Sistema { std::function<void()> ajustes; std::function<double()> latenciaSalida; };
inline Sistema sistema;

struct Exportado { juce::File archivo; String nombre; };

class Estudio : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    Estudio() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true))
    {
        catalogo = Catalogo::leer (archivoCatalogo().loadFileAsString()); motor.preparar (48000, 512); motor.publicar (c); leerGrabar();
        if (propios::raiz() != juce::File()) { carpeta = std::make_unique<Carpeta>(); carpeta->empezar (propios::raiz(), archivoCatalogo().getSiblingFile ("propios.xml"), propios::tipicas()); }
    }
    ~Estudio() override { cancelPendingUpdate(); motor.mic.cerrar(); motor.tomando = false; motor.ponerEscritor (nullptr); escritor.reset(); render.stopThread (20000); *vivo = false; }

    static juce::File archivoCatalogo() { return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("Olimpo").getChildFile ("catalogo.json"); }
    bool esPrograma() const { return wrapperType == wrapperType_Standalone; }

    //==== Sonido
    void prepareToPlay (double sr, int n) override
    {
        if (render.isThreadRunning()) render.stopThread (20000);
        const juce::ScopedLock l (datos); motor.esperarQuieto(); motor.preparar (sr, n); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u); }); motor.publicar (c); preparado = true; motor.pausa = false; ajustarLatencia();
    }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { juce::ScopedNoDenormals s; motor.procesar (b, m, getPlayHead()); m.clear(); }

    template <class F> void cadaUnidad (F f) { for (auto& p : c.pistas) { for (auto& u : p->instrumentos) f (*u); for (auto& u : p->efectos) f (*u); } for (auto& u : c.master) f (*u); }

    //==== Cambios. Todos pasan por aqui y ocurren en el hilo de la ventana
    template <class F> void cambiar (F f, bool deshacible = true)
    {
        if (render.isThreadRunning()) return;
        { const juce::ScopedLock l (datos); if (deshacible) recordar(); f(); motor.publicar (c); }
        ajustarLatencia(); ++revision; updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }
    void recordar() { atras.push_back (foto()); if (atras.size() > 100) atras.erase (atras.begin()); adelante.clear(); }
    void deshacer (bool rehacer = false)
    {
        auto& de = rehacer ? adelante : atras; auto& a = rehacer ? atras : adelante; if (de.empty() || render.isThreadRunning()) return;
        const auto f = de.back(); de.pop_back(); a.push_back (foto());
        cambiar ([&] { for (auto& p : c.pistas) if (p->congelada == nullptr) for (auto& x : f) if (x.first == p->id) p->clips = x.second; }, false);
    }

    // La lista de siempre y, en el escritorio, lo que hay en la carpeta del usuario
    std::vector<Producto> todos (bool conMalos = false) const { auto v = catalogo.plugins; if (carpeta != nullptr) for (auto& p : carpeta->lista) if (conMalos || ! p.malo) v.push_back (p); return v; }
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
        if (estado.getSize() > 0) u->p->setStateInformation (estado.getData(), (int) estado.getSize());
        motor.prepararUnidad (*u); return u;
    }
    static juce::Colour colorDe (int i) { return hefesto::colorPad (i * 3 + 4); }

    //==== En el escritorio cada cancion tiene su carpeta en Exportaciones, con todo lo suyo dentro
    static bool deEscritorio() { return propios::raiz() != juce::File(); }
    static juce::File exportaciones() { return propios::raiz().getChildFile ("Exportaciones"); }
    juce::File carpetaCancion()
    {
        if (! deEscritorio()) return carpetaOlimpo();
        if (proyecto == juce::File()) proyecto = exportaciones().getChildFile (juce::File::createLegalFileName (nombre.isEmpty() ? tx ("Canción ") + juce::Time::getCurrentTime().formatted ("%Y-%m-%d") : nombre)).getNonexistentSibling();
        proyecto.createDirectory(); return proyecto;
    }
    void soltarCarpeta() { if (deEscritorio() && proyecto.isDirectory() && proyecto.getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0) { proyecto.deleteFile(); proyecto = juce::File(); } } // si al final no se uso
    // La cancion se guarda junto a lo exportado. La version anterior no se pierde
    void guardarProyecto()
    {
        if (! deEscritorio()) return; const auto d = carpetaCancion(), f = d.getChildFile (juce::File::createLegalFileName (nombre.isEmpty() ? d.getFileName() : nombre) + ".olimpo");
        if (f.existsAsFile()) { const auto v = d.getChildFile ("Versiones anteriores"); v.createDirectory(); f.copyFileTo (v.getChildFile (f.getFileNameWithoutExtension() + " " + f.getLastModificationTime().formatted ("%Y-%m-%d %H-%M-%S") + ".olimpo")); } guardar (f);
    }
    // Si la carpeta de la cancion se movio, sus archivos se buscan dentro de ella
    juce::File hallar (const String& ruta) const
    {
        if (! juce::File::isAbsolutePath (ruta)) return {}; const juce::File f (ruta); if (f.existsAsFile() || proyecto == juce::File()) return f; for (auto* s : { "Grabaciones", "Samples", "Congeladas" }) if (const auto g = proyecto.getChildFile (s).getChildFile (f.getFileName()); g.existsAsFile()) return g; return f;
    }

    PistaPtr nuevaPista (const String& tipo) // vacio: pista de audio
    {
        auto p = std::make_shared<Pista>(); p->color = juce::Colour (colorDe ((int) c.pistas.size())); p->audio = tipo.isEmpty(); p->nombre = p->audio ? String ("Audio") : String();
        if (! p->audio)
        {
            auto u = nuevaUnidad (tipo); if (u->falta()) return nullptr;
            p->nombre = u->nombre; if (const auto prod = producto (tipo); prod.id.isNotEmpty() && ! prod.propio) p->color = juce::Colour (prod.color);
            if (auto* h = dynamic_cast<hefesto::Procesador*> (u->p.get()))
            {
                h->poner ("modo", 1); if (c.pistas.empty()) ponerTempo (h->gen (hefesto::gTempo));
                Clip k; k.largo = 16; k.nombre = "Ritmo A"; k.notas.push_back ({ 0, 16, hefesto::kNotaPatron, 0.8f }); p->clips.push_back (k); // suena el patron A
            }
            p->instrumentos.push_back (u);
        }
        int igual = 1; const auto base = p->nombre; for (bool otra = true; otra;) { otra = false; for (auto& q : c.pistas) if (q->nombre == p->nombre) { p->nombre = base + " " + String (++igual); otra = true; } }
        cambiar ([&] { c.pistas.push_back (p); }); return p;
    }
    bool congelada (const PistaPtr& p) { if (p->congelada == nullptr) return false; aviso = tx ("Esta pista está congelada. Descongélala para cambiarla."); return true; }

    bool ponerSample (const juce::File& f, PistaPtr p, double beat)
    {
        auto a = leerAudio (f); if (a == nullptr) { aviso = "No se pudo leer " + f.getFileName(); return false; }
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
    void arrancar() { const bool daw = motor.sigueDaw; const double d = juce::jmax (0.0, motor.posicion.load()); motor.grabaDesde = daw ? Motor::kNada : d; if (! daw) { motor.saltar = conCuenta ? d - 4 : d; motor.tocando = true; } }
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
        aviso = juce::jmax (i, d) < 0.002f ? tx ("No llegó sonido. Revisa el micrófono elegido y el permiso de micrófono en la configuración de privacidad de Windows.") : juce::jmax (i, d) > 0.999f ? tx ("Toma guardada, pero entró demasiado fuerte y se saturó. Baja la entrada y repítela.") : tx ("Toma guardada. Pulsa Tocar para escucharla.");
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
            k.largo = std::ceil (fin / 4 - 1e-6) * 4; cambiar ([&] { p->clips.clear(); p->clips.push_back (k); p->nombre = x.nombre; }, false); algo = true;
        }
        if (algo && vacia && t >= 40 && t <= 240) ponerTempo (t); if (algo) aviso = f.getFileName() + tx (" abierto en ") + String (partes.size()) + (partes.size() == 1 ? " pista." : " pistas."); return algo;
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
        auto n = std::make_shared<Unidad>(); n->tipo = u.tipo; n->nombre = u.nombre; n->activa = u.activa.load(); n->bajo = u.bajo; n->alto = u.alto; n->sube = u.sube; n->vol = u.vol.load(); n->pan = u.pan.load();
        if (u.p != nullptr) u.p->getStateInformation (n->estado); else n->estado = u.estado; return n;
    }
    void descongelar (PistaPtr p)
    {
        std::vector<UnidadPtr> a, b; for (auto& u : p->instrumentos) a.push_back (despertar (*u)); for (auto& u : p->efectos) b.push_back (despertar (*u));
        cambiar ([&] { p->instrumentos = a; p->efectos = b; p->congelada = nullptr; }, false);
    }
    UnidadPtr despertar (Unidad& u) { auto n = nuevaUnidad (u.tipo, u.estado); n->activa = u.activa.load(); n->bajo = u.bajo; n->alto = u.alto; n->sube = u.sube; n->vol = u.vol.load(); n->pan = u.pan.load(); return n; }

    //==== Exportar a WAV
    enum Que { todaLaCancion, soloBucle, unaPista, cadaPista };
    // La ultima carpeta elegida se recuerda para la proxima vez
    static juce::File archivoDestino() { return archivoCatalogo().getSiblingFile ("exportar.txt"); }
    juce::File carpetaExportar() { if (deEscritorio()) return carpetaCancion(); const auto s = archivoDestino().loadFileAsString().trim(); if (juce::File::isAbsolutePath (s) && juce::File (s).isDirectory()) return juce::File (s); return carpetaOlimpo().getChildFile ("Exportados"); }
    static void recordarCarpeta (const juce::File& d) { archivoDestino().getParentDirectory().createDirectory(); archivoDestino().replaceWithText (d.getFullPathName()); }
    String nombreExportar (Que que, PistaPtr p) const { const auto b = nombre.isEmpty() ? tx ("Canción") : nombre; return juce::File::createLegalFileName (que == unaPista && p != nullptr ? b + " - " + p->nombre : que == soloBucle ? b + " (bucle)" : b); }

    // destino: el archivo, que decide el formato por su extension, o la carpeta si son varias pistas
    void exportar (Que que, PistaPtr p, juce::File destino, std::function<void()> alTerminar = {}, String tipo = "wav")
    {
        const double a = que == soloBucle ? c.bucleDesde : 0, z = que == soloBucle ? c.bucleHasta : c.final_(); if (z <= a) { aviso = tx ("La canción está vacía: añade algo antes de exportar."); return; }
        struct Uno { int via; String nombre; }; std::vector<Uno> lista; const auto base = nombre.isEmpty() ? tx ("Canción") : nombre;
        if (que == unaPista || que == cadaPista) { for (int i = 0; i < (int) c.pistas.size(); ++i) if ((que == cadaPista || c.pistas[(size_t) i] == p) && ! c.pistas[(size_t) i]->clips.empty()) lista.push_back ({ i, base + " - " + c.pistas[(size_t) i]->nombre }); }
        else lista.push_back ({ -1, base + (que == soloBucle ? " (bucle)" : "") });
        if (lista.empty()) { aviso = tx ("Esa pista está vacía."); return; }
        auto hechos = std::make_shared<std::vector<Exportado>>(); auto error = std::make_shared<String>(); empezar ("Exportando", [this, lista, hechos, destino, que, a, z, tipo, error] (Render& r)
        {
            float hecho = 0; for (auto& u : lista)
            {
                juce::AudioBuffer<float> b; if (! motor.renderizar (c, u.via, a, z, 8, b, [&] (float v) { r.avance = (hecho + v) / (float) lista.size(); return ! r.threadShouldExit(); })) return; ++hecho;
                if (u.via >= 0) { const auto& m = *c.pistas[(size_t) u.via]->mandos; const float g = juce::Decibels::decibelsToGain (m.vol.load(), -59.f); for (int k = 0; k < juce::jmin (2, b.getNumChannels()); ++k) b.applyGain (k, 0, b.getNumSamples(), g * ladoPan (m.pan.load(), k)); } // cada pista sale con su volumen y su paneo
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
        pon (v, "formato", 1); if (proyecto != juce::File()) pon (v, "proyecto", proyecto.getFileName()); pon (v, "nombre", nombre); pon (v, "tempo", c.tempo); pon (v, "raiz", c.raiz); pon (v, "escala", c.escala); pon (v, "bucle", c.bucle); pon (v, "desde", c.bucleDesde); pon (v, "hasta", c.bucleHasta); pon (v, "vol", motor.volumen.load());
        auto unidad = [&] (const char* clase, Unidad& u) { juce::ValueTree t (clase); pon (t, "tipo", u.tipo); pon (t, "nombre", u.nombre); pon (t, "activa", u.activa.load()); pon (t, "bajo", u.bajo); pon (t, "alto", u.alto); pon (t, "sube", u.sube); pon (t, "vol", u.vol.load()); pon (t, "pan", u.pan.load());
            juce::MemoryBlock m; if (u.p != nullptr) u.p->getStateInformation (m); else m = u.estado; pon (t, "estado", m); return t; };
        for (auto& p : c.pistas)
        {
            juce::ValueTree t ("Pista"); pon (t, "id", p->id.toString()); pon (t, "nombre", p->nombre); pon (t, "color", p->color.toString()); pon (t, "audio", p->audio); pon (t, "vol", p->mandos->vol.load()); pon (t, "pan", p->mandos->pan.load()); pon (t, "mudo", p->mandos->mudo.load()); pon (t, "solo", p->mandos->solo.load()); pon (t, "fuente", p->fuente); pon (t, "genero", p->genero); pon (t, "mujer", p->mujer);
            if (p->congelada != nullptr) pon (t, "congelada", p->congelada->archivo.getFullPathName());
            for (auto& u : p->instrumentos) t.appendChild (unidad ("Instrumento", *u), nullptr); for (auto& u : p->efectos) t.appendChild (unidad ("Efecto", *u), nullptr);
            for (auto& k : p->clips)
            {
                juce::ValueTree q ("Clip"); pon (q, "inicio", k.inicio); pon (q, "largo", k.largo); pon (q, "nombre", k.nombre); if (k.audio != nullptr) { pon (q, "sample", k.audio->archivo.getFullPathName()); pon (q, "ganancia", k.ganancia); pon (q, "salto", k.salto); }
                String s; for (auto& n : k.notas) s << n.inicio << " " << n.largo << " " << n.tono << " " << n.vel << ";"; if (s.isNotEmpty()) pon (q, "notas", s); t.appendChild (q, nullptr);
            }
            v.appendChild (t, nullptr);
        }
        for (auto& u : c.master) v.appendChild (unidad ("Master", *u), nullptr); return v;
    }
    bool ponerArbol (const juce::ValueTree& v)
    {
        if (! v.hasType ("Olimpo") || ocupado) return false; terminarToma();
        Cancion n; n.tempo = juce::jlimit (40.0, 240.0, (double) v.getProperty ("tempo", 120.0)); n.raiz = juce::jlimit (0, 11, (int) v["raiz"]); n.escala = juce::jmax (0, (int) v["escala"]); n.bucle = v["bucle"]; n.bucleDesde = juce::jmax (0.0, (double) v["desde"]); n.bucleHasta = juce::jmax (n.bucleDesde + 0.25, (double) v.getProperty ("hasta", 16.0));
        StringArrayUnico perdidos; proyecto = juce::File(); if (deEscritorio()) { if (abriendo.isDirectory()) proyecto = abriendo; else if (const auto s = v["proyecto"].toString(); s.isNotEmpty() && ! s.containsAnyOf ("\\/:")) if (const auto d = exportaciones().getChildFile (s); d.isDirectory() && d.isAChildOf (exportaciones())) proyecto = d; }
        auto unidad = [&] (const juce::ValueTree& t, bool dormir)
        {
            juce::MemoryBlock m; if (auto* b = t["estado"].getBinaryData()) m = *b; UnidadPtr u;
            if (dormir) { u = std::make_shared<Unidad>(); u->tipo = t["tipo"].toString(); u->estado = m; } else { u = nuevaUnidad (t["tipo"].toString(), m); if (u->falta()) perdidos.addIfNotAlreadyThere (t["nombre"].toString()); }
            u->nombre = t["nombre"].toString(); u->activa = (bool) t.getProperty ("activa", true); u->bajo = juce::jlimit (0, 127, (int) t.getProperty ("bajo", 0)); u->alto = juce::jlimit (0, 127, (int) t.getProperty ("alto", 127)); u->sube = juce::jlimit (-48, 48, (int) t["sube"]); u->vol = (float) t["vol"]; u->pan = juce::jlimit (-1.f, 1.f, (float) t["pan"]); return u;
        };
        for (const auto& t : v)
        {
            if (t.hasType ("Master")) { n.master.push_back (unidad (t, false)); continue; }
            if (! t.hasType ("Pista")) continue;
            auto p = std::make_shared<Pista>(); p->id = juce::Uuid (t["id"].toString()); p->nombre = t["nombre"].toString(); p->color = juce::Colour::fromString (t["color"].toString()); p->audio = t["audio"];
            p->mandos->vol = (float) t["vol"]; p->mandos->pan = juce::jlimit (-1.f, 1.f, (float) t["pan"]); p->mandos->mudo = (bool) t["mudo"]; p->mandos->solo = (bool) t["solo"]; p->fuente = juce::jlimit (-1, (int) kFuentes - 1, (int) t.getProperty ("fuente", -1)); p->genero = juce::jlimit (-1, kGeneros - 1, (int) t.getProperty ("genero", -1)); p->mujer = (bool) t["mujer"];
            if (const auto f = t["congelada"].toString(); juce::File::isAbsolutePath (f)) p->congelada = leerAudio (hallar (f));
            for (const auto& q : t)
            {
                if (q.hasType ("Instrumento")) p->instrumentos.push_back (unidad (q, p->congelada != nullptr)); else if (q.hasType ("Efecto")) p->efectos.push_back (unidad (q, p->congelada != nullptr));
                else if (q.hasType ("Clip"))
                {
                    Clip k; k.inicio = juce::jmax (0.0, (double) q["inicio"]); k.largo = juce::jmax (0.05, (double) q["largo"]); k.nombre = q["nombre"].toString(); k.ganancia = (float) q.getProperty ("ganancia", 1.f); k.salto = juce::jmax (0.0, (double) q["salto"]);
                    if (const auto f = q["sample"].toString(); f.isNotEmpty()) { if (juce::File::isAbsolutePath (f)) k.audio = leerAudio (hallar (f)); if (k.audio == nullptr) { perdidos.addIfNotAlreadyThere ("sample " + k.nombre); k.audio = std::make_shared<Audio>(); k.audio->datos.setSize (2, 2); k.audio->datos.clear(); k.audio->archivo = juce::File::isAbsolutePath (f) ? juce::File (f) : juce::File(); k.audio->nombre = k.nombre; } }
                    juce::StringArray notas; notas.addTokens (q["notas"].toString(), ";", ""); for (auto& s : notas) { const auto x = juce::StringArray::fromTokens (s, " ", ""); if (x.size() == 4) k.notas.push_back ({ x[0].getDoubleValue(), juce::jmax (0.01, x[1].getDoubleValue()), juce::jlimit (0, 127, x[2].getIntValue()), juce::jlimit (0.01f, 1.f, x[3].getFloatValue()) }); }
                    p->clips.push_back (std::move (k));
                }
            }
            n.pistas.push_back (p);
        }
        atras.clear(); adelante.clear(); nombre = v["nombre"].toString(); motor.volumen = (float) v["vol"]; motor.armada = n.pistas.empty() ? -1 : 0; ++cambioCancion;
        cambiar ([&] { std::swap (c, n); }, false); if (perdidos.size() > 0) aviso = tx ("Falta: ") + perdidos.joinIntoString (", ") + tx (". Lo demás sí se abrió."); return true;
    }
    void vaciar() { juce::ValueTree v ("Olimpo"); ponerArbol (v); }
    bool guardar (const juce::File& f) { juce::MemoryBlock m; { juce::MemoryOutputStream o (m, false); juce::GZIPCompressorOutputStream z (o); arbol().writeToStream (z); } return f.replaceWithData (m.getData(), m.getSize()); }
    bool abrir (const juce::File& f) { juce::MemoryBlock m; if (! f.loadFileAsData (m)) return false; const auto d = f.getParentDirectory(); abriendo = deEscritorio() && d.isAChildOf (exportaciones()) ? d : juce::File(); const bool ok = ponerArbol (juce::ValueTree::readFromGZIPData (m.getData(), m.getSize())); abriendo = juce::File(); return ok; }

    void getStateInformation (juce::MemoryBlock& d) override
    {
        { const juce::ScopedLock l (esperaLock); if (enEspera.getSize() > 0) { d = enEspera; return; } }
        juce::MemoryOutputStream o (d, false); arbol().writeToStream (o);
    }
    void setStateInformation (const void* x, int n) override
    {
        { const juce::ScopedLock l (esperaLock); enEspera.replaceAll (x, (size_t) n); }
        if (juce::MessageManager::existsAndIsCurrentThread()) handleAsyncUpdate(); else triggerAsyncUpdate(); // los plugins solo se pueden crear en el hilo de la ventana
    }

    const String getName() const override { return "Olimpo"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return "Olimpo"; } void changeProgramName (int, const String&) override {}
    bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override;

    void ajustarLatencia() { const int l = motor.latencia(); if (l != getLatencySamples()) setLatencySamples (l); }
    void vigilarLatencia() // un efecto puede cambiar la suya mientras suena
    {
        int s = 0; const juce::ScopedLock l (datos); cadaUnidad ([&] (Unidad& u) { if (u.p != nullptr) s = s * 31 + u.p->getLatencySamples(); }); if (s != latencias) { latencias = s; if (! ocupado) { motor.publicar (c); ajustarLatencia(); } }
    }

    Cancion c; Motor motor; Cargador cargador; Catalogo catalogo; Render render; String aviso, nombre, tarea; std::vector<Exportado> exportados; int revision = 0, cambioCancion = 0; std::unique_ptr<Carpeta> carpeta; juce::File proyecto, abriendo; bool micSimulado = false; // las pruebas no tienen microfono

private:
    using StringArrayUnico = juce::StringArray; using Foto = std::vector<std::pair<juce::Uuid, std::vector<Clip>>>;
    Foto foto() const { Foto f; for (auto& p : c.pistas) f.push_back ({ p->id, p->clips }); return f; }
    void handleAsyncUpdate() override
    {
        juce::MemoryBlock m; { const juce::ScopedLock l (esperaLock); m = enEspera; } if (m.getSize() == 0) return;
        if (ocupado) { juce::Timer::callAfterDelay (500, [this, v = vivo] { if (*v) triggerAsyncUpdate(); }); return; }
        ponerArbol (juce::ValueTree::readFromData (m.getData(), m.getSize())); const juce::ScopedLock l (esperaLock); enEspera.reset();
    }
    void empezar (const String& que, std::function<void (Render&)> f, std::function<void()> fin)
    {
        if (ocupado) return; terminarToma(); ocupado = true; tarea = que; motor.tocando = false; motor.grabando = false; motor.esperarQuieto(); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u, true); }); render.avance = 0;
        render.trabajo = [this, f, fin, v = vivo] (Render& r) { f (r); juce::MessageManager::callAsync ([this, fin, v]
        {
            if (! *v) return; render.stopThread (5000); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u); }); motor.publicar (c); motor.pausa = false; ocupado = false; tarea = {}; fin(); ++revision;
        }); };
        render.startThread();
    }
    juce::CriticalSection datos, esperaLock; juce::MemoryBlock enEspera; std::vector<Foto> atras, adelante; bool preparado = false, ocupado = false; int latencias = 0, esperaToma = 0, numeroToma = 0; bool tomaMono = true; juce::File toma; PistaPtr tomaPista; juce::TimeSliceThread disco { "Olimpo grabar" }; std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> escritor; std::shared_ptr<bool> vivo = std::make_shared<bool> (true);
};
}
