#pragma once
#include "Defs.h"

namespace sb
{
struct Preset { const char* family; const char* name; const char* text; float level; };
static const Preset presets[] =
{
    { "Funk con dedos", "Semicorcheas de Oakland", "bass 0 where 0.3 force 0.6 nail 0.4 ghost 45 mute 0.3 foam 0.18 bright 0.45 tone 0.7 comp 0.45 amp 0.35 mid 2 midf 700 rel 0.05", 1.7f },
    { "Funk con dedos", "Dos bobinas al puente",   "bass 1 where 0.2 force 0.6 nail 0.6 blend 0.8 bright 0.6 comp 0.4 mid 3 midf 800 ghost 38 amp 0.25", -1.1f },
    { "Funk con dedos", "Padrino del funk",        "bass 1 where 0.4 force 0.65 nail 0.4 blend 0.35 bright 0.45 tone 0.65 comp 0.4 amp 0.45 low 2 ghost 35", 0.7f },
    { "Funk con dedos", "Cuerda gruñona",          "bass 1 where 0.3 force 0.85 nail 0.55 buzz 0.75 blend 0.6 bright 0.65 comp 0.45 amp 0.3 ghost 32", -1.3f },
    { "Funk con dedos", "Disco en octavas",        "bass 2 where 0.35 force 0.6 nail 0.5 bright 0.5 comp 0.5 low 2 high -1 ghost 30 rel 0.05", 0.7f },
    { "Funk con dedos", "Funk moderno",            "bass 5 where 0.35 force 0.6 nail 0.55 bright 0.6 comp 0.55 low 2 mid -1 midf 500 high 1.5 ghost 36 amp 0.1", 0.8f },
    { "Funk con dedos", "Sucio de barrio",         "bass 0 where 0.35 force 0.75 nail 0.5 bright 0.5 drive 0.4 comp 0.45 amp 0.7 mid 2 ghost 34", 0.7f },
    { "Slap", "Slap clásico",                      "bass 1 tech 2 force 0.6 nail 0.55 blend 0.5 bright 0.75 tone 1 comp 0.5 low 3 mid -3 midf 600 high 3 amp 0.1", -2.2f },
    { "Slap", "Slap brillante 79",                 "bass 2 tech 2 force 0.65 nail 0.65 bright 0.85 tone 1 comp 0.6 low 3 mid -4 midf 550 high 4 amp 0.05", -2.2f },
    { "Slap", "Slap gordo",                        "bass 0 tech 2 force 0.65 nail 0.4 bright 0.6 tone 0.9 comp 0.5 low 4 mid -2 amp 0.35", -1.4f },
    { "Slap", "Slap moderno 5 cuerdas",            "bass 5 tech 2 force 0.6 nail 0.65 bright 0.8 tone 1 comp 0.65 low 4 mid -5 midf 500 high 4 amp 0", -1.6f },
    { "Slap", "Slap agresivo",                     "bass 2 tech 2 force 0.95 nail 0.8 buzz 0.75 bright 0.9 tone 1 comp 0.6 drive 0.25 amp 0.4 low 2 high 2", 0.3f },
    { "Slap", "Solo pulgar",                       "bass 1 tech 2 pop 2 force 0.55 nail 0.35 blend 0.4 bright 0.6 comp 0.5 low 3 amp 0.2", -1.8f },
    { "Slap", "Tirones con uau",                   "bass 2 tech 2 force 0.65 nail 0.6 bright 0.85 tone 1 comp 0.5 wah 0.55 wsens 0.45 wres 0.5 amp 0.1", -2.2f },
    { "Mute", "Mute con pulgar",                   "bass 0 tech 1 where 0.5 force 0.6 nail 0.2 mute 0.5 bright 0.4 tone 0.6 comp 0.45 low 2 amp 0.35", 4.0f },
    { "Mute", "Mute seco de funk",                 "bass 1 tech 1 where 0.3 force 0.7 nail 0.55 mute 0.8 blend 0.6 bright 0.6 comp 0.55 mid 2 midf 900 amp 0.25", 1.8f },
    { "Mute", "Reggae profundo",                   "bass 0 tech 1 where 0.9 force 0.6 nail 0 mute 0.35 bright 0.2 tone 0.25 comp 0.4 low 5 high -6 amp 0.4", 3.8f },
    { "Mute", "Pop de estudio",                    "bass 1 tech 1 where 0.4 force 0.6 nail 0.4 mute 0.3 blend 0.4 bright 0.5 comp 0.5 low 2 amp 0.2", 2.1f },
    { "Mute", "Mute con uau",                      "bass 1 tech 1 force 0.7 nail 0.5 mute 0.55 bright 0.7 comp 0.5 wah 0.6 wsens 0.6 wres 0.6 amp 0.2", 1.6f },
    { "Uau y efectos", "Uau espacial",             "bass 1 where 0.3 force 0.65 nail 0.55 bright 0.75 tone 1 wah 0.75 wsens 0.55 wres 0.7 comp 0.45 low 2 amp 0.15", -2.6f },
    { "Uau y efectos", "Uau gomoso",               "bass 0 where 0.4 force 0.65 nail 0.4 bright 0.6 tone 0.9 wah 0.6 wsens 0.7 wres 0.85 comp 0.5 low 3 amp 0.25", -1.4f },
    { "Uau y efectos", "Uau con mugre",            "bass 2 where 0.3 force 0.75 nail 0.6 bright 0.8 wah 0.65 wsens 0.6 wres 0.6 drive 0.45 comp 0.4 amp 0.6", 0.8f },
    { "Soul y clásicos", "Soul de Detroit",        "bass 0 where 0.65 force 0.55 nail 0.1 foam 0.3 bright 0.1 tone 0.45 comp 0.3 amp 0.45 low 1 mid 1 midf 400", 2.2f },
    { "Soul y clásicos", "Estudio 57",             "bass 0 where 0.5 force 0.5 nail 0.35 bright 0.45 tone 0.7 comp 0.4 amp 0.25", 1.4f },
    { "Soul y clásicos", "Violín de los 60",       "bass 4 where 0.6 force 0.5 nail 0.3 bright 0.4 tone 0.7 comp 0.3 amp 0.4", 0.7f },
    { "Soul y clásicos", "Balada redonda",         "bass 1 where 0.75 force 0.45 nail 0.15 blend 0.15 bright 0.35 tone 0.5 comp 0.35 amp 0.2 low 2 sus 0.65", 1.4f },
    { "Rock", "Filo inglés",                       "bass 3 where 0.25 force 0.8 nail 0.85 blend 0.55 bright 0.8 tone 1 buzz 0.55 drive 0.25 comp 0.45 amp 0.6", -0.6f },
    { "Rock", "Muro de distorsión",                "bass 0 where 0.35 force 0.85 nail 0.7 bright 0.8 tone 1 drive 0.85 comp 0.4 amp 0.9", 3.5f },
    { "Rock", "Corcheas rectas",                   "bass 0 where 0.3 force 0.7 nail 0.75 bright 0.65 tone 0.85 comp 0.5 drive 0.2 amp 0.5 legato 0 ghost 0", 0.3f },
    { "Sin trastes y contrabajo", "Fretless que canta", "bass 6 where 0.25 force 0.6 nail 0.4 buzz 0.7 blend 0.8 bright 0.55 tone 0.85 comp 0.4 glide 0.05 mid 3 midf 700 sus 0.7 ghost 15", -1.0f },
    { "Sin trastes y contrabajo", "Fretless suave",     "bass 6 where 0.6 force 0.45 nail 0.2 blend 0.4 bright 0.4 tone 0.6 comp 0.35 glide 0.08 sus 0.65 ghost 0", 2.0f },
    { "Sin trastes y contrabajo", "Contrabajo de jazz", "bass 7 where 0.8 force 0.6 nail 0.25 bright 0.45 tone 0.85 comp 0.25 amp 0.1 ghost 20 noise 0.45", 1.4f },
    { "Sin trastes y contrabajo", "Boogaloo",           "bass 7 where 0.7 force 0.8 nail 0.4 bright 0.55 tone 0.9 comp 0.45 amp 0.2 mute 0.3 low 1 noise 0.5 rel 0.05", 0.1f },
    { "Sin trastes y contrabajo", "Slap de rockabilly", "bass 7 tech 2 pop 1 force 0.8 nail 0.5 buzz 0.8 bright 0.7 tone 1 comp 0.45 amp 0.1", -3.4f },
};
static const int kPresets = (int) (sizeof (presets) / sizeof (presets[0]));
inline bool presetValues (int i, float* out) { if (! readValues (presets[i].text, out)) return false; out[pLev] = presets[i].level; return presets[i].level >= -24.f && presets[i].level <= 24.f; }
}
