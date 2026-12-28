#pragma once
// Controles y modelos de bajo. Los usan el motor, los presets, la ventana y las pruebas.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace sb
{
enum Param
{
    // Como se toca
    pBass, pTech, pWhere, pForce, pNail, pBuzz, pGhost, pPop, pMute, pHuman, pNoise,
    // Mano izquierda
    pStrings, pHand, pLegato, pGlide, pRelease, pBend,
    // Cuerdas
    pBright, pSustain, pFoam,
    // Electronica
    pBlend, pTone, pLow, pMid, pMidF, pHigh,
    // Efectos
    pComp, pWah, pWahSens, pWahRes, pDrive, pAmp,
    // General
    pLev, pVol, pTune,
    kParams
};
enum Technique { fingers, mute, slap, kTechniques };
enum { kBasses = 8 };

// n: 0 a 1; x: exponencial; f: decimal; i: entero; c: lista
struct Def { const char* id; const char* name; char kind; float def, lo, hi; const char* text; };
static const Def defs[kParams] =
{
    { "bass",   "Bajo",            'c', 1, 0, 7, "Partido 57|Dos bobinas 62|Activo 76|Filo 64|Violín 63|Moderno 5|Sin trastes|Contrabajo" },
    { "tech",   "Forma de tocar",  'c', 0, 0, 2, "Dedos|Mute|Slap" },
    { "where",  "Dónde tocas",     'n', 0.45f, 0, 1, "" },
    { "force",  "Fuerza de la mano",        'n', 0.55f, 0, 1, "" },
    { "nail",   "Yema / uña",      'n', 0.45f, 0, 1, "" },
    { "buzz",   "Trasteo",         'n', 0.4f, 0, 1, "" },
    { "ghost",  "Fantasmas",       'i', 28, 0, 80, "" },
    { "pop",    "Tirón en slap",   'c', 0, 0, 2, "Cuerdas agudas|Muy fuerte|Nunca" },
    { "mute",   "Apagar",          'n', 0.5f, 0, 1, "" },
    { "human",  "Humano",          'n', 0.4f, 0, 1, "" },
    { "noise",  "Ruido de dedos",  'n', 0.25f, 0, 1, "" },

    { "strs",   "Cuerdas",         'c', 0, 0, 1, "4|5" },
    { "hand",   "Mano en traste",  'i', 3, 0, 12, "" },
    { "legato", "Ligar notas",     'c', 1, 0, 1, "No|Sí" },
    { "glide",  "Deslizar",        'x', 0.01f, 0.01f, 1, "s" },
    { "rel",    "Soltar",          'x', 0.07f, 0.03f, 1.5f, "s" },
    { "bend",   "Palanca",         'i', 2, 0, 12, "st" },

    { "bright", "Viejas / nuevas", 'n', 0.6f, 0, 1, "" },
    { "sus",    "Duración",        'n', 0.5f, 0, 1, "" },
    { "foam",   "Espuma",          'n', 0, 0, 1, "" },

    { "blend",  "Pastillas",       'n', 0.5f, 0, 1, "" },
    { "tone",   "Tono",            'n', 0.8f, 0, 1, "" },
    { "low",    "Graves",          'f', 0, -12, 12, "dB" },
    { "mid",    "Medios",          'f', 0, -12, 12, "dB" },
    { "midf",   "Zona media",      'x', 600, 200, 3000, "Hz" },
    { "high",   "Agudos",          'f', 0, -12, 12, "dB" },

    { "comp",   "Compresor",       'n', 0.3f, 0, 1, "" },
    { "wah",    "Uau",             'n', 0, 0, 1, "" },
    { "wsens",  "Sensible",        'n', 0.5f, 0, 1, "" },
    { "wres",   "Chillido",        'n', 0.5f, 0, 1, "" },
    { "drive",  "Suciedad",        'n', 0, 0, 1, "" },
    { "amp",    "Amplificador",    'n', 0.3f, 0, 1, "" },

    { "lev",    "Nivel",           'f', 0, -24, 24, "dB" },
    { "vol",    "Volumen",         'f', -3, -40, 6, "dB" },
    { "tune",   "Afinación",       'f', 0, -50, 50, "ct" },
};

// Un instrumento. Distancias en centimetros desde el puente.
struct Pickup { float lowStrings, highStrings, coilGap, width; };   // coilGap 0: una sola bobina
struct Body
{
    float scale;
    Pickup near, far;          // hacia el mastil y hacia el puente; iguales = una sola pastilla
    float resonance, q;        // la bobina con su cable: un filtro con pico
    float loss, stiff, sustain;// brillo que se pierde, rigidez y duracion de sus cuerdas
    float height;              // altura de las cuerdas sobre el traste 12, en milimetros
    bool fretless;
    float lowShelf, highShelf; // preamplificador fijo
    float wood[3][3];          // resonancias de la caja: Hz, anchura, cantidad
    const char* help;
};
// Posiciones medidas por usuarios de bassic.de: https://agschaid.github.io/pickup-position-db
static const Body bodies[kBasses] =
{
    { 86.36f, { 14.9f, 12.2f, 0, 2.2f }, { 14.9f, 12.2f, 0, 2.2f }, 3300, 1.25f, 1.15f, 1.f, 1.f, 2.1f, false, 0, 0, {}, "Una pastilla partida: gordo y con pegada. El del soul y el rock." },
    { 86.36f, { 15.5f, 15.5f, 0, 1.7f }, { 6.6f, 6.6f, 0, 1.7f }, 4600, 1.4f, 0.9f, 1.f, 1.f, 1.9f, false, 0, 0, {}, "Dos pastillas que se mezclan: gruñe hacia el puente. Muy de funk." },
    { 86.36f, { 8.6f, 8.6f, 3.2f, 1.6f }, { 8.6f, 8.6f, 3.2f, 1.6f }, 7200, 1.0f, 0.75f, 1.f, 1.05f, 1.8f, false, 3.f, 3.5f, {}, "Pastilla doble y circuito activo: brillante y con golpe. Ideal para slap." },
    { 84.46f, { 20.5f, 20.5f, 0, 1.8f }, { 9.4f, 9.4f, 0, 1.8f }, 5200, 1.5f, 0.7f, 1.1f, 1.1f, 1.7f, false, -1.5f, 1.5f, {}, "Cuerdas metálicas y mucho filo. Se abre paso en la mezcla." },
    { 76.2f, { 14.6f, 14.6f, 1.6f, 1.6f }, { 5.f, 5.f, 1.6f, 1.6f }, 2500, 0.95f, 2.6f, 0.7f, 0.6f, 2.2f, false, 1.5f, 0, { { 95, 2.2f, 0.35f }, { 210, 2.5f, 0.22f }, { 0, 1, 0 } }, "Corto y hueco, con cuerdas lisas: redondo, de los 60." },
    { 88.9f, { 14.f, 14.f, 2.2f, 1.6f }, { 6.2f, 6.2f, 2.2f, 1.6f }, 9500, 0.8f, 0.65f, 0.95f, 1.2f, 1.6f, false, 1.5f, 2.5f, {}, "Escala larga y circuito activo: claro, parejo y moderno." },
    { 86.36f, { 15.5f, 15.5f, 0, 1.7f }, { 6.6f, 6.6f, 0, 1.7f }, 3800, 1.3f, 1.35f, 1.f, 0.9f, 1.5f, true, 0, 0, {}, "La cuerda roza la madera: canta y se desliza sin escalones." },
    { 105.f, { 4.f, 4.f, 0, 3.5f }, { 4.f, 4.f, 0, 3.5f }, 2300, 0.75f, 3.4f, 0.8f, 0.33f, 3.6f, true, 2.f, 0, { { 63, 3.f, 0.55f }, { 108, 3.f, 0.6f }, { 205, 3.5f, 0.4f } }, "Grande y de madera, pellizcado. Aire de jazz y de boogaloo." },
};

// Lee "id valor id valor". Falso si hay un nombre desconocido o un valor fuera de rango.
inline bool readValues (const char* text, float* out)
{
    for (int i = 0; i < kParams; ++i) out[i] = defs[i].def;
    const char* p = text;
    while (*p)
    {
        while (*p == ' ') ++p;
        if (! *p) break;
        const char* start = p;
        while (*p && *p != ' ') ++p;
        int found = -1;
        for (int i = 0; i < kParams; ++i) if (std::strlen (defs[i].id) == (size_t) (p - start) && std::strncmp (defs[i].id, start, (size_t) (p - start)) == 0) found = i;
        char* end = nullptr;
        const float v = std::strtof (p, &end);
        if (found < 0 || end == p || v < defs[found].lo || v > defs[found].hi) return false;
        out[found] = v;
        p = end;
    }
    return true;
}
}
