#pragma once
#include "Instalador.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// Los VST3 y SoundFonts que el usuario pone en la carpeta de Olimpo, y los VST3 que ya tiene instalados. Solo en la version de escritorio
namespace olimpo
{
namespace propios
{
inline juce::File carpeta() // junto a Olimpo.exe; si Windows no deja escribir ahi, en Documentos
{
    static const juce::File f = []
    {
        const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory(); auto hacer = [] (const juce::File& b) { bool ok = true; for (auto* n : { "Plugins", "SoundFonts", "Audios", "Exportaciones", "Proyectos" }) ok = b.getChildFile (n).createDirectory().wasOk() && ok; return ok; }; if (hacer (exe)) return exe;
        const auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Olimpo"); hacer (d); return d;
    }();
    return f;
}
inline juce::File& raiz() { static juce::File f; return f; } // vacia mientras no se use (dentro de un DAW)
inline bool es (const juce::String& id) { return id.startsWith ("vst:") || id.startsWith ("sf:") || id.startsWith ("sfa:") || id.startsWith ("pc:"); }
// Las carpetas donde todos los programas instalan y buscan los VST3
inline juce::Array<juce::File> tipicas()
{
    juce::Array<juce::File> v { instalador::carpetaVst3() }; v.addIfNotAlreadyThere (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("Programs/Common/VST3")); return v;
}
inline juce::Array<juce::File>& rutas() { static juce::Array<juce::File> v; return v; }
inline juce::File archivo (const juce::String& id)
{
    if (id.startsWith ("sfa:")) { const auto r = id.substring (4); return juce::File::isAbsolutePath (r) && juce::File (r).hasFileExtension ("sf2") ? juce::File (r) : juce::File(); } // un SoundFont suelto, desde el plugin
    if (raiz() == juce::File() || ! es (id)) return {}; if (id.startsWith ("pc:")) { const auto r = id.substring (3); if (juce::File::isAbsolutePath (r)) { const juce::File f (r); if (f.hasFileExtension ("vst3")) for (auto& d : rutas()) if (f.isAChildOf (d)) return f; } return {}; }
    const auto base = raiz().getChildFile (id.startsWith ("sf:") ? "SoundFonts" : "Plugins"), f = base.getChildFile (id.fromFirstOccurrenceOf (":", false, false)); return f.isAChildOf (base) ? f : juce::File();
}
// Un .vst3 puede ser un archivo o una carpeta: no se mira dentro de las que ya son un plugin
inline void buscar (const juce::File& d, const juce::String& ext, juce::Array<juce::File>& v, int hondo = 0)
{
    if (hondo > 5) return; for (const auto& x : juce::RangedDirectoryIterator (d, false, "*", juce::File::findFilesAndDirectories)) { const auto f = x.getFile(); if (f.hasFileExtension (ext)) v.add (f); else if (f.isDirectory()) buscar (f, ext, v, hondo + 1); }
}

// Abre un VST3 en otro programa, para que uno estropeado no cierre Olimpo. Orden: --mirar <vst3> <respuesta>
inline int mirar (const juce::StringArray& a)
{
    if (a.size() < 3 || ! juce::File::isAbsolutePath (a[1]) || ! juce::File::isAbsolutePath (a[2])) return 2; juce::OwnedArray<juce::PluginDescription> d; juce::VST3PluginFormat().findAllTypesForFile (d, a[1]);
    juce::XmlElement x ("Plugins"); for (auto* p : d) x.addChildElement (p->createXml().release()); return x.writeTo (juce::File (a[2])) ? 0 : 3;
}
}

class Carpeta : private juce::Thread
{
public:
    Carpeta() : Thread ("Olimpo carpeta") {}
    ~Carpeta() override { *vivo = false; stopThread (6000); }
    void empezar (const juce::File& base, const juce::File& memoria, const juce::Array<juce::File>& delPc) { propios::raiz() = base; propios::rutas() = delPc; guardado = memoria; startThread (juce::Thread::Priority::low); }
    std::vector<Producto> lista; juce::Array<juce::File> audios; int cambios = 0; bool mirando = false; std::function<void()> cambio; // hilo de la ventana

private:
    void run() override
    {
        juce::String antes; if (auto x = juce::parseXML (guardado)) if (x->hasTagName ("Propios")) saber = std::move (x);
        if (saber == nullptr) saber = std::make_unique<juce::XmlElement> ("Propios");
        while (! threadShouldExit())
        {
            juce::Array<juce::File> v, s, a; const auto base = propios::raiz(); propios::buscar (base.getChildFile ("Plugins"), "vst3", v); if (vueltas++ % 10 == 0) mirarPc(); v.addArray (pc); propios::buscar (base.getChildFile ("SoundFonts"), "sf2", s); propios::buscar (base.getChildFile ("Audios"), "wav;mp3;flac;ogg;aif;aiff", a);
            juce::String deAudio; for (auto& f : a) deAudio << f.getFullPathName() << "|"; if (deAudio != antesAudio) { antesAudio = deAudio; a.sort(); juce::MessageManager::callAsync ([this, a, q = vivo] { if (*q) audios = a; }); }
            juce::String firma; for (auto* l : { &v, &s }) for (auto& f : *l) firma << f.getFullPathName() << cuando (f) << "|";
            // Dos vistazos iguales seguidos: asi no se lee un archivo a medio copiar
            if (firma != antes && firma == vista) { antes = firma; leer (v, s); } vista = firma; wait (2000);
        }
    }
    // Los nuestros ya salen en la lista de siempre, y Olimpo no se abre a si mismo
    void mirarPc()
    {
        pc.clear(); for (auto& d : propios::rutas()) { juce::Array<juce::File> x; if (d.isDirectory()) propios::buscar (d, "vst3", x); for (auto& f : x) { const auto t = instalador::ficha (f); if (t.containsIgnoreCase ("527673764f6c6939") || (d == propios::rutas()[0] && t.containsIgnoreCase ("52767376"))) continue; pc.add (f); } }
    }
    static juce::String cuando (const juce::File& f) { return juce::String (f.getLastModificationTime().toMilliseconds()) + "-" + juce::String (f.isDirectory() ? 0 : f.getSize()); }
    juce::String id (const juce::File& f, bool sf) const { if (! sf && ! f.isAChildOf (propios::raiz().getChildFile ("Plugins"))) return "pc:" + f.getFullPathName(); return (sf ? "sf:" : "vst:") + f.getRelativePathFrom (propios::raiz().getChildFile (sf ? "SoundFonts" : "Plugins")).replaceCharacter ('\\', '/'); }
    void leer (const juce::Array<juce::File>& v, const juce::Array<juce::File>& s)
    {
        std::vector<Producto> l; auto base = [&] (const juce::File& f, bool sf) { Producto p; p.propio = true; p.id = id (f, sf); p.nombre = f.getFileNameWithoutExtension(); p.color = sf ? 0xff4f7f5a : 0xff5a63a8; return p; };
        for (auto& f : s) { auto p = base (f, true); p.descripcion = "SoundFont de tu carpeta. " + juce::File::descriptionOfSizeInBytes (f.getSize()) + "."; l.push_back (p); } publicar (l, ! v.isEmpty());
        for (auto& f : v)
        {
            if (threadShouldExit()) return; auto p = base (f, false); auto* x = saber->getChildByAttribute ("id", p.id); if (x == nullptr || x->getStringAttribute ("cuando") != cuando (f)) { if (x != nullptr) saber->removeChildElement (x, true); x = examinar (f, p.id); }
            if (x == nullptr) return; auto* d = x->getChildByName ("PLUGIN"); if (d == nullptr) { p.malo = true; p.descripcion = tx (x->getStringAttribute ("error").toRawUTF8()); }
            else { p.nombre = d->getStringAttribute ("descriptiveName", d->getStringAttribute ("name", p.nombre)).substring (0, 60); p.efecto = ! d->getBoolAttribute ("isInstrument"); const auto marca = d->getStringAttribute ("manufacturer"); p.descripcion = tx (p.delPc() ? (p.efecto ? "Efecto instalado en tu PC." : "Instrumento instalado en tu PC.") : p.efecto ? "Efecto de tu carpeta." : "Instrumento de tu carpeta.") + (marca.isNotEmpty() ? " De " + marca + "." : juce::String()); }
            l.push_back (p); publicar (l, true);
        }
        guardado.getParentDirectory().createDirectory(); saber->writeTo (guardado); publicar (l, false);
    }
    juce::XmlElement* examinar (const juce::File& f, const juce::String& quien)
    {
        const auto r = juce::File::createTempFile (".xml"); auto x = std::make_unique<juce::XmlElement> ("Propio"); x->setAttribute ("id", quien); x->setAttribute ("cuando", cuando (f)); juce::ChildProcess c; juce::String error = "No se pudo abrir. Puede estar incompleto o no ser de 64 bits.";
        if (c.start (juce::StringArray { juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName(), "--mirar", f.getFullPathName(), r.getFullPathName() }, 0))
        {
            int t = 0; while (c.isRunning() && t < 450 && ! threadShouldExit()) { wait (100); ++t; } if (c.isRunning()) { c.kill(); if (threadShouldExit()) { r.deleteFile(); return nullptr; } error = juce::String::fromUTF8 ("Tardó demasiado en abrirse y se dejó fuera."); }
            if (auto y = juce::parseXML (r)) for (auto* p : y->getChildWithTagNameIterator ("PLUGIN")) x->addChildElement (new juce::XmlElement (*p));
        }
        r.deleteFile(); if (x->getNumChildElements() == 0) x->setAttribute ("error", error); saber->addChildElement (x.get()); return x.release();
    }
    void publicar (std::vector<Producto> l, bool sigue)
    {
        std::sort (l.begin(), l.end(), [] (auto& a, auto& b) { return a.delPc() != b.delPc() ? b.delPc() : a.efecto != b.efecto ? ! a.efecto : a.nombre.compareIgnoreCase (b.nombre) < 0; });
        juce::MessageManager::callAsync ([this, l, sigue, v = vivo] { if (! *v) return; lista = l; mirando = sigue; ++cambios; if (cambio) cambio(); });
    }
    juce::Array<juce::File> pc; int vueltas = 0; juce::File guardado; juce::String antesAudio, vista { "-" }; std::unique_ptr<juce::XmlElement> saber; std::shared_ptr<bool> vivo = std::make_shared<bool> (true);
};
}
