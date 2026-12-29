#pragma once
#include <numeric>
#include "../../Comun/Notas.h"
#include "Instalador.h"
#include "../../Hefesto/Source/Completo.h"
#include "Carpeta.h"
#include "Polytheist.h"
#include "SoundFont.h"
#include <atomic>
#include <memory>

// La cancion: pistas, instrumentos, clips y notas. Lo edita solo la ventana; el sonido recibe copias (ver Motor.h)
namespace olimpo
{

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
// Pasa un audio a la frecuencia del proyecto con un filtro largo, para que no pierda brillo ni ensucie los agudos
inline void igualarFrecuencia (Audio& a, double sr)
{
    const int de = juce::roundToInt (a.sr), hacia = juce::roundToInt (sr); if (de == hacia || de < 1000 || hacia < 1000) return; const int m = std::gcd (de, hacia), L = hacia / m, M = de / m; if (L > 1280) return; // frecuencias raras: las ajusta el motor al sonar
    const double corte = juce::jmin (1.0, (double) hacia / de) * 0.97; const int medio = (int) std::ceil (24 / corte), taps = 2 * medio; std::vector<float> h ((size_t) (L * taps));
    for (int f = 0; f < L; ++f) { double suma = 0; for (int k = 0; k < taps; ++k) { const double x = k - medio + 1 - (double) f / L, w = x / medio, p = juce::MathConstants<double>::pi * x * corte, v = std::abs (w) >= 1 ? 0 : (std::abs (p) < 1e-9 ? 1.0 : std::sin (p) / p) * (0.42 + 0.5 * std::cos (juce::MathConstants<double>::pi * w) + 0.08 * std::cos (2 * juce::MathConstants<double>::pi * w)); h[(size_t) (f * taps + k)] = (float) v; suma += v; } for (int k = 0; k < taps; ++k) h[(size_t) (f * taps + k)] /= (float) suma; }
    const int n = a.datos.getNumSamples(), o = (int) ((juce::int64) n * L / M); juce::AudioBuffer<float> b (2, juce::jmax (2, o)); b.clear();
    for (int c = 0; c < 2; ++c) { std::vector<float> x ((size_t) (n + 2 * taps), 0.f); std::copy_n (a.datos.getReadPointer (c), n, x.data() + taps); auto* y = b.getWritePointer (c); for (int i = 0; i < o; ++i) { const auto t = (juce::int64) i * M; const float* s = x.data() + taps + (int) (t / L) - medio + 1; const float* q = h.data() + (size_t) (t % L) * (size_t) taps; float v = 0; for (int k = 0; k < taps; ++k) v += s[k] * q[k]; y[i] = v; } }
    a.datos = std::move (b); a.sr = sr; a.dibujar();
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
    String nombre; std::vector<Punto> puntos; // puntos: solo en las pistas de automatizacion
};

// Un plugin cargado (instrumento o efecto). Los que vienen dentro de Olimpo no necesitan descarga
struct Unidad
{
    // Recuerda el ultimo mando que se movio, para automatizarlo
    struct Oido : juce::AudioProcessorListener { std::atomic<int> cual { -1 }; std::atomic<juce::int64> cuando { 0 }; void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {} void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override {} void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int i) override { cual = i; cuando = juce::Time::getHighResolutionTicks(); } } oido;
    juce::Uuid id; std::atomic<int> ventanas { 0 }; int callado = 0; // callado: muestras seguidas en silencio, solo lo usa el sonido
    std::unique_ptr<juce::AudioProcessor> p; String tipo, nombre; std::atomic<bool> activa { true };
    int bajo = 0, alto = 127, sube = 0, midi = 0; String sonido; std::atomic<float> vol { 0.f }, pan { 0.f }; // reparto por notas (solo instrumentos). midi: que canal escucha, 0 todos. sonido: el elegido en la biblioteca
    juce::MemoryBlock estado; // sonido guardado mientras el plugin no esta cargado (pista congelada o plugin sin instalar)
    bool falta() const { return p == nullptr; }
};
using UnidadPtr = std::shared_ptr<Unidad>;

// Paneo: -1 izquierda, 1 derecha. En el centro no cambia nada
inline float ladoPan (float pan, int canal) { return juce::jmin (1.f, canal == 0 ? 1.f - pan : 1.f + pan); }
struct Mandos { std::atomic<float> vol { 0.f }, pan { 0.f }, picoI { 0.f }, picoD { 0.f }; std::atomic<bool> mudo { false }, solo { false }; };

// A que mueve una automatizacion. Un mando de un plugin, o el volumen o el paneo de una pista, un canal o el master
struct Destino
{
    enum Que { mando, volPista, panPista, volCanal, panCanal, volMaster, kQue }; int que = mando; juce::Uuid de; int canal = 0, indice = -1; String clave, nombre; float min = 0, max = 1; // de: la unidad o la pista
    bool igual (const Destino& o) const { return que == o.que && de == o.de && canal == o.canal && (que != mando || (indice == o.indice && clave == o.clave)); }
};
inline const char* nombreQue (int q) { static const char* n[] { "Mando", "Volumen", "Paneo", "Volumen", "Paneo", "Volumen general" }; return n[juce::jlimit (0, 5, q)]; }
inline String claveDe (juce::AudioProcessorParameter* p) { if (auto* h = dynamic_cast<juce::HostedAudioProcessorParameter*> (p)) return h->getParameterID(); return {}; }
inline juce::AudioProcessorParameter* mandoDe (juce::AudioProcessor& p, const Destino& d)
{
    const auto& l = p.getParameters(); if (d.indice >= 0 && d.indice < l.size() && (d.clave.isEmpty() || claveDe (l[d.indice]) == d.clave)) return l[d.indice]; if (d.clave.isNotEmpty()) for (auto* x : l) if (const auto k = claveDe (x); k == d.clave || String (k.hashCode() & 0x7fffffff) == d.clave) return x; return nullptr; // el numero: como los nombraba el VST3 cuando el instrumento no venia dentro
}
// El recorrido de un fader, igual que en una mesa: arriba se afina mas
inline float dbDeFader (float v) { return v <= 0.022f ? -60.f : juce::jlimit (-60.f, 6.f, 6.f + 40.f * std::log10 (v)); } inline float faderDeDb (float db) { return db <= -59.f ? 0.f : juce::jlimit (0.f, 1.f, std::pow (10.f, (db - 6.f) / 40.f)); }

// Un canal de la mixer. salida: 0 el master, o el numero de otro canal
constexpr int kCanales = 40;
struct Canal { String nombre; std::vector<UnidadPtr> efectos; std::shared_ptr<Mandos> mandos = std::make_shared<Mandos>(); int salida = 0; };
using CanalPtr = std::shared_ptr<Canal>;

struct Pista
{
    juce::Uuid id; String nombre; juce::Colour color; bool audio = false, automatica = false; int canal = 0; std::vector<Destino> destinos; // automatica: sus clips son curvas que mueven los destinos
    std::vector<UnidadPtr> instrumentos, efectos; std::vector<Clip> clips; std::shared_ptr<Mandos> mandos = std::make_shared<Mandos>();
    AudioPtr congelada; // si existe, suena esto en vez de los instrumentos y efectos
    int fuente = -1, genero = -1; bool mujer = false; // lo que se eligio al grabar
    bool soloRitmo() const { return instrumentos.size() == 1 && instrumentos[0]->tipo == "hefesto"; }
};
using PistaPtr = std::shared_ptr<Pista>;

struct Cancion
{
    std::vector<PistaPtr> pistas; std::vector<UnidadPtr> master; std::vector<CanalPtr> canales = [] { std::vector<CanalPtr> v; for (int i = 0; i < kCanales; ++i) v.push_back (std::make_shared<Canal>()); return v; }(); Compas compas; double tempo = 120; int raiz = 0, escala = 0;
    bool bucle = false; double bucleDesde = 0, bucleHasta = 16;
    Canal* canal (int n) const { return n >= 1 && n <= (int) canales.size() ? canales[(size_t) n - 1].get() : nullptr; }
    bool llega (int de, int a) const { for (int v = 0; de > 0 && v <= kCanales; ++v) { if (de == a) return true; de = canal (de)->salida; } return de == a; } // si "de" acaba pasando por "a"
    int canalLibre() const { for (int i = 1; i <= kCanales; ++i) { bool usado = ! canal (i)->efectos.empty(); for (auto& p : pistas) usado = usado || (! p->automatica && p->canal == i); for (auto& k : canales) usado = usado || k->salida == i; if (! usado) return i; } return kCanales; }
    double final_() const
    {
        double f = 0; for (auto& p : pistas) if (! p->automatica) for (auto& c : p->clips) f = juce::jmax (f, c.inicio + c.largo); return f;
    }
};

// Las notas del piano roll que cada instrumento de Olimpo lleva dentro. Los instalados aparte las guardan en su estado.
// callar: ademas las deja en silencio, para que no suenen dos veces al pasarlas a la pista
inline bool notasPropias (Unidad& u, Pauta& s, bool callar)
{
    if (u.p == nullptr) return false; if (auto* c = dynamic_cast<Cuaderno*> (u.p.get())) { s = c->p; if (s.notas.empty() && c->deFabrica) s.notas = c->deFabrica (s.largo); if (callar) c->cambiar ([&] { c->p.conDaw = false; }, false); return true; }
    juce::MemoryBlock m, b; u.p->getStateInformation (m); auto x = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); auto* k = x != nullptr ? x->getChildByName ("IComponent") : nullptr; if (k == nullptr || ! b.fromBase64Encoding (k->getAllSubText().trim())) return false;
    const auto* d = static_cast<const char*> (b.getData()); const int n = (int) b.getSize(); for (int i = 0; i + 8 < juce::jmin (n, 4096); ++i) if (std::memcmp (d + i, "OlC1", 4) == 0)
    {
        const int t = (int) juce::ByteOrder::littleEndianInt (d + i + 4), en = i + 8 + t; if (t < 0 || t > n - i - 8 || en >= n) return false; juce::MemoryInputStream e (d + en, (size_t) (n - en), false); auto v = juce::ValueTree::readFromStream (e); const int fin = en + (int) e.getPosition(); if (! v.hasType ("Pauta")) return false; Cuaderno c; c.ponerArbol (v); s = c.p; if (! callar || ! s.conDaw) return true;
        v.setProperty ("conDaw", false, nullptr); juce::MemoryBlock nuevo; { juce::MemoryOutputStream o (nuevo, false); o.write (d, (size_t) en); v.writeToStream (o); o.write (d + fin, (size_t) juce::jmax (0, n - fin)); } k->deleteAllChildElements(); k->addTextElement (nuevo.toBase64Encoding()); juce::MemoryBlock y; juce::AudioProcessor::copyXmlToBinary (*x, y); u.p->setStateInformation (y.getData(), (int) y.getSize()); return true;
    }
    return false;
}

// Las canciones de cuando el instrumento era un VST3 aparte guardan su sonido envuelto en lo que anade el VST3
inline juce::MemoryBlock sinEnvoltorio (const juce::MemoryBlock& m)
{
    auto x = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); auto* k = x != nullptr ? x->getChildByName ("IComponent") : nullptr; juce::MemoryBlock b; if (k == nullptr || ! b.fromBase64Encoding (k->getAllSubText().trim())) return m;
    const auto* d = static_cast<const char*> (b.getData()); const int n = (int) b.getSize(); for (int i = 0; i + 8 < juce::jmin (n, 4096); ++i) if (std::memcmp (d + i, "OlC1", 4) == 0 || std::memcmp (d + i, "VC2!", 4) == 0) return { d + i, (size_t) (n - i) }; return b;
}

inline juce::File carpetaOlimpo() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Olimpo"); }

inline std::unique_ptr<juce::AudioProcessor> crearOlimpo (const juce::File& vst3); // el plugin Olimpo dentro del de escritorio, en Coleccion.h

// Lista de plugins que se pueden usar: los de dentro y los instalados
struct Cargador
{
    juce::AudioPluginFormatManager formatos; juce::File carpeta = instalador::carpetaVst3();
    Cargador() { formatos.addFormat (new juce::VST3PluginFormat()); }

    static bool incluido (const String& tipo) { return tipo == "hefesto" || tipo == "polytheist" || tipo == "hermes" || tipo == "dioniso" || tipo == "olimpo" || instrumento (tipo); }
    static bool instrumento (const String& tipo) { return tipo == "zeus" || tipo == "synth-atenea" || tipo == "bajo-hades" || tipo == "retro-loki" || tipo == "apolo"; }
    bool disponible (const Producto& p) const { return p.propio ? ! p.malo : incluido (p.id) || instalador::mirar (carpeta, p).version.isNotEmpty(); }

    // Devuelve siempre una unidad; si no se pudo cargar queda vacia y "error" dice por que
    UnidadPtr crear (const Producto& prod, double sr, int bloque, String& error)
    {
        auto u = std::make_shared<Unidad>(); u->tipo = prod.id; u->nombre = prod.nombre;
        if (prod.id == "hefesto") u->p = std::make_unique<hefesto::Completo>();
        else if (prod.id == "polytheist") u->p = polytheist::crear();
        else if (prod.id == "hermes") u->p = crearHermes();
        else if (prod.id == "dioniso") u->p = crearDioniso();
        else if (prod.id == "olimpo") u->p = crearOlimpo (carpeta);
        else if (instrumento (prod.id)) u->p = crearInstrumento (prod.id);
        else if (prod.propio)
        {
            const auto f = propios::archivo (prod.id); if (! f.exists()) { error = prod.nombre + tx (prod.delPc() ? " ya no está instalado en este PC." : " ya no está en tu carpeta."); return u; }
            if (prod.id.startsWith ("sf:") || prod.id.startsWith ("sfa:")) { auto s = std::make_unique<SoundFont>(); if (! s->cargar (f, error)) return u; u->p = std::move (s); }
            else
            {
                juce::OwnedArray<juce::PluginDescription> d; formatos.getFormat (0)->findAllTypesForFile (d, f.getFullPathName()); if (d.isEmpty()) { error = "No se pudo abrir " + prod.nombre + "."; return u; }
                u->p = formatos.createPluginInstance (*d[0], sr, bloque, error); if (u->p == nullptr) return u;
            }
        }
        else
        {
            const auto suya = instalador::sitio (carpeta, prod); auto f = instalador::paquete (suya, prod.nombre);
            if (! instalador::esNuestro (f, prod)) f = instalador::paquete (suya, prod.antes);
            if (! instalador::esNuestro (f, prod)) { error = prod.nombre + tx (" no está instalado. Descárgalo en la pestaña Plugins."); return u; }
            juce::OwnedArray<juce::PluginDescription> d; formatos.getFormat (0)->findAllTypesForFile (d, f.getFullPathName());
            if (d.isEmpty()) { error = "No se pudo abrir " + prod.nombre + "."; return u; }
            juce::Idioma::nombresFijos (true); u->p = formatos.createPluginInstance (*d[0], sr, bloque, error); juce::Idioma::nombresFijos (false); // sus sonidos y mandos se buscan por su nombre de siempre
            if (u->p == nullptr) return u;
        }
        u->p->disableNonMainBuses(); // sin entrada de sidechain
        return u;
    }
};
}
