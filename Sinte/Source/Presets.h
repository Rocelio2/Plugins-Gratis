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
    { "Metales", "Metal suave", "fine2 5 cut 0.3 res 0.05 fenv 0.36 a1 0.12 d1 1.2 s1 0.5 r1 0.5 a2 0.06 s2 0.9 r2 0.5", nullptr, nullptr },
    { "Metales", "Metal grande ochentero", "rng1 1 rng2 -12 fine2 7 cut 0.38 res 0.12 fenv 0.45 a1 0.03 d1 0.5 s1 0.55 r1 0.4 a2 0.01 s2 0.9 r2 0.4", nullptr, nullptr },
    { "Metales", "Golpe de metal", "fine2 8 cut 0.32 res 0.15 fenv 0.5 a1 0.012 d1 0.35 s1 0.2 r1 0.25 a2 0.004 d2 0.7 s2 0.5 r2 0.25", nullptr, nullptr },
    { "Metales", "Metal con azar", "lrate 7 lwav 3 fine2 6 cut 0.42 res 0.35 fenv 0.3 flfo 0.6 a1 0.05 d1 0.8 s1 0.6 r1 0.4 a2 0.03 s2 0.9 r2 0.4", nullptr, nullptr },

    { "Cuerdas", "Cuerdas graves", "wav1 1 wav2 1 rng1 0 rng2 0 fine2 7 mlfo 0.06 lrate 5.2 cut 0.6 a2 0.35 s2 0.95 r2 0.9 lev 0.75", nullptr, nullptr },
    { "Cuerdas", "Cuerdas medias", "fine2 8 mlfo 0.07 lrate 5.5 hpf 0.35 cut 0.68 a2 0.4 s2 0.95 r2 1.1", nullptr, nullptr },
    { "Cuerdas", "Cuerdas altas", "rng1 2 rng2 0 fine2 9 mlfo 0.07 lrate 5.8 hpf 0.45 cut 0.76 a2 0.45 s2 0.95 r2 1.3", nullptr, nullptr },
    { "Cuerdas", "Cuerdas cálidas", "wav1 2 wav2 1 pw 0.7 pwm 0 lrate 0.7 fine2 6 cut 0.52 a2 0.7 s2 0.95 r2 1.8", nullptr, nullptr },
    { "Cuerdas", "Conjunto PWM", "wav1 2 wav2 2 pw 0.75 pwm 0 lrate 0.9 fine2 9 hpf 0.25 cut 0.66 a2 0.5 s2 1 r2 1.5", nullptr, nullptr },

    { "Colchones", "Colchón resonante", "sync 1 rng2 7 cut 0.5 res 0.6 fenv 0.3 pol1 1 a1 0.01 d1 4 s1 0.1 r1 3 a2 0.02 d2 3 s2 0.8 r2 2.5", nullptr, nullptr },
    { "Colchones", "Nube lenta", "fine2 10 lrate 0.15 flfo 0.4 cut 0.45 res 0.25 a2 1.8 s2 1 r2 4", nullptr, nullptr },
    { "Colchones", "Cristal", "wav1 0 wav2 0 rng1 1 rng2 12 fine2 5 xmod 0.12 cut 0.72 a2 0.5 d2 3 s2 0.7 r2 3", nullptr, nullptr },
    { "Colchones", "Atardecer", "wav1 2 pw 0.6 pwm 0 lrate 0.4 rng2 -12 fine2 6 cut 0.42 res 0.2 fenv 0.18 a1 2 d1 4 s1 0.4 r1 3 a2 0.9 s2 0.95 r2 3", nullptr, nullptr },
    { "Colchones", "Coro", "wav1 2 wav2 0 pw 0.5 rng2 0 mlfo 0.1 lrate 5 ldel 0.8 cut 0.55 res 0.5 hpf 0.3 a2 0.4 s2 0.9 r2 1.2", nullptr, nullptr },
    { "Colchones", "Barrido", "fine2 8 cut 0.25 res 0.45 fenv 0.45 a1 3 d1 5 s1 0.3 r1 4 a2 0.6 s2 1 r2 3.5", nullptr, nullptr },

    { "Solistas", "Solo con sync", "sync 1 rng2 12 mix 0.8 menv 0.6 mdst 2 cut 0.85 a1 0.003 d1 1.4 s1 0.1 r1 0.4 s2 1 r2 0.2 asg 0", nullptr, nullptr },
    { "Solistas", "Barrido con sync", "sync 1 rng2 5 mix 0.85 menv 0.7 mdst 2 cut 0.82 res 0.15 a1 0.9 d1 2.5 s1 0.2 r1 0.5 s2 1 r2 0.3 asg 1", nullptr, nullptr },
    { "Solistas", "Solo suave", "wav1 3 wav2 1 mix 0.4 fine2 4 mlfo 0.13 lrate 5.6 ldel 0.7 cut 0.52 fenv 0.15 d1 0.6 s1 0.4 s2 0.95 r2 0.2 asg 0", nullptr, nullptr },
    { "Solistas", "Solo gordo", "rng2 -12 fine2 5 cut 0.6 res 0.2 fenv 0.2 d1 0.4 s1 0.4 s2 0.95 r2 0.18 asg 1", nullptr, nullptr },
    { "Solistas", "Silbido", "wav1 0 wav2 0 mlfo 0.12 lrate 5.4 ldel 0.5 rng1 2 rng2 12 cut 0.68 a2 0.05 s2 0.9 r2 0.25 asg 0", nullptr, nullptr },
    { "Solistas", "Unison enorme", "fine2 9 cut 0.78 res 0.1 s2 1 r2 0.35 asg 1", nullptr, nullptr },

    { "Bajos", "Bajo redondo", "rng1 0 rng2 -12 wav1 3 wav2 1 fine2 3 cut 0.32 res 0.1 fenv 0.3 d1 0.35 s1 0.15 r1 0.15 d2 0.8 s2 0.7 r2 0.12 asg 0", nullptr, nullptr },
    { "Bajos", "Bajo punzante", "rng1 0 rng2 -12 fine2 4 cut 0.28 res 0.4 fenv 0.45 a1 0.001 d1 0.22 s1 0.05 r1 0.12 a2 0.001 d2 0.6 s2 0.6 r2 0.1 asg 0", nullptr, nullptr },
    { "Bajos", "Bajo unison", "rng1 0 rng2 -12 fine2 7 cut 0.42 res 0.2 fenv 0.3 d1 0.4 s1 0.2 s2 0.9 r2 0.15 asg 1", nullptr, nullptr },
    { "Bajos", "Bajo de goma", "rng1 0 wav1 2 wav2 2 pw 0.4 rng2 -12 cut 0.25 res 0.65 fenv 0.38 a1 0.02 d1 0.3 s1 0.1 r1 0.1 d2 0.7 s2 0.6 r2 0.1 asg 0", nullptr, nullptr },
    { "Bajos", "Subgrave", "rng1 0 wav1 0 wav2 0 rng2 -12 fine2 0 cut 0.5 s2 1 r2 0.12 asg 0", nullptr, nullptr },

    { "Teclas y cuerda pulsada", "Pulsado invertido", "fine2 6 cut 0.72 res 0.35 fenv 0.32 pol1 1 a1 0.001 d1 0.6 s1 0.2 r1 0.5 a2 0.001 d2 0.9 s2 0.3 r2 0.6", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Funk jugoso", "wav1 2 wav2 1 pw 0.5 cut 0.6 res 0.7 fenv 0.28 pol1 1 a1 0.03 d1 0.35 s1 0 r1 0.2 a2 0.001 d2 0.5 s2 0.2 r2 0.12", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Clavinete", "wav1 2 wav2 2 pw 0.8 fine2 3 hpf 0.45 cut 0.55 res 0.25 fenv 0.3 a1 0.001 d1 0.3 s1 0.1 a2 0.001 d2 0.7 s2 0.15 r2 0.08", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Clavecín", "wav1 2 wav2 2 pw 0.85 rng2 12 hpf 0.55 cut 0.9 a2 0.001 d2 1.5 s2 0 r2 0.15", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Piano eléctrico", "wav1 0 wav2 0 rng2 12 mix 0.35 fine2 2 cut 0.55 fenv 0.12 a1 0.001 d1 0.9 s1 0 a2 0.001 d2 2.5 s2 0.05 r2 0.3 vlfo 1 lrate 5", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Arpa", "wav1 1 wav2 0 rng2 12 cut 0.48 fenv 0.22 fkey 100 a1 0.001 d1 0.5 s1 0 a2 0.001 d2 1.6 s2 0 r2 1.4 k2 1", nullptr, nullptr },
    { "Teclas y cuerda pulsada", "Pizzicato", "fine2 5 cut 0.4 fenv 0.32 a1 0.001 d1 0.16 s1 0 r1 0.16 a2 0.001 d2 0.3 s2 0 r2 0.25", nullptr, nullptr },

    { "Órganos", "Órgano de barras", "wav1 0 wav2 0 rng1 0 rng2 7 fine2 0 cut 0.75 a2 0.002 s2 1 r2 0.05 mlfo 0.06 lrate 6.5", nullptr, nullptr },
    { "Órganos", "Órgano de combo", "wav1 3 wav2 2 pw 0.3 rng1 1 rng2 12 mlfo 0.1 lrate 6 cut 0.72 a2 0.002 s2 1 r2 0.04", nullptr, nullptr },
    { "Órganos", "Órgano de iglesia", "wav1 3 wav2 1 rng1 0 rng2 12 mix 0.42 fine2 3 cut 0.66 a2 0.05 s2 1 r2 0.5", nullptr, nullptr },

    { "Campanas", "Campana cruzada", "wav1 0 wav2 0 xmod 0.45 rng1 2 rng2 0 fine2 0 mix 0.68 cut 0.85 a2 0.001 d2 3 s2 0 r2 2.5", nullptr, nullptr },
    { "Campanas", "Gong", "wav1 0 wav2 0 rng1 0 rng2 6 xmod 0.6 mix 0.2 cut 0.55 fenv 0.2 a1 0.3 d1 4 s1 0 r1 4 a2 0.002 d2 7 s2 0 r2 6", nullptr, nullptr },
    { "Campanas", "Xilófono", "wav1 0 wav2 0 rng1 2 rng2 24 fine2 0 mix 0.3 cut 0.7 fenv 0.15 a1 0.001 d1 0.08 s1 0 a2 0.001 d2 0.45 s2 0 r2 0.4 k2 1", nullptr, nullptr },

    { "Efectos", "Viento", "wav2 3 mix 1 cut 0.5 res 0.8 lrate 0.12 flfo 0.6 fkey 100 a2 1.2 s2 1 r2 3", nullptr, nullptr },
    { "Efectos", "Pájaros", "wav1 0 low2 1 wav2 0 rng2 6 xmod 0.75 mix 0 rng1 3 mlfo 0.7 lrate 0.6 cut 0.85 a2 0.1 s2 0.8 r2 0.6", nullptr, nullptr },
    { "Efectos", "Computadora", "lwav 3 lrate 9 mlfo 0.9 wav1 3 wav2 2 cut 0.7 res 0.4 s2 1 r2 0.3", nullptr, nullptr },
    { "Efectos", "Despegue", "xmod 0.35 menv 0.65 a1 4 d1 8 s1 0.6 r1 6 cut 0.5 fenv 0.3 a2 1.5 s2 1 r2 6", nullptr, nullptr },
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
};
static const int kPresets = (int) (sizeof (presets) / sizeof (presets[0]));
}
