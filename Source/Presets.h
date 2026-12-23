#pragma once
#include "EffectChain.h"
#include <cstdlib>
#include <vector>

// active: letras de los efectos encendidos (minusculas = master). order: cadena completa (nullptr = la inicial).
// Lo que un preset no menciona vuelve a su valor inicial.
struct Preset { const char* category; const char* name; const char* active; const char* order; const char* values; };

inline const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> presets {
        { "Voces", "Natural", "REK", nullptr, "rmix=22 decay=1.6 size=22 pre=30 lowcut=200 comp=25 duck=25 high=1" },
        { "Voces", "Balada", "REK", nullptr, "rmix=32 decay=3.4 size=48 pre=55 warmth=55 lowcut=220 mid=-2 comp=30 duck=45" },
        { "Voces", "\xc3\x8dntima", "RK", nullptr, "rmix=16 decay=0.8 size=8 pre=12 attack=10 warmth=65 lowcut=180 width=75 comp=30" },
        { "Voces", "Pop brillante", "REK", nullptr, "rmix=26 decay=2.1 size=26 pre=40 warmth=20 lowcut=300 highcut=16000 high=3 comp=40 duck=40" },
        { "Voces", "Rap cercano", "RDK", nullptr, "rmix=14 decay=0.7 size=6 pre=20 attack=10 lowcut=300 dtime=110 dfb=10 dlevel=30 comp=45 duck=35" },
        { "Voces", "Eco y espacio", "RDK", nullptr, "rmix=26 decay=1.8 size=26 sync=3 dfb=30 dtone=40 dlevel=60 comp=20 duck=50" },
        { "Voces", "Coro celestial", "RCK", nullptr, "rmix=36 decay=5 size=55 shimmer=45 shtone=45 lowcut=260 cmix=35 comp=20 duck=35" },

        { "Bater\xc3\xad" "a", "Puerta 80s", "RGKS", "TANXWBMCDRGKSE", "rmix=42 decay=4 size=12 pre=0 attack=0 warmth=20 gate=280 comp=45 sdrive=25 smix=40" },
        { "Bater\xc3\xad" "a", "Caja gigante", "RGE", nullptr, "rmix=45 decay=5 size=30 pre=8 attack=10 warmth=15 gate=420 grel=40 low=-3 high=2" },
        { "Bater\xc3\xad" "a", "Sala real", "RK", nullptr, "rmix=22 decay=0.9 size=12 pre=5 attack=0 lowcut=150 comp=30" },
        { "Bater\xc3\xad" "a", "Percusi\xc3\xb3n dub", "RDS", "TANXSDWBMCRGEK", "rmix=35 decay=1.6 size=20 sync=3 dfb=60 dtone=25 dlevel=60 sdrive=40" },
        { "Bater\xc3\xad" "a", "Triturada", "RXK", "TANSWBMCDRXKGE", "rmix=30 decay=1.2 size=15 attack=0 xtype=2 xdrive=60 xmix=70 xout=-5 comp=80" },

        { "Guitarra", "Ac\xc3\xbastica natural", "RE", nullptr, "rmix=20 decay=1.5 size=20 pre=18 lowcut=180 low=-2" },
        { "Guitarra", "Limpia con chorus", "RC", nullptr, "rmix=30 decay=2.2 size=28 lowcut=160 crate=0.5 cdepth=45 cmix=60" },
        { "Guitarra", "Surf", "RS", nullptr, "rmix=35 decay=1.9 size=14 attack=0 warmth=30 motion=60 lowcut=250 sdrive=35 smix=50" },
        { "Guitarra", "Solo con eco", "RDK", nullptr, "rmix=30 decay=2.4 size=32 sync=2 dfb=35 dlevel=60 comp=25 duck=30" },
        { "Guitarra", "Post-rock infinito", "RDE", nullptr, "rmix=50 decay=12 size=75 attack=75 shimmer=40 sync=3 dfb=50 dlevel=70 lowcut=200 low=-3" },

        { "Piano y teclas", "Sala de conciertos", "R", nullptr, "rmix=28 decay=2.6 size=42 pre=25 warmth=50 lowcut=100" },
        { "Piano y teclas", "Piano so\xc3\xb1" "ador", "RK", nullptr, "rmix=42 decay=7 size=62 attack=65 shimmer=30 shtone=35 warmth=55 lowcut=180 duck=30 comp=20" },
        { "Piano y teclas", "El\xc3\xa9" "ctrico c\xc3\xa1lido", "RCS", nullptr, "rmix=28 decay=1.8 size=22 warmth=60 crate=0.8 cmix=50 sdrive=30 smix=50 stype=1" },
        { "Piano y teclas", "Teclas de casete", "RWM", nullptr, "rmix=30 decay=1.7 size=20 warmth=60 wdepth=45 mwear=55 mdrop=20" },

        { "Sintes y pads", "Pad inmenso", "RC", nullptr, "rmix=50 decay=10 size=85 attack=80 motion=60 warmth=40 cmix=45 cdepth=60" },
        { "Sintes y pads", "Lead ancho", "RD", nullptr, "rmix=26 decay=2 size=28 sync=4 ping=1 dfb=35 dlevel=55 lowcut=220" },
        { "Sintes y pads", "Arpegio flotante", "RDK", nullptr, "rmix=36 decay=4 size=45 sync=3 ping=1 dfb=45 dlevel=55 shimmer=25 duck=35 comp=20" },
        { "Sintes y pads", "Retro 84", "RCGK", nullptr, "rmix=40 decay=4 size=20 attack=0 warmth=20 crate=0.7 cmix=60 gate=450 sens=-40 grel=60 comp=35" },

        { "Bajo", "Aire sin barro", "RE", nullptr, "rmix=14 decay=1.1 size=12 lowcut=500 low=-9 mid=1" },
        { "Bajo", "Synth bass ancho", "RCE", nullptr, "rmix=20 decay=1.2 size=14 lowcut=400 low=-8 cmix=60 cdepth=35" },

        { "Cuerdas y vientos", "Orquesta", "R", nullptr, "rmix=32 decay=2.8 size=55 pre=30 attack=55 warmth=50 lowcut=90" },
        { "Cuerdas y vientos", "Cuerdas de cine", "RE", nullptr, "rmix=42 decay=6 size=72 attack=70 warmth=55 low=1 high=-1 shimmer=15 shtone=30" },
        { "Cuerdas y vientos", "Metales en estudio", "RK", nullptr, "rmix=22 decay=1.4 size=20 pre=20 warmth=35 lowcut=200 comp=30" },
        { "Cuerdas y vientos", "Flauta en catedral", "R", nullptr, "rmix=40 decay=8 size=90 pre=45 attack=60 warmth=65 lowcut=150" },

        { "Shimmer y ambiente", "Cielo abierto", "R", nullptr, "rmix=50 decay=8 size=70 attack=70 shimmer=65 shtone=55 motion=55 lowcut=200 highcut=14000" },
        { "Shimmer y ambiente", "\xc3\x93rgano de cristal", "R", nullptr, "rmix=55 decay=12 size=60 attack=80 shimmer=90 shtone=60 motion=50 lowcut=250" },
        { "Shimmer y ambiente", "Quintas al amanecer", "R", nullptr, "rmix=45 decay=7 size=65 attack=65 shimmer=55 shift=7 shtone=40 lowcut=180" },
        { "Shimmer y ambiente", "Arriba y abajo", "R", nullptr, "rmix=48 decay=9 size=75 attack=75 shimmer=70 shmode=1 shtone=45 lowcut=90" },
        { "Shimmer y ambiente", "Marea en reversa", "R", nullptr, "rmix=52 decay=8 size=80 attack=90 shimmer=75 shmode=2 shtone=50 lowcut=200" },
        { "Shimmer y ambiente", "Abismo", "R", nullptr, "rmix=50 decay=14 size=100 attack=85 shimmer=60 shift=-12 warmth=70 highcut=6000 lowcut=40" },

        { "Voces con afinaci\xc3\xb3n", "Autotune trap", "ARDK", nullptr, "atscale=2 atspeed=0 rmix=22 decay=1.8 size=22 lowcut=250 sync=3 dfb=25 dlevel=22 comp=25 duck=35" },
        { "Voces con afinaci\xc3\xb3n", "Afinaci\xc3\xb3n discreta", "TRK", nullptr, "tuamt=80 tuspeed=110 tutol=8 rmix=18 decay=1.5 size=20 pre=25 lowcut=200 comp=20 duck=25" },
        { "Voces con afinaci\xc3\xb3n", "Robot", "AXCR", nullptr, "atspeed=0 xtype=3 xdrive=30 xmix=50 cmix=40 rmix=16 decay=1.2 size=14" },
        { "Voces con afinaci\xc3\xb3n", "Voz grave de villano", "AXR", nullptr, "attrans=-5 atspeed=20 xtype=3 xdrive=35 xmix=60 rmix=24 decay=2.5 size=40" },

        { "Retro y lo-fi", "Beat polvoriento", "NWBMK", nullptr, "nlevel=45 wdepth=25 bbits=10 brate=20000 mwear=35 mdrop=15 comp=40 compto=1" },
        { "Retro y lo-fi", "Casete olvidado", "NWM", nullptr, "ntype=1 nlevel=50 wdepth=60 wflut=45 mwear=65 mdrop=45" },
        { "Retro y lo-fi", "Radio vieja", "NXEM", nullptr, "ntype=2 nlevel=35 xtype=0 xdrive=45 xlow=350 mwear=50 mdrop=30 low=-12 mid=5 high=-8 eqto=1" },
        { "Retro y lo-fi", "Consola de 8 bits", "BD", nullptr, "bbits=5 brate=8000 bsmooth=20 bmix=100 sync=4 dfb=30 dlevel=30" },
        { "Retro y lo-fi", "Ventana con lluvia", "NWR", nullptr, "ntype=3 nlevel=55 nfollow=10 wdepth=30 rmix=35 decay=4 size=50 warmth=65" },

        { "Creativo", "Muro de fuzz", "XRK", nullptr, "xtype=1 xdrive=65 xtone=55 rmix=35 decay=5 size=60 attack=60 comp=50 compto=1" },
        { "Creativo", "Bajo el agua", "RCEW", nullptr, "rmix=70 decay=5 size=50 attack=60 highcut=2500 cdepth=90 crate=0.3 cmix=80 high=-10 eqto=1 wdepth=45" },
        { "Creativo", "Pliegues", "XCDR", nullptr, "xtype=4 xdrive=45 xmix=60 cmix=50 sync=3 ping=1 dfb=50 dlevel=45 rmix=40 decay=6 size=65" },

        { "M\xc3\xa1ster", "Pulido suave", "sqkl", nullptr, "rsdepth=30 qcut=25 qhigh=1 qlow=0.5 kthr=-14 kratio=1.6 katk=30 kmake=1 lgain=2" },
        { "M\xc3\xa1ster", "Fuerte y firme", "qkl", nullptr, "qcut=28 qlow=1 qm1=-1 qhigh=1.5 kthr=-18 kratio=2.5 katk=15 kmake=3 lgain=6" },
        { "M\xc3\xa1ster", "Quitar aspereza", "s", nullptr, "rsdepth=60 rssens=60 rslow=1500 rshigh=12000" },
        { "M\xc3\xa1ster", "Cinta c\xc3\xa1lida", "Sqkl", nullptr, "stype=1 sdrive=15 smix=40 qlow=1 qhigh=-1 qana=60 kthr=-16 kratio=2 kmake=1 kana=60 lgain=2" },
    };
    return presets;
}

// Convierte un preset en valores y orden. Devuelve false si tiene un nombre o valor no valido.
inline bool readPreset (const Preset& preset, EffectChain::Values& v, Order& order)
{
    v = EffectChain::defaults();
    for (int m = 0; m < kAllModules; ++m)
        v[(size_t) (pOnReverb + m)] = 0.f;
    for (const char* a = preset.active; *a != 0; ++a)
    {
        const int m = moduleFromLetter (*a);
        if (m < 0) return false;
        v[(size_t) (pOnReverb + m)] = 1.f;
    }
    for (const char* s = preset.values; *s != 0;)
    {
        const char* eq = std::strchr (s, '=');
        if (eq == nullptr) return false;
        const int p = findParam (s, (std::size_t) (eq - s));
        char* end = nullptr;
        const float x = std::strtof (eq + 1, &end);
        if (p < 0 || end == eq + 1 || x < kParams[p].min || x > kParams[p].max) return false;
        v[(size_t) p] = x;
        s = end;
        while (*s == ' ') ++s;
    }
    return packOrder (preset.order != nullptr ? preset.order : kDefaultOrder, order);
}
