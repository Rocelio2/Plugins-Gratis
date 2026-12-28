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
        { "Voces", "Natural", "R", nullptr, "rmix=22 decay=1.6 size=22 pre=30 lowcut=200 rcomp=25 rduck=19 rhigh=1" },
        { "Voces", "Balada", "R", nullptr, "rmix=32 decay=3.4 size=48 pre=55 warmth=55 lowcut=220 rmid=-2 rcomp=30 rduck=34" },
        { "Voces", "\xc3\x8dntima", "R", nullptr, "rmix=16 decay=0.8 size=8 pre=12 attack=10 warmth=65 lowcut=180 width=75 rcomp=30" },
        { "Voces", "Pop brillante", "R", nullptr, "rmix=26 decay=2.1 size=26 pre=40 warmth=20 lowcut=300 highcut=16000 rhigh=3 rcomp=40 rduck=30" },
        { "Voces", "Rap cercano", "RD", nullptr, "rmix=14 decay=0.7 size=6 pre=20 attack=10 lowcut=300 dtime=110 dfb=10 dlevel=30 rcomp=45 rduck=26" },
        { "Voces", "Eco y espacio", "RD", nullptr, "rmix=26 decay=1.8 size=26 sync=3 dfb=30 dtone=40 dlevel=60 rcomp=20 rduck=38" },
        { "Voces", "Coro celestial", "RC", nullptr, "rmix=36 decay=5 size=55 shimmer=45 shtone=45 lowcut=260 cmix=35 rcomp=20 rduck=26" },
        { "Voces", "Plate cl\xc3\xa1sico", "R", nullptr, "rtype=1 rmix=26 decay=2.5 size=45 pre=15 warmth=40 lowcut=180 rduck=20" },
        { "Voces", "Plate moderno", "R", nullptr, "rtype=1 rmix=24 decay=1.5 size=30 pre=60 warmth=25 lowcut=300 rhigh=2 rduck=35" },
        { "Voces", "C\xc3\xa1mara de soul", "R", nullptr, "rtype=3 rmix=24 decay=1.7 size=40 pre=25 warmth=60 lowcut=200 rduck=15" },
        { "Voces", "Rebote rockabilly", "DSR", nullptr, "dtime=135 dfb=0 dlevel=50 dtone=45 stype=1 sdrive=25 smix=50 rtype=5 rmix=10 decay=1.2" },
        { "Voces", "Siempre al frente", "RD", nullptr, "rtype=1 rmix=34 decay=3 size=50 lowcut=250 rduck=75 rdrel=350 sync=2 dfb=35 dlevel=45 dduck=85 ddrel=400" },
        { "Voces", "Pop de ensue\xc3\xb1o", "RCD", nullptr, "rtype=4 rmix=42 decay=5 size=45 lowcut=250 rduck=35 cmix=40 cdepth=45 sync=3 dfb=40 dlevel=35 dduck=50" },
        { "Voces", "Trap oscuro", "RD", nullptr, "rtype=1 rmix=24 decay=2 size=30 warmth=70 highcut=6000 lowcut=300 rduck=45 sync=2 dfb=30 dlevel=35 dtone=25 dduck=70 ping=1" },
        { "Voces", "Voz grave con cuerpo", "IR", nullptr, "isemi=-4 rtype=1 rmix=18 decay=1.8 size=35 lowcut=220 rduck=30" },

        { "Bater\xc3\xad" "a", "Puerta 80s", "RGS", "TANXWBMCDRGKSE", "rmix=42 decay=4 size=12 pre=0 attack=0 warmth=20 gate=280 rcomp=45 sdrive=25 smix=40" },
        { "Bater\xc3\xad" "a", "Caja gigante", "RG", nullptr, "rmix=45 decay=5 size=30 pre=8 attack=10 warmth=15 gate=420 grel=40 rlow=-3 rhigh=2" },
        { "Bater\xc3\xad" "a", "Sala real", "R", nullptr, "rmix=22 decay=0.9 size=12 pre=5 attack=0 lowcut=150 rcomp=30" },
        { "Bater\xc3\xad" "a", "Percusi\xc3\xb3n dub", "RDS", "TANXSDWBMCRGEK", "rmix=35 decay=1.6 size=20 sync=3 dfb=60 dtone=25 dlevel=60 sdrive=40" },
        { "Bater\xc3\xad" "a", "Triturada", "RXK", "TANSWBMCDRXKGE", "rmix=30 decay=1.2 size=15 attack=0 xtype=2 xdrive=60 xmix=70 xout=-5 comp=80" },
        { "Bater\xc3\xad" "a", "Plate en la caja", "R", nullptr, "rtype=1 rmix=30 decay=1.4 size=30 pre=0 warmth=35 lowcut=250" },
        { "Bater\xc3\xad" "a", "Habitaci\xc3\xb3n de rock", "R", nullptr, "rtype=2 rmix=32 decay=0.6 size=45 pre=0 lowcut=90 rcomp=45" },
        { "Bater\xc3\xad" "a", "C\xc3\xa1mara de funk", "RS", nullptr, "rtype=3 rmix=24 decay=0.9 size=25 pre=5 lowcut=150 stype=1 sdrive=25 smix=50" },
        { "Bater\xc3\xad" "a", "Muelle de reggae", "RD", nullptr, "rtype=5 rmix=32 decay=2 lowcut=300 sync=3 dfb=55 dlevel=40 dtone=30" },

        { "Guitarra", "Ac\xc3\xbastica natural", "R", nullptr, "rmix=20 decay=1.5 size=20 pre=18 lowcut=180 rlow=-2" },
        { "Guitarra", "Limpia con chorus", "RC", nullptr, "rmix=30 decay=2.2 size=28 lowcut=160 crate=0.5 cdepth=45 cmix=60" },
        { "Guitarra", "Surf", "RS", nullptr, "rmix=35 decay=1.9 size=14 attack=0 warmth=30 motion=60 lowcut=250 sdrive=35 smix=50" },
        { "Guitarra", "Solo con eco", "RD", nullptr, "rmix=30 decay=2.4 size=32 sync=2 dfb=35 dlevel=60 rcomp=25 rduck=23" },
        { "Guitarra", "Post-rock infinito", "RD", nullptr, "rmix=50 decay=12 size=75 attack=75 shimmer=40 sync=3 dfb=50 dlevel=70 lowcut=200 rlow=-3" },
        { "Guitarra", "Muelle de amplificador", "R", nullptr, "rtype=5 rmix=28 decay=2 lowcut=200" },
        { "Guitarra", "Muro de zapatos", "XRCW", nullptr, "xtype=1 xdrive=45 xtone=50 xmix=70 xout=-3 rtype=4 rmix=52 decay=5 size=40 attack=80 cmix=40 wdepth=35" },
        { "Guitarra", "Tr\xc3\xa9molo del oeste", "VR", nullptr, "vrate=5.5 vdepth=65 rtype=5 rmix=35 decay=2.6" },
        { "Guitarra", "Solo gigante", "RDS", nullptr, "sdrive=35 rtype=4 rmix=32 decay=4 size=40 rduck=45 sync=2 dfb=40 dlevel=45 dduck=55" },

        { "Piano y teclas", "Sala de conciertos", "R", nullptr, "rmix=28 decay=2.6 size=42 pre=25 warmth=50 lowcut=100" },
        { "Piano y teclas", "Piano so\xc3\xb1" "ador", "R", nullptr, "rmix=42 decay=7 size=62 attack=65 shimmer=30 shtone=35 warmth=55 lowcut=180 rduck=23 rcomp=20" },
        { "Piano y teclas", "El\xc3\xa9" "ctrico c\xc3\xa1lido", "RCS", nullptr, "rmix=28 decay=1.8 size=22 warmth=60 crate=0.8 cmix=50 sdrive=30 smix=50 stype=1" },
        { "Piano y teclas", "Teclas de casete", "RWM", nullptr, "rmix=30 decay=1.7 size=20 warmth=60 wdepth=45 mwear=55 mdrop=20" },
        { "Piano y teclas", "Piano de catedral", "R", nullptr, "rtype=4 rmix=38 decay=5.5 size=45 pre=35 lowcut=150 rduck=25" },
        { "Piano y teclas", "Balada con plate", "R", nullptr, "rtype=1 rmix=26 decay=2.8 size=50 pre=30 warmth=45 lowcut=160" },

        { "Sintes y pads", "Pad inmenso", "RC", nullptr, "rmix=50 decay=10 size=85 attack=80 motion=60 warmth=40 cmix=45 cdepth=60" },
        { "Sintes y pads", "Lead ancho", "RD", nullptr, "rmix=26 decay=2 size=28 sync=4 ping=1 dfb=35 dlevel=55 lowcut=220" },
        { "Sintes y pads", "Arpegio flotante", "RD", nullptr, "rmix=36 decay=4 size=45 sync=3 ping=1 dfb=45 dlevel=55 shimmer=25 rduck=26 rcomp=20" },
        { "Sintes y pads", "Retro 84", "RCG", nullptr, "rmix=40 decay=4 size=20 attack=0 warmth=20 crate=0.7 cmix=60 gate=450 sens=-40 grel=60 rcomp=35" },
        { "Sintes y pads", "Techno dub", "DFHR", nullptr, "fcut=1800 fres=30 flfo=25 flrate=0.08 hrate=0.15 hmix=60 sync=3 dfb=68 dlevel=55 dtone=30 rtype=4 rmix=35 decay=5 size=40" },
        { "Sintes y pads", "Pasillo de vapor", "FWRC", nullptr, "fcut=3200 wdepth=40 wrate=0.5 cmix=50 rtype=1 rmix=45 decay=4.5 size=70 warmth=60" },

        { "Bajo", "Aire sin barro", "R", nullptr, "rmix=14 decay=1.1 size=12 lowcut=500 rlow=-9 rmid=1" },
        { "Bajo", "Synth bass ancho", "RC", nullptr, "rmix=20 decay=1.2 size=14 lowcut=400 rlow=-8 cmix=60 cdepth=35" },
        { "Bajo", "Deja paso al bombo", "K", nullptr, "compsrc=1 comp=45 catk=4 crel=120" },
        { "Bajo", "A contratiempo", "PS", nullptr, "pshape=0 pdiv=2 pdepth=85 pcurve=60 sdrive=25 smix=50" },

        { "Cuerdas y vientos", "Orquesta", "R", nullptr, "rmix=32 decay=2.8 size=55 pre=30 attack=55 warmth=50 lowcut=90" },
        { "Cuerdas y vientos", "Cuerdas de cine", "R", nullptr, "rmix=42 decay=6 size=72 attack=70 warmth=55 rlow=1 rhigh=-1 shimmer=15 shtone=30" },
        { "Cuerdas y vientos", "Metales en estudio", "R", nullptr, "rmix=22 decay=1.4 size=20 pre=20 warmth=35 lowcut=200 rcomp=30" },
        { "Cuerdas y vientos", "Flauta en catedral", "R", nullptr, "rmix=40 decay=8 size=90 pre=45 attack=60 warmth=65 lowcut=150" },

        { "Shimmer y ambiente", "Cielo abierto", "R", nullptr, "rmix=50 decay=8 size=70 attack=70 shimmer=65 shtone=55 motion=55 lowcut=200 highcut=14000" },
        { "Shimmer y ambiente", "\xc3\x93rgano de cristal", "R", nullptr, "rmix=55 decay=12 size=60 attack=80 shimmer=90 shtone=60 motion=50 lowcut=250" },
        { "Shimmer y ambiente", "Quintas al amanecer", "R", nullptr, "rmix=45 decay=7 size=65 attack=65 shimmer=55 shift=7 shtone=40 lowcut=180" },
        { "Shimmer y ambiente", "Arriba y abajo", "R", nullptr, "rmix=48 decay=9 size=75 attack=75 shimmer=70 shmode=1 shtone=45 lowcut=90" },
        { "Shimmer y ambiente", "Marea en reversa", "R", nullptr, "rmix=52 decay=8 size=80 attack=90 shimmer=75 shmode=2 shtone=50 lowcut=200" },
        { "Shimmer y ambiente", "Abismo", "R", nullptr, "rmix=50 decay=14 size=100 attack=85 shimmer=60 shift=-12 warmth=70 highcut=6000 lowcut=40" },

        { "Reverbs masivas", "Catedral de piedra", "R", nullptr, "rtype=4 rmix=50 decay=9 size=70 pre=45 attack=60 warmth=60 lowcut=120" },
        { "Reverbs masivas", "Espacio infinito", "R", nullptr, "rtype=4 rmix=58 decay=26 size=100 attack=90 motion=70 warmth=35 lowcut=150 rduck=20" },
        { "Reverbs masivas", "Muro de shimmer", "R", nullptr, "rtype=6 rmix=58 decay=14 size=85 attack=85 shimmer=70 shtone=60 lowcut=220" },
        { "Reverbs masivas", "Plate gigante", "R", nullptr, "rtype=1 rmix=50 decay=9 size=100 pre=20 attack=20 warmth=25 lowcut=200" },
        { "Reverbs masivas", "Ca\xc3\xb1\xc3\xb3n", "DR", nullptr, "sync=2 dfb=50 dlevel=45 dtone=35 rtype=4 rmix=48 decay=11 size=80 pre=120 lowcut=180" },
        { "Reverbs masivas", "Caverna profunda", "R", nullptr, "rtype=4 rmix=52 decay=16 size=95 warmth=85 highcut=4500 lowcut=50 shimmer=30 shift=-12" },
        { "Reverbs masivas", "Nube que respira", "PR", "TANXSOFWBMHVCDRPGEKZ", "rtype=6 rmix=55 decay=12 size=80 attack=85 lowcut=200 pshape=3 pdiv=1 pdepth=55" },
        { "Reverbs masivas", "Gigante que da paso", "R", nullptr, "rtype=4 rmix=60 decay=14 size=90 attack=70 lowcut=200 rduck=80 rdrel=600" },
        { "Reverbs masivas", "Tormenta lejana", "RXF", "TANSOWBMHVCDRXFGEKPZ", "rtype=4 rmix=60 decay=13 size=90 xtype=3 xdrive=30 xmix=40 xout=-4 fcut=2500 flfo=30 flrate=0.07" },

        { "Voces con afinaci\xc3\xb3n", "Voz trap afinada", "ARD", nullptr, "atscale=2 atspeed=0 rmix=22 decay=1.8 size=22 lowcut=250 sync=3 dfb=25 dlevel=22 rcomp=25 rduck=26" },
        { "Voces con afinaci\xc3\xb3n", "Afinaci\xc3\xb3n discreta", "AR", nullptr, "atmode=0 atamt=80 atnspeed=110 attol=8 rmix=18 decay=1.5 size=20 pre=25 lowcut=200 rcomp=20 rduck=19" },
        { "Voces con afinaci\xc3\xb3n", "Robot", "AXCR", nullptr, "atspeed=0 xtype=3 xdrive=30 xmix=50 cmix=40 rmix=16 decay=1.2 size=14" },
        { "Voces con afinaci\xc3\xb3n", "Voz grave de villano", "AXR", nullptr, "attrans=-5 atspeed=20 xtype=3 xdrive=35 xmix=60 rmix=24 decay=2.5 size=40" },

        { "Retro y lo-fi", "Beat polvoriento", "NWBMK", nullptr, "nlevel=45 wdepth=25 bbits=10 brate=20000 mwear=35 mdrop=15 comp=40" },
        { "Retro y lo-fi", "Casete olvidado", "NWM", nullptr, "ntype=1 nlevel=50 wdepth=60 wflut=45 mwear=65 mdrop=45" },
        { "Retro y lo-fi", "Radio vieja", "NXEM", nullptr, "ntype=2 nlevel=35 xtype=0 xdrive=45 xlow=350 mwear=50 mdrop=30 low=-12 mid=5 high=-8" },
        { "Retro y lo-fi", "Consola de 8 bits", "BD", nullptr, "bbits=5 brate=8000 bsmooth=20 bmix=100 sync=4 dfb=30 dlevel=30" },
        { "Retro y lo-fi", "Ventana con lluvia", "NWR", nullptr, "ntype=3 nlevel=55 nfollow=10 wdepth=30 rmix=35 decay=4 size=50 warmth=65" },

        { "Retro y lo-fi", "Beats para estudiar", "NWFMP", nullptr, "nlevel=42 wdepth=30 fcut=3800 fres=10 mwear=30 mdrop=10 pdepth=35" },
        { "Retro y lo-fi", "Piano de madrugada", "NWFVR", nullptr, "ntype=1 nlevel=35 wdepth=40 fcut=2600 vrate=3.5 vdepth=30 rmix=28 decay=2.4 size=30 warmth=65" },
        { "Retro y lo-fi", "Sample de vinilo", "NOWS", nullptr, "nlevel=55 otype=2 omix=75 omono=60 wdepth=25 wrate=0.55 stype=1 sdrive=25" },
        { "Retro y lo-fi", "Llamada perdida", "ONR", nullptr, "otype=1 odrive=45 ntype=2 nlevel=25 rmix=18 decay=1.4 size=18" },
        { "Retro y lo-fi", "Teclas con tr\xc3\xa9molo", "VSR", nullptr, "vrate=5 vdepth=60 vpan=100 stype=1 sdrive=25 smix=50 rmix=20 decay=1.8 size=22" },
        { "Retro y lo-fi", "Phaser so\xc3\xb1oliento", "HWR", nullptr, "hrate=0.25 hdepth=75 wdepth=30 rmix=30 decay=3 size=40" },
        { "Retro y lo-fi", "Tarde nublada", "FPRC", nullptr, "fcut=1800 flfo=20 flrate=0.1 pdepth=70 pcurve=40 rmix=40 decay=4 size=55 cmix=35" },
        { "Retro y lo-fi", "Ralentizado con reverb", "IWR", nullptr, "isemi=-3 wdepth=25 rtype=1 rmix=38 decay=4 size=60 warmth=55 lowcut=180" },

        { "Movimiento y sidechain", "House cl\xc3\xa1sico", "P", nullptr, "pshape=0 pdiv=2 pdepth=80 pcurve=70" },
        { "Movimiento y sidechain", "Trance largo", "PR", nullptr, "pshape=1 pdiv=2 pdepth=90 pcurve=90 rmix=30 decay=4 size=60" },
        { "Movimiento y sidechain", "Techno seco", "P", nullptr, "pshape=2 pdiv=2 pdepth=95 pcurve=60" },
        { "Movimiento y sidechain", "Olas tranquilas", "PF", nullptr, "pshape=3 pdiv=1 pdepth=65 fcut=6000 flfo=20 flrate=0.1" },
        { "Movimiento y sidechain", "Entrecortado", "PR", nullptr, "pshape=4 pdiv=3 pdepth=100 pcurve=45 rtype=1 rmix=22 decay=1.5" },
        { "Movimiento y sidechain", "Doble golpe", "P", nullptr, "pshape=5 pdiv=2 pdepth=80 pcurve=70" },
        { "Movimiento y sidechain", "Disco filtrado", "PFH", nullptr, "pshape=0 pdepth=75 fcut=2200 fres=45 flfo=40 flrate=0.12 hmix=50" },
        { "Movimiento y sidechain", "Reverb que bombea", "RP", nullptr, "rtype=1 rmix=55 decay=5 size=80 lowcut=200 pshape=1 pdepth=80 pcurve=75" },

        { "Creativo", "Muro de fuzz", "XRK", nullptr, "xtype=1 xdrive=65 xtone=55 rmix=35 decay=5 size=60 attack=60 comp=50" },
        { "Creativo", "Bajo el agua", "RCEW", nullptr, "rmix=70 decay=5 size=50 attack=60 highcut=2500 cdepth=90 crate=0.3 cmix=80 high=-10 wdepth=45" },
        { "Creativo", "Pliegues", "XCDR", nullptr, "xtype=4 xdrive=45 xmix=60 cmix=50 sync=3 ping=1 dfb=50 dlevel=45 rmix=40 decay=6 size=65" },
        // Al final, para no mover el numero de los demas en los proyectos guardados
        { "Bater\xc3\xad" "a por estilo", "80s: caja con puerta", "EKRG", "EKRGYTA2INXS3OFWBMHVCQDJU1LPZ", "low=2 lowf=70 mid=2 midf=3500 high=2 highf=9000 cmod=5 cratio=4 comp=30 rmix=34 decay=3 size=18 pre=0 attack=0 warmth=20 lowcut=220 gate=300 grel=30 rcomp=40" },
        { "Bater\xc3\xad" "a por estilo", "80s: caja de ritmos", "EKC", "EKCYTA2INXS3OFWBMHVQDRGJU1LPZ", "low=2 lowf=60 high=3 highf=8000 cmod=1 cratio=4 comp=30 catk=12 crel=80 cmode=2 cmix=18" },
        { "Bater\xc3\xad" "a por estilo", "90s: boom bap", "BSEK", "BSEKYTA2INX3OFWMHVCQDRGJU1LPZ", "btype=1 bmix=60 stype=1 sdrive=30 smix=50 low=3 lowf=75 eqm2f=400 eqm2=-2 high=-1.5 highf=9000 cmod=5 cratio=4 comp=38 catk=20 crel=90" },
        { "Bater\xc3\xad" "a por estilo", "90s: rock alternativo", "EKR", "EKRYTA2INXS3OFWBMHVCQDGJU1LPZ", "low=2.5 lowf=70 eqm2f=420 eqm2=-4 mid=3 midf=4200 high=2 highf=9000 cmod=1 cratio=4 comp=40 catk=15 crel=70 rtype=2 rmix=22 decay=0.6 size=40 pre=0 lowcut=120" },
        { "Bater\xc3\xad" "a por estilo", "90s: house", "EKS", "EKSYTA2INX3OFWBMHVCQDRGJU1LPZ", "low=3 lowf=55 high=2.5 highf=10000 cmod=3 cratio=4 comp=32 catk=30 crel=100 sdrive=20 smix=40" },
        { "Bater\xc3\xad" "a por estilo", "90s: jungle", "BEK", "BEKYTA2INXS3OFWMHVCQDRGJU1LPZ", "btype=1 bmix=45 low=2.5 lowf=80 mid=2 midf=5000 cmod=1 cratio=8 comp=48 catk=8 crel=50" },
        { "Bater\xc3\xad" "a por estilo", "2000s: pop potente", "EKU", "EKUYTA2INXS3OFWBMHVCQDRGJ1LPZ", "low=2 lowf=60 eqm2f=350 eqm2=-3 mid=2 midf=4500 high=2 highf=11000 cmod=9 cratio=4 comp=32 catk=30 crel=100 udepth=12" },
        { "Bater\xc3\xad" "a por estilo", "Rap: bombo y caja al frente", "ESK", "ESKYTA2INX3OFWBMHVCQDRGJU1LPZ", "eqhp=28 low=3 lowf=60 eqm2f=350 eqm2=-3 mid=2.5 midf=3800 stype=3 sdrive=25 smix=45 cmod=5 cratio=4 comp=36 catk=25 crel=90" },
        { "Bater\xc3\xad" "a por estilo", "Trap: grave y hats limpios", "ESU", "ESUYTA2INX3OFWBMHVCQDRGKJ1LPZ", "eqhp=24 low=3 lowf=50 eqm2f=320 eqm2=-4 high=3 highf=10000 stype=2 sdrive=25 smix=30 udepth=14" },
        { "Bater\xc3\xad" "a por estilo", "Drill", "ESK", "ESKYTA2INX3OFWBMHVCQDRGJU1LPZ", "eqhp=26 low=3.5 lowf=48 eqm2f=300 eqm2=-3 mid=2 midf=5500 stype=1 sdrive=35 smix=45 cmod=1 cratio=4 comp=28 catk=20 crel=70" },
        { "Bater\xc3\xad" "a por estilo", "Reguet\xc3\xb3n", "ESK", "ESKYTA2INX3OFWBMHVCQDRGJU1LPZ", "eqhp=28 low=3 lowf=58 eqm2f=380 eqm2=-3 mid=2.5 midf=3000 high=1.5 highf=9000 sdrive=25 smix=45 cmod=5 cratio=4 comp=32 catk=22 crel=90" },
        { "Bater\xc3\xad" "a por estilo", "Funk seco de los 70", "SEK", "SEKYTA2INX3OFWBMHVCQDRGJU1LPZ", "stype=1 sdrive=30 smix=55 low=1.5 lowf=90 eqm2f=500 eqm2=-2 mid=2 midf=3000 high=-1 highf=10000 cmod=6 cratio=4 comp=36 crel=100" },
        { "Bater\xc3\xad" "a por estilo", "Disco", "EKR", "EKRYTA2INXS3OFWBMHVCQDGJU1LPZ", "low=2 lowf=80 eqm2f=400 eqm2=-3 high=3 highf=9000 cmod=2 comp=30 rtype=1 rmix=14 decay=0.9 size=25 pre=0 lowcut=300" },
        { "Bater\xc3\xad" "a por estilo", "Rock cl\xc3\xa1sico: sala grande", "EKR", "EKRYTA2INXS3OFWBMHVCQDGJU1LPZ", "low=2 lowf=75 mid=2 midf=4000 cmod=8 cratio=4 comp=30 catk=20 crel=120 rtype=2 rmix=30 decay=0.9 size=70 pre=0 lowcut=80 rcomp=45" },
        { "Bater\xc3\xad" "a por estilo", "Metal: pegada y clic", "EKJ", "EKJYTA2INXS3OFWBMHVCQDRGU1LPZ", "eqhp=35 low=2.5 lowf=65 eqm2f=400 eqm2=-6 mid=3 midf=5000 high=1.5 highf=10000 cmod=5 cratio=6 comp=32 catk=10 crel=60 cmake=-1.5 jamt=50" },
        { "Bater\xc3\xad" "a por estilo", "Jazz natural", "KR", "KRYTA2INXS3OFWBMHVCQDGEJU1LPZ", "cmod=2 comp=16 rtype=2 rmix=16 decay=0.7 size=45 pre=5 lowcut=120" },
        { "Bater\xc3\xad" "a por estilo", "Techno: bombo pesado", "SEK", "SEKYTA2INX3OFWBMHVCQDRGJU1LPZ", "stype=2 sdrive=35 smix=40 low=3 lowf=52 eqm2f=300 eqm2=-3 high=2 highf=9000 cmod=9 cratio=4 comp=36 catk=20 crel=80 cside=90" },
        { "Bater\xc3\xad" "a por estilo", "Hardcore y gabber", "XE", "XEYTA2INS3OFWBMHVCQDRGKJU1LPZ", "xtype=3 xdrive=60 xmix=65 xout=-1 low=2 lowf=60 eqm2f=350 eqm2=-3 high=2 highf=8000" },
        { "Bater\xc3\xad" "a por estilo", "Lo-fi", "NBWEK", "NBWEKYTA2IXS3OFMHVCQDRGJU1LPZ", "nlevel=30 btype=1 bmix=60 wdepth=15 high=-4 highf=7000 low=1.5 lowf=90 cmod=2 comp=35" },
        { "Bater\xc3\xad" "a por estilo", "Compresi\xc3\xb3n paralela", "K", "KYTA2INXS3OFWBMHVCQDRGEJU1LPZ", "cmod=1 cratio=8 comp=70 catk=4 crel=60 cpdry=100 cpar=35 cmake=-6" },
        { "Bater\xc3\xad" "a por estilo", "Compresi\xc3\xb3n paralela con grave y brillo", "KE", "KEYTA2INXS3OFWBMHVCQDRGJU1LPZ", "cmod=1 cratio=8 comp=70 catk=4 crel=60 cpdry=100 cpar=40 cmake=-6 low=1.5 lowf=70 high=1.5 highf=9000" },

        { "Raros", "Gigante en la cueva", "4R", nullptr, "thform=-8 thchar=120 rtype=4 rmix=38 decay=5 lowcut=140" },
        { "Raros", "Coro de cristal", "75R", nullptr, "rotype=6 rochord=3 ronote=60 romix=35 esmode=0 esamt=70 esdry=60 esmix=40 rmix=35 decay=6" },
        { "Raros", "Sue\xc3\xb1o derretido", "5DR", nullptr, "esmode=7 esamt=36 esdry=45 esmix=60 sync=3 dfb=50 dlevel=35 rmix=40 decay=6" },
        { "Raros", "Radio de otro planeta", "6OD", nullptr, "frmode=1 frhz=65 frdry=0 frmix=100 otype=0 odrive=40 sync=3 dfb=45 dlevel=35" },
        { "Raros", "Jard\xc3\xadn de granos", "8R", nullptr, "nbsemi=12 nbton=55 nbscat=900 nbmix=45 rmix=40 decay=7 size=65" },
        { "Raros", "M\xc3\xa1quina rota", "9B6", nullptr, "glmode=0 gldiv=3 glprob=70 bbits=8 brate=11000 bmix=60 frmode=3 frhz=180 frdry=75 frmix=30" },
        { "Raros", "Fantasma que susurra", "5R", nullptr, "esmode=1 esamt=95 estone=85 rtype=4 rmix=45 decay=8 lowcut=250" },
        { "Raros", "Criatura", "4X", nullptr, "thform=-6 thmove=3 thdepth=9 thrate=4 thchar=150 xtype=3 xdrive=35 xmix=50" },
        { "Raros", "Orquesta de latas", "79", nullptr, "rotype=7 rochord=7 ronote=50 rotime=1 rodry=40 romix=60 glmode=1 gldiv=2 glprob=30" },
        { "Raros", "Escalera sin fin", "6DR", nullptr, "frmode=4 frhz=0.7 frfb=80 frdel=7 frdry=0 frmix=100 sync=2 dfb=40 dlevel=30 rmix=30 decay=4" },
    };
    return presets;
}

// Lee "id=valor id=valor". Devuelve false si algo no es valido.
inline bool readValues (const char* text, EffectChain::Values& v)
{
    bool given[kNumParams] {};
    for (const char* s = text; *s != 0;)
    {
        const char* eq = std::strchr (s, '=');
        if (eq == nullptr) return false;
        const int p = findParam (s, (std::size_t) (eq - s));
        char* end = nullptr;
        const float x = std::strtof (eq + 1, &end);
        if (p < 0 || end == eq + 1 || x < kParams[p].min || x > kParams[p].max) return false;
        v[(size_t) p] = x;
        given[p] = true;
        s = end;
        while (*s == ' ') ++s;
    }
    for (const auto& pair : EffectChain::kMixPairs)
        if (! given[pair.dry]) EffectChain::fillDry (v, pair);
    return true;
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
    if (! readValues (preset.values, v)) return false;
    return packOrder (preset.order != nullptr ? preset.order : kDefaultOrder, order);
}
