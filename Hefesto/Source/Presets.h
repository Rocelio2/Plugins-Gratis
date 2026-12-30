#pragma once
#include "Motor.h"
#include "Recreados.h"

namespace hefesto
{
struct Sonido { int tipo; const char* nombre; float v[13]; float x[5] { 0, 0, 1500, 0, 20 }; const float* y = nullptr; int familia = -1, genero = -1, numero = 0; float detalle (int i) const { return y != nullptr ? y[i] : kDefs[aDetalle + i].def; } }; // x: cuerpo aguante tclic madera singrave. v: // tono caida golpe tgolpe ataque ruido brillo sat paralela reverb vol pan largo
inline juce::String nombreSonido (const Sonido& s) { return s.numero > 0 ? tx (s.nombre) + " " + tx (kGeneros[s.genero]) + " " + juce::String (s.numero) : tx (s.nombre); }
inline juce::String claveSonido (const Sonido& s) { using S = juce::String; return s.numero > 0 ? S::fromUTF8 (s.nombre) + " " + S::fromUTF8 (kGeneros[s.genero]) + " " + S (s.numero) : S::fromUTF8 (s.nombre); } // siempre en espanol: la usan los kits
inline const std::vector<Sonido>& sonidos()
{
    static const auto lista = [] { std::vector<Sonido> l {
        { tKick, "Kick EDM",            {  0, 0.45f, 70, 24, 60, 10, 6000, 35, 30, 0, -5, 0, 1 } },
        { tKick, "Kick House",          {  2, 0.36f, 48, 28, 40, 12, 4500, 22, 25, 0, -5, 0, 1 } },
        { tKick, "Kick Deep House",     {  0, 0.42f, 30, 34, 16,  8, 2500, 12, 15, 0, -5, 0, 1 } },
        { tKick, "Kick Techno",         { -1, 0.40f, 60, 20, 35, 22, 3000, 48, 35, 8, -6, 0, 1 } },
        { tKick, "Kick Reguetón", { 3, 0.20f, 26, 9, 30, 8, 3200, 34, 35, 0, -8, 0, 1 }, { 35, 45, 2200, 38, 32 } },
        { tKick, "Kick Reguetón clásico", { 6, 0.13f, 20, 7, 42, 20, 2600, 42, 45, 0, -8, 0, 1 }, { 50, 25, 1500, 55, 45 } },
        { tKick, "Kick Reguetón grave", { 0, 0.32f, 24, 11, 22, 5, 2400, 28, 25, 0, -8, 0, 1 }, { 28, 80, 1800, 24, 26 } },
        { tKick, "Kick Dembow seco", { 8, 0.10f, 16, 6, 50, 24, 3400, 38, 40, 0, -8, 0, 1 }, { 60, 18, 1100, 68, 60 } },
        { tKick, "Kick Perreo", { 2, 0.24f, 34, 8, 40, 10, 4200, 60, 40, 0, -8, 0, 1 }, { 55, 50, 2800, 42, 30 } },
        { tKick, "Kick Hardcore",       {  2, 0.60f, 85, 32, 50, 18, 7000, 92, 20, 0, -9, 0, 1 } },
        { tKick, "Kick Hardstyle",      {  5, 0.75f, 95, 40, 70, 12, 8000, 78, 25, 0, -9, 0, 1 } },
        { tKick, "Kick 808 largo",      { -2, 1.80f, 26, 40, 14,  0, 2000, 18,  0, 0, -5, 0, 1 } },
        { tKick, "Kick Trap corto",     {  1, 0.50f, 62, 16, 60,  6, 6500, 40, 20, 0, -5, 0, 1 } },
        { tKick, "Kick Boom bap",       {  5, 0.24f, 32, 14, 48, 34, 2600, 38, 45, 5, -6, 0, 1 } },
        { tKick, "Kick Funk seco",      {  7, 0.17f, 26, 12, 58, 22, 3500, 16, 35, 0, -5, 0, 1 } },
        { tKick, "Kick Rock",           {  5, 0.30f, 30, 14, 78, 30, 5200, 24, 45, 12, -6, 0, 1 } },
        { tKick, "Kick Synthwave",      {  3, 0.34f, 44, 22, 52, 18, 4000, 24, 30, 20, -6, 0, 1 } },
        { tKick, "Kick Drum & bass",    {  6, 0.22f, 55, 13, 65, 16, 6000, 32, 40, 0, -5, 0, 1 } },
        { tKick, "Kick 808 corto", { 0, 0.55f, 20, 9, 16, 0, 2000, 24, 10, 0, -8, 0, 1 }, { 18, 60, 2500, 14, 22 } },
        { tKick, "Kick 808 distorsionado", { -1, 1.30f, 24, 12, 28, 4, 3500, 85, 15, 0, -8, 0, 1 }, { 60, 120, 3000, 20, 24 } },
        { tKick, "Kick Drill", { -2, 0.80f, 38, 14, 34, 4, 3000, 45, 20, 0, -8, 0, 1 }, { 35, 90, 2600, 30, 24 } },
        { tKick, "Kick Trap golpe", { 3, 0.30f, 45, 7, 55, 8, 5500, 50, 35, 0, -8, 0, 1 }, { 40, 35, 3800, 45, 34 } },
        { tKick, "Kick Pop", { 3, 0.26f, 34, 12, 42, 12, 4500, 24, 35, 4, -8, 0, 1 }, { 25, 35, 3200, 28, 34 } },
        { tKick, "Kick Disco", { 6, 0.19f, 18, 10, 34, 24, 2800, 18, 40, 6, -8, 0, 1 }, { 30, 20, 1300, 48, 45 } },
        { tKick, "Kick House clásico", { 1, 0.30f, 26, 22, 24, 10, 2800, 30, 30, 0, -8, 0, 1 }, { 45, 30, 1900, 22, 30 } },
        { tKick, "Kick Techno oscuro", { -2, 0.50f, 30, 18, 16, 28, 1400, 60, 40, 25, -8, 0, 1 }, { 50, 40, 1200, 18, 26 } },
        { tKick, "Kick Minimal", { 5, 0.14f, 24, 8, 28, 4, 2600, 12, 20, 0, -8, 0, 1 }, { 15, 20, 2600, 30, 36 } },
        { tKick, "Kick Afro", { 4, 0.28f, 16, 14, 14, 10, 2200, 20, 25, 6, -8, 0, 1 }, { 25, 35, 900, 44, 34 } },
        { tKick, "Kick Cumbia", { 8, 0.18f, 14, 10, 26, 22, 2400, 20, 35, 6, -8, 0, 1 }, { 35, 20, 800, 58, 55 } },
        { tKick, "Kick Acústico", { 7, 0.24f, 12, 9, 46, 34, 3200, 14, 45, 14, -8, 0, 1 }, { 22, 15, 2400, 46, 45 } },
        { tKick, "Kick Acústico blando", { 5, 0.32f, 10, 14, 12, 38, 1500, 10, 35, 18, -8, 0, 1 }, { 18, 15, 900, 36, 40 } },
        { tKick, "Kick Metal", { 6, 0.17f, 18, 7, 85, 22, 7000, 34, 50, 4, -7, 0, 1 }, { 28, 15, 5200, 62, 50 } },
        { tKick, "Kick Cinta vieja", { 6, 0.18f, 14, 12, 8, 46, 1000, 60, 40, 4, -8, 0, 1 }, { 55, 25, 700, 40, 70 } },
        { tKick, "Kick 8 bits", { 9, 0.16f, 60, 22, 10, 0, 5000, 80, 0, 0, -9, 0, 1 }, { 100, 0, 3000, 0, 60 } },
        { tKick, "Kick Lo-fi",          {  3, 0.25f, 28, 18, 14, 40, 1300, 45, 30, 0, -6, 0, 1 } },

        { tCaja, "Caja 80s enorme",     { -2, 0.32f, 40, 20, 50, 70, 8500, 25, 45, 85, -8, 0, 1 } },
        { tCaja, "Caja Balada 80s",     { -4, 0.40f, 34, 24, 34, 64, 6500, 15, 35, 70, -8, 0, 1 } },
        { tCaja, "Caja EDM",            {  1, 0.28f, 55, 16, 60, 74, 10000, 32, 45, 18, -8, 0, 1 } },
        { tCaja, "Caja House",          {  2, 0.20f, 36, 14, 45, 68, 8000, 18, 30, 10, -8, 0, 1 } },
        { tCaja, "Caja Reguetón",       {  5, 0.15f, 45, 12, 70, 58, 9000, 28, 45, 5, -7, 0, 1 } },
        { tCaja, "Caja Reguetón clásica", { 8, 0.11f, 30, 8, 60, 44, 6500, 38, 50, 4, -7, 0, 1 }, { 0, 10, 1500, 55, 160 } },
        { tCaja, "Caja Dembow", { 10, 0.09f, 26, 7, 74, 36, 8000, 30, 45, 0, -7, 0, 1 }, { 0, 8, 2100, 70, 200 } },
        { tCaja, "Aro de caja", { 12, 0.06f, 10, 5, 60, 18, 7000, 12, 35, 6, -7, 0, 1 }, { 0, 0, 1700, 95, 280 } },
        { tCaja, "Caja Trap",           {  3, 0.22f, 48, 10, 66, 80, 12000, 24, 35, 8, -8, 0, 1 } },
        { tCaja, "Caja Hardcore",       {  2, 0.24f, 65, 14, 70, 76, 9500, 72, 40, 10, -10, 0, 1 } },
        { tCaja, "Caja Rock",           {  0, 0.26f, 30, 14, 62, 62, 7500, 20, 55, 22, -8, 0, 1 } },
        { tCaja, "Caja Funk apretada",  {  6, 0.13f, 24, 10, 66, 52, 9000, 14, 50, 4, -7, 0, 1 } },
        { tCaja, "Caja Drum & bass",    {  4, 0.18f, 42, 11, 72, 60, 9500, 34, 55, 8, -8, 0, 1 } },
        { tCaja, "Caja Boom bap",       {  1, 0.19f, 26, 13, 48, 66, 4200, 40, 55, 6, -8, 0, 1 } },
        { tCaja, "Caja Lo-fi",          {  0, 0.18f, 22, 15, 18, 62, 2600, 42, 30, 6, -8, 0, 1 } },

        { tClap, "Clap House",          {  0, 0.22f, 45, 20, 20, 30, 3000, 14, 20, 12, -7, 0, 1 } },
        { tClap, "Clap 80s",            {  0, 0.30f, 60, 20, 24, 40, 2700, 18, 30, 65, -8, 0, 1 } },
        { tClap, "Clap EDM",            {  0, 0.26f, 40, 20, 40, 60, 4500, 30, 40, 22, -8, 0, 1 } },
        { tClap, "Clap Trap",           {  0, 0.16f, 25, 20, 45, 45, 3800, 24, 25, 8, -7, 0, 1 } },
        { tClap, "Clap Reguetón",       {  0, 0.14f, 30, 20, 50, 38, 3400, 22, 35, 5, -7, 0, 1 } },

        { tHat, "Hat cerrado",          {  0, 0.06f, 0, 10, 20, 45, 8000,  0,  0, 0, -7, 12, 1 } },
        { tHat, "Hat Trap",             {  5, 0.04f, 0, 10, 34, 30, 9500,  8,  0, 0, -7, 0, 1 } },
        { tHat, "Hat Funk",             { -2, 0.08f, 0, 10, 28, 60, 7000,  6, 10, 0, -8, 15, 1 } },
        { tHat, "Hat Lo-fi",            { -5, 0.07f, 0, 10,  5, 70, 4500, 28,  0, 0, -8, 8, 1 } },
        { tHatAbierto, "Hat abierto",   {  0, 0.38f, 0, 10, 12, 45, 7500,  0,  0, 0, -9, 12, 1 } },
        { tHatAbierto, "Hat abierto House", { 1, 0.28f, 0, 10, 20, 55, 8200, 8, 15, 6, -8, 8, 1 } },
        { tHatAbierto, "Plato crash",   { -4, 2.20f, 0, 10, 30, 72, 5200,  6, 10, 25, -8, 0, 1 } },

        { tTom, "Tom grave",            { -3, 0.45f, 35, 40, 28, 14, 3000, 14, 25, 25, -7, -20, 1 } },
        { tTom, "Tom 80s",              {  3, 0.55f, 62, 60, 22, 12, 4000, 18, 25, 70, -8, 20, 1 } },
        { tTom, "Percusión aguda",      { 16, 0.12f, 30, 14, 40, 10, 6000, 10, 15, 4, -9, 25, 1 } },
        { tTom, "Conga",                {  9, 0.22f, 14, 18, 30,  6, 3500,  8, 20, 6, -8, -25, 1 } },

        { tSubida, "Subida de ruido",   {  0, 1, 40, 30, 20, 100, 12000, 10, 0, 15, -14, 0, 2 } },
        { tSubida, "Subida con tono",   {  0, 1, 85, 30, 30,  35, 10000, 20, 0, 20, -15, 0, 2 } },
        { tSubida, "Subida larga",      { -5, 1, 70, 30, 45,  65, 14000, 15, 0, 25, -15, 0, 3 } },
        { tBajada, "Subida invertida",  {  0, 1, 50, 30, 20, 100, 11000, 10, 0, 25, -14, 0, 1 } },
        { tBajada, "Caída con tono",    {  0, 1, 90, 30, 30,  35,  8000, 25, 0, 30, -15, 0, 2 } },
    };
    for (auto& r : kRecreados) { Sonido s { kFamilias[r.familia].tipo, kFamilias[r.familia].nombre, {} }; std::copy (r.v, r.v + 13, s.v); std::copy (r.v + 13, r.v + 18, s.x); s.y = r.v + 18; s.familia = r.familia; s.genero = r.genero; s.numero = r.numero; l.push_back (s); }
    return l; }();
    return lista;
}

// Un kit: ocho sonidos y un ritmo de un compas (x fuerte, o suave)
// "Perreo 12": grupo "Perreo" y numero 12
struct Kit { const char* nombre; float tempo, swing; const char* pads[kPads]; const char* pasos[kPads]; };
inline const std::vector<Kit>& kits()
{
    static const std::vector<Kit> lista {
        { "EDM", 128, 0, { "Kick EDM", "Caja EDM", "Clap EDM", "Hat cerrado", "Hat abierto House", "Tom 80s", "Subida de ruido", "Subida invertida" },
          { "x...x...x...x...", "................", "....x.......x...", "..o...o...o...o.", "..x...x...x...x.", "", "", "" } },
        { "House", 124, 12, { "Kick House", "Caja House", "Clap House", "Hat cerrado", "Hat abierto House", "Conga", "Subida de ruido", "Subida invertida" },
          { "x...x...x...x...", "", "....x.......x...", "x.o.x.o.x.o.x.oo", "..x...x...x...x.", "...o..o....o..o.", "", "" } },
        { "Techno", 134, 0, { "Kick Techno", "Caja House", "Clap House", "Hat cerrado", "Hat abierto", "Percusión aguda", "Subida con tono", "Subida invertida" },
          { "x...x...x...x...", "", "............x...", "oooooooooooooooo", "..x...x...x...x.", "...x....x.....x.", "", "" } },
        { "Reguetón", 94, 0, { "Kick Reguetón", "Caja Reguetón", "Clap Reguetón", "Hat cerrado", "Hat abierto", "Conga", "Subida de ruido", "Caída con tono" },
          { "x...x...x...x...", "...x..x....x..x.", "", "o.o.o.o.o.o.o.o.", "", "..............o.", "", "" } },
        { "Hardcore", 175, 0, { "Kick Hardcore", "Caja Hardcore", "Clap EDM", "Hat cerrado", "Hat abierto", "Percusión aguda", "Subida con tono", "Caída con tono" },
          { "x...x...x...x...", "....x.......x...", "", "", "..x...x...x...x.", "", "", "" } },
        { "Trap", 140, 0, { "Kick 808 largo", "Caja Trap", "Clap Trap", "Hat Trap", "Hat abierto", "Percusión aguda", "Subida larga", "Subida invertida" },
          { "x......x..x.....", "........x.......", "........x.......", "x.x.x.x.x.xxx.x.", "..............o.", "", "", "" } },
        { "Boom bap", 90, 35, { "Kick Boom bap", "Caja Boom bap", "Clap House", "Hat Lo-fi", "Hat abierto", "Conga", "Subida de ruido", "Subida invertida" },
          { "x.....o.x.x.....", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "..............o.", "", "", "" } },
        { "Funk", 104, 14, { "Kick Funk seco", "Caja Funk apretada", "Clap House", "Hat Funk", "Hat abierto", "Conga", "Subida de ruido", "Subida invertida" },
          { "x.x.....o.x..o..", "....x..o.o..x..o", "", "x.x.x.x.x.x.x.x.", "", "", "", "" } },
        { "Synthwave", 100, 0, { "Kick Synthwave", "Caja 80s enorme", "Clap 80s", "Hat cerrado", "Hat abierto", "Tom 80s", "Subida con tono", "Subida invertida" },
          { "x.......x.x.....", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "..............x.", "..............xx", "", "" } },
        { "Rock", 118, 0, { "Kick Rock", "Caja Rock", "Clap House", "Hat Funk", "Plato crash", "Tom grave", "Subida de ruido", "Subida invertida" },
          { "x.......x.x.....", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "x...............", "", "", "" } },
        { "Drum & bass", 174, 0, { "Kick Drum & bass", "Caja Drum & bass", "Clap Trap", "Hat Trap", "Hat abierto", "Percusión aguda", "Subida con tono", "Caída con tono" },
          { "x.........x.....", "....x..o.o..x...", "", "x.x.x.x.x.x.x.x.", "", "", "", "" } },
        { "Lo-fi", 78, 45, { "Kick Lo-fi", "Caja Lo-fi", "Clap House", "Hat Lo-fi", "Hat abierto", "Conga", "Subida de ruido", "Subida invertida" },
          { "x......xx.......", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "", "..........o.....", "", "" } },
#include "Kits.inc"
    };
    return lista;
}
// Un ritmo de transicion no cambia los sonidos del kit: solo el patron que se ve y la fila 8, que recibe la subida o el impacto. 1-9 es la fuerza del golpe
struct Transicion { int genero; const char* sonido; const char* pasos[kPads - 1]; };
inline const std::vector<Transicion>& transiciones()
{
    static const std::vector<Transicion> lista {
#include "Transiciones.inc"
    };
    return lista;
}
inline juce::String grupoKit (const Kit& k) { const auto s = juce::String::fromUTF8 (k.nombre); return s.getTrailingIntValue() > 0 ? s.upToLastOccurrenceOf (" ", false, false) : juce::String(); }
inline int generoKit (const Kit& k) { auto g = grupoKit (k); if (g == "Perreo" || g == tx ("Reguetón clásico")) g = tx ("Reguetón"); if (g == "Disco house") g = "House"; for (int i = 0; i < kCuantosGeneros; ++i) if (g == tx (kGeneros[i])) return i; return -1; } // -1: los basicos
inline juce::String nombreKit (const Kit& k) { const auto g = grupoKit (k); return g.isEmpty() ? tx (k.nombre) : tx (g.toRawUTF8()) + " " + juce::String (juce::String::fromUTF8 (k.nombre).getTrailingIntValue()); }
}
