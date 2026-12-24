#pragma once
// Sonidos propios, inspirados en los usos mas recordados de cada sinte. No copian los bancos originales.
#include "Defs.h"

namespace ss
{
// Un operador del FM: nivel, fija, multiplo, fino, desafinar, R1-R4, L1-L4, fuerza, agudos rapidos, punto, izq, der, curvas, tremolo
struct OpSet { int v[kOp]; };
struct Preset { const char* family; const char* name; const char* text; float level; };
struct FmPreset { const char* family; const char* name; const char* text; float level; OpSet op[6]; };

static const Preset miniPresets[] =
{
    { "Bajos", "Bajo funk con uau",      "r1 2 w1 2 v1 0.8 r2 2 w2 2 f2 0.09 v2 0.75 r3 1 w3 3 f3 -0.07 v3 0.6 cut 0.24 res 0.42 con 0.78 key 1 a1 0.035 d1 0.45 s1 0.12 a2 0.002 d2 0.12 s2 0.95", 6.3f },
    { "Bajos", "Bajo funk al rojo",      "r1 2 w1 2 v1 1 r2 2 w2 3 f2 -0.08 v2 0.9 r3 1 w3 2 f3 0.05 v3 0.9 feed 0.45 cut 0.27 res 0.35 con 0.7 key 1 a1 0.012 d1 0.28 s1 0.18 d2 0.1 s2 0.95", 3.1f },
    { "Bajos", "Bajo de terror 82",      "r1 2 w1 2 v1 0.8 r2 2 w2 2 f2 0.11 v2 0.8 cut 0.33 res 0.22 con 0.5 key 1 a1 0.004 d1 0.38 s1 0.2 d2 0.5 s2 0.6 rel 1", 9.6f },
    { "Bajos", "Bajo redondo",           "r1 2 w1 0 v1 0.9 r2 2 w2 2 f2 0.04 v2 0.35 cut 0.42 res 0.05 con 0.2 d1 0.3 s1 0.3 d2 0.15 s2 0.9", 6.1f },
    { "Bajos", "Pedal gigante",          "r1 1 w1 2 v1 0.85 r2 2 w2 2 f2 0.07 v2 0.8 cut 0.36 res 0.1 con 0.35 a1 0.01 d1 1.2 s1 0.4 a2 0.006 d2 0.7 s2 0.95", 4.4f },
    { "Bajos", "Bajo de goma",           "r1 2 w1 3 v1 0.8 r2 3 w2 2 f2 0.05 v2 0.35 cut 0.25 res 0.55 con 0.62 key 1 a1 0.002 d1 0.16 s1 0.05 d2 0.35 s2 0.4", 9.6f },
    { "Bajos", "Bajo disco en octavas",  "r1 2 w1 2 v1 0.8 r2 3 w2 3 f2 0.04 v2 0.5 cut 0.34 res 0.3 con 0.55 key 1 d1 0.18 s1 0.1 d2 0.22 s2 0.55", 7.4f },
    { "Bajos", "Bajo del oeste",         "r1 2 w1 3 v1 0.8 r2 1 w2 3 f2 0.03 v2 0.7 cut 0.38 res 0.12 con 0.3 a1 0.003 d1 0.25 s1 0.25 d2 0.1 s2 0.95 glon 1 glide 0.05", 4.8f },
    { "Bajos", "Bajo electro",           "r1 2 w1 4 v1 0.85 r2 2 w2 2 f2 0.12 v2 0.7 cut 0.4 res 0.45 con 0.45 d1 0.12 s1 0.08 d2 0.25 s2 0.5", 9.6f },
    { "Bajos", "Bajo que canta",         "r1 2 w1 2 v1 0.9 cut 0.3 res 0.72 con 0.6 key 2 a1 0.06 d1 0.5 s1 0.3 d2 0.1 s2 1 glon 1 glide 0.06", 5.6f },
    { "Bajos", "Sub limpio",             "r1 2 w1 0 v1 1 cut 0.5 con 0.1 d1 0.2 s1 0.2 d2 0.12 s2 1", 5.4f },
    { "Bajos", "Ladrillo",               "r1 1 w1 3 v1 1 r2 2 w2 2 f2 0.1 v2 1 r3 2 w3 2 f3 -0.1 v3 1 feed 0.75 cut 0.42 res 0.15 con 0.3 d1 0.3 s1 0.5 d2 0.1 s2 1", -3.0f },
    { "Solos", "Silbido del oeste",      "r1 4 w1 2 v1 0.6 r2 4 w2 0 f2 0.02 v2 0.6 cut 0.62 res 0.1 con 0.1 key 2 a2 0.02 d2 0.12 s2 1 glon 1 glide 0.14 r3 0 k3 0 w3 0 f3 -1.8 wheel 0.25", 1.1f },
    { "Solos", "Solo sinfónico",         "r1 3 w1 3 v1 0.8 r2 3 w2 3 f2 0.07 v2 0.75 r3 2 w3 3 f3 -0.06 v3 0.5 cut 0.6 res 0.08 con 0.3 key 2 a1 0.05 d1 1.2 s1 0.6 a2 0.01 d2 0.5 s2 0.95 glon 1 glide 0.35", -5.1f },
    { "Solos", "Solo de fusión",         "r1 3 w1 2 v1 0.8 r2 3 w2 3 f2 0.05 v2 0.6 cut 0.45 res 0.35 con 0.5 key 2 a1 0.01 d1 0.5 s1 0.45 d2 0.12 s2 1 glon 1 glide 0.045", 0 },
    { "Solos", "Solo en quintas",        "r1 3 w1 2 v1 0.75 r2 3 w2 2 f2 7 v2 0.7 r3 2 w3 2 f3 0.05 v3 0.55 cut 0.5 res 0.15 con 0.45 key 2 a1 0.005 d1 0.7 s1 0.5 d2 0.25 s2 0.95 glon 1 glide 0.05", 1.7f },
    { "Solos", "Autopista",              "r1 3 w1 4 v1 0.7 r2 3 w2 1 f2 0.08 v2 0.7 cut 0.52 res 0.25 con 0.3 key 2 a1 0.08 d1 0.9 s1 0.4 a2 0.03 d2 0.4 s2 0.9 glon 1 glide 0.08", 1.7f },
    { "Solos", "Flauta mágica",          "r1 3 w1 0 v1 0.85 noise 0.05 pink 1 cut 0.58 con 0.1 key 2 a1 0.05 d1 0.3 s1 0.5 a2 0.05 d2 0.15 s2 0.9 r3 0 k3 0 w3 0 f3 -2.4 wheel 0.2", 3.4f },
    { "Solos", "Trompeta de sinte",      "r1 3 w1 2 v1 0.85 cut 0.36 res 0.1 con 0.55 key 2 a1 0.06 d1 0.4 s1 0.6 a2 0.025 d2 0.12 s2 0.9", 6.3f },
    { "Solos", "Guitarra de circuitos",  "r1 3 w1 2 v1 1 r2 3 w2 3 f2 0.06 v2 1 feed 1 cut 0.62 res 0.3 con 0.2 key 2 d1 0.6 s1 0.5 d2 0.2 s2 1 glon 1 glide 0.03", -8.7f },
    { "Solos", "Metal de una voz",       "r1 3 w1 2 v1 0.8 r2 3 w2 2 f2 0.1 v2 0.8 r3 2 w3 2 f3 -0.08 v3 0.7 cut 0.3 res 0.1 con 0.65 key 1 a1 0.05 d1 0.6 s1 0.5 a2 0.015 d2 0.2 s2 0.95", 0.9f },
    { "Efectos", "Viento",               "v1 0 noise 0.9 pink 1 cut 0.52 res 0.8 a1 2 d1 4 s1 0.4 con 0.35 a2 1.2 d2 2 s2 0.9 r3 0 k3 0 w3 0 f3 -12 omod 0 fmod 1 wheel 0.45", 2.9f },
    { "Efectos", "Sirena",               "r1 3 w1 0 v1 0.9 cut 0.7 r3 0 k3 0 w3 0 f3 -8 omod 1 wheel 1 a2 0.05 d2 0.3 s2 1", 1.0f },
    { "Efectos", "Bombo de sinte",       "r1 1 w1 0 v1 0.7 cut 0.12 res 0.98 con 0.95 a1 0.001 d1 0.09 s1 0 a2 0.001 d2 0.45 s2 0", 18.1f },
    { "Efectos", "Tom espacial",         "r1 2 w1 0 v1 0.7 noise 0.25 cut 0.3 res 0.9 con 0.6 key 3 a1 0.001 d1 0.2 s1 0 d2 0.5 s2 0", 11.1f },
};
static const Preset junoPresets[] =
{
    { "Colchones", "Colchón clásico",    "saw 1 pulse 1 pwm 0.55 psrc 0 rate 0.6 sub 0.3 cut 0.56 res 0.08 env 0.12 a 0.55 d 0.6 s 0.8 r 0.6 cho 1", -6.8f },
    { "Colchones", "Cuerdas ochenteras", "saw 1 cut 0.76 hpf 1 res 0 env 0.03 key 0.4 a 0.45 d 0.5 s 0.9 r 0.52 cho 2", 0 },
    { "Colchones", "Cuerdas cálidas",    "saw 1 sub 0.35 cut 0.6 env 0.08 a 0.5 d 0.6 s 0.85 r 0.58 cho 1", 0 },
    { "Colchones", "Niebla",             "saw 0 pulse 1 pwm 0.8 psrc 0 rate 0.35 sub 0.6 noise 0.06 cut 0.47 res 0.25 flfo 0.25 a 0.7 d 0.7 s 0.8 r 0.72 cho 2", -1.3f },
    { "Colchones", "Amanecer",           "saw 1 pulse 1 pwm 0.4 psrc 0 rate 0.8 cut 0.4 res 0.3 env 0.32 a 0.85 d 0.75 s 0.5 r 0.7 cho 1 voices 1", -5.9f },
    { "Teclas",    "Solo nórdico 85",    "saw 0 pulse 1 pwm 0.35 psrc 1 sub 0.45 cut 0.5 res 0.15 env 0.33 a 0 d 0.44 s 0.25 r 0.3 cho 1", 2.3f },
    { "Teclas",    "Punteo brillante",   "saw 1 pulse 1 pwm 0.3 psrc 1 cut 0.42 res 0.25 env 0.42 key 0.6 a 0 d 0.38 s 0.05 r 0.38 cho 2", 1.4f },
    { "Teclas",    "Acordes de house",   "saw 1 pulse 1 pwm 0.5 psrc 1 sub 0.2 cut 0.5 res 0.12 env 0.28 a 0 d 0.33 s 0.3 r 0.25 cho 1", 1.5f },
    { "Teclas",    "Teclas de cristal",  "saw 0 pulse 1 pwm 0.75 psrc 1 range 2 cut 0.6 res 0.3 env 0.2 key 0.8 a 0 d 0.5 s 0 r 0.5 cho 2 hpf 1", 3.5f },
    { "Teclas",    "Órgano con giro",    "saw 0 pulse 1 pwm 0 psrc 1 sub 0.8 cut 0.62 res 0.05 key 0.6 a 0.02 d 0.3 s 1 r 0.1 cho 3", -4.2f },
    { "Teclas",    "Clavi eléctrico",    "saw 0 pulse 1 pwm 0.8 psrc 1 cut 0.55 res 0.35 env 0.25 a 0 d 0.4 s 0.1 r 0.12 hpf 1 cho 0", 7.2f },
    { "Metales",   "Metal amable",       "saw 1 cut 0.36 res 0.08 env 0.4 a 0.22 d 0.45 s 0.6 r 0.3 cho 1", 5.0f },
    { "Metales",   "Metal de estadio",   "saw 1 pulse 1 pwm 0.4 psrc 0 rate 1.2 cut 0.46 res 0.05 env 0.34 a 0.12 d 0.45 s 0.7 r 0.32 cho 2 voices 1", -5.7f },
    { "Bajos",     "Bajo 106",           "model 1 range 0 saw 1 sub 0.7 hpf 0 cut 0.36 res 0.25 env 0.3 a 0 d 0.33 s 0.2 r 0.15 cho 0", 10.5f },
    { "Bajos",     "Bajo funk de goma",  "model 1 range 0 pulse 1 saw 0 pwm 0.3 psrc 1 sub 0.8 hpf 0 cut 0.3 res 0.45 env 0.36 a 0 d 0.27 s 0.1 r 0.12 cho 0", 9.9f },
    { "Bajos",     "Bajo con sub",       "range 0 saw 1 sub 1 cut 0.4 res 0.1 env 0.18 a 0 d 0.4 s 0.6 r 0.15 cho 0", 8.0f },
    { "Bajos",     "Bajo ácido",         "range 0 saw 1 cut 0.32 res 0.85 env 0.34 a 0 d 0.27 s 0 r 0.1 cho 0 keys 1 glon 1 glide 0.05", 16.0f },
    { "Bajos",     "Bajo ancho",         "range 0 saw 1 sub 0.6 cut 0.45 res 0.15 env 0.2 a 0 d 0.4 s 0.5 r 0.2 cho 1", 9.2f },
    { "Solos",     "Solo con PWM",       "pulse 1 saw 0 pwm 0.7 psrc 0 rate 4.5 cut 0.7 res 0.1 dlfo 0.12 ldel 0.6 a 0.03 d 0.4 s 0.9 r 0.25 cho 1", 1.2f },
    { "Solos",     "Unison de neón",     "saw 1 pulse 1 pwm 0.4 psrc 0 rate 0.7 keys 1 cut 0.66 res 0.15 env 0.1 a 0 d 0.5 s 0.8 r 0.3 glon 1 glide 0.09 cho 2", -5.1f },
    { "Solos",     "Flautín",            "pulse 1 saw 0 pwm 0 psrc 1 range 2 cut 0.48 res 0.2 key 1 noise 0.05 dlfo 0.13 ldel 0.5 rate 5.5 a 0.12 d 0.3 s 0.9 r 0.22 cho 1", 14.1f },
    { "Efectos",   "Barrido lento",      "saw 1 pulse 1 pwm 0.5 psrc 0 rate 0.2 cut 0.42 res 0.7 flfo 0.75 a 0.6 d 0.7 s 1 r 0.7 cho 2", -10.1f },
    { "Efectos",   "Lluvia de láser",    "saw 1 cut 0.3 res 0.9 env 0.6 a 0 d 0.35 s 0 r 0.35 key 1 cho 3", 5.1f },
    { "Efectos",   "Oleaje",             "saw 0 noise 0.9 cut 0.45 res 0.3 flfo 0.7 rate 0.15 a 0.7 d 0.7 s 1 r 0.75 cho 2", 15.6f },
};
static const Preset prophetPresets[] =
{
    { "Metales",   "Metal del profeta",  "ta 0 tb 0 fb 7 cut 0.36 res 0.1 env 0.4 key 1 a1 0.05 d1 0.7 s1 0.5 r1 0.3 a2 0.02 d2 0.5 s2 0.9 r2 0.3", 1.0f },
    { "Metales",   "Metal en octavas",   "ta -12 tb 0 fb 6 cut 0.4 res 0.08 env 0.36 a1 0.03 d1 0.6 s1 0.5 r1 0.35 a2 0.01 d2 0.5 s2 0.85 r2 0.35", 2.1f },
    { "Metales",   "Fanfarria suave",    "fb 5 cut 0.33 res 0.05 env 0.36 a1 0.14 d1 1.2 s1 0.55 r1 0.6 a2 0.08 s2 0.9 r2 0.6", 0.4f },
    { "Colchones", "Colchón de cine",    "fb 9 tb -12 cut 0.42 res 0.12 env 0.16 a1 1.4 d1 2.5 s1 0.5 r1 2.2 a2 0.7 d2 1 s2 0.9 r2 2.4 voices 1", 1.6f },
    { "Colchones", "Ciudad con lluvia",  "fb 8 cut 0.4 res 0.1 env 0.26 a1 0.45 d1 2.2 s1 0.45 r1 2.5 a2 0.3 d2 1.5 s2 0.85 r2 2.8 rate 4.6 wheel 0.16 voices 1", 1.0f },
    { "Colchones", "Cuerdas del 78",     "fb 8 cut 0.68 res 0 env 0.05 a1 0.3 d1 1 s1 0.6 r1 0.8 a2 0.35 d2 0.6 s2 0.95 r2 0.9 rate 5.2 wheel 0.1 voices 1", -2.1f },
    { "Colchones", "Coro de circuitos",  "sawa 0 pula 1 pwa 0.2 sawb 0 pulb 1 pwb 0.75 fb 7 cut 0.52 res 0.45 env 0.05 a1 0.5 a2 0.4 s2 0.9 r2 1.2 rate 4.8 wheel 0.2 wpw 1", -1.5f },
    { "Colchones", "Pulso ancho",        "sawa 0 pula 1 pwa 0.5 sawb 0 pulb 1 pwb 0.4 fb 6 rate 0.5 wave 1 wheel 0.85 wa 0 wb 0 wpw 1 cut 0.55 env 0.1 a1 0.6 a2 0.4 s2 0.9 r2 1.4", -3.5f },
    { "Teclas",    "Teclas en el aire",  "fb 6 cut 0.42 res 0.15 env 0.24 a1 0.003 d1 1.6 s1 0.2 r1 0.8 a2 0.004 d2 2.2 s2 0.35 r2 0.9", 2.4f },
    { "Teclas",    "Clavi funk",         "sawa 0 pula 1 pwa 0.12 vb 0 cut 0.46 res 0.35 env 0.36 key 2 a1 0.001 d1 0.22 s1 0.1 r1 0.1 a2 0.001 d2 0.6 s2 0.2 r2 0.08", 9.1f },
    { "Teclas",    "Latido eléctrico",   "sawa 0 pula 1 pwa 0.5 sawb 1 tb 12 fb 4 vb 0.35 cut 0.44 res 0.2 env 0.26 a1 0.001 d1 0.35 s1 0.1 r1 0.3 a2 0.001 d2 0.7 s2 0.25 r2 0.3", 5.0f },
    { "Teclas",    "Órgano de humo",     "sawa 0 pula 1 pwa 0.5 sawb 0 trib 1 tb 12 fb 2 cut 0.56 env 0.05 a2 0.004 d2 0.4 s2 0.95 r2 0.08", -1.5f },
    { "Campanas",  "Campana poly-mod",   "sawa 0 pula 1 pwa 0.5 sawb 0 trib 1 tb 19 fb 3 vb 0.12 xosc 0.6 xfreq 1 cut 0.62 env 0.12 key 2 a1 0.001 d1 1.4 s1 0 r1 1.2 a2 0.001 d2 1.8 s2 0 r2 1.6", 0 },
    { "Campanas",  "Vidrio roto",        "sawa 1 sawb 0 trib 1 tb 26 vb 0 xosc 0.75 xfreq 1 xpw 1 cut 0.6 res 0.2 env 0.14 key 2 a1 0.001 d1 0.7 s1 0 r1 0.7 a2 0.001 d2 1 s2 0 r2 0.9", 8.5f },
    { "Solos",     "Sync que corta",     "ta 0 tb 0 fb 0 sync 1 vb 0 xenv 0.72 xfreq 1 cut 0.74 res 0.1 env 0.1 a1 0.002 d1 0.9 s1 0.25 r1 0.4 a2 0.002 d2 0.4 s2 0.9 r2 0.2 keys 1", 6.5f },
    { "Solos",     "Sync en acordes",    "ta 7 sync 1 vb 0.15 xenv 0.5 xfreq 1 cut 0.66 res 0.05 env 0.12 a1 0.01 d1 0.8 s1 0.2 r1 0.4 a2 0.004 d2 0.6 s2 0.7 r2 0.35", 8.6f },
    { "Solos",     "Unison monstruoso",  "fb 11 cut 0.6 res 0.2 env 0.22 a1 0.004 d1 0.7 s1 0.4 r1 0.4 a2 0.003 s2 0.95 r2 0.25 keys 1 glon 1 glide 0.09", 2.4f },
    { "Solos",     "Solo que ruge",      "sawb 0 trib 1 tb 0 xosc 0.42 xcut 1 vb 0.3 cut 0.52 res 0.35 env 0.18 a1 0.004 d1 0.6 s1 0.4 a2 0.004 s2 0.95 r2 0.2 keys 1 glon 1 glide 0.05 rev 0", 5.3f },
    { "Bajos",     "Bajo de película 82","ta -12 tb -12 fb 8 cut 0.34 res 0.25 env 0.3 a1 0.002 d1 0.35 s1 0.15 r1 0.2 a2 0.002 d2 0.5 s2 0.6 r2 0.15 rev 0", 13.2f },
    { "Bajos",     "Bajo funk jugoso",   "ta -12 pula 1 pwa 0.35 tb -12 fb 6 cut 0.27 res 0.5 env 0.36 a1 0.012 d1 0.26 s1 0.12 r1 0.12 a2 0.002 d2 0.4 s2 0.7 r2 0.08 keys 1 rev 0", 11.5f },
    { "Bajos",     "Bajo sync",          "ta -12 tb -12 sync 1 xenv 0.6 xfreq 1 vb 0.4 cut 0.5 res 0.1 env 0.15 a1 0.001 d1 0.2 s1 0.1 r1 0.12 a2 0.001 d2 0.35 s2 0.6 r2 0.1", 12.6f },
    { "Bajos",     "Bajo profundo",      "sawa 0 pula 1 pwa 0.5 ta -12 sawb 0 trib 1 tb -24 cut 0.36 res 0.1 env 0.14 a1 0.002 d1 0.3 s1 0.3 r1 0.15 a2 0.002 s2 0.95 r2 0.12", 10.8f },
    { "Efectos",   "Máquina loca",       "sawb 0 pulb 1 lowb 1 keyb 0 tb 14 vb 0 xosc 0.7 xfreq 1 xcut 1 cut 0.5 res 0.5 env 0.1 a2 0.01 s2 0.9 r2 0.5", 6.2f },
    { "Efectos",   "Radio de otro planeta","sawb 0 trib 1 tb 31 xosc 0.95 xfreq 1 xpw 1 pula 1 vb 0 cut 0.55 res 0.6 env 0.2 a1 0.8 d1 1.5 s1 0.3 a2 0.2 s2 0.8 r2 1.5 noise 0.05", -1.3f },
};
//  nivel fija mult fino des   R1  R2  R3  R4   L1  L2  L3  L4  fuerza rs  punto izq der cizq cder trem
static const FmPreset fmPresets[] =
{
    { "Teclas", "Piano eléctrico de balada", "alg 5 fb 5 rate 33 pmd 0", -5.3f,
      {{{ 99,0,1,0,2,  95,28,22,60, 99,80,0,0, 2,3 }}, {{ 60,0,13,0,0, 96,54,38,72, 99,70,0,0, 7,3 }}, {{ 97,0,1,0,-1, 95,24,21,55, 99,92,0,0, 2,2 }}, {{ 84,0,1,0,0, 95,32,22,55, 99,90,0,0, 6,3 }}, {{ 92,0,1,0,-5, 94,24,20,54, 99,90,0,0, 1,2 }}, {{ 74,0,1,0,5, 95,34,24,54, 99,88,0,0, 6,3 }}} },
    { "Teclas", "Piano eléctrico duro", "alg 5 fb 6", -4.7f,
      {{{ 99,0,1,0,3,  97,30,24,62, 99,82,0,0, 3,3 }}, {{ 70,0,14,0,0, 97,58,42,70, 99,66,0,0, 7,3 }}, {{ 99,0,1,0,-3, 97,28,24,62, 99,88,0,0, 3,3 }}, {{ 90,0,1,0,0, 97,36,26,60, 99,86,0,0, 7,3 }}, {{ 90,0,2,0,0, 97,36,28,62, 99,80,0,0, 4,3 }}, {{ 72,0,1,0,0, 97,40,30,60, 99,80,0,0, 7,3 }}} },
    { "Teclas", "Clavi de plástico", "alg 3 fb 5 trans 0", -6.4f,
      {{{ 99,0,1,0,0, 97,36,30,72, 99,82,0,0, 2,3 }}, {{ 80,0,3,0,0, 97,46,34,72, 99,82,0,0, 5,3 }}, {{ 72,0,5,0,0, 97,52,36,72, 99,70,0,0, 6,3 }}, {{ 95,0,1,0,2, 97,38,32,72, 99,80,0,0, 2,3 }}, {{ 82,0,2,0,0, 97,44,34,72, 99,80,0,0, 5,3 }}, {{ 74,0,8,0,0, 97,58,40,72, 99,60,0,0, 6,3 }}} },
    { "Teclas", "Órgano de barras", "alg 32 fb 3 rate 41 pmd 6 pms 2", 1.9f,
      {{{ 90,0,0,0,0, 95,90,90,80, 99,99,99,0 }}, {{ 88,0,1,0,1, 95,90,90,80, 99,99,99,0 }}, {{ 86,0,1,50,0, 95,90,90,80, 99,99,99,0 }}, {{ 82,0,2,0,-1, 95,90,90,80, 99,99,99,0 }}, {{ 76,0,3,0,0, 95,90,90,80, 99,99,99,0 }}, {{ 80,0,4,0,0, 99,62,60,80, 99,60,0,0, 3 }}} },
    { "Teclas", "Clavecín digital", "alg 5 fb 0", -3.3f,
      {{{ 96,0,1,0,0, 98,34,26,66, 99,84,0,0, 1,3 }}, {{ 82,0,4,0,0, 98,38,30,66, 99,86,0,0, 3,3 }}, {{ 94,0,2,0,2, 98,38,28,66, 99,82,0,0, 1,3 }}, {{ 82,0,6,0,0, 98,42,32,66, 99,80,0,0, 3,3 }}, {{ 86,0,4,0,-2, 98,42,32,66, 99,78,0,0, 1,3 }}, {{ 76,0,9,0,0, 98,50,38,66, 99,70,0,0, 3,3 }}} },
    { "Bajos", "Bajo de los hits 86", "alg 16 fb 6 trans -12 keys 0", 3.0f,
      {{{ 99,0,1,0,0, 97,40,28,74, 99,90,0,0, 2,2 }}, {{ 80,0,1,0,0, 97,50,36,70, 99,82,60,0, 5,2 }}, {{ 78,0,1,0,3, 97,56,40,70, 99,76,50,0, 5,2 }}, {{ 74,0,5,0,0, 97,64,50,70, 99,50,0,0, 6,2 }}, {{ 76,0,1,0,-3, 97,56,40,70, 99,74,50,0, 5,2 }}, {{ 72,0,9,0,0, 97,68,52,70, 99,40,0,0, 7,2 }}} },
    { "Bajos", "Bajo slap", "alg 17 fb 5 trans -12", 4.2f,
      {{{ 99,0,1,0,0, 98,44,32,76, 99,88,0,0, 2,2 }}, {{ 82,0,1,0,0, 98,54,38,74, 99,78,55,0, 6,2 }}, {{ 82,0,3,0,0, 98,60,42,74, 99,66,30,0, 6,2 }}, {{ 72,0,1,0,0, 98,60,50,74, 99,60,0,0, 6,2 }}, {{ 84,0,2,0,0, 98,66,46,74, 99,52,20,0, 7,2 }}, {{ 74,0,7,0,0, 98,72,60,74, 99,30,0,0, 7,2 }}} },
    { "Bajos", "Bajo funk de goma FM", "alg 18 fb 6 trans -12", 4.8f,
      {{{ 99,0,1,0,0, 96,38,30,74, 99,92,0,0, 1,2 }}, {{ 74,0,1,0,2, 82,48,34,70, 99,84,60,0, 5,2 }}, {{ 72,0,1,0,-2, 72,44,34,70, 99,82,55,0, 5,2 }}, {{ 76,0,2,0,0, 96,58,40,70, 99,70,30,0, 6,2 }}, {{ 60,0,1,0,0, 96,50,40,70, 99,70,0,0, 4,2 }}, {{ 50,0,3,0,0, 96,50,40,70, 99,60,0,0, 4,2 }}} },
    { "Bajos", "Bajo de disco italiano", "alg 5 fb 6 trans -12", 7.6f,
      {{{ 99,0,1,0,0, 98,46,34,76, 99,86,0,0, 1,2 }}, {{ 84,0,2,0,0, 98,56,42,76, 99,74,40,0, 5,2 }}, {{ 92,0,1,0,2, 98,48,36,76, 99,84,0,0, 1,2 }}, {{ 80,0,3,0,0, 98,60,46,76, 99,68,30,0, 6,2 }}, {{ 84,0,0,0,0, 98,44,34,76, 99,88,0,0 }}, {{ 72,0,1,0,0, 98,54,40,76, 99,70,0,0, 4,2 }}} },
    { "Bajos", "Sub con clic", "alg 1 fb 0 trans -12", 5.7f,
      {{{ 99,0,1,0,0, 97,30,24,74, 99,96,90,0 }}, {{ 76,0,4,0,0, 99,74,60,74, 99,20,0,0, 5,1 }}, {{ 80,0,1,0,0, 97,40,30,74, 99,90,80,0 }}, {{ 62,0,2,0,0, 97,60,40,74, 99,50,0,0, 4 }}, {{ 0,0,1 }}, {{ 0,0,1 }}} },
    { "Campanas", "Campanas tubulares", "alg 5 fb 6", -5.3f,
      {{{ 98,0,1,0,2,  96,30,22,42, 99,86,0,0, 1,2 }}, {{ 80,0,3,50,0, 96,28,22,42, 99,86,0,0, 3,1 }}, {{ 96,0,1,0,-3, 96,28,20,42, 99,86,0,0, 1,2 }}, {{ 78,0,3,51,0, 96,30,22,42, 99,84,0,0, 3,1 }}, {{ 84,0,2,0,0, 96,38,30,48, 99,78,0,0, 1,2 }}, {{ 74,0,5,20,0, 96,46,34,48, 99,70,0,0, 4,1 }}} },
    { "Campanas", "Cristal de hielo", "alg 5 fb 2 trans 0", -1.4f,
      {{{ 94,0,2,0,3, 97,36,26,42, 99,82,0,0, 1,3 }}, {{ 66,0,7,3,0, 97,44,30,44, 99,72,0,0, 5,3 }}, {{ 92,0,2,0,-3, 97,34,26,42, 99,82,0,0, 1,3 }}, {{ 60,0,11,0,0, 97,52,36,44, 99,66,0,0, 6,3 }}, {{ 82,0,4,0,1, 97,42,30,44, 99,78,0,0, 2,3 }}, {{ 58,0,3,0,0, 97,48,34,44, 99,70,0,0, 5,3 }}} },
    { "Campanas", "Vibráfono con trémolo", "alg 23 fb 0 rate 34 amd 60 wave 4", 0.9f,
      {{{ 97,0,1,0,0, 95,32,26,48, 99,86,0,0, 1,3,0,0,0,0,0,1 }}, {{ 58,0,4,0,0, 96,48,34,50, 99,72,0,0, 5,3 }}, {{ 40,0,10,0,0, 98,62,50,60, 99,40,0,0, 6,3 }}, {{ 88,0,1,0,2, 95,34,28,48, 99,84,0,0, 1,3,0,0,0,0,0,1 }}, {{ 80,0,4,0,0, 96,50,38,52, 99,66,0,0, 2,3 }}, {{ 40,0,1,0,0, 95,40,30,50, 99,70,0,0, 3,3 }}} },
    { "Campanas", "Marimba", "alg 7 fb 0", 0,
      {{{ 99,0,1,0,0, 97,54,44,60, 99,72,0,0, 1,4 }}, {{ 70,0,4,0,0, 98,66,56,64, 99,40,0,0, 5,4 }}, {{ 90,0,1,0,0, 97,56,46,60, 99,70,0,0, 1,4 }}, {{ 66,0,10,0,0, 99,74,64,66, 99,20,0,0, 6,4 }}, {{ 50,0,3,0,0, 98,66,56,64, 99,40,0,0, 5,4 }}, {{ 0,0,1 }}} },
    { "Campanas", "Tambor de acero", "alg 15 fb 4", -1.5f,
      {{{ 99,0,1,0,0, 90,46,34,56, 99,82,0,0, 2,3 }}, {{ 78,0,1,41,0, 94,50,40,56, 99,76,0,0, 4,3 }}, {{ 94,0,1,0,3, 92,44,34,56, 99,82,0,0, 2,3 }}, {{ 74,0,2,1,0, 94,46,38,56, 99,78,0,0, 4,3 }}, {{ 64,0,3,7,0, 96,56,44,58, 99,60,0,0, 5,3 }}, {{ 60,0,1,72,0, 96,56,44,58, 99,60,0,0, 5,3 }}} },
    { "Metales", "Metal digital 84", "alg 22 fb 6 rate 37 pl4 49 pr1 88", -8.2f,
      {{{ 96,0,1,0,3, 76,40,26,62, 99,94,90,0, 1 }}, {{ 80,0,1,0,0, 62,42,24,60, 99,90,84,0, 3 }}, {{ 98,0,1,0,-3, 74,40,26,62, 99,95,92,0, 1 }}, {{ 98,0,1,0,2, 74,40,26,62, 99,95,92,0, 1 }}, {{ 96,0,1,0,-1, 76,40,26,62, 99,95,92,0, 1 }}, {{ 81,0,1,0,0, 58,44,24,60, 99,91,85,0, 3 }}} },
    { "Metales", "Trompetas lejanas", "alg 18 fb 5 rate 36 pmd 5 pms 2 ldel 40", -5.6f,
      {{{ 99,0,1,0,0, 66,40,28,58, 99,95,92,0, 1 }}, {{ 72,0,1,0,2, 54,40,26,56, 99,88,82,0, 3 }}, {{ 76,0,1,0,-1, 56,42,26,56, 99,88,82,0, 3 }}, {{ 62,0,3,0,0, 60,46,30,58, 99,76,60,0, 4 }}, {{ 40,0,1,0,0, 60,40,30,58, 99,80,70,0 }}, {{ 30,0,1,0,0, 60,40,30,58, 99,80,70,0 }}} },
    { "Colchones", "Cuerdas digitales", "alg 2 fb 5 rate 32 pmd 7 pms 3 ldel 35", -6.1f,
      {{{ 96,0,1,0,3, 50,34,26,48, 99,95,93,0 }}, {{ 77,0,1,0,-2, 56,36,24,46, 99,90,86,0, 1 }}, {{ 98,0,1,0,-3, 48,34,26,48, 99,96,94,0 }}, {{ 74,0,1,0,2, 54,34,24,46, 99,92,88,0, 1 }}, {{ 58,0,3,0,0, 54,34,24,46, 99,90,86,0 }}, {{ 50,0,2,0,0, 54,34,24,46, 99,90,86,0 }}} },
    { "Colchones", "Voces de silicio", "alg 5 fb 3 rate 32 pmd 8 pms 3 ldel 30", -0.8f,
      {{{ 97,0,1,0,3, 44,34,26,46, 99,95,93,0 }}, {{ 62,0,1,0,0, 50,34,26,46, 99,94,90,0 }}, {{ 86,0,3,0,-2, 42,34,26,46, 99,93,90,0 }}, {{ 55,0,1,0,0, 46,34,26,46, 99,94,90,0 }}, {{ 92,0,1,0,-4, 40,34,26,46, 99,95,93,0 }}, {{ 58,0,2,0,0, 46,34,26,46, 99,92,88,0 }}} },
    { "Colchones", "Aurora", "alg 5 fb 4 rate 18 pmd 4 pms 3", -2.4f,
      {{{ 96,0,1,0,4, 36,28,22,38, 99,94,92,0 }}, {{ 74,0,2,0,-3, 28,26,20,36, 99,88,78,0 }}, {{ 94,0,1,0,-4, 34,28,22,38, 99,94,92,0 }}, {{ 72,0,3,0,3, 24,24,20,36, 99,86,70,0 }}, {{ 84,0,2,0,1, 38,28,22,38, 99,92,88,0 }}, {{ 66,0,7,0,0, 26,30,22,36, 99,80,50,0 }}} },
    { "Solos", "Armónica", "alg 14 fb 5 rate 36 pmd 7 pms 3 ldel 25", 2.6f,
      {{{ 98,0,1,0,0, 66,50,40,68, 99,96,94,0, 1 }}, {{ 80,0,1,0,0, 62,50,38,66, 99,93,90,0, 3 }}, {{ 90,0,2,0,1, 66,50,40,68, 99,95,93,0, 1 }}, {{ 74,0,2,0,0, 60,50,38,66, 99,90,86,0, 3 }}, {{ 64,0,6,0,0, 60,50,38,66, 99,86,80,0, 3 }}, {{ 58,0,1,0,0, 60,50,38,66, 99,86,80,0, 3 }}} },
    { "Solos", "Flauta dulce FM", "alg 5 fb 6 rate 35 pmd 6 pms 3 ldel 35", 5.8f,
      {{{ 98,0,1,0,0, 62,46,36,64, 99,96,94,0, 1 }}, {{ 58,0,1,0,0, 66,50,38,64, 99,82,76,0, 3 }}, {{ 74,0,2,0,0, 60,46,36,64, 99,92,88,0, 1 }}, {{ 50,0,1,0,0, 66,50,38,64, 99,80,70,0, 3 }}, {{ 62,0,1,0,0, 86,64,50,64, 99,60,40,0, 2 }}, {{ 84,0,7,60,0, 90,64,50,64, 99,80,70,0, 3 }}} },
    { "Solos", "Solo de neón FM", "alg 1 fb 7 keys 1 glon 1 glide 0.05 rate 37 pmd 6 pms 3 ldel 40", 0,
      {{{ 98,0,1,0,2, 90,50,40,68, 99,96,94,0, 1 }}, {{ 80,0,1,0,0, 90,46,30,66, 99,90,84,0, 3 }}, {{ 97,0,1,0,-2, 90,50,40,68, 99,96,94,0, 1 }}, {{ 78,0,1,0,0, 90,46,30,66, 99,90,84,0, 3 }}, {{ 66,0,2,0,0, 90,46,30,66, 99,86,78,0, 3 }}, {{ 62,0,1,0,0, 90,46,30,66, 99,90,84,0, 2 }}} },
    { "Solos", "Koto", "alg 3 fb 4", 1.3f,
      {{{ 99,0,1,0,0, 98,42,30,58, 99,80,0,0, 2,3 }}, {{ 74,0,3,0,0, 98,48,36,58, 99,76,0,0, 5,3 }}, {{ 62,0,5,0,0, 98,58,44,58, 99,60,0,0, 6,3 }}, {{ 92,0,1,0,2, 98,44,32,58, 99,78,0,0, 2,3 }}, {{ 76,0,2,0,0, 98,52,40,58, 99,70,0,0, 5,3 }}, {{ 66,0,9,0,0, 99,66,52,58, 99,40,0,0, 6,3 }}} },
};
template <typename T, int N> constexpr int lengthOf (const T (&)[N]) { return N; }
static const int kPresetCount[kModels] = { lengthOf (miniPresets), lengthOf (junoPresets), lengthOf (prophetPresets), lengthOf (fmPresets) };
static const int kPresets = lengthOf (miniPresets) + lengthOf (junoPresets) + lengthOf (prophetPresets) + lengthOf (fmPresets);

inline int levelIndex (int model) { return model == mini ? (int) mLev : model == juno ? (int) jLev : model == prophet ? (int) pLev : (int) dLev; }
inline const char* presetName (int m, int i) { return m == mini ? miniPresets[i].name : m == juno ? junoPresets[i].name : m == prophet ? prophetPresets[i].name : fmPresets[i].name; }
inline const char* presetFamily (int m, int i) { return m == mini ? miniPresets[i].family : m == juno ? junoPresets[i].family : m == prophet ? prophetPresets[i].family : fmPresets[i].family; }
// Valores de un preset. Falso si algo no existe o se sale de rango.
inline bool presetValues (int m, int i, float* out)
{
    const char* text; float level;
    if (m == fm) { text = fmPresets[i].text; level = fmPresets[i].level; }
    else { const auto& p = m == mini ? miniPresets[i] : m == juno ? junoPresets[i] : prophetPresets[i]; text = p.text; level = p.level; }
    if (! readValues (m, text, out)) return false;
    out[levelIndex (m)] = level;
    if (m == fm)
        for (int op = 0; op < 6; ++op) for (int k = 0; k < kOp; ++k)
        {
            const float v = (float) fmPresets[i].op[op].v[k];
            if (v < opDefs[k].lo || v > opDefs[k].hi) return false;
            out[opIndex (op, k)] = v;
        }
    return level >= -24.f && level <= 24.f;
}
}
