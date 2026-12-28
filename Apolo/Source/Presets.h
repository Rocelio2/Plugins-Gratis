#pragma once
#include "Defs.h"

namespace ap
{
struct Preset { const char* family; const char* name; const char* text; float level; };
static const Preset presets[] =
{
    { "Acústicas de acero", "Fogata",                  "guitar 8 play 3 ampt 0 room 0.25 strum 0.032 where 0.5 pick 0.4 body 0.65", -14.0f },
    { "Acústicas de acero", "Cantautor nota por nota",  "guitar 8 tech 1 ampt 0 room 0.25 where 0.55 pick 0.45", -6.6f },
    { "Acústicas de acero", "Pop de estadio",           "guitar 8 play 4 ampt 0 room 0.3 comp 0.35 strum 0.022 bright 0.7 pick 0.55 low -2 high 2", -5.3f },
    { "Acústicas de acero", "Balada que respira",       "guitar 8 play 6 ampt 0 room 0.4 strum 0.055 pick 0.3 bright 0.6", -14.2f },
    { "Acústicas de acero", "Pulgar alterno",           "guitar 9 tech 1 play 12 ampt 0 room 0.25 pick 0.5 where 0.45", -9.9f },
    { "Acústicas de acero", "Blues del porche",         "guitar 9 tech 1 ampt 0 room 0.18 force 0.65 pick 0.6 buzz 0.45 bright 0.4", -10.0f },
    { "Acústicas de acero", "Country de carretera",     "guitar 8 play 10 ampt 0 room 0.2 strum 0.02 pick 0.6 bright 0.7", -14.6f },
    { "Acústicas de acero", "Doce cuerdas al viento",   "guitar 10 play 3 ampt 0 room 0.35 strum 0.035 bright 0.65", -15.4f },
    { "Acústicas de acero", "Doce cuerdas en cascada",  "guitar 10 play 16 ampt 0 room 0.45 pick 0.45", -10.4f },
    { "Acústicas de acero", "Re abierto infinito",      "guitar 8 tech 1 play 11 tuning 5 ampt 0 room 0.5 sus 0.7", -7.2f },

    { "Nailon", "Clásica de concierto",                 "guitar 11 tech 1 ampt 0 room 0.35 where 0.6 pick 0.45", -4.1f },
    { "Nailon", "Trémolo de la noche",                  "guitar 11 tech 1 play 15 ampt 0 room 0.45 pick 0.55 where 0.5", -3.8f },
    { "Nailon", "Estudio en arpegio",                   "guitar 11 tech 1 play 13 ampt 0 room 0.35 pick 0.4", -3.6f },
    { "Nailon", "Bossa de tarde",                       "guitar 11 tech 1 play 17 ampt 0 room 0.25 pick 0.3 where 0.7 chord 4 bright 0.45", -4.3f },
    { "Nailon", "Bolero",                               "guitar 11 tech 1 play 13 chord 1 ampt 0 room 0.4 where 0.65 pick 0.35", -1.9f },
    { "Nailon", "Rumba",                                "guitar 12 tech 1 play 9 ampt 0 room 0.2 strum 0.014 pick 0.8 force 0.65 buzz 0.4", -15.4f },
    { "Nailon", "Falseta flamenca",                     "guitar 12 tech 1 ampt 0 room 0.25 where 0.25 pick 0.85 force 0.65 buzz 0.45 legato 1 rel 0.08", -10.6f },
    { "Nailon", "Reguetón con nailon",                  "guitar 11 tech 1 play 13 chord 1 ampt 0 comp 0.4 echot 1 echo 0.3 room 0.25 pick 0.55 low -2", 2.8f },

    { "Limpias", "Campana de tres bobinas",             "guitar 1 blend 0.75 ampt 1 amp 0.35 comp 0.3 room 0.2", 0.3f },
    { "Limpias", "Balada con chorus",                   "guitar 1 play 13 blend 0.25 ampt 1 modt 1 mod 0.55 comp 0.4 echot 1 echo 0.25 room 0.35", 1.7f },
    { "Limpias", "Jangle de los 80",                    "guitar 6 play 11 blend 0.8 ampt 1 comp 0.5 modt 1 mod 0.4 room 0.3", 1.2f },
    { "Limpias", "Folk rock del 65",                    "guitar 6 play 4 blend 0.6 ampt 1 comp 0.55 room 0.2 roomt 1", 0.7f },
    { "Limpias", "Indie nocturno",                      "guitar 5 play 11 blend 0.4 ampt 1 modt 5 mod 0.4 echot 0 echo 0.3 room 0.45 roomt 1", -2.5f },
    { "Limpias", "Post rock que brilla",                "guitar 1 play 16 blend 0.2 ampt 1 comp 0.45 echot 2 echo 0.65 room 0.7 sus 0.7", -2.3f },
    { "Limpias", "Lo-fi de madrugada",                  "guitar 3 play 11 chord 4 blend 0.1 tone 0.45 ampt 1 modt 4 mod 0.35 room 0.3 high -4 swing 0.45", -4.3f },
    { "Limpias", "Neo soul",                            "guitar 1 tech 1 blend 0 tone 0.7 ampt 1 comp 0.45 legato 1 modt 2 mod 0.3 room 0.25", 1.4f },

    { "Funk y disco", "Semicorcheas de funk",           "guitar 1 play 19 blend 0.75 chord 3 ampt 1 amp 0.3 comp 0.6 bright 0.7 strum 0.012", 0.1f },
    { "Funk y disco", "Disco del 78",                   "guitar 1 play 20 blend 0.9 chord 3 ampt 1 amp 0.3 comp 0.65 modt 2 mod 0.4 bright 0.75 strum 0.01", 3.0f },
    { "Funk y disco", "Pizca seca",                     "guitar 1 play 21 blend 0.75 chord 2 ampt 0 comp 0.65 bright 0.7 gate 0.4 strum 0.01", -4.1f },
    { "Funk y disco", "Wah de persecución",             "guitar 1 play 23 blend 0.5 chord 3 ampt 1 comp 0.5 wah 0.75 bright 0.7 strum 0.012", -4.3f },
    { "Funk y disco", "Nota suelta con palma",          "guitar 1 tech 2 blend 0.75 mute 0.55 ampt 1 comp 0.65 bright 0.7", 2.9f },
    { "Funk y disco", "Acordes cortos con aire",        "guitar 3 play 24 blend 0.3 chord 3 ampt 1 comp 0.5 modt 2 mod 0.35 room 0.2", 2.6f },

    { "Blues y rock", "Solo de blues",                  "guitar 3 blend 0.1 legato 1 bend 2 ampt 2 amp 0.42 drivet 1 drive 0.25 room 0.25 roomt 1", 1.7f },
    { "Blues y rock", "Rock del 59",                    "guitar 2 blend 1 ampt 2 amp 0.6 room 0.15", -1.3f },
    { "Blues y rock", "Solo que canta",                 "guitar 2 blend 0 legato 1 ampt 2 amp 0.6 drivet 1 drive 0.5 echot 0 echo 0.35 room 0.25 sus 0.75", -0.9f },
    { "Blues y rock", "Quintas de garaje",              "guitar 2 play 26 blend 1 ampt 2 amp 0.65 mute 0.45 room 0.1", -0.7f },
    { "Blues y rock", "Punk a toda prisa",              "guitar 7 play 28 blend 1 ampt 2 amp 0.75 drivet 3 drive 0.35 pick 0.75", 0.8f },
    { "Blues y rock", "Rasgueo crujiente",              "guitar 0 play 5 blend 0.5 ampt 2 amp 0.42 pick 0.6 room 0.15", -3.9f },
    { "Blues y rock", "Rockabilly",                     "guitar 4 blend 1 ampt 2 amp 0.25 echot 0 echo 0.4 roomt 1 room 0.25 pick 0.65 tone 1 bright 0.7", 1.0f },
    { "Blues y rock", "Country eléctrico",              "guitar 0 blend 1 legato 1 ampt 1 amp 0.45 comp 0.6 roomt 1 room 0.2 pick 0.65 where 0.3 bright 0.7", 2.6f },

    { "Metal y fuzz", "Galope de metal",                "guitar 7 play 27 blend 1 ampt 3 amp 0.55 drivet 1 drive 0.1 mute 0.6 pick 0.8", 0.9f },
    { "Metal y fuzz", "Metal moderno en Re",            "guitar 7 play 30 tuning 1 blend 1 ampt 3 amp 0.65 drivet 1 drive 0.12 mute 0.65 pick 0.85 mid -2", 2.1f },
    { "Metal y fuzz", "Solo heroico",                   "guitar 7 blend 1 legato 1 ampt 3 amp 0.6 echot 0 echo 0.4 room 0.25 sus 0.8", 0.4f },
    { "Metal y fuzz", "Muro de fuzz",                   "guitar 5 play 5 blend 0.5 ampt 2 amp 0.4 drivet 4 drive 0.65 room 0.4 gate 1", 1.8f },
    { "Metal y fuzz", "Desierto lento",                 "guitar 2 play 25 tuning 2 blend 0.3 ampt 2 amp 0.5 drivet 4 drive 0.7 room 0.15", 2.5f },
    { "Metal y fuzz", "Grunge",                         "guitar 5 play 29 blend 1 ampt 2 amp 0.5 drivet 3 drive 0.6 modt 1 mod 0.25", 1.7f },

    { "Jazz y surf", "Club de jazz",                    "guitar 4 tech 1 blend 0 tone 0.5 ampt 1 amp 0.25 room 0.25 pick 0.35", -3.5f },
    { "Jazz y surf", "Acompañar swing",                 "guitar 4 play 2 chord 3 tone 0.6 ampt 1 amp 0.25 swing 0.5 strum 0.012 rel 0.06 room 0.15", -5.8f },
    { "Jazz y surf", "Ola gigante",                     "guitar 5 blend 1 ampt 1 amp 0.5 roomt 1 room 0.75 modt 5 mod 0.35 pick 0.7", -5.0f },
    { "Jazz y surf", "Película del oeste",              "guitar 5 blend 0 ampt 1 amp 0.45 roomt 1 room 0.6 modt 5 mod 0.6 pick 0.5 sus 0.65", -5.2f },
    { "Jazz y surf", "Reggae a contratiempo",           "guitar 0 play 7 blend 0.4 ampt 1 comp 0.4 roomt 1 room 0.35 gate 0.35 tone 0.7 strum 0.014", -0.7f },

    { "Slide y raras", "Slide del delta",               "guitar 13 tech 4 tuning 3 ampt 0 room 0.25 glide 0.12 force 0.6 pick 0.5", -9.4f },
    { "Slide y raras", "Slide eléctrico",               "guitar 2 tech 4 blend 0.5 ampt 2 amp 0.55 glide 0.12 room 0.3 sus 0.8", -1.1f },
    { "Slide y raras", "Resonadora con dedos",          "guitar 13 tech 1 play 12 tuning 3 ampt 0 room 0.2 pick 0.65", -6.1f },
    { "Slide y raras", "Armónicos de cristal",          "guitar 1 tech 3 blend 0.75 ampt 1 comp 0.5 modt 1 mod 0.5 echot 2 echo 0.5 room 0.6 sus 0.8", 1.2f },
    { "Slide y raras", "Guitarra al revés",             "guitar 2 blend 0.3 ampt 2 amp 0.4 echot 3 echo 0.9 room 0.6 legato 1", -2.8f },
    { "Slide y raras", "Psicodelia",                    "guitar 1 blend 0 legato 1 ampt 2 amp 0.4 drivet 4 drive 0.5 modt 4 mod 0.7 echot 0 echo 0.45 room 0.35", 1.6f },
};
static const int kPresets = (int) (sizeof (presets) / sizeof (presets[0]));
inline bool presetValues (int i, float* out) { if (! readValues (presets[i].text, out)) return false; out[pLev] = presets[i].level; return presets[i].level >= -24.f && presets[i].level <= 24.f; }
}
