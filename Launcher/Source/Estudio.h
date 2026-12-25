#pragma once
#include "Motor.h"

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

struct Exportado { juce::File archivo; String nombre; };

class Estudio : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    Estudio() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true))
    {
        catalogo = Catalogo::leer (archivoCatalogo().loadFileAsString()); motor.preparar (48000, 512); motor.publicar (c);
    }
    ~Estudio() override { cancelPendingUpdate(); render.stopThread (20000); *vivo = false; }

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

    UnidadPtr nuevaUnidad (const String& tipo, const juce::MemoryBlock& estado = {})
    {
        const auto* prod = catalogo.buscar (tipo);
        if (prod == nullptr) { auto u = std::make_shared<Unidad>(); u->tipo = tipo; u->nombre = tipo; u->estado = estado; return u; }
        String error; auto u = cargador.crear (*prod, motor.frecuencia(), motor.tamano(), error); if (error.isNotEmpty()) aviso = error;
        if (u->falta()) { u->estado = estado; return u; }
        if (estado.getSize() > 0) u->p->setStateInformation (estado.getData(), (int) estado.getSize());
        motor.prepararUnidad (*u); return u;
    }
    static juce::Colour colorDe (int i) { return hefesto::colorPad (i * 3 + 4); }

    PistaPtr nuevaPista (const String& tipo) // vacio: pista de audio
    {
        auto p = std::make_shared<Pista>(); p->color = juce::Colour (colorDe ((int) c.pistas.size())); p->audio = tipo.isEmpty(); p->nombre = p->audio ? String ("Audio") : String();
        if (! p->audio)
        {
            auto u = nuevaUnidad (tipo); if (u->falta()) return nullptr;
            p->nombre = u->nombre; if (const auto* prod = catalogo.buscar (tipo)) p->color = juce::Colour (prod->color);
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
        if (! f.isAChildOf (carpetaOlimpo())) // copia propia, para que la cancion no se quede sin el si se mueve el original
        {
            const auto dir = carpetaOlimpo().getChildFile ("Samples"); dir.createDirectory(); auto d = dir.getChildFile (f.getFileName());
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

    //==== Congelar: guarda el sonido de la pista y saca sus plugins de la memoria
    void congelar (PistaPtr p)
    {
        double fin = 0; for (auto& k : p->clips) fin = juce::jmax (fin, k.inicio + k.largo);
        if (fin <= 0 || p->congelada != nullptr) { aviso = tx ("La pista está vacía: no hay nada que congelar."); return; }
        int i = 0; while (c.pistas[(size_t) i] != p) ++i;
        auto b = std::make_shared<juce::AudioBuffer<float>>(); auto ok = std::make_shared<bool> (false); const auto f = carpetaOlimpo().getChildFile ("Congeladas").getChildFile (p->id.toString() + "-" + String::toHexString (juce::Random::getSystemRandom().nextInt()) + ".wav");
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
        auto n = std::make_shared<Unidad>(); n->tipo = u.tipo; n->nombre = u.nombre; n->activa = u.activa.load(); n->bajo = u.bajo; n->alto = u.alto; n->sube = u.sube; n->vol = u.vol.load();
        if (u.p != nullptr) u.p->getStateInformation (n->estado); else n->estado = u.estado; return n;
    }
    void descongelar (PistaPtr p)
    {
        std::vector<UnidadPtr> a, b; for (auto& u : p->instrumentos) a.push_back (despertar (*u)); for (auto& u : p->efectos) b.push_back (despertar (*u));
        cambiar ([&] { p->instrumentos = a; p->efectos = b; p->congelada = nullptr; }, false);
    }
    UnidadPtr despertar (Unidad& u) { auto n = nuevaUnidad (u.tipo, u.estado); n->activa = u.activa.load(); n->bajo = u.bajo; n->alto = u.alto; n->sube = u.sube; n->vol = u.vol.load(); return n; }

    //==== Exportar a WAV
    enum Que { todaLaCancion, soloBucle, unaPista, cadaPista };
    // La ultima carpeta elegida se recuerda para la proxima vez
    static juce::File archivoDestino() { return archivoCatalogo().getSiblingFile ("exportar.txt"); }
    static juce::File carpetaExportar() { const auto s = archivoDestino().loadFileAsString().trim(); if (juce::File::isAbsolutePath (s) && juce::File (s).isDirectory()) return juce::File (s); return carpetaOlimpo().getChildFile ("Exportados"); }
    static void recordarCarpeta (const juce::File& d) { archivoDestino().getParentDirectory().createDirectory(); archivoDestino().replaceWithText (d.getFullPathName()); }
    String nombreExportar (Que que, PistaPtr p) const { const auto b = nombre.isEmpty() ? tx ("Canción") : nombre; return juce::File::createLegalFileName (que == unaPista && p != nullptr ? b + " - " + p->nombre : que == soloBucle ? b + " (bucle)" : b); }

    // destino: el archivo .wav, o la carpeta si son varias pistas
    void exportar (Que que, PistaPtr p, juce::File destino, std::function<void()> alTerminar = {})
    {
        const double a = que == soloBucle ? c.bucleDesde : 0, z = que == soloBucle ? c.bucleHasta : c.final_(); if (z <= a) { aviso = tx ("La canción está vacía: añade algo antes de exportar."); return; }
        struct Uno { int via; String nombre; }; std::vector<Uno> lista; const auto base = nombre.isEmpty() ? tx ("Canción") : nombre;
        if (que == unaPista || que == cadaPista) { for (int i = 0; i < (int) c.pistas.size(); ++i) if ((que == cadaPista || c.pistas[(size_t) i] == p) && ! c.pistas[(size_t) i]->clips.empty()) lista.push_back ({ i, base + " - " + c.pistas[(size_t) i]->nombre }); }
        else lista.push_back ({ -1, base + (que == soloBucle ? " (bucle)" : "") });
        if (lista.empty()) { aviso = tx ("Esa pista está vacía."); return; }
        auto hechos = std::make_shared<std::vector<Exportado>>(); empezar ("Exportando", [this, lista, hechos, destino, que, a, z] (Render& r)
        {
            float hecho = 0; for (auto& u : lista)
            {
                juce::AudioBuffer<float> b; if (! motor.renderizar (c, u.via, a, z, 8, b, [&] (float v) { r.avance = (hecho + v) / (float) lista.size(); return ! r.threadShouldExit(); })) return; ++hecho;
                if (const float pico = b.getMagnitude (0, b.getNumSamples()); pico > 0.999f) b.applyGain (0.999f / pico); // nunca se satura el archivo
                const auto f = que == cadaPista ? destino.getChildFile (juce::File::createLegalFileName (u.nombre) + ".wav").getNonexistentSibling() : destino; if (escribirWav (f, b, motor.frecuencia(), 24)) hechos->push_back ({ f, u.nombre });
            }
        }, [this, hechos, alTerminar, cuantos = lista.size()] { exportados = *hechos; aviso = hechos->size() == cuantos ? tx ("WAV listo. Arrástralo a tu pista o abre su carpeta.") : tx ("No se pudo exportar. Prueba con otra carpeta."); ++revision; if (alTerminar) alTerminar(); });
    }
    bool trabajando() const { return ocupado; }

    //==== Guardar y abrir
    juce::ValueTree arbol()
    {
        const juce::ScopedLock l (datos); juce::ValueTree v ("Olimpo"); auto pon = [] (juce::ValueTree& t, const char* k, const juce::var& x) { t.setProperty (k, x, nullptr); };
        pon (v, "formato", 1); pon (v, "nombre", nombre); pon (v, "tempo", c.tempo); pon (v, "raiz", c.raiz); pon (v, "escala", c.escala); pon (v, "bucle", c.bucle); pon (v, "desde", c.bucleDesde); pon (v, "hasta", c.bucleHasta); pon (v, "vol", motor.volumen.load());
        auto unidad = [&] (const char* clase, Unidad& u) { juce::ValueTree t (clase); pon (t, "tipo", u.tipo); pon (t, "nombre", u.nombre); pon (t, "activa", u.activa.load()); pon (t, "bajo", u.bajo); pon (t, "alto", u.alto); pon (t, "sube", u.sube); pon (t, "vol", u.vol.load());
            juce::MemoryBlock m; if (u.p != nullptr) u.p->getStateInformation (m); else m = u.estado; pon (t, "estado", m); return t; };
        for (auto& p : c.pistas)
        {
            juce::ValueTree t ("Pista"); pon (t, "id", p->id.toString()); pon (t, "nombre", p->nombre); pon (t, "color", p->color.toString()); pon (t, "audio", p->audio); pon (t, "vol", p->mandos->vol.load()); pon (t, "pan", p->mandos->pan.load()); pon (t, "mudo", p->mandos->mudo.load()); pon (t, "solo", p->mandos->solo.load());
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
        if (! v.hasType ("Olimpo") || ocupado) return false;
        Cancion n; n.tempo = juce::jlimit (40.0, 240.0, (double) v.getProperty ("tempo", 120.0)); n.raiz = juce::jlimit (0, 11, (int) v["raiz"]); n.escala = juce::jmax (0, (int) v["escala"]); n.bucle = v["bucle"]; n.bucleDesde = juce::jmax (0.0, (double) v["desde"]); n.bucleHasta = juce::jmax (n.bucleDesde + 0.25, (double) v.getProperty ("hasta", 16.0));
        StringArrayUnico perdidos;
        auto unidad = [&] (const juce::ValueTree& t, bool dormir)
        {
            juce::MemoryBlock m; if (auto* b = t["estado"].getBinaryData()) m = *b; UnidadPtr u;
            if (dormir) { u = std::make_shared<Unidad>(); u->tipo = t["tipo"].toString(); u->estado = m; } else { u = nuevaUnidad (t["tipo"].toString(), m); if (u->falta()) perdidos.addIfNotAlreadyThere (t["nombre"].toString()); }
            u->nombre = t["nombre"].toString(); u->activa = (bool) t.getProperty ("activa", true); u->bajo = juce::jlimit (0, 127, (int) t.getProperty ("bajo", 0)); u->alto = juce::jlimit (0, 127, (int) t.getProperty ("alto", 127)); u->sube = juce::jlimit (-48, 48, (int) t["sube"]); u->vol = (float) t["vol"]; return u;
        };
        for (const auto& t : v)
        {
            if (t.hasType ("Master")) { n.master.push_back (unidad (t, false)); continue; }
            if (! t.hasType ("Pista")) continue;
            auto p = std::make_shared<Pista>(); p->id = juce::Uuid (t["id"].toString()); p->nombre = t["nombre"].toString(); p->color = juce::Colour::fromString (t["color"].toString()); p->audio = t["audio"];
            p->mandos->vol = (float) t["vol"]; p->mandos->pan = juce::jlimit (-1.f, 1.f, (float) t["pan"]); p->mandos->mudo = (bool) t["mudo"]; p->mandos->solo = (bool) t["solo"];
            if (const auto f = t["congelada"].toString(); juce::File::isAbsolutePath (f)) p->congelada = leerAudio (juce::File (f));
            for (const auto& q : t)
            {
                if (q.hasType ("Instrumento")) p->instrumentos.push_back (unidad (q, p->congelada != nullptr)); else if (q.hasType ("Efecto")) p->efectos.push_back (unidad (q, p->congelada != nullptr));
                else if (q.hasType ("Clip"))
                {
                    Clip k; k.inicio = juce::jmax (0.0, (double) q["inicio"]); k.largo = juce::jmax (0.05, (double) q["largo"]); k.nombre = q["nombre"].toString(); k.ganancia = (float) q.getProperty ("ganancia", 1.f); k.salto = juce::jmax (0.0, (double) q["salto"]);
                    if (const auto f = q["sample"].toString(); f.isNotEmpty()) { if (juce::File::isAbsolutePath (f)) k.audio = leerAudio (juce::File (f)); if (k.audio == nullptr) { perdidos.addIfNotAlreadyThere ("sample " + k.nombre); k.audio = std::make_shared<Audio>(); k.audio->datos.setSize (2, 2); k.audio->datos.clear(); k.audio->archivo = juce::File::isAbsolutePath (f) ? juce::File (f) : juce::File(); k.audio->nombre = k.nombre; } }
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
    bool abrir (const juce::File& f) { juce::MemoryBlock m; if (! f.loadFileAsData (m)) return false; return ponerArbol (juce::ValueTree::readFromGZIPData (m.getData(), m.getSize())); }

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

    Cancion c; Motor motor; Cargador cargador; Catalogo catalogo; Render render; String aviso, nombre, tarea; std::vector<Exportado> exportados; int revision = 0, cambioCancion = 0;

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
        if (ocupado) return; ocupado = true; tarea = que; motor.tocando = false; motor.grabando = false; motor.esperarQuieto(); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u, true); }); render.avance = 0;
        render.trabajo = [this, f, fin, v = vivo] (Render& r) { f (r); juce::MessageManager::callAsync ([this, fin, v]
        {
            if (! *v) return; render.stopThread (5000); cadaUnidad ([this] (Unidad& u) { motor.prepararUnidad (u); }); motor.publicar (c); motor.pausa = false; ocupado = false; tarea = {}; fin(); ++revision;
        }); };
        render.startThread();
    }
    juce::CriticalSection datos, esperaLock; juce::MemoryBlock enEspera; std::vector<Foto> atras, adelante; bool preparado = false, ocupado = false; int latencias = 0; std::shared_ptr<bool> vivo = std::make_shared<bool> (true);
};
}
