#pragma once
// Tabla de controles: la usan el motor, la ventana, los presets y las pruebas.
#include <cmath>
#include <cstring>
#include <cstdlib>

namespace zeus
{
enum LayerParam
{
    lRate, lDelay, lWave, mLfo, mEnv, mDest, pWidth, pMode,
    xMod, range1, wave1, sync2, low2, range2, fine2, wave2, oscMix,
    hpCut, cutoff, reso, slope, fEnv, fSel, fLfo, fKey, level, aLfo,
    att1, dec1, sus1, rel1, key1, pol1, att2, dec2, sus2, rel2, key2, assign, kLayer
};
enum GlobalParam
{
    keyMode, splitAt, balance, tune, volume, glide, glideMode, bendVco, bend1, bend2, bendVcf,
    wheelVco, wheelVcf, arpOn, arpMode, arpRange, arpRate, arpSync, hold, voices, spread, variation, velocity, kGlobal
};

// tipo: n = 0 a 10 del panel, x = exponencial, f = lineal, i = entero, c = opciones, h = corte del filtro, l = corte de graves
struct Def { const char* id; const char* name; char kind; float def, lo, hi; const char* text; };

static const Def layerDefs[kLayer] =
{
    { "lrate", "Velocidad",   'x', 5.f, 0.05f, 40.f, "Hz" },
    { "ldel",  "Retardo",     'f', 0.f, 0.f, 4.f, "s" },
    { "lwav",  "Onda",        'c', 0.f, 0, 3, "Triángulo|Sierra|Cuadrada|Azar" },
    { "mlfo",  "LFO",         'n', 0.f, 0, 1, "" },
    { "menv",  "ENV-1",       'n', 0.f, 0, 1, "" },
    { "mdst",  "Destino",     'c', 1.f, 0, 2, "VCO-1|Los dos|VCO-2" },
    { "pw",    "Ancho pulso", 'n', 0.f, 0, 1, "" },
    { "pwm",   "Lo mueve",    'c', 1.f, 0, 2, "LFO|Manual|ENV-1" },
    { "xmod",  "Mod. cruzada",'n', 0.f, 0, 1, "" },
    { "rng1",  "Octava",      'c', 1.f, 0, 3, "16'|8'|4'|2'" },
    { "wav1",  "Onda",        'c', 1.f, 0, 3, "Triángulo|Sierra|Pulso|Cuadrada" },
    { "sync",  "Sync",        'c', 0.f, 0, 1, "No|Sí" },
    { "low2",  "Modo",        'c', 0.f, 0, 1, "Normal|Lento" },
    { "rng2",  "Tono",        'i', 0.f, -12, 24, "st" },
    { "fine2", "Afinar",      'f', 4.f, -50, 50, "ct" },
    { "wav2",  "Onda",        'c', 1.f, 0, 3, "Seno|Sierra|Pulso|Ruido" },
    { "mix",   "VCO 1 - 2",   'n', 0.5f, 0, 1, "" },
    { "hpf",   "Corte",       'l', 0.f, 0, 1, "Hz" },
    { "cut",   "Corte",       'h', 0.75f, 0, 1, "Hz" },
    { "res",   "Resonancia",  'n', 0.f, 0, 1, "" },
    { "slope", "Pendiente",   'c', 0.f, 0, 1, "24 dB|12 dB" },
    { "fenv",  "Envolvente",  'n', 0.f, 0, 1, "" },
    { "fsel",  "Cuál",        'c', 0.f, 0, 1, "ENV-1|ENV-2" },
    { "flfo",  "LFO",         'n', 0.f, 0, 1, "" },
    { "fkey",  "Teclado",     'f', 50.f, 0, 120, "%" },
    { "lev",   "Nivel",       'n', 0.8f, 0, 1, "" },
    { "vlfo",  "LFO",         'c', 0.f, 0, 3, "0|1|2|3" },
    { "a1",    "Ataque",      'x', 0.003f, 0.001f, 5.f, "s" },
    { "d1",    "Decay",       'x', 0.5f, 0.001f, 10.f, "s" },
    { "s1",    "Sostener",    'n', 0.5f, 0, 1, "" },
    { "r1",    "Soltar",      'x', 0.3f, 0.001f, 10.f, "s" },
    { "k1",    "Teclado",     'c', 0.f, 0, 1, "No|Sí" },
    { "pol1",  "Polaridad",   'c', 0.f, 0, 1, "Normal|Invertida" },
    { "a2",    "Ataque",      'x', 0.003f, 0.001f, 5.f, "s" },
    { "d2",    "Decay",       'x', 0.5f, 0.001f, 10.f, "s" },
    { "s2",    "Sostener",    'n', 0.8f, 0, 1, "" },
    { "r2",    "Soltar",      'x', 0.3f, 0.001f, 10.f, "s" },
    { "k2",    "Teclado",     'c', 0.f, 0, 1, "No|Sí" },
    { "asg",   "Teclas",      'c', 2.f, 0, 3, "Solo|Unison|Poly 1|Poly 2" },
};
static const Def globalDefs[kGlobal] =
{
    { "keymode", "Capas",      'c', 0.f, 0, 2, "Entero|Dual|Split" },
    { "split",   "División",   'i', 60.f, 36, 96, "nota" },
    { "bal",     "Balance I-S",'n', 0.5f, 0, 1, "" },
    { "tune",    "Afinación",  'f', 0.f, -50, 50, "ct" },
    { "vol",     "Volumen",    'f', -3.f, -40, 6, "dB" },
    { "ptime",   "Tiempo",     'x', 0.1f, 0.01f, 5.f, "s" },
    { "pmode",   "Portamento", 'c', 0.f, 0, 2, "No|Sí|Solo sup." },
    { "bvco",    "Tono",       'f', 2.f, 0, 12, "st" },
    { "b1",      "VCO-1",      'c', 1.f, 0, 1, "No|Sí" },
    { "b2",      "VCO-2",      'c', 1.f, 0, 1, "No|Sí" },
    { "bvcf",    "Filtro",     'n', 0.f, 0, 1, "" },
    { "wvco",    "Tono",       'n', 0.3f, 0, 1, "" },
    { "wvcf",    "Filtro",     'n', 0.f, 0, 1, "" },
    { "arp",     "Arpegio",    'c', 0.f, 0, 1, "No|Sí" },
    { "amode",   "Sentido",    'c', 0.f, 0, 3, "Sube|Baja|Sube y baja|Azar" },
    { "arng",    "Octavas",    'c', 0.f, 0, 3, "1|2|3|4" },
    { "arate",   "Velocidad",  'x', 8.f, 1.f, 20.f, "Hz" },
    { "async",   "Al tempo",   'c', 0.f, 0, 5, "Libre|1/4|1/8|1/8 T|1/16|1/16 T" },
    { "hold",    "Hold",       'c', 0.f, 0, 1, "No|Sí" },
    { "voices",  "Voces",      'c', 0.f, 0, 1, "8|16" },
    { "spread",  "Estéreo",    'n', 0.3f, 0, 1, "" },
    { "var",     "Variación",  'n', 0.4f, 0, 1, "" },
    { "vel",     "Fuerza",     'n', 0.f, 0, 1, "" },
};

inline float cutoffHz (float x) { return 10.f * std::exp2 (11.f * x); }
inline float hpHz (float x) { return 10.f * std::exp2 (9.3f * x); }

template <int N> inline int findDef (const Def (&defs)[N], const char* id, size_t len)
{
    for (int i = 0; i < N; ++i) if (std::strlen (defs[i].id) == len && std::strncmp (defs[i].id, id, len) == 0) return i;
    return -1;
}
// Lee "id valor id valor". Devuelve false si hay un nombre desconocido o un valor fuera de rango.
template <int N> inline bool readValues (const Def (&defs)[N], const char* text, float* out)
{
    for (int i = 0; i < N; ++i) out[i] = defs[i].def;
    const char* p = text;
    while (p && *p)
    {
        while (*p == ' ') ++p;
        if (! *p) break;
        const char* e = std::strchr (p, ' ');
        if (! e) return false;
        const int i = findDef (defs, p, (size_t) (e - p));
        char* end = nullptr;
        const float v = std::strtof (e, &end);
        if (i < 0 || end == e || v < defs[i].lo || v > defs[i].hi) return false;
        out[i] = v; p = end;
    }
    return true;
}
}
