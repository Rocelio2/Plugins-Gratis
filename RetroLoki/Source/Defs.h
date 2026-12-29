#pragma once
// Controles y epocas. Los usan el motor, los presets, la ventana y las pruebas.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace sr
{
enum Param
{
    pEra,
    // Fuente
    pSrc, pDuty, pDutyMove, pWave, pInst, pNoise,
    pLayer, pLayerVol, pDetune,
    // FM
    pAlg, pFb, pR1, pR2, pR3, pR4, pL1, pL2, pL3, pL4, pD1, pD2, pD3, pD4,
    // Trucos de programador
    pArp, pArpHz, pVib, pVibHz, pVibWait, pSweep, pSweepT, pGlide,
    // Volumen y filtro
    pA, pD, pS, pR, pSteps, pCut, pRes, pFenv,
    // Salida de la consola
    pGrain, pColor, pSpeaker, pEcho, pEchoT, pEchoF, pRoom, pWide,
    // General
    pKeys, pVel, pBend, pLev, pVol, pTune, pWear,
    kParams
};
enum Source { srcPulse, srcWave, srcNoise, srcFm, srcInst, srcDrums };
enum { kEras = 8, kWaves = 10, kInsts = 18 };

// n: 0 a 1; x: exponencial; f: decimal; i: entero; c: lista
struct Def { const char* id; const char* name; char kind; float def, lo, hi; const char* text; };
static const Def defs[kParams] =
{
    { "era",   "Época",          'c', 1, 0, 7, "Ordenador 82|Consola 83|Portátil 89|FM 88|16 bits 90|CD 95|Portátil 01|Doble 04" },
    { "src",   "Fuente",         'c', 0, 0, 5, "Pulso|Onda|Ruido|FM|Muestra|Batería" },
    { "duty",  "Ancho",          'n', 0.5f, 0.05f, 0.95f, "" },
    { "dmove", "Movimiento",     'c', 0, 0, 3, "Quieto|Golpe fino|Rueda|Ondula" },
    { "wave",  "Onda",           'c', 0, 0, 9, "Escalera|Sierra|Seno 4 bits|Órgano|Bajo redondo|Metálica|Nasal|Campana|Hueca|Voz" },
    { "inst",  "Instrumento",    'c', 0, 0, 17, "Trompeta|Metales|Cuerdas|Pizzicato|Piano|P. eléctrico|Flauta|Ocarina|Coro|Bajo|Bajo slap|Arpa|Marimba|Caja música|Guitarra|Órgano|Acordeón|Timbal" },
    { "noise", "Tipo de ruido",  'c', 0, 0, 1, "Soplo|Metálico" },
    { "layer", "Segundo canal",  'c', 0, 0, 5, "No|Igual|Octava abajo|Octava arriba|Quinta|Eco" },
    { "lvol",  "Vol. segundo",   'n', 0.5f, 0, 1, "" },
    { "det",   "Desafinar",      'f', 6, 0, 50, "ct" },

    { "alg",   "Algoritmo",      'i', 1, 1, 8, "" },
    { "fb",    "Realimenta",     'n', 0.3f, 0, 1, "" },
    { "r1",    "Múltiplo 1",     'i', 1, 0, 15, "" }, { "r2", "Múltiplo 2", 'i', 1, 0, 15, "" }, { "r3", "Múltiplo 3", 'i', 1, 0, 15, "" }, { "r4", "Múltiplo 4", 'i', 1, 0, 15, "" },
    { "l1",    "Nivel 1",        'n', 0.5f, 0, 1, "" }, { "l2", "Nivel 2", 'n', 0.5f, 0, 1, "" }, { "l3", "Nivel 3", 'n', 0.5f, 0, 1, "" }, { "l4", "Nivel 4", 'n', 1, 0, 1, "" },
    { "d1",    "Caída 1",        'n', 0.6f, 0, 1, "" }, { "d2", "Caída 2", 'n', 0.6f, 0, 1, "" }, { "d3", "Caída 3", 'n', 0.6f, 0, 1, "" }, { "d4", "Caída 4", 'n', 1, 0, 1, "" },

    { "arp",   "Arpegio",        'c', 0, 0, 6, "No|Mayor|Menor|Octava|Cuarta|Séptima|Quinta" },
    { "arphz", "Vel. arpegio",   'x', 30, 4, 60, "Hz" },
    { "vib",   "Vibrato",        'f', 0, 0, 2, "st" },
    { "vibhz", "Vel. vibrato",   'x', 6, 1, 20, "Hz" },
    { "vibw",  "Espera",         'x', 0.25f, 0.01f, 2, "s" },
    { "sweep", "Barrido",        'f', 0, -36, 36, "st" },
    { "swt",   "Tiempo barrido", 'x', 0.06f, 0.01f, 2, "s" },
    { "glide", "Deslizar",       'x', 0.01f, 0.01f, 1, "s" },

    { "a",     "Ataque",         'x', 0.002f, 0.002f, 3, "s" },
    { "d",     "Caída",          'x', 0.4f, 0.01f, 8, "s" },
    { "s",     "Sostén",         'n', 0.7f, 0, 1, "" },
    { "r",     "Soltar",         'x', 0.05f, 0.005f, 4, "s" },
    { "steps", "Volumen",        'c', 0, 0, 1, "Suave|16 pasos" },
    { "cut",   "Filtro",         'x', 18000, 60, 18000, "Hz" },
    { "res",   "Resonancia",     'n', 0, 0, 1, "" },
    { "fenv",  "Env. filtro",    'f', 0, -6, 6, "oct" },

    { "grain", "Rejilla",        'n', 0.25f, 0, 1, "" },
    { "color", "Color consola",  'n', 1, 0, 1, "" },
    { "spk",   "Se oye por",     'c', 0, 0, 2, "Cable|Altavocito|Tele vieja" },
    { "echo",  "Eco",            'n', 0, 0, 1, "" },
    { "echot", "Tiempo eco",     'x', 0.16f, 0.016f, 0.6f, "s" },
    { "echof", "Repetir",        'n', 0.4f, 0, 0.9f, "" },
    { "room",  "Sala",           'n', 0, 0, 1, "" },
    { "wide",  "Estéreo",        'n', 0.3f, 0, 1, "" },

    { "keys",  "Teclas",         'c', 0, 0, 2, "Acordes|Solo|Acorde a arpegio" },
    { "vel",   "Fuerza",         'n', 0.5f, 0, 1, "" },
    { "bend",  "Palanca",        'i', 2, 0, 24, "st" },
    { "lev",   "Nivel",          'f', 0, -24, 24, "dB" },
    { "vol",   "Volumen",        'f', -3, -40, 6, "dB" },
    { "tune",  "Afinación",      'f', 0, -50, 50, "ct" },
    { "wear",  "Desgaste",       'n', 0.3f, 0, 1, "" },
};

// Lo que cada aparato le hacia al sonido: frecuencia de muestreo, bits, graves y agudos que deja pasar
struct Era { float rate, bits, lowCut, highCut; const char* help; };
static const Era eras[kEras] =
{
    { 0,     0,  25,  9000,  "Ordenadores domésticos: tres voces, ondas que se mueven y un filtro analógico." },
    { 0,     0,  60,  13000, "Consolas de cartucho: dos pulsos, un bajo en escalera y un canal de ruido." },
    { 0,     0,  35,  12000, "La portátil gris: dos pulsos, una onda dibujada a mano de 32 puntos y ruido." },
    { 53267, 9,  20,  7500,  "Consolas de 16 bits con FM: metales ásperos, bajos con chasquido y campanas." },
    { 32000, 15, 20,  8500,  "Consolas de 16 bits con muestras: sonidos redondos y su eco característico." },
    { 44100, 16, 20,  13000, "Consolas de CD y 3D: muestras más largas dentro de una sala." },
    { 13379, 8,  40,  6200,  "La portátil de 32 bits: metales y cuerdas de 8 bits, con su grano." },
    { 32768, 10, 40,  11500, "La portátil de dos pantallas: orquestas pequeñas junto a pulsos de los de antes." },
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
        const size_t n = (size_t) (p - start);
        int found = -1;
        for (int i = 0; i < kParams; ++i) if (std::strlen (defs[i].id) == n && std::strncmp (defs[i].id, start, n) == 0) found = i;
        char* end = nullptr;
        const float v = std::strtof (p, &end);
        if (found < 0 || end == p || v < defs[found].lo || v > defs[found].hi) return false;
        out[found] = v;
        p = end;
    }
    return true;
}
}
