#pragma once
#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>
#include <functional>
#include <vector>

#ifndef OLIMPO_TX // tambien esta en Comun/Base.h; el instalador no necesita lo demas
#define OLIMPO_TX
inline juce::String tx (const char* s) { return juce::String::fromUTF8 (s); }
#endif

// Un plugin que Olimpo sabe instalar y usar. Los nuevos llegan por el catalogo de GitHub sin actualizar Olimpo
struct Producto
{
    juce::String id, nombre, antes, codigo, descripcion;
    juce::uint32 color = 0xff80559b; bool efecto = false;
    juce::String version, zip, sha; juce::int64 bytes = 0; // lo publicado; vacio si no se ha podido mirar
    bool propio = false, malo = false; // puesto por el usuario en la carpeta de Olimpo, o ya instalado en su PC; malo: no se pudo abrir
    bool delPc() const { return id.startsWith ("pc:"); }

    static bool nombreBueno (const juce::String& n)
    {
        return n.isNotEmpty() && n.length() < 40 && n == n.trim() && n.containsOnly ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ");
    }
    // Los nombres acaban siendo carpetas: solo letras, numeros y espacios
    bool valido() const
    {
        return id.isNotEmpty() && id.containsOnly ("abcdefghijklmnopqrstuvwxyz0123456789-") && nombreBueno (nombre) && (antes.isEmpty() || nombreBueno (antes))
            && codigo.length() == 8 && codigo.containsOnly ("0123456789abcdef");
    }
};

inline std::vector<Producto> deFabrica()
{
    // "codigo" es el identificador interno del plugin en hexadecimal: distingue los nuestros de otros con el mismo nombre
    return {
        { "polytheist", "Polytheist", "Multi Efecto", "52737631", tx ("34 efectos y una pedalera de guitarra: reverb, delay, EQ, afinador, distorsión, efectos raros y máster."), 0xff3f9c86, true, {}, {}, {}, 0 },
        { "hermes", "Hermes", "", "48657236", tx ("Modulador de voz: tono, formante, velocidad, vocoder, talk box y voces de dios."), 0xffb8862b, true, {}, {}, {}, 0 },
        { "synth-atenea", "Synth Atenea", "Super Synth", "53737934", tx ("Cuatro sintetizadores en uno: mono de los 70, polifónico, cinco voces y FM."), 0xffc9861c, false, {}, {}, {}, 0 },
        { "zeus", "Zeus", "Zeus 8", "5a657538", tx ("Sintetizador inspirado en los polifónicos analógicos de los 80."), 0xff4a6cae, false, {}, {}, {}, 0 },
        { "bajo-hades", "Bajo Hades", "Super Bajo", "426a6f35", tx ("Bajo eléctrico y contrabajo para funk: dedos, mute y slap."), 0xffb23a3a, false, {}, {}, {}, 0 },
        { "apolo", "Apolo", "", "41706f31", tx ("Guitarras eléctricas y acústicas: nota por nota, rasgueo, arpegio, funk y quintas."), 0xffd9a02e, false, {}, {}, {}, 0 },
        { "retro-loki", "Retro Loki", "Super Retro", "52657438", tx ("Instrumentos de videojuego, de los 8 bits a las portátiles de 2004."), 0xff6d9440, false, {}, {}, {}, 0 },
        { "dioniso", "Dioniso", "", "44696f33", tx ("Sampler: trocea voces y canciones, y tócalas con el teclado. Cambia tono, formante y duración."), 0xff80559b, false, {}, {}, {}, 0 },
        { "hefesto", "Hefesto", "", "48656637", tx ("Kicks, cajas, claps, hats y subidas hechos a tu gusto, con secuenciador de pasos."), 0xffc8622e, false, {}, {}, {}, 0 },
    };
}

// 1 si a es mas nueva que b, -1 si es mas vieja, 0 si son iguales
inline int comparar (const juce::String& a, const juce::String& b)
{
    const auto x = juce::StringArray::fromTokens (a, ".", {}), y = juce::StringArray::fromTokens (b, ".", {});
    for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i)
        if (const int d = x[i].getIntValue() - y[i].getIntValue()) return d > 0 ? 1 : -1;
    return 0;
}

inline juce::String huella (const juce::MemoryBlock& datos) { return juce::SHA256 (datos.getData(), datos.getSize()).toHexString(); }

struct Catalogo
{
    std::vector<Producto> plugins = deFabrica(); // los de siempre primero, luego los que anada GitHub
    juce::String olimpo, pagina; bool leido = false;

    static bool deGitHub (const juce::String& u) { return u.startsWith ("https://github.com/"); }
    const Producto* buscar (const juce::String& id) const { for (auto& p : plugins) if (p.id == id) return &p; return nullptr; }

    static Catalogo leer (const juce::String& texto)
    {
        Catalogo c; const auto raiz = juce::JSON::parse (texto);
        if (auto* lista = raiz["plugins"].getArray())
            for (auto& v : *lista)
            {
                Producto p; p.id = v["id"].toString(); p.nombre = v["nombre"].toString(); p.antes = v["antes"].toString(); p.codigo = v["codigo"].toString().toLowerCase();
                p.descripcion = v["descripcion"].toString().substring (0, 200); p.color = (juce::uint32) v["color"].toString().getHexValue32() | 0xff000000u; p.efecto = v["efecto"];
                p.version = v["version"].toString(); p.zip = v["zip"].toString(); p.sha = v["sha256"].toString().toLowerCase(); p.bytes = (juce::int64) v["bytes"];
                if (! p.valido() || ! deGitHub (p.zip) || p.sha.length() != 64 || ! p.sha.containsOnly ("0123456789abcdef") || p.version.isEmpty() || ! p.version.containsOnly ("0123456789.")) continue;
                bool ya = false; for (auto& q : c.plugins) if (q.id == p.id) { ya = true; if (q.codigo == p.codigo) q = p; }
                if (! ya) c.plugins.push_back (p);
                c.leido = true;
            }
        c.olimpo = raiz["olimpo"].toString(); if (deGitHub (raiz["pagina"].toString())) c.pagina = raiz["pagina"].toString();
        return c;
    }
};

namespace red
{
// Con el numero del repositorio, no con su nombre: sigue sirviendo si cambia de nombre o de usuario,
// y nadie puede ocupar el nombre viejo para colar otros archivos
const char* const kCatalogo = "https://api.github.com/repositories/1509299951/contents/Olimpo/catalogo.json";

using Avance = std::function<bool (juce::int64)>; // devuelve false para cancelar

inline bool bajar (const juce::String& url, const juce::String& cabeceras, juce::MemoryBlock& datos, const Avance& avance, juce::int64 maximo)
{
    int estado = 0;
    auto entrada = juce::URL (url).createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
        .withConnectionTimeoutMs (15000).withNumRedirectsToFollow (5).withExtraHeaders (cabeceras).withStatusCode (&estado));
    if (entrada == nullptr || estado != 200) return false;
    datos.reset();
    juce::HeapBlock<char> trozo (65536);
    for (;;)
    {
        const int n = entrada->read (trozo, 65536);
        if (n < 0) return false;
        if (n == 0) return entrada->isExhausted() && datos.getSize() > 0;
        datos.append (trozo, (size_t) n);
        if ((juce::int64) datos.getSize() > maximo || (avance && ! avance ((juce::int64) datos.getSize()))) return false;
    }
}

inline juce::String catalogo (const juce::String& extra = {})
{
    juce::MemoryBlock datos;
    return bajar (kCatalogo, "Accept: application/vnd.github.raw+json" + extra, datos, {}, 1 << 20) ? datos.toString() : juce::String();
}
}
