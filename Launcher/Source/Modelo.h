#pragma once
#include "Instalador.h"
#include "../../Hefesto/Source/Editor.h"
#include "Carpeta.h"
#include "Polytheist.h"
#include "SoundFont.h"
#include <atomic>
#include <memory>

// La cancion: pistas, instrumentos, clips y notas. Lo edita solo la ventana; el sonido recibe copias (ver Motor.h)
namespace olimpo
{
using juce::String;
inline constexpr double kEterno = 1.0e9;

struct Nota { double inicio = 0, largo = 1; int tono = 60; float vel = 0.8f; };

struct Audio // Un sample o una pista congelada, ya en memoria
{
    juce::AudioBuffer<float> datos; double sr = 48000; juce::File archivo; String nombre;
    std::vector<float> dibujo; // picos para pintar la onda
    void dibujar()
    {
        const int n = datos.getNumSamples(), q = juce::jlimit (1, 4000, n / 64); dibujo.assign ((size_t) q, 0.f);
        for (int i = 0; i < q; ++i) { const int a = (int) ((juce::int64) i * n / q), z = juce::jmax (a + 1, (int) ((juce::int64) (i + 1) * n / q)); dibujo[(size_t) i] = datos.getMagnitude (a, juce::jmin (z, n) - a); }
    }
    double segundos() const { return datos.getNumSamples() / sr; }
};
using AudioPtr = std::shared_ptr<Audio>;

inline AudioPtr leerAudio (const juce::File& f)
{
    juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 2 || r->sampleRate < 1000 || r->lengthInSamples > (juce::int64) (r->sampleRate * 1200)) return nullptr;
    auto a = std::make_shared<Audio>(); const int n = (int) r->lengthInSamples; a->datos.setSize (2, n); a->sr = r->sampleRate; a->archivo = f; a->nombre = f.getFileNameWithoutExtension();
    if (! r->read (&a->datos, 0, n, 0, true, true)) return nullptr;
    if (r->numChannels == 1) a->datos.copyFrom (1, 0, a->datos, 0, 0, n);
    a->dibujar(); return a;
}
inline bool escribirWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr, int bits)
{
    f.getParentDirectory().createDirectory(); juce::TemporaryFile t (f);
    { auto o = std::make_unique<juce::FileOutputStream> (t.getFile()); if (! o->openedOk()) return false;
      std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (o.get(), sr, (unsigned) b.getNumChannels(), bits, {}, 0)); if (w == nullptr) return false;
      o.release(); if (! w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples())) return false; }
    return t.overwriteTargetFileWithTemporary();
}

struct Clip
{
    double inicio = 0, largo = 4; std::vector<Nota> notas; AudioPtr audio; float ganancia = 1; double salto = 0; // salto: segundos recortados al principio del audio
    String nombre;
};

// Un plugin cargado (instrumento o efecto). Los que vienen dentro de Olimpo no necesitan descarga
struct Unidad
{
    std::unique_ptr<juce::AudioProcessor> p; String tipo, nombre; std::atomic<bool> activa { true };
    int bajo = 0, alto = 127, sube = 0; std::atomic<float> vol { 0.f }, pan { 0.f }; // reparto por notas (solo instrumentos)
    juce::MemoryBlock estado; // sonido guardado mientras el plugin no esta cargado (pista congelada o plugin sin instalar)
    bool falta() const { return p == nullptr; }
};
using UnidadPtr = std::shared_ptr<Unidad>;

// Paneo: -1 izquierda, 1 derecha. En el centro no cambia nada
inline float ladoPan (float pan, int canal) { return juce::jmin (1.f, canal == 0 ? 1.f - pan : 1.f + pan); }
struct Mandos { std::atomic<float> vol { 0.f }, pan { 0.f }, picoI { 0.f }, picoD { 0.f }; std::atomic<bool> mudo { false }, solo { false }; };

struct Pista
{
    juce::Uuid id; String nombre; juce::Colour color; bool audio = false;
    std::vector<UnidadPtr> instrumentos, efectos; std::vector<Clip> clips; std::shared_ptr<Mandos> mandos = std::make_shared<Mandos>();
    AudioPtr congelada; // si existe, suena esto en vez de los instrumentos y efectos
    int fuente = -1, genero = -1; bool mujer = false; // lo que se eligio al grabar
    bool soloRitmo() const { return instrumentos.size() == 1 && instrumentos[0]->tipo == "hefesto"; }
};
using PistaPtr = std::shared_ptr<Pista>;

struct Cancion
{
    std::vector<PistaPtr> pistas; std::vector<UnidadPtr> master; double tempo = 120; int raiz = 0, escala = 0;
    bool bucle = false; double bucleDesde = 0, bucleHasta = 16;
    double final_() const
    {
        double f = 0; for (auto& p : pistas) for (auto& c : p->clips) f = juce::jmax (f, c.inicio + c.largo); return f;
    }
};

inline juce::File carpetaOlimpo() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Olimpo"); }

// Lista de plugins que se pueden usar: los de dentro y los instalados
struct Cargador
{
    juce::AudioPluginFormatManager formatos; juce::File carpeta = instalador::carpetaVst3();
    Cargador() { formatos.addFormat (new juce::VST3PluginFormat()); }

    static bool incluido (const String& tipo) { return tipo == "hefesto" || tipo == "polytheist" || tipo == "hermes"; }
    bool disponible (const Producto& p) const { return p.propio ? ! p.malo : incluido (p.id) || instalador::mirar (carpeta, p).version.isNotEmpty(); }

    // Devuelve siempre una unidad; si no se pudo cargar queda vacia y "error" dice por que
    UnidadPtr crear (const Producto& prod, double sr, int bloque, String& error)
    {
        auto u = std::make_shared<Unidad>(); u->tipo = prod.id; u->nombre = prod.nombre;
        if (prod.id == "hefesto") u->p = std::make_unique<hefesto::Procesador>();
        else if (prod.id == "polytheist") u->p = polytheist::crear();
        else if (prod.id == "hermes") u->p = crearHermes();
        else if (prod.propio)
        {
            const auto f = propios::archivo (prod.id); if (! f.exists()) { error = prod.nombre + tx (prod.delPc() ? " ya no está instalado en este PC." : " ya no está en tu carpeta."); return u; }
            if (prod.id.startsWith ("sf:")) { auto s = std::make_unique<SoundFont>(); if (! s->cargar (f, error)) return u; u->p = std::move (s); }
            else
            {
                juce::OwnedArray<juce::PluginDescription> d; formatos.getFormat (0)->findAllTypesForFile (d, f.getFullPathName()); if (d.isEmpty()) { error = "No se pudo abrir " + prod.nombre + "."; return u; }
                u->p = formatos.createPluginInstance (*d[0], sr, bloque, error); if (u->p == nullptr) return u;
            }
        }
        else
        {
            auto f = instalador::paquete (carpeta, prod.nombre);
            if (! instalador::esNuestro (f, prod)) f = instalador::paquete (carpeta, prod.antes);
            if (! instalador::esNuestro (f, prod)) { error = prod.nombre + tx (" no está instalado. Descárgalo en la pestaña Plugins."); return u; }
            juce::OwnedArray<juce::PluginDescription> d; formatos.getFormat (0)->findAllTypesForFile (d, f.getFullPathName());
            if (d.isEmpty()) { error = "No se pudo abrir " + prod.nombre + "."; return u; }
            u->p = formatos.createPluginInstance (*d[0], sr, bloque, error);
            if (u->p == nullptr) return u;
        }
        u->p->disableNonMainBuses(); // sin entrada de sidechain
        return u;
    }
};
}
