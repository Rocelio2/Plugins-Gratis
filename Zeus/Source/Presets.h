#pragma once
// Sonidos propios, inspirados en las familias clasicas de los sintetizadores de 1981.
#include "Defs.h"

namespace zeus
{
// lower/global vacios: el preset solo cambia la capa que se esta editando
struct Preset { const char* family; const char* name; const char* upper; const char* lower; const char* global; };

static const Preset presets[] =
{
    { "Metales", "Metal clásico", "mix 0.5 fine2 6 cut 0.36 res 0.08 fenv 0.42 fkey 60 a1 0.045 d1 0.7 s1 0.45 r1 0.35 a2 0.02 d2 0.6 s2 0.85 r2 0.3", nullptr, nullptr },
    { "Metales", "Metal suave", "fine2 5 cut 0.3 res 0.05 fenv 0.36 a1 0.12 d1 1.2 s1 0.5 r1 0.5 a2 0.06 s2 0.9 r2 0.5 lev 0.614", nullptr, nullptr },
    { "Metales", "Metal grande ochentero", "rng1 1 rng2 -12 fine2 7 cut 0.38 res 0.12 fenv 0.45 a1 0.03 d1 0.5 s1 0.55 r1 0.4 a2 0.01 s2 0.9 r2 0.4", nullptr, nullptr },
    { "Metales", "Golpe de metal", "fine2 8 cut 0.32 res 0.15 fenv 0.5 a1 0.012 d1 0.35 s1 0.2 r1 0.25 a2 0.004 d2 0.7 s2 0.5 r2 0.25 lev 0.58", nullptr, nullptr },
    { "Metales", "Metal con azar", "lrate 7 lwav 3 fine2 6 cut 0.42 res 0.35 fenv 0.3 flfo 0.6 a1 0.05 d1 0.8 s1 0.6 r1 0.4 a2 0.03 s2 0.9 r2 0.4", nullptr, nullptr },

    { "Cuerdas", "Cuerdas graves", "wav1 1 wav2 1 rng1 0 rng2 0 fine2 7 mlfo 0.06 lrate 5.2 cut 0.6 a2 0.35 s2 0.95 r2 0.9 lev 0.75", nullptr, nullptr },
    { "Cuerdas", "Cuerdas medias", "fine2 8 mlfo 0.07 lrate 5.5 hpf 0.35 cut 0.68 a2 0.4 s2 0.95 r2 1.1", nullptr, nullptr },
    { "Cuerdas", "Cuerdas altas", "rng1 2 rng2 0 fine2 9 mlfo 0.07 lrate 5.8 hpf 0.45 cut 0.76 a2 0.45 s2 0.95 r2 1.3", nullptr, nullptr },
    { "Cuerdas", "Cuerdas cálidas", "wav1 2 wav2 1 pw 0.7 pwm 0 lrate 0.7 fine2 6 cut 0.52 a2 0.7 s2 0.95 r2 1.8", nullptr, nullptr },
    { "Cuerdas", "Conjunto PWM", "wav1 2 wav2 2 pw 0.75 pwm 0 lrate 0.9 fine2 9 hpf 0.25 cut 0.66 a2 0.5 s2 1 r2 1.5 lev 1", nullptr, nullptr },

    { "Colchones", "Colchón resonante", "sync 1 rng2 7 cut 0.5 res 0.6 fenv 0.3 pol1 1 a1 0.01 d1 4 s1 0.1 r1 3 a2 0.02 d2 3 s2 0.8 r2 2.5 lev 0.607", nullptr, nullptr },
    { "Colchones", "Nube lenta", "fine2 10 lrate 0.15 flfo 0.4 cut 0.45 res 0.25 a2 1.8 s2 1 r2 4 lev 0.482", nullptr, nullptr },
    { "Colchones", "Cristal", "wav1 0 wav2 0 rng1 1 rng2 12 fine2 5 xmod 0.12 cut 0.72 a2 0.5 d2 3 s2 0.7 r2 3", nullptr, nullptr },
    { "Colchones", "Atardecer", "wav1 2 pw 0.6 pwm 0 lrate 0.4 rng2 -12 fine2 6 cut 0.42 res 0.2 fenv 0.18 a1 2 d1 4 s1 0.4 r1 3 a2 0.9 s2 0.95 r2 3", nullptr, nullptr },
    { "Colchones", "Coro", "wav1 2 wav2 0 pw 0.5 rng2 0 mlfo 0.1 lrate 5 ldel 0.8 cut 0.55 res 0.5 hpf 0.3 a2 0.4 s2 0.9 r2 1.2 lev 1", nullptr, nullptr },
    { "Colchones", "Barrido", "fine2 8 cut 0.25 res 0.45 fenv 0.45 a1 3 d1 5 s1 0.3 r1 4 a2 0.6 s2 1 r2 3.5", nullptr, nullptr },

    { "Solistas", "Solo con sync", "sync 1 rng2 12 mix 0.8 menv 0.6 mdst 2 cut 0.85 a1 0.003 d1 1.4 s1 0.1 r1 0.4 s2 1 r2 0.2 asg 0", nullptr, nullptr },
    { "Solistas", "Barrido con sync", "sync 1 rng2 5 mix 0.85 menv 0.7 mdst 2 cut 0.82 res 0.15 a1 0.9 d1 2.5 s1 0.2 r1 0.5 s2 1 r2 0.3 asg 1", nullptr, nullptr },
    { "Solistas", "Solo suave", "wav1 3 wav2 1 mix 0.4 fine2 4 mlfo 0.13 lrate 5.6 ldel 0.7 cut 0.52 fenv 0.15 d1 0.6 s1 0.4 s2 0.95 r2 0.2 asg 0", nullptr, nullptr },
    { "Solistas", "Solo gordo", "rng2 -12 fine2 5 cut 0.6 res 0.2 fenv 0.2 d1 0.4 s1 0.4 s2 0.95 r2 0.18 asg 1 lev 0.621", nullptr, nullptr },
    { "Solistas", "Silbido", "wav1 0 wav2 0 mlfo 0.12 lrate 5.4 ldel 0.5 rng1 2 rng2 12 cut 0.68 a2 0.05 s2 0.9 r2 0.25 asg 0", nullptr, nullptr },
    { "Solistas", "Unison enorme", "fine2 9 cut 0.78 res 0.1 s2 1 r2 0.35 asg 1", nullptr, nullptr },

    { "Bajos", "Bajo redondo", "rng1 0 rng2 -12 wav1 3 wav2 1 fine2 3 cut 0.32 res 0.1 fenv 0.3 d1 0.35 s1 0.15 r1 0.15 d2 0.8 s2 0.7 r2 0.12 asg 0 lev 0.658", nullptr, nullptr },
    { "Bajos", "Bajo punzante", "rng1 0 rng2 -12 fine2 4 cut 0.28 res 0.4 fenv 0.45 a1 0.001 d1 0.22 s1 0.05 r1 0.12 a2 0.001 d2 0.6 s2 0.6 r2 0.1 asg 0 lev 0.58", nullptr, nullptr },
    { "Bajos", "Bajo unison", "rng1 0 rng2 -12 fine2 7 cut 0.42 res 0.2 fenv 0.3 d1 0.4 s1 0.2 s2 0.9 r2 0.15 asg 1", nullptr, nullptr },
    { "Bajos", "Bajo de goma", "rng1 0 wav1 2 wav2 2 pw 0.4 rng2 -12 cut 0.25 res 0.65 fenv 0.38 a1 0.02 d1 0.3 s1 0.1 r1 0.1 d2 0.7 s2 0.6 r2 0.1 asg 0", nullptr, nullptr },
    { "Bajos", "Subgrave", "rng1 0 wav1 0 wav2 0 rng2 -12 fine2 0 cut 0.5 s2 1 r2 0.12 asg 0", nullptr, nullptr },

    { "Teclas y cuerda pulsada", "Pulsado invertido", "fine2 6 cut 0.72 res 0.35 fenv 0.32 pol1 1 a1 0.001 d1 0.6 s1 0.2 r1 0.5 a2 0.001 d2 0.9 s2 0.3 r2 0.6", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Funk jugoso", "wav1 2 wav2 1 pw 0.5 cut 0.6 res 0.7 fenv 0.28 pol1 1 a1 0.03 d1 0.35 s1 0 r1 0.2 a2 0.001 d2 0.5 s2 0.2 r2 0.12 lev 1", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Clavi", "wav1 2 wav2 2 pw 0.8 fine2 3 hpf 0.45 cut 0.55 res 0.25 fenv 0.3 a1 0.001 d1 0.3 s1 0.1 a2 0.001 d2 0.7 s2 0.15 r2 0.08 lev 0.996", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Clavecín", "wav1 2 wav2 2 pw 0.85 rng2 12 hpf 0.55 cut 0.9 a2 0.001 d2 1.5 s2 0 r2 0.15 lev 1", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Piano eléctrico", "wav1 0 wav2 0 rng2 12 mix 0.35 fine2 2 cut 0.55 fenv 0.12 a1 0.001 d1 0.9 s1 0 a2 0.001 d2 2.5 s2 0.05 r2 0.3 vlfo 1 lrate 5", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Arpa", "wav1 1 wav2 0 rng2 12 cut 0.48 fenv 0.22 fkey 100 a1 0.001 d1 0.5 s1 0 a2 0.001 d2 1.6 s2 0 r2 1.4 k2 1 lev 0.665", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Pizzicato", "fine2 5 cut 0.4 fenv 0.32 a1 0.001 d1 0.16 s1 0 r1 0.16 a2 0.001 d2 0.3 s2 0 r2 0.25 lev 0.621", nullptr, nullptr },

    { "Órganos", "Órgano de barras", "wav1 0 wav2 0 rng1 0 rng2 7 fine2 0 cut 0.75 a2 0.002 s2 1 r2 0.05 mlfo 0.06 lrate 6.5", nullptr, nullptr },
    { "Órganos", "Órgano de combo", "wav1 3 wav2 2 pw 0.3 rng1 1 rng2 12 mlfo 0.1 lrate 6 cut 0.72 a2 0.002 s2 1 r2 0.04 lev 1", nullptr, nullptr },
    { "Órganos", "Órgano de iglesia", "wav1 3 wav2 1 rng1 0 rng2 12 mix 0.42 fine2 3 cut 0.66 a2 0.05 s2 1 r2 0.5", nullptr, nullptr },

    { "Campanas", "Campana cruzada", "wav1 0 wav2 0 xmod 0.45 rng1 2 rng2 0 fine2 0 mix 0.68 cut 0.85 a2 0.001 d2 3 s2 0 r2 2.5", nullptr, nullptr },
    { "Campanas", "Gong", "wav1 0 wav2 0 rng1 0 rng2 6 xmod 0.6 mix 0.2 cut 0.55 fenv 0.2 a1 0.3 d1 4 s1 0 r1 4 a2 0.002 d2 7 s2 0 r2 6 lev 0.635", nullptr, nullptr },
    { "Campanas", "Xilófono", "wav1 0 wav2 0 rng1 2 rng2 24 fine2 0 mix 0.3 cut 0.7 fenv 0.15 a1 0.001 d1 0.08 s1 0 a2 0.001 d2 0.45 s2 0 r2 0.4 k2 1", nullptr, nullptr },

    { "Efectos", "Viento", "wav2 3 mix 1 cut 0.5 res 0.8 lrate 0.12 flfo 0.6 fkey 100 a2 1.2 s2 1 r2 3", nullptr, nullptr },
    { "Efectos", "Pájaros", "wav1 0 low2 1 wav2 0 rng2 6 xmod 0.75 mix 0 rng1 3 mlfo 0.7 lrate 0.6 cut 0.85 a2 0.1 s2 0.8 r2 0.6", nullptr, nullptr },
    { "Efectos", "Computadora", "lwav 3 lrate 9 mlfo 0.9 wav1 3 wav2 2 cut 0.7 res 0.4 s2 1 r2 0.3 lev 1", nullptr, nullptr },
    { "Efectos", "Despegue", "xmod 0.35 menv 0.65 a1 4 d1 8 s1 0.6 r1 6 cut 0.5 fenv 0.3 a2 1.5 s2 1 r2 6 lev 0.65", nullptr, nullptr },
    { "Efectos", "Palmas", "wav2 3 mix 1 lev 1 hpf 0.5 cut 0.7 res 0.6 lwav 1 lrate 38 vlfo 3 a2 0.001 d2 0.25 s2 0 r2 0.25", nullptr, nullptr },

    { "Dos capas", "Dual: metal y cuerdas", "fine2 6 cut 0.36 res 0.08 fenv 0.42 a1 0.045 d1 0.7 s1 0.45 r1 0.35 a2 0.02 s2 0.85 r2 0.4",
      "fine2 8 mlfo 0.07 lrate 5.5 hpf 0.35 cut 0.68 a2 0.5 s2 0.95 r2 1.4", "keymode 1 voices 1 bal 0.5 spread 0.6" },
    { "Dos capas", "Dual: campana y colchón", "wav1 0 wav2 0 xmod 0.45 rng1 2 rng2 0 fine2 0 mix 0.68 cut 0.85 a2 0.001 d2 3 s2 0 r2 2.5 lev 0.6",
      "wav1 2 wav2 2 pw 0.75 pwm 0 lrate 0.6 fine2 9 hpf 0.25 cut 0.55 a2 0.8 s2 1 r2 2.5", "keymode 1 voices 1 bal 0.5 spread 0.7" },
    { "Dos capas", "Split: bajo y solo", "rng2 -12 fine2 5 cut 0.6 res 0.2 fenv 0.2 d1 0.4 s1 0.4 s2 0.95 r2 0.18 asg 1",
      "rng1 0 rng2 -12 fine2 4 cut 0.28 res 0.4 fenv 0.45 a1 0.001 d1 0.22 s1 0.05 r1 0.12 a2 0.001 d2 0.6 s2 0.6 r2 0.1 asg 0", "keymode 2 split 55 ptime 0.12 pmode 2" },
    { "Dos capas", "Split: arpegio y cuerdas", "fine2 8 mlfo 0.07 lrate 5.5 hpf 0.35 cut 0.68 a2 0.5 s2 0.95 r2 1.4",
      "rng1 0 fine2 5 cut 0.36 res 0.4 fenv 0.35 a1 0.001 d1 0.2 s1 0.1 r1 0.15 a2 0.001 d2 0.4 s2 0.4 r2 0.15", "keymode 2 split 55 arp 1 amode 0 arng 1 async 4 arate 8 spread 0.5" },
    { "Dos capas", "Arpegio 1981", "fine2 5 cut 0.42 res 0.3 fenv 0.32 a1 0.001 d1 0.25 s1 0.1 r1 0.2 a2 0.001 d2 0.5 s2 0.4 r2 0.25",
      "", "arp 1 amode 0 arng 2 async 4 arate 8 spread 0.6" },
    // Por genero: recreados midiendo frecuencias y tiempos, sin grabaciones
    { "Pop", "Pad pop que crece", "lrate 4.88 pw 0.15 pwm 0 rng1 2 fine2 6.52 wav2 0 mix 0.4 hpf 0.086 cut 0.72 res 0.29 slope 1 fenv 0.27 fkey 60 a1 0.004 d1 4.38 s1 0.003 pol1 1 a2 5 d2 0.36 s2 0.059 r2 1.4 lev 1", nullptr, nullptr },
    { "Pop", "Pad pop de aire", "pw 0.024 fine2 -9.61 mix 0.29 hpf 0.52 cut 0.63 res 0.58 fenv 0.003 fkey 60 a1 0.004 d1 0.88 s1 0.53 a2 1.96 d2 0.4 s2 0.98 r2 1.4 lev 0.89", nullptr, nullptr },
    { "Pop", "Pad pop con vaivén", "lrate 0.45 pw 0.86 pwm 0 wav1 2 fine2 2.15 mix 0.86 hpf 0.004 cut 0.51 res 0.073 fenv 0.049 fkey 60 a1 0.002 d1 0.4 s1 0.43 a2 1.05 d2 0.73 s2 1 r2 1.8 mlfo 0.05 lev 0.776", nullptr, nullptr },
    { "Pop", "Pad pop que se apaga", "pw 0.019 pwm 2 fine2 -12.3 wav2 3 mix 0.26 hpf 0.25 cut 0.72 fenv 0.077 fkey 60 a1 0.002 d1 0.45 s1 0 a2 0.001 d2 2.63 s2 0.011 r2 2.5 lev 1", nullptr, nullptr },
    { "Pop", "Violín pop brillante", "pw 0.37 sync 1 rng2 10 fine2 15.5 mix 0.51 hpf 0.39 cut 0.9 res 0.035 fenv 0.096 fkey 60 a1 0.001 d1 7.83 s1 0.46 r1 0.4 pol1 1 a2 0.056 d2 0.5 s2 0.85 r2 0.2 lev 0.737", nullptr, nullptr },
    { "Pop", "Violonchelo pop", "wav1 0 sync 1 rng2 10 fine2 16 mix 0.87 hpf 0.32 cut 0.95 slope 1 fenv 0.056 fkey 60 a1 0.004 d1 0.57 s1 0.068 r1 0.4 pol1 1 a2 0.003 d2 0.63 s2 0.73 r2 0.2 lev 0.9", nullptr, nullptr },
    { "Pop", "Sinte pop abierto", "pw 0.97 wav1 2 sync 1 rng2 6 fine2 16 wav2 2 mix 0.46 hpf 0.069 cut 0.84 slope 1 fenv 0.82 fkey 60 a1 0.062 d1 0.18 s1 0.067 pol1 1 a2 0.067 d2 0.63 s2 0 r2 0.2 lev 1", nullptr, nullptr },
    { "Pop", "Sinte pop de casete", "lrate 3 pw 0.1 sync 1 fine2 1.2 wav2 2 mix 0.5 hpf 0.38 cut 0.3 res 0.19 slope 1 fenv 0.49 fkey 60 a1 0.023 d1 0.65 s1 0.28 r1 0.35 a2 0.011 d2 0.001 s2 0.59 r2 0.4 mlfo 0.06 lev 0.66", nullptr, nullptr },
    { "Pop", "Sinte pop gastado", "lrate 2.5 pw 0.68 pwm 0 wav1 3 fine2 9.27 wav2 3 mix 0.039 cut 0.46 res 0.003 fenv 0.21 fkey 60 a1 0.001 d1 2.17 s1 0.23 a2 0.001 d2 1.12 s2 0.007 r2 1.4 k2 1 mlfo 0.05 lev 0.85", nullptr, nullptr },
    { "Pop", "Bajo pop corto", "pw 0.86 pwm 2 wav1 2 sync 1 rng2 -2 fine2 12.7 wav2 3 cut 0.52 res 0.061 slope 1 fkey 60 a1 0.044 d1 0.84 s1 0 a2 0.035 d2 0.3 s2 0 r2 0.25 k2 1", nullptr, nullptr },
    { "Pop", "Bajo pop con golpe", "lrate 2.1 pw 0.028 pwm 0 wav1 3 fine2 -0.9 wav2 2 mix 0.47 hpf 0.37 cut 0.46 res 0.46 slope 1 fenv 0.11 fkey 60 a1 0.001 d1 1.08 s1 0 a2 0.017 d2 1.34 s2 0 r2 0.08 lev 0.984", nullptr, nullptr },
    { "Trap", "Pad trap nublado", "rng1 2 wav1 2 fine2 7.82 mix 0.76 hpf 0.47 cut 0.74 slope 1 fenv 0.053 fkey 60 a1 0.004 d1 2.62 s1 0.059 pol1 1 a2 0.44 d2 0.56 s2 1 r2 1.3 lev 0.65", nullptr, nullptr },
    { "Trap", "Pad trap oscuro", "pw 0.55 wav1 2 fine2 0.44 wav2 2 mix 0.36 hpf 0.39 cut 0.54 res 0.55 fenv 0.051 fkey 60 a1 0.002 d1 1 s1 0.14 pol1 1 a2 0.36 d2 0.65 s2 1 r2 1.2 lev 0.527", nullptr, nullptr },
    { "Trap", "Bajo trap que crece", "lrate 3.9 pwm 0 rng1 2 fine2 8.46 wav2 2 mix 0.69 hpf 0.34 cut 0.69 slope 1 fenv 0.027 fkey 60 a1 0.003 d1 0.42 s1 0.71 pol1 1 a2 3.17 d2 0.44 s2 0.65 r2 0.25 lev 0.71", nullptr, nullptr },
    { "Trap", "Bajo trap con cuerpo", "pw 0.032 sync 1 rng2 -5 fine2 -11.6 wav2 2 mix 0.29 hpf 0.3 cut 0.41 res 0.19 fenv 0.62 fkey 60 a1 0.044 d1 2.69 s1 0.25 r1 0.5 a2 0.13 d2 0.88 s2 0.64 r2 0.25 lev 0.73", nullptr, nullptr },
    { "Trap", "Bajo trap áspero", "pw 0.072 wav1 2 sync 1 rng2 -3 fine2 -10.81 mix 0.63 hpf 0.072 cut 0.91 res 0.14 fenv 0.037 fkey 60 a1 1.29 d1 1.24 s1 0 r1 0.5 pol1 1 a2 0.009 d2 0.22 s2 0.74 r2 0.2 lev 0.64", nullptr, nullptr },
    { "Trap", "Bajo trap denso", "pw 0.072 wav1 2 fine2 5.57 wav2 3 mix 0.33 hpf 0.098 cut 0.78 res 0.064 slope 1 fenv 0.15 fkey 60 a1 0.004 d1 0.27 s1 0.45 pol1 1 a2 0.002 d2 1.4 s2 0.38 r2 0.25 lev 0.7", nullptr, nullptr },
    { "Trap", "Bajo trap rugoso", "lrate 2.72 pw 0.42 pwm 0 rng1 2 sync 1 rng2 17 fine2 11.2 wav2 3 mix 0.42 hpf 0.18 cut 1 fenv 0.069 fkey 60 a1 0.004 d1 1.12 s1 0.94 a2 0.018 d2 0.9 s2 0.93 r2 0.25 lev 0.52", nullptr, nullptr },
    { "House", "Bajo house hondo", "pw 0.009 pwm 2 wav1 3 fine2 16 wav2 0 mix 0.45 hpf 0.097 cut 0.49 res 0.13 fenv 0.026 fkey 60 a1 0.039 d1 6.55 s1 0.58 pol1 1 a2 0.002 d2 2.6 s2 0 r2 0.25 lev 0.66", nullptr, nullptr },
    { "House", "Bajo house que cae", "pw 0.52 sync 1 rng2 24 fine2 -8.32 mix 0.048 hpf 0.18 cut 0.18 res 0.21 fenv 0.74 fkey 60 a1 0.041 d1 0.66 s1 0 a2 0.003 d2 1.3 s2 0 r2 0.08 menv 0.04 lev 0.661", nullptr, nullptr },
    { "House", "Bajo house mordido", "pw 0.29 wav1 2 fine2 3.24 wav2 2 mix 0.49 hpf 0.4 cut 0.41 res 0.48 slope 1 fenv 0.37 fkey 60 a1 0.002 d1 0.95 s1 0 a2 0.001 d2 0.69 s2 0.046 r2 0.08 lev 1", nullptr, nullptr },
    { "Progressive house", "Bajo progressive corto", "lrate 6.57 pw 0.72 pwm 0 wav1 3 sync 1 rng2 2 fine2 16 mix 0.59 hpf 0.21 slope 1 fenv 0.92 fkey 60 a1 0.015 d1 1.15 s1 0 r1 0.25 a2 0.023 d2 2.41 s2 0.75 r2 0.25 lev 0.49", nullptr, nullptr },
    { "Progressive house", "Bajo progressive abisal", "pw 0.12 rng2 12 fine2 1.03 mix 0.73 cut 0.31 res 0.24 fenv 0.35 fkey 60 a1 0.006 d1 9.14 s1 0.72 r1 0.4 a2 0.009 d2 6.97 s2 0.28 r2 0.25 lev 0.704", nullptr, nullptr },
    { "Progressive house", "Bajo progressive firme", "pw 0.46 wav1 2 rng2 12 fine2 5.8 wav2 0 mix 0.62 cut 0.7 res 0.018 slope 1 fenv 0.036 fkey 60 a1 0.001 d1 0.23 s1 0.79 a2 0.003 d2 10 s2 0.66 r2 0.06 lev 0.42", nullptr, nullptr },
    { "Progressive house", "Bajo progressive redondo", "pw 0.47 pwm 2 wav1 0 rng2 12 fine2 3.09 wav2 0 mix 0.34 hpf 0.19 cut 0.55 slope 1 fenv 0.061 fkey 60 a1 0.001 d1 1.05 s1 0.39 pol1 1 a2 0.031 d2 10 s2 0.75 r2 0.2 lev 0.623", nullptr, nullptr },
    { "Progressive house", "Bajo progressive brillante", "pw 0.11 wav1 2 rng2 12 fine2 4.89 mix 0.98 hpf 0.35 cut 0.49 res 0.047 fenv 0.27 fkey 60 a1 0.002 d1 5.3 s1 0 a2 0.002 d2 5.72 s2 0 r2 0.08 lev 0.684", nullptr, nullptr },
    { "Progressive house", "Bajo progressive constante", "pw 0.36 wav1 3 rng2 12 fine2 0.007 wav2 2 mix 0.42 hpf 0.042 cut 0.59 fenv 0.045 fkey 60 a1 0.018 d1 4.72 s1 0 a2 0.001 d2 0.38 s2 0.93 r2 0.06 lev 0.5", nullptr, nullptr },
    { "Progressive house", "Bajo progressive clásico", "pw 0.15 rng2 12 fine2 -1.44 mix 0.49 cut 0.63 res 0.22 fenv 0.005 fkey 60 a1 0.003 d1 0.63 s1 0.84 pol1 1 a2 0.019 d2 0.41 s2 1 r2 0.06 lev 0.566", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave eterno", "lrate 3.12 pw 0.093 pwm 0 sync 1 rng2 7 fine2 -8.89 wav2 2 mix 0.24 hpf 0.036 cut 0.62 res 0.095 fenv 0.44 fkey 60 a1 0.005 d1 5.83 s1 0 r1 0.5 a2 0.002 d2 0.57 s2 0.98 r2 0.2 lev 0.614", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave nocturno", "pw 0.26 wav1 2 fine2 16 wav2 0 mix 0.54 hpf 0.29 cut 0.3 res 0.059 fenv 0.79 fkey 60 a1 0.018 d1 2.54 s1 0 a2 0.002 d2 5.18 s2 0.51 r2 0.25 k2 1 lev 0.54", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave de carretera", "pw 0.27 wav1 2 rng2 12 fine2 1.27 wav2 0 mix 0.38 hpf 0.11 cut 0.54 res 0.12 fenv 0.61 fkey 60 a1 0.003 d1 4.54 s1 0 a2 0.005 d2 0.23 s2 1 r2 0.06 lev 0.45", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave seco", "pw 0.72 wav1 2 sync 1 rng2 13 fine2 3.04 mix 0.76 hpf 0.21 cut 0.2 res 0.23 fenv 0.86 fkey 60 a1 0.001 d1 1.13 s1 0 r1 0.4 a2 0.001 d2 10 s2 1 r2 0.2 lev 0.554", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave que se apaga", "pw 0.037 wav1 2 sync 1 fine2 4.77 wav2 0 mix 0.78 hpf 0.008 cut 0.6 res 0.062 slope 1 fenv 0.032 fkey 60 a1 0.74 d1 0.1 s1 0.76 r1 0.25 pol1 1 a2 0.003 d2 1 s2 0.12 r2 0.25 lev 0.643", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave con filtro", "pw 0.43 wav1 2 sync 1 rng2 10 fine2 16 wav2 2 mix 0.6 hpf 0.031 cut 0.24 res 0.53 slope 1 fenv 0.59 fkey 60 a1 0.005 d1 0.93 s1 0 r1 0.2 a2 0.01 d2 0.84 s2 0 r2 0.12 lev 0.643", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave de neón", "pw 0.88 wav1 3 fine2 15.49 mix 0.99 hpf 0.083 cut 0.89 res 0.8 fenv 0.14 fkey 60 a1 4.53 d1 9.41 s1 0.32 r1 0.5 pol1 1 a2 0.008 d2 7.44 s2 0 r2 0.2 lev 0.733", nullptr, nullptr },
    { "Synthwave", "Bajo synthwave apretado", "pw 0.017 pwm 2 sync 1 rng2 12 fine2 -7.73 wav2 0 mix 0.53 hpf 0.27 cut 0.28 res 0.32 fenv 0.87 fkey 60 a1 0.001 d1 0.86 s1 0 a2 0.001 d2 1.85 s2 0.21 r2 0.25 k2 1 lev 0.65", nullptr, nullptr },
};
static const int kPresets = (int) (sizeof (presets) / sizeof (presets[0]));
}
