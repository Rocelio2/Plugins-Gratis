#pragma once
// Controles, guitarras y ritmos de Apolo. Los usan el motor, los presets, la ventana, las pruebas y Olimpo. Sin JUCE.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace ap
{
enum Param
{
    // Que suena y como se toca
    pGuitar, pTech, pPlay, pChord, pTuning,
    pWhere, pForce, pPick, pBuzz, pMute, pHuman, pNoise,
    pStrum, pGate, pSwing,
    // Mano izquierda
    pHand, pLegato, pGlide, pRelease, pBend,
    // Cuerdas y sonido propio de la guitarra
    pBright, pSustain, pBlend, pTone, pBody,
    // Efectos
    pComp, pWah, pDriveT, pDrive, pAmpT, pAmp, pModT, pMod, pEchoT, pEcho, pRoomT, pRoom,
    pLow, pMid, pMidF, pHigh,
    // General
    pLev, pVol, pTune,
    kParams
};
enum Technique { pick, fingers, mute, harmonic, slide, kTechniques };
enum Mode { mNotes, mStrum, mArp, mFunk, mPower, kModesOfPlay };
enum { kGuitars = 14, kElectrics = 8, kTunings = 6 };

// n: 0 a 1; x: exponencial; f: decimal; i: entero; c: lista
struct Def { const char* id; const char* name; char kind; float def, lo, hi; const char* text; };
static const Def defs[kParams] =
{
    { "guitar", "Guitarra",        'c', 1, 0, 13, "Filo country 52|Tres bobinas 54|Doble bobina 59|Semicaja 58|Caja de jazz 48|Surf 62|Doce cuerdas 64|Metal moderna|Folk grande 41|Dedos de los 30|Doce cuerdas folk|Española clásica|Flamenca|Resonadora 28" },
    { "tech",   "Forma de tocar",  'c', 0, 0, 4, "Púa|Dedos|Palm mute|Armónicos|Slide" },
    { "play",   "Ritmo",           'c', 0, 0, 30, "Notas sueltas|"
                                                   "Rasgueo: una vez|Rasgueo: negras|Rasgueo: folk|Rasgueo: pop|Rasgueo: corcheas|Rasgueo: balada|Rasgueo: reggae|Rasgueo: vals|Rasgueo: rumba|Rasgueo: country|"
                                                   "Arpegio: sube y baja|Arpegio: pulgar alterno|Arpegio: balada|Arpegio: vals|Arpegio: trémolo clásico|Arpegio: cascada|Arpegio: pellizcado|Arpegio: rock lento|"
                                                   "Funk: semicorcheas|Funk: disco|Funk: compacto|Funk: con huecos|Funk: rasca y pega|Funk: acordes cortos|"
                                                   "Quintas: una vez|Quintas: corcheas|Quintas: galope|Quintas: punk|Quintas: a saltos|Quintas: metal" },
    { "chord",  "Con una sola tecla", 'c', 0, 0, 6, "Mayor|Menor|Séptima|Menor 7|Mayor 7|Suspendido|Quinta" },
    { "tuning", "Afinación de cuerdas", 'c', 0, 0, 5, "Normal|Re grave|Medio tono abajo|Sol abierto|Re abierto|Re La Re" },

    { "where",  "Dónde tocas",     'n', 0.45f, 0, 1, "" },
    { "force",  "Fuerza de la mano", 'n', 0.5f, 0, 1, "" },
    { "pick",   "Blando / duro",   'n', 0.5f, 0, 1, "" },
    { "buzz",   "Trasteo",         'n', 0.25f, 0, 1, "" },
    { "mute",   "Apagar",          'n', 0.5f, 0, 1, "" },
    { "human",  "Humano",          'n', 0.4f, 0, 1, "" },
    { "noise",  "Ruido de dedos",  'n', 0.35f, 0, 1, "" },

    { "strum",  "Abrir el rasgueo", 'x', 0.028f, 0.004f, 0.25f, "s" },
    { "gate",   "Dejar sonar",     'n', 0.6f, 0, 1, "" },
    { "swing",  "Swing",           'n', 0, 0, 1, "" },

    { "hand",   "Mano en traste",  'i', 0, 0, 12, "" },
    { "legato", "Ligar notas",     'c', 0, 0, 1, "No|Sí" },
    { "glide",  "Deslizar",        'x', 0.01f, 0.01f, 1, "s" },
    { "rel",    "Soltar",          'x', 0.12f, 0.03f, 3, "s" },
    { "bend",   "Rueda de tono",   'i', 2, 0, 12, "st" },

    { "bright", "Viejas / nuevas", 'n', 0.55f, 0, 1, "" },
    { "sus",    "Duración",        'n', 0.5f, 0, 1, "" },
    { "blend",  "Pastillas",       'n', 0.5f, 0, 1, "" },
    { "tone",   "Tono",            'n', 0.85f, 0, 1, "" },
    { "body",   "Caja de madera",  'n', 0.6f, 0, 1, "" },

    { "comp",   "Compresor",       'n', 0, 0, 1, "" },
    { "wah",    "Uau",             'n', 0, 0, 1, "" },
    { "drivet", "Pedal",           'c', 0, 0, 5, "Ninguno|Suave|Claro|Distorsión|Muro de fuzz|Metal" },
    { "drive",  "Ganancia del pedal", 'n', 0.5f, 0, 1, "" },
    { "ampt",   "Amplificador",    'c', 1, 0, 3, "Directo|Limpio|Crujiente|Pesado" },
    { "amp",    "Ganancia del ampli", 'n', 0.4f, 0, 1, "" },
    { "modt",   "Movimiento",      'c', 0, 0, 5, "Ninguno|Chorus|Phaser|Flanger|Vibe|Trémolo" },
    { "mod",    "Cuánto movimiento", 'n', 0.5f, 0, 1, "" },
    { "echot",  "Eco",             'c', 0, 0, 3, "Cinta|Analógico|Corchea con punto|Al revés" },
    { "echo",   "Cuánto eco",      'n', 0, 0, 1, "" },
    { "roomt",  "Espacio",         'c', 0, 0, 1, "Sala|Muelle" },
    { "room",   "Cuánto espacio",  'n', 0.2f, 0, 1, "" },

    { "low",    "Graves",          'f', 0, -12, 12, "dB" },
    { "mid",    "Medios",          'f', 0, -12, 12, "dB" },
    { "midf",   "Zona media",      'x', 800, 200, 4000, "Hz" },
    { "high",   "Agudos",          'f', 0, -12, 12, "dB" },

    { "lev",    "Nivel",           'f', 0, -24, 24, "dB" },
    { "vol",    "Volumen",         'f', -3, -40, 6, "dB" },
    { "tune",   "Afinación",       'f', 0, -50, 50, "ct" },
};

// Cuerdas al aire, de la grave a la aguda
static const int tunings[kTunings][6] = { { 40, 45, 50, 55, 59, 64 }, { 38, 45, 50, 55, 59, 64 }, { 39, 44, 49, 54, 58, 63 }, { 38, 43, 50, 55, 59, 62 }, { 38, 45, 50, 54, 57, 62 }, { 38, 45, 50, 55, 57, 62 } };

// Un ritmo. Cada letra es un paso:
//   D d  rasgueo hacia abajo, fuerte y suave     U u  hacia arriba     x y  cuerdas apagadas, abajo y arriba     -  parar     .  dejar sonar
//   b a  bajo y segundo bajo     1 2 3 4  cuerdas desde la aguda     P  bajo y primera a la vez     Q  bajo y tres agudas     Z  solo las tres agudas
//   R  quinta abierta     m  quinta con la palma
struct Pattern { const char* steps; Mode mode; int perBeat; float ring; };   // ring: pasos que dura cada golpe; 0, hasta el siguiente
static const int kPatterns = 31;
static const Pattern patterns[kPatterns] =
{
    { "", mNotes, 4, 0 },
    { "D", mStrum, 0, 0 }, { "D...D...D...D...", mStrum, 4, 0 }, { "D...D.U...U.D.U.", mStrum, 4, 0 }, { "D..uD.u..uD.D.u.", mStrum, 4, 0 }, { "D.d.D.d.D.d.D.d.", mStrum, 4, 1.7f },
    { "D.......d...d.u.", mStrum, 4, 0 }, { "..D...D...D...Du", mStrum, 4, 1.1f }, { "b...d...d...", mStrum, 4, 0 }, { "D..uD.xuD..uD.xu", mStrum, 4, 0 }, { "b...D.u.a...D.u.", mStrum, 4, 0 },
    { "b.a.3.2.1.2.3.a.", mArp, 4, 0 }, { "P...3.2.a.1.3.2.", mArp, 4, 0 }, { "b.3.2.1.2.1.2.3.", mArp, 4, 0 }, { "b...Z...Z...", mArp, 4, 0 }, { "b111a111b111a111", mArp, 4, 0 },
    { "123a123b123a12ab", mArp, 4, 0 }, { "Q...b...Q...a...", mArp, 4, 0 }, { "b32123", mArp, 3, 0 },
    { "D.xyDxyU.yxUDyxy", mFunk, 4, 0.8f }, { "x.UyD.Uyx.UyD.Uy", mFunk, 4, 0.7f }, { "Dy.uxyDy.yxUxyDu", mFunk, 4, 0.7f }, { "D..U..x.x.DU....", mFunk, 4, 0.8f }, { "xyDyxyUyxyDyxuDy", mFunk, 4, 0.6f }, { "D...x..U.yD.x...", mFunk, 4, 0.9f },
    { "R", mPower, 0, 0 }, { "RmmmRmmmRmmmRmRm", mPower, 2, 0 }, { "Rmm.mmm.mmm.mmR.", mPower, 4, 0 }, { "RRRRRRRR", mPower, 2, 0 }, { "R..R..R.mmR..R..", mPower, 4, 0 }, { "mm.mm.mmR.mm.mRR", mPower, 4, 0 },
};

struct Pickup { float low, high, gap, width; };     // centimetros desde el puente en graves y agudos; gap 0: una sola bobina
struct Body
{
    float scale;                 // cuerda al aire, en centimetros
    int pickups; Pickup coil[3]; // del mastil al puente. Ninguna: suena la caja
    float resonance, q;          // la bobina con su cable: un filtro con pico
    float loss[5];               // lo que pierde cada cuerda por segundo: fijo; lisas, por kHz y por kHz al cuadrado; entorchadas, igual
    float stiff[6];              // rigidez de cada cuerda, en cienmilesimas
    float height;                // cuerdas sobre el traste 12, en milimetros
    int twelve;                  // 1: cuerdas dobles
    float wood[8][3];            // resonancias de la caja: Hz, anchura, cantidad
    float dense, air;            // resonancias pequeñas de la tapa y brillo directo de la cuerda
    const char* help;
};
static const Body bodies[kGuitars] =
{
    { 64.8f, 2, { { 16.2f, 16.2f, 0, 1.6f }, { 4.6f, 3.4f, 0, 1.4f }, {} }, 4700, 2.0f, { 0.36f, 0.42f, 0.04f, 0.45f, 0.35f }, { 16, 12, 4.5f, 11, 4.5f, 1.7f }, 1.6f, 0, {}, 0, 0, "Madera maciza y pastilla pegada al puente: seca, brillante y directa. Country, indie y rock and roll." },
    { 64.8f, 3, { { 16.2f, 16.2f, 0, 1.5f }, { 9.8f, 9.8f, 0, 1.5f }, { 4.6f, 3.5f, 0, 1.5f } }, 5200, 2.3f, { 0.38f, 0.42f, 0.04f, 0.45f, 0.35f }, { 16, 12, 4.5f, 11, 4.5f, 1.7f }, 1.7f, 0, {}, 0, 0, "Tres pastillas finas: campanas, blues y funk. Entre dos pastillas suena hueca y elástica." },
    { 62.8f, 2, { { 14.6f, 14.6f, 1.8f, 1.5f }, { 4.3f, 4.3f, 1.8f, 1.5f }, {} }, 2900, 1.5f, { 0.3f, 0.4f, 0.03f, 0.4f, 0.35f }, { 16, 12, 4.5f, 11, 4.5f, 1.7f }, 1.6f, 0, {}, 0, 0, "Pesada y con pastillas dobles: gorda, cálida y con notas que no se acaban. Rock y blues." },
    { 62.8f, 2, { { 14.6f, 14.6f, 1.8f, 1.5f }, { 4.3f, 4.3f, 1.8f, 1.5f }, {} }, 3300, 1.4f, { 0.5f, 0.45f, 0.04f, 0.5f, 0.4f }, { 16, 12, 4.5f, 11, 4.5f, 1.7f }, 1.7f, 0, { { 128, 4, 0.10f }, { 245, 5, 0.14f }, { 410, 6, 0.08f } }, 0, 0, "Medio hueca: suave y con aire, pero aguanta la distorsión. Blues, soul y rock clásico." },
    { 63.5f, 1, { { 14.2f, 14.2f, 1.8f, 1.6f }, {}, {} }, 2300, 1.0f, { 0.95f, 1.1f, 0.3f, 1.4f, 1.6f }, { 17, 13, 8, 6, 6, 3 }, 2.2f, 0, { { 105, 4, 0.22f }, { 196, 5, 0.24f }, { 330, 6, 0.14f }, { 520, 7, 0.08f } }, 0, 0, "Caja entera y cuerdas lisas: redonda, oscura y con la nota corta. Jazz y bolero." },
    { 64.8f, 2, { { 15.9f, 15.9f, 0, 2.6f }, { 5.2f, 4.2f, 0, 2.6f }, {} }, 4300, 1.7f, { 0.65f, 0.5f, 0.05f, 0.55f, 0.5f }, { 16, 12, 4.5f, 11, 4.5f, 1.7f }, 1.7f, 0, {}, 0, 0, "Clara y con golpe corto. Con muelle y trémolo, playa de los 60; con fuzz, muro de sonido." },
    { 62.8f, 2, { { 15.4f, 15.4f, 0, 1.9f }, { 5.6f, 5.6f, 0, 1.9f }, {} }, 5600, 1.6f, { 0.5f, 0.45f, 0.04f, 0.5f, 0.4f }, { 16, 12, 4.5f, 11, 4.5f, 1.7f }, 1.8f, 1, { { 140, 4, 0.06f }, { 260, 5, 0.08f } }, 0, 0, "Cuerdas dobles que tintinean: folk rock de los 60 y pop de los 80." },
    { 64.8f, 2, { { 15.f, 15.f, 1.8f, 1.4f }, { 4.0f, 4.0f, 1.8f, 1.4f }, {} }, 6500, 1.0f, { 0.28f, 0.38f, 0.03f, 0.38f, 0.32f }, { 16, 12, 4.5f, 11, 4.5f, 1.7f }, 1.4f, 0, {}, 0, 0, "Pastillas activas y cuerdas bajas: apretada, clara y agresiva. Hecha para distorsión." },
    { 64.5f, 0, {}, 0, 1, { 0.5f, 0.7f, 0.15f, 1.5f, 1.5f }, { 14, 9, 5, 13, 6, 2.5f }, 2.0f, 0, { { 98, 9, 0.9f }, { 188, 11, 1.0f }, { 226, 14, 0.55f }, { 345, 14, 0.5f }, { 425, 16, 0.45f }, { 560, 18, 0.5f }, { 720, 20, 0.45f }, { 900, 20, 0.4f } }, 1.0f, 0.8f, "Caja grande y cuerdas de acero: graves llenos y brillo. La de rasguear canciones." },
    { 63.2f, 0, {}, 0, 1, { 0.6f, 0.75f, 0.16f, 1.6f, 1.6f }, { 14, 9, 5, 13, 6, 2.5f }, 1.9f, 0, { { 116, 10, 0.7f }, { 214, 12, 0.95f }, { 262, 14, 0.6f }, { 392, 14, 0.6f }, { 505, 16, 0.55f }, { 640, 18, 0.5f }, { 830, 20, 0.3f }, { 1010, 20, 0.28f } }, 1.0f, 0.8f, "Caja pequeña de acero: medios claros y ataque rápido. Para tocar con los dedos." },
    { 64.5f, 0, {}, 0, 1, { 0.55f, 0.7f, 0.15f, 1.5f, 1.5f }, { 14, 9, 5, 13, 6, 2.5f }, 2.1f, 1, { { 98, 9, 0.8f }, { 192, 11, 0.9f }, { 232, 14, 0.55f }, { 350, 14, 0.5f }, { 440, 16, 0.45f }, { 580, 18, 0.5f }, { 740, 20, 0.45f }, { 930, 20, 0.4f } }, 1.0f, 0.85f, "Doce cuerdas de acero: un coro de brillo. Rasgueos enormes y arpegios que flotan." },
    { 65.f, 0, {}, 0, 1, { 0.8f, 1.4f, 0.14f, 0.5f, 1.4f }, { 3, 3, 3, 20, 13, 7 }, 3.2f, 0, { { 99, 9, 1.0f }, { 196, 11, 1.0f }, { 240, 13, 0.6f }, { 312, 14, 0.5f }, { 410, 15, 0.45f }, { 540, 16, 0.4f }, { 700, 18, 0.35f }, { 880, 18, 0.3f } }, 0.7f, 0.3f, "Cuerdas de nailon: dulce y redonda. Clásica, bossa y boleros." },
    { 65.f, 0, {}, 0, 1, { 1.3f, 1.6f, 0.16f, 0.8f, 1.5f }, { 3, 3, 3, 20, 13, 7 }, 2.4f, 0, { { 104, 8, 0.8f }, { 206, 9, 1.0f }, { 252, 11, 0.7f }, { 335, 12, 0.6f }, { 450, 13, 0.55f }, { 610, 14, 0.5f }, { 790, 16, 0.45f }, { 980, 16, 0.4f } }, 0.9f, 0.45f, "Nailon con cuerdas bajas: seca, rápida y con golpe. Flamenco y rumba." },
    { 63.5f, 0, {}, 0, 1, { 0.7f, 0.8f, 0.16f, 1.6f, 1.6f }, { 14, 9, 5, 13, 6, 2.5f }, 2.6f, 0, { { 128, 8, 0.4f }, { 262, 7, 0.9f }, { 415, 7, 1.1f }, { 590, 7, 1.0f }, { 860, 8, 0.9f }, { 1240, 8, 0.8f }, { 1750, 9, 0.7f }, { 2500, 9, 0.5f } }, 0.6f, 0.35f, "Un cono de metal en vez de tapa: nasal, fuerte y con carácter. Blues con slide." },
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
