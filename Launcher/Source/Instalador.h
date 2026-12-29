#pragma once
#include "Catalogo.h"

// Todo lo que toca la carpeta VST3. Cada cambio se hace entero o no se hace.
namespace instalador
{
enum Codigo { bien = 0, zipMalo = 10, ocupado = 11, sinAcceso = 12, ajeno = 13, ordenMala = 14 };

inline juce::File carpetaVst3()
{
    return juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files").getChildFile ("VST3");
}
inline juce::File paquete (const juce::File& carpeta, const juce::String& nombre) { return carpeta.getChildFile (nombre + ".vst3"); }

inline juce::String ficha (const juce::File& vst) { return vst.getChildFile ("Contents/Resources/moduleinfo.json").loadFileAsString(); }
inline bool esNuestro (const juce::File& vst, const Producto& p) { return p.codigo.length() == 8 && ficha (vst).containsIgnoreCase ("52767376" + p.codigo); }
inline juce::String versionDe (const juce::File& vst)
{
    return ficha (vst).fromFirstOccurrenceOf ("\"Version\":", false, false).fromFirstOccurrenceOf ("\"", false, false).upToFirstOccurrenceOf ("\"", false, false);
}

struct Instalado { juce::String version; bool nombreViejo = false; };
// Los plugins pueden estar sueltos en la carpeta VST3 o juntos en su carpeta Olimpo. Si ya esta suelto, sigue suelto; si no, va a la carpeta Olimpo cuando exista
inline juce::File sitio (const juce::File& raiz, const Producto& p)
{
    if (const auto d = raiz.getChildFile ("Olimpo"); d.isDirectory() && ! esNuestro (paquete (raiz, p.nombre), p) && ! (p.antes.isNotEmpty() && esNuestro (paquete (raiz, p.antes), p))) return d;
    return raiz;
}
inline Instalado mirar (const juce::File& raiz, const Producto& p)
{
    const auto carpeta = sitio (raiz, p);
    if (const auto v = paquete (carpeta, p.nombre); esNuestro (v, p)) return { versionDe (v), false };
    if (const auto v = paquete (carpeta, p.antes); p.antes.isNotEmpty() && esNuestro (v, p)) return { versionDe (v), true };
    return {};
}

// Saca del ZIP lo que empieza por "dentro" y lo deja en destino
inline bool extraer (juce::ZipFile& zip, const juce::String& dentro, const juce::File& destino)
{
    int sacados = 0;
    for (int i = 0; i < zip.getNumEntries(); ++i)
    {
        const auto nombre = zip.getEntry (i)->filename.replaceCharacter ('\\', '/');
        if (! nombre.startsWith (dentro) || nombre.endsWithChar ('/')) continue;
        const auto resto = nombre.substring (dentro.length());
        const auto archivo = resto.isEmpty() ? destino : destino.getChildFile (resto);
        if (resto.contains ("..") || resto.containsChar (':') || (resto.isNotEmpty() && ! archivo.isAChildOf (destino))) return false;
        std::unique_ptr<juce::InputStream> de (zip.createStreamForEntry (i));
        if (de == nullptr || ! archivo.getParentDirectory().createDirectory()) return false;
        archivo.deleteFile();
        juce::FileOutputStream a (archivo);
        if (! a.openedOk() || a.writeFromInputStream (*de, -1) != zip.getEntry (i)->uncompressedSize) return false;
        a.flush();
        if (a.getStatus().failed()) return false;
        ++sacados;
    }
    return sacados > 0;
}

// Carpeta de paso, junto a VST3 para que el cambio final sea solo renombrar
struct Paso
{
    juce::File base, aqui;
    explicit Paso (const juce::File& carpeta) : base (carpeta.getSiblingFile ("Olimpo-temporal"))
    {
        base.deleteRecursively(); // restos de una vez anterior
        aqui = base.getChildFile (juce::Uuid().toString());
    }
    ~Paso() { base.deleteRecursively(); }
    bool crear() const { return aqui.createDirectory().wasOk(); }
};

inline int instalar (const juce::File& raiz, const Producto& p, const juce::MemoryBlock& datos)
{
    const auto carpeta = sitio (raiz, p);
    const auto destino = paquete (carpeta, p.nombre), viejo = paquete (carpeta, p.antes);
    if (destino.exists() && ! esNuestro (destino, p)) return ajeno;
    Paso paso (carpeta);
    if (! carpeta.createDirectory() || ! paso.crear()) return sinAcceso;

    const auto nuevo = paso.aqui.getChildFile ("nuevo.vst3"), copia = paso.aqui.getChildFile ("copia"), copiaVieja = paso.aqui.getChildFile ("copiaVieja");
    juce::ZipFile zip (new juce::MemoryInputStream (datos, false), true);
    if (! extraer (zip, "VST3/" + p.nombre + ".vst3/", nuevo) || ! esNuestro (nuevo, p)
        || ! nuevo.getChildFile ("Contents/x86_64-win/" + p.nombre + ".vst3").existsAsFile()) return zipMalo;

    const bool habiaViejo = p.antes.isNotEmpty() && esNuestro (viejo, p), habia = destino.exists();
    if (habiaViejo && ! viejo.moveFileTo (copiaVieja)) return ocupado;
    if (habia && ! destino.moveFileTo (copia)) { if (habiaViejo) copiaVieja.moveFileTo (viejo); return ocupado; }
    if (! nuevo.moveFileTo (destino))
    {
        if (habia) copia.moveFileTo (destino);
        if (habiaViejo) copiaVieja.moveFileTo (viejo);
        return sinAcceso;
    }
    return bien;
}

inline int quitar (const juce::File& raiz, const Producto& p)
{
    const auto carpeta = sitio (raiz, p);
    for (auto& nombre : { p.nombre, p.antes })
        if (const auto v = paquete (carpeta, nombre); nombre.isNotEmpty() && esNuestro (v, p))
        {
            Paso paso (carpeta);
            if (! paso.crear()) return sinAcceso;
            if (! v.moveFileTo (paso.aqui.getChildFile ("copia"))) return ocupado;
        }
    return bien;
}

// Lo que hace la copia con permiso de administrador. Vuelve a comprobar la huella de cada ZIP,
// por si algo lo cambio entre la descarga y este momento.
// Cada orden es: --instalar nombre anterior codigo huella zip   o bien   --quitar nombre anterior codigo   ("-" si no hubo nombre anterior)
inline int ejecutar (const juce::StringArray& orden, const juce::File& carpeta)
{
    if (orden.isEmpty()) return ordenMala;
    for (int i = 0; i < orden.size();)
    {
        Producto p; p.id = "x"; p.nombre = orden[i + 1]; p.antes = orden[i + 2] == "-" ? juce::String() : orden[i + 2]; p.codigo = orden[i + 3];
        if (! p.valido()) return ordenMala;
        int r = ordenMala;
        if (orden[i] == "--quitar") { r = quitar (carpeta, p); i += 4; }
        else if (orden[i] == "--instalar" && i + 5 < orden.size())
        {
            juce::MemoryBlock datos;
            if (! juce::File::isAbsolutePath (orden[i + 5]) || ! juce::File (orden[i + 5]).loadFileAsData (datos) || huella (datos) != orden[i + 4]) return zipMalo;
            r = instalar (carpeta, p, datos); i += 6;
        }
        if (r != bien) return r;
    }
    return bien;
}

inline juce::String explicar (int codigo)
{
    switch (codigo)
    {
        case bien:      return {};
        case zipMalo:   return tx ("La descarga llegó dañada. Vuelve a intentarlo.");
        case ocupado:   return tx ("El plugin está en uso. Cierra tu DAW y los programas que lo usen, y vuelve a intentarlo.");
        case ajeno:     return tx ("Ya tienes otro plugin con ese nombre en la carpeta VST3. No se tocó.");
        case sinAcceso: return tx ("Windows no dejó escribir en la carpeta VST3.");
        case -1:        return tx ("No diste el permiso de Windows, así que no se cambió nada.");
        default:        return tx ("No se pudo completar. Vuelve a intentarlo.");
    }
}

}
