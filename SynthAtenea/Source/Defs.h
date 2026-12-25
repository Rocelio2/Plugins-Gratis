#pragma once
// Tabla de controles de los cuatro sintes: la usan el motor, la ventana, los presets y las pruebas.
#include <cmath>
#include <cstring>
#include <cstdlib>

namespace ss
{
enum Model { mini, poly, five, fm, kModels };

enum MiniParam
{
    mGlide, mGlideOn, mMix, mWheel, mOscMod, mFiltMod,
    mR1, mW1, mR2, mF2, mW2, mR3, mF3, mW3, mK3,
    mV1, mV2, mV3, mNoise, mPink, mFeed,
    mCut, mRes, mCon, mKey, mA1, mD1, mS1, mA2, mD2, mS2, mRelease, mPrio, mRetrig, mLev, kMini
};
enum PolyParam
{
    jModel, jRate, jDelay, jRange, jLfo, jPwm, jPwmSrc, jPulse, jSaw, jSub, jNoise,
    jHpf, jCut, jRes, jPol, jEnv, jLfoF, jKey, jVca, jA, jD, jS, jR, jChorus,
    jKeys, jVoices, jGlide, jGlideOn, jWheel, jLev, kPoly
};
enum FiveParam
{
    pxEnv, pxOsc, pxFreq, pxPw, pxCut, pRate, pWave, pMix, pWheel, pwA, pwB, pwPw, pwCut,
    pTuneA, pSawA, pPulA, pPwA, pSync, pTuneB, pFineB, pSawB, pTriB, pPulB, pPwB, pLowB, pKeyB,
    pVa, pVb, pNoise, pCut, pRes, pEnv, pKey, pRev, pA1, pD1, pS1, pR1, pA2, pD2, pS2, pR2,
    pKeys, pVoices, pGlide, pGlideOn, pLev, kFive
};
enum FmParam
{
    dAlg, dFb, dSync, dTrans, dRate, dDelay, dPmd, dAmd, dWave, dPms, dWheel,
    dPR1, dPR2, dPR3, dPR4, dPL1, dPL2, dPL3, dPL4, dKeys, dGlide, dGlideOn, dLev, kFmCommon
};
// Controles de cada uno de los seis operadores
enum OpParam { oLvl, oMode, oCoarse, oFine, oDet, oR1, oR2, oR3, oR4, oL1, oL2, oL3, oL4, oVel, oRs, oBp, oLd, oRd, oLc, oRc, oAms, kOp };
enum GlobalParam { gModel, gVol, gTune, gBend, gVar, gSpread, gVel, kGlobal };

static const int kFm = kFmCommon + 6 * kOp, kMost = kFm;

// tipo: n = 0 a 10 del panel, x = exponencial, f = lineal, i = entero, c = opciones, h = corte del filtro,
//       A y D = tiempos medidos en un polifonico japones de 1982, w = velocidad del LFO del FM
struct Def { const char* id; const char* name; char kind; float def, lo, hi; const char* text; };

#define NOSI "No|Sí"
static const Def miniDefs[kMini] =
{
    { "glide", "Tiempo",      'x', 0.08f, 0.005f, 5.f, "s" },
    { "glon",  "Glide",       'c', 0.f, 0, 1, NOSI },
    { "mmix",  "Osc 3 - Ruido", 'n', 0.f, 0, 1, "" },
    { "wheel", "Rueda",       'n', 0.f, 0, 1, "" },
    { "omod",  "Mueve tono",  'c', 1.f, 0, 1, NOSI },
    { "fmod",  "Mueve filtro",'c', 0.f, 0, 1, NOSI },
    { "r1",    "Octava 1",    'c', 3.f, 0, 5, "LO|32'|16'|8'|4'|2'" },
    { "w1",    "Onda 1",      'c', 2.f, 0, 5, "Triángulo|Tiburón|Sierra|Cuadrada|Ancha|Angosta" },
    { "r2",    "Octava 2",    'c', 3.f, 0, 5, "LO|32'|16'|8'|4'|2'" },
    { "f2",    "Afinar 2",    'f', 0.06f, -8, 8, "st" },
    { "w2",    "Onda 2",      'c', 2.f, 0, 5, "Triángulo|Tiburón|Sierra|Cuadrada|Ancha|Angosta" },
    { "r3",    "Octava 3",    'c', 2.f, 0, 5, "LO|32'|16'|8'|4'|2'" },
    { "f3",    "Afinar 3",    'f', -0.05f, -12, 12, "st" },
    { "w3",    "Onda 3",      'c', 2.f, 0, 5, "Triángulo|Rampa|Sierra|Cuadrada|Ancha|Angosta" },
    { "k3",    "Sigue teclas",'c', 1.f, 0, 1, NOSI },
    { "v1",    "Osc 1",       'n', 0.8f, 0, 1, "" },
    { "v2",    "Osc 2",       'n', 0.f, 0, 1, "" },
    { "v3",    "Osc 3",       'n', 0.f, 0, 1, "" },
    { "noise", "Ruido",       'n', 0.f, 0, 1, "" },
    { "pink",  "Color",       'c', 0.f, 0, 1, "Blanco|Rosa" },
    { "feed",  "Retorno",     'n', 0.f, 0, 1, "" },
    { "cut",   "Corte",       'h', 0.6f, 0, 1, "Hz" },
    { "res",   "Énfasis",     'n', 0.f, 0, 1, "" },
    { "con",   "Contorno",    'n', 0.f, 0, 1, "" },
    { "key",   "Teclado",     'c', 0.f, 0, 3, "No|1/3|2/3|Todo" },
    { "a1",    "Ataque",      'x', 0.002f, 0.001f, 10.f, "s" },
    { "d1",    "Decay",       'x', 0.5f, 0.004f, 24.f, "s" },
    { "s1",    "Sostener",    'n', 0.3f, 0, 1, "" },
    { "a2",    "Ataque",      'x', 0.002f, 0.001f, 10.f, "s" },
    { "d2",    "Decay",       'x', 0.3f, 0.004f, 24.f, "s" },
    { "s2",    "Sostener",    'n', 0.8f, 0, 1, "" },
    { "rel",   "Decay suelta",'c', 1.f, 0, 1, NOSI },
    { "prio",  "Manda",       'c', 0.f, 0, 1, "Última|Más grave" },
    { "trig",  "Al ligar",    'c', 0.f, 0, 1, "Sigue|Ataca" },
    { "lev",   "Nivel",       'f', 0.f, -24, 24, "dB" },
};
static const Def polyDefs[kPoly] =
{
    { "model", "Modelo",      'c', 0.f, 0, 1, "1982|1984" },
    { "rate",  "Velocidad",   'x', 5.f, 0.1f, 30.f, "Hz" },
    { "ldel",  "Retardo",     'f', 0.f, 0, 3, "s" },
    { "range", "Octava",      'c', 1.f, 0, 2, "16'|8'|4'" },
    { "dlfo",  "LFO",         'n', 0.f, 0, 1, "" },
    { "pwm",   "PWM",         'n', 0.f, 0, 1, "" },
    { "psrc",  "Lo mueve",    'c', 1.f, 0, 2, "LFO|Manual|ENV" },
    { "pulse", "Pulso",       'c', 0.f, 0, 1, NOSI },
    { "saw",   "Sierra",      'c', 1.f, 0, 1, NOSI },
    { "sub",   "Sub",         'n', 0.f, 0, 1, "" },
    { "noise", "Ruido",       'n', 0.f, 0, 1, "" },
    { "hpf",   "Posición",    'c', 0.f, 0, 3, "0|1|2|3" },
    { "cut",   "Corte",       'h', 0.7f, 0, 1, "Hz" },
    { "res",   "Resonancia",  'n', 0.f, 0, 1, "" },
    { "pol",   "Polaridad",   'c', 0.f, 0, 1, "Normal|Invertida" },
    { "env",   "ENV",         'n', 0.f, 0, 1, "" },
    { "flfo",  "LFO",         'n', 0.f, 0, 1, "" },
    { "key",   "Teclado",     'n', 0.5f, 0, 1, "" },
    { "vca",   "Forma",       'c', 0.f, 0, 1, "ENV|GATE" },
    { "a",     "Ataque",      'A', 0.f, 0, 1, "s" },
    { "d",     "Decay",       'D', 0.4f, 0, 1, "s" },
    { "s",     "Sostener",    'n', 0.7f, 0, 1, "" },
    { "r",     "Soltar",      'D', 0.3f, 0, 1, "s" },
    { "cho",   "Modo",        'c', 1.f, 0, 3, "No|I|II|I + II" },
    { "keys",  "Teclas",      'c', 0.f, 0, 1, "Acordes|Unison" },
    { "voices","Voces",       'c', 0.f, 0, 1, "6|12" },
    { "glide", "Tiempo",      'x', 0.1f, 0.005f, 5.f, "s" },
    { "glon",  "Portamento",  'c', 0.f, 0, 1, NOSI },
    { "wheel", "Rueda",       'n', 0.f, 0, 1, "" },
    { "lev",   "Nivel",       'f', 0.f, -24, 24, "dB" },
};
static const Def fiveDefs[kFive] =
{
    { "xenv",  "Env. filtro", 'n', 0.f, 0, 1, "" },
    { "xosc",  "Osc B",       'n', 0.f, 0, 1, "" },
    { "xfreq", "Tono A",      'c', 0.f, 0, 1, NOSI },
    { "xpw",   "Pulso A",     'c', 0.f, 0, 1, NOSI },
    { "xcut",  "Filtro",      'c', 0.f, 0, 1, NOSI },
    { "rate",  "Velocidad",   'x', 5.f, 0.05f, 30.f, "Hz" },
    { "wave",  "Onda",        'c', 1.f, 0, 2, "Sierra|Triángulo|Cuadrada" },
    { "mmix",  "LFO - Ruido", 'n', 0.f, 0, 1, "" },
    { "wheel", "Rueda",       'n', 0.f, 0, 1, "" },
    { "wa",    "Tono A",      'c', 1.f, 0, 1, NOSI },
    { "wb",    "Tono B",      'c', 1.f, 0, 1, NOSI },
    { "wpw",   "Pulso A y B", 'c', 0.f, 0, 1, NOSI },
    { "wcut",  "Filtro",      'c', 0.f, 0, 1, NOSI },
    { "ta",    "Tono",        'i', 0.f, -24, 36, "st" },
    { "sawa",  "Sierra",      'c', 1.f, 0, 1, NOSI },
    { "pula",  "Pulso",       'c', 0.f, 0, 1, NOSI },
    { "pwa",   "Ancho",       'n', 0.5f, 0, 1, "" },
    { "sync",  "Sync",        'c', 0.f, 0, 1, NOSI },
    { "tb",    "Tono",        'i', 0.f, -24, 36, "st" },
    { "fb",    "Afinar",      'f', 6.f, -50, 50, "ct" },
    { "sawb",  "Sierra",      'c', 1.f, 0, 1, NOSI },
    { "trib",  "Triángulo",   'c', 0.f, 0, 1, NOSI },
    { "pulb",  "Pulso",       'c', 0.f, 0, 1, NOSI },
    { "pwb",   "Ancho",       'n', 0.5f, 0, 1, "" },
    { "lowb",  "Lento",       'c', 0.f, 0, 1, NOSI },
    { "keyb",  "Sigue teclas",'c', 1.f, 0, 1, NOSI },
    { "va",    "Osc A",       'n', 0.8f, 0, 1, "" },
    { "vb",    "Osc B",       'n', 0.8f, 0, 1, "" },
    { "noise", "Ruido",       'n', 0.f, 0, 1, "" },
    { "cut",   "Corte",       'h', 0.6f, 0, 1, "Hz" },
    { "res",   "Resonancia",  'n', 0.f, 0, 1, "" },
    { "env",   "Envolvente",  'n', 0.f, 0, 1, "" },
    { "key",   "Teclado",     'c', 1.f, 0, 2, "No|Medio|Todo" },
    { "rev",   "Versión",     'c', 1.f, 0, 1, "Rev 2|Rev 3" },
    { "a1",    "Ataque",      'x', 0.003f, 0.001f, 10.f, "s" },
    { "d1",    "Decay",       'x', 0.5f, 0.002f, 20.f, "s" },
    { "s1",    "Sostener",    'n', 0.4f, 0, 1, "" },
    { "r1",    "Soltar",      'x', 0.3f, 0.002f, 20.f, "s" },
    { "a2",    "Ataque",      'x', 0.003f, 0.001f, 10.f, "s" },
    { "d2",    "Decay",       'x', 0.5f, 0.002f, 20.f, "s" },
    { "s2",    "Sostener",    'n', 0.8f, 0, 1, "" },
    { "r2",    "Soltar",      'x', 0.3f, 0.002f, 20.f, "s" },
    { "keys",  "Teclas",      'c', 0.f, 0, 1, "Acordes|Unison" },
    { "voices","Voces",       'c', 0.f, 0, 1, "5|10" },
    { "glide", "Tiempo",      'x', 0.1f, 0.005f, 5.f, "s" },
    { "glon",  "Glide",       'c', 0.f, 0, 1, NOSI },
    { "lev",   "Nivel",       'f', 0.f, -24, 24, "dB" },
};
static const Def fmDefs[kFmCommon] =
{
    { "alg",   "Algoritmo",   'i', 5.f, 1, 32, "" },
    { "fb",    "Realimenta",  'i', 0.f, 0, 7, "" },
    { "sync",  "Fase fija",   'c', 1.f, 0, 1, NOSI },
    { "trans", "Transponer",  'i', 0.f, -24, 24, "st" },
    { "rate",  "Velocidad",   'w', 35.f, 0, 99, "Hz" },
    { "ldel",  "Retardo",     'i', 0.f, 0, 99, "" },
    { "pmd",   "Vibrato",     'i', 0.f, 0, 99, "" },
    { "amd",   "Trémolo",     'i', 0.f, 0, 99, "" },
    { "wave",  "Onda",        'c', 0.f, 0, 5, "Triángulo|Baja|Sube|Cuadrada|Seno|Azar" },
    { "pms",   "Sens. tono",  'i', 3.f, 0, 7, "" },
    { "wheel", "Rueda",       'n', 0.f, 0, 1, "" },
    { "pr1",   "Vel. 1",      'i', 99.f, 0, 99, "" }, { "pr2", "Vel. 2", 'i', 99.f, 0, 99, "" }, { "pr3", "Vel. 3", 'i', 99.f, 0, 99, "" }, { "pr4", "Vel. 4", 'i', 99.f, 0, 99, "" },
    { "pl1",   "Tono 1",      'i', 50.f, 0, 99, "" }, { "pl2", "Tono 2", 'i', 50.f, 0, 99, "" }, { "pl3", "Tono 3", 'i', 50.f, 0, 99, "" }, { "pl4", "Tono 4", 'i', 50.f, 0, 99, "" },
    { "keys",  "Teclas",      'c', 0.f, 0, 1, "Acordes|Solo" },
    { "glide", "Tiempo",      'x', 0.08f, 0.005f, 5.f, "s" },
    { "glon",  "Portamento",  'c', 0.f, 0, 1, NOSI },
    { "lev",   "Nivel",       'f', 0.f, -24, 24, "dB" },
};
static const Def opDefs[kOp] =
{
    { "lvl",  "Nivel",       'i', 0.f, 0, 99, "" },
    { "mode", "Frecuencia",  'c', 0.f, 0, 1, "Sigue|Fija" },
    { "crs",  "Múltiplo",    'i', 1.f, 0, 31, "" },
    { "fin",  "Fino",        'i', 0.f, 0, 99, "" },
    { "det",  "Desafinar",   'i', 0.f, -7, 7, "" },
    { "r1",   "Vel. 1",      'i', 99.f, 0, 99, "" }, { "r2", "Vel. 2", 'i', 99.f, 0, 99, "" }, { "r3", "Vel. 3", 'i', 99.f, 0, 99, "" }, { "r4", "Vel. 4", 'i', 99.f, 0, 99, "" },
    { "l1",   "Nivel 1",     'i', 99.f, 0, 99, "" }, { "l2", "Nivel 2", 'i', 99.f, 0, 99, "" }, { "l3", "Nivel 3", 'i', 99.f, 0, 99, "" }, { "l4", "Nivel 4", 'i', 0.f, 0, 99, "" },
    { "vel",  "Fuerza",      'i', 0.f, 0, 7, "" },
    { "rs",   "Agudos rápidos",'i', 0.f, 0, 7, "" },
    { "bp",   "Punto",       'i', 39.f, 0, 99, "" },
    { "ld",   "Izquierda",   'i', 0.f, 0, 99, "" },
    { "rd",   "Derecha",     'i', 0.f, 0, 99, "" },
    { "lc",   "Curva izq.",  'c', 0.f, 0, 3, "-Lin|-Exp|+Exp|+Lin" },
    { "rc",   "Curva der.",  'c', 0.f, 0, 3, "-Lin|-Exp|+Exp|+Lin" },
    { "ams",  "Trémolo",     'i', 0.f, 0, 3, "" },
};
static const Def globalDefs[kGlobal] =
{
    { "synth",  "Sinte",      'c', 0.f, 0, 3, "Mono 70|Poly 82|Cinco 78|FM 83" },
    { "vol",    "Volumen",    'f', -3.f, -40, 6, "dB" },
    { "tune",   "Afinación",  'f', 0.f, -50, 50, "ct" },
    { "bend",   "Palanca",    'i', 2.f, 0, 12, "st" },
    { "var",    "Variación",  'n', 0.35f, 0, 1, "" },
    { "spread", "Estéreo",    'n', 0.25f, 0, 1, "" },
    { "vel",    "Fuerza",     'n', 0.3f, 0, 1, "" },
};
#undef NOSI

static const int kCount[kModels] = { kMini, kPoly, kFive, kFm };
inline const Def& defOf (int model, int i)
{
    switch (model)
    {
        case mini:    return miniDefs[i];
        case poly:    return polyDefs[i];
        case five: return fiveDefs[i];
        default:      return i < kFmCommon ? fmDefs[i] : opDefs[(i - kFmCommon) % kOp];
    }
}
// op: 0 a 5 = operadores 1 a 6
inline int opIndex (int op, int p) { return kFmCommon + op * kOp + p; }

inline float cutoffHz (float x) { return 10.f * std::exp2 (11.f * x); }
// Tiempos segun la posicion del deslizador, medidos en un polifonico japones de 1982
inline float polyAttack (float x) { return 0.001f + (std::exp (5.f * x) - 1.f) / 147.413f * 3.25f; }
inline float polyDecay (float x) { return 0.002f + (std::exp (4.f * x) - 1.f) / 53.598f * x * 17.46f; }
inline float fmLfoHz (float x) { const int r = (int) (x + 0.5f); const float s = r == 0 ? 1.f : (float) ((165 * r) >> 6); return (s < 160.f ? s : s * (11.f + (float) (((int) s - 160) >> 4)) / 11.f) / 15.5f; }

// Lee "id valor id valor" de los controles normales. Devuelve false si hay un nombre desconocido o un valor fuera de rango.
inline bool readValues (int model, const char* text, float* out)
{
    const int n = model == fm ? kFmCommon : kCount[model];
    for (int i = 0; i < kCount[model]; ++i) out[i] = defOf (model, i).def;
    const char* p = text;
    while (p && *p)
    {
        while (*p == ' ') ++p;
        if (! *p) break;
        const char* e = std::strchr (p, ' ');
        if (! e) return false;
        int i = 0;
        for (; i < n; ++i) if (const char* id = defOf (model, i).id; std::strlen (id) == (size_t) (e - p) && std::strncmp (id, p, (size_t) (e - p)) == 0) break;
        char* end = nullptr;
        const float v = std::strtof (e, &end);
        if (i == n || end == e || v < defOf (model, i).lo || v > defOf (model, i).hi) return false;
        out[i] = v; p = end;
    }
    return true;
}
}
