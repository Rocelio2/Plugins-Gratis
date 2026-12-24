#pragma once
#include "Defs.h"

namespace sr
{
// Los nombres y las pistas describen el tipo de juego. Los ajustes son propios: aqui no hay datos ni melodias de ningun juego.
struct Preset { int era; const char* family; const char* name; const char* hint; const char* text; float level; };
#define DRY "a 0.002 r 0.03 "
static const Preset presets[] =
{
    // --- Ordenador 82
    { 0, "Melodías", "Solo de demo", "Pantallas de presentación de los 80, con el ancho del pulso siempre en movimiento", "src 0 dmove 3 duty 0.4 a 0.004 d 1 s 0.7 r 0.2 vib 0.25 layer 1 det 12 echo 0.2 keys 1 glide 0.03", 2.1f },
    { 0, "Melodías", "Sierra filtrada", "Juegos de naves en ordenador", "src 1 wave 1 cut 1400 res 0.45 fenv 2 a 0.004 d 0.5 s 0.4 r 0.2 vib 0.15", 3.8f },
    { 0, "Bajos", "Bajo de cinta", "Aventuras cargadas desde casete", "src 0 duty 0.3 dmove 3 cut 700 res 0.35 fenv 2.5 d 0.25 s 0.3 keys 1", 8.9f },
    { 0, "Bajos", "Bajo ácido 82", "Carreras y acción en ordenador", "src 1 wave 1 cut 400 res 0.75 fenv 3.5 d 0.18 s 0.15 keys 1 glide 0.04", 9.0f },
    { 0, "Arpegios", "Acorde burbujeante", "El acorde rápido típico de la época", "src 0 duty 0.5 dmove 3 arp 2 arphz 50 d 0.8 s 0.6 r 0.15 wide 0", 4.7f },
    { 0, "Arpegios", "Arpegio mayor filtrado", "Pantalla de puntuaciones", "src 0 duty 0.25 arp 1 arphz 50 cut 3000 res 0.3 d 0.5 s 0.5 r 0.1", 5.7f },
    { 0, "Percusión", "Batería de ordenador", "Golpes hechos con ruido y barridos", "src 5 cut 9000 grain 0", 4.3f },

    // --- Consola 83
    { 1, "Melodías", "Héroe saltarín", "Plataformas alegres de colores", "src 0 duty 0.5 " DRY "d 0.35 s 0.45 steps 1", 5.9f },
    { 1, "Melodías", "Flauta de leyenda", "Aventuras con espada y mapas secretos", "src 0 duty 0.25 a 0.01 d 1 s 0.8 r 0.05 vib 0.2 vibw 0.3 steps 1", 4.1f },
    { 1, "Melodías", "Robot azul", "Acción futurista muy rápida", "src 0 duty 0.25 dmove 1 " DRY "d 0.5 s 0.6 vib 0.3 vibw 0.12 vibhz 7 layer 5 lvol 0.6", 5.9f },
    { 1, "Melodías", "Cazadora espacial", "Exploración solitaria en otro planeta", "src 0 duty 0.125 a 0.05 d 2 s 0.7 r 0.3 vib 0.15 layer 1 det 14 echo 0.3 echot 0.25", 4.5f },
    { 1, "Melodías", "Castillo gótico", "Vampiros, látigos y órgano", "src 0 duty 0.5 dmove 1 d 0.6 s 0.55 r 0.06 layer 5 lvol 0.7 det 8 steps 1", 4.7f },
    { 1, "Melodías", "Fantasía de cristal", "Arpegios suaves de un juego de rol", "src 0 duty 0.5 a 0.002 d 0.7 s 0 r 0.4 layer 5 echo 0.3 echot 0.2 echof 0.45", 6.9f },
    { 1, "Bajos", "Bajo en escalera", "El bajo de casi toda la consola", "src 1 wave 0 " DRY "d 0.1 s 1 vel 0", 1.6f },
    { 1, "Bajos", "Bajo en escalera corto", "Plataformas con bajo saltarín", "src 1 wave 0 a 0.002 d 0.16 s 0 r 0.02 vel 0", 11.5f },
    { 1, "Arpegios", "Acorde en un canal", "Tres notas que parecen una", "src 0 duty 0.5 arp 1 arphz 60 d 0.6 s 0.5 steps 1", 4.4f },
    { 1, "Efectos", "Moneda", "Recoger algo brillante", "src 0 duty 0.5 sweep -5 swt 0.12 d 0.6 s 0 r 0.3", 7.2f },
    { 1, "Efectos", "Salto", "Barrido corto hacia arriba", "src 0 duty 0.5 sweep -14 swt 0.25 d 0.25 s 0 r 0.1", 11.2f },
    { 1, "Percusión", "Batería de cartucho", "Bombo en escalera, caja y platos de ruido", "src 5 steps 1 s 0.4", 5.1f },
    { 1, "Percusión", "Ruido metálico", "Pasos, motores y golpes de metal", "src 2 noise 1 d 0.3 s 0.3 steps 1", 0.3f },

    // --- Portatil 89
    { 2, "Criaturas", "Pueblo natal", "Criaturas de bolsillo: el primer pueblo, tranquilo", "src 0 duty 0.5 a 0.005 d 1.2 s 0.55 r 0.08 vib 0.12 vibw 0.35 steps 1", 3.6f },
    { 2, "Criaturas", "Ruta con hierba alta", "Criaturas de bolsillo: caminar por la primera ruta", "src 0 duty 0.75 a 0.002 d 0.45 s 0.35 r 0.04 steps 1", 6.9f },
    { 2, "Criaturas", "Combate salvaje", "Criaturas de bolsillo: melodía tensa de combate", "src 0 duty 0.25 dmove 1 " DRY "d 0.8 s 0.75 vib 0.25 vibw 0.15 vibhz 7.5 steps 1", 4.6f },
    { 2, "Criaturas", "Líder del gimnasio", "Criaturas de bolsillo: combate importante, con dos canales", "src 0 duty 0.125 " DRY "d 0.9 s 0.75 layer 1 det 10 lvol 0.7 vib 0.2 steps 1", 4.7f },
    { 2, "Criaturas", "Torre encantada", "Criaturas de bolsillo: el pueblo que daba miedo", "src 1 wave 7 a 0.01 d 1.8 s 0.3 r 0.5 vib 0.2 vibhz 4 layer 5 lvol 0.6 det 18 echo 0.3 echot 0.3", 1.0f },
    { 2, "Criaturas", "Centro de curación", "Criaturas de bolsillo: el sitio donde descansan", "src 0 duty 0.5 a 0.002 d 0.3 s 0.2 r 0.06 layer 3 lvol 0.25 steps 1", 7.8f },
    { 2, "Criaturas", "Bicicleta", "Criaturas de bolsillo: paseo rápido", "src 0 duty 0.25 " DRY "d 0.22 s 0.25 steps 1 layer 5 lvol 0.5", 9.7f },
    { 2, "Criaturas", "Grito de criatura", "Criaturas de bolsillo: voz inventada, cambia con cada tecla", "src 0 duty 0.125 dmove 2 sweep 9 swt 0.5 vib 1.4 vibhz 18 vibw 0.01 d 0.7 s 0 r 0.2 layer 1 det 45 lvol 0.8 grain 0.5", 6.0f },
    { 2, "Bajos", "Bajo de onda", "Criaturas de bolsillo: el canal de 32 puntos en los graves", "src 1 wave 4 " DRY "d 0.8 s 0.8 vel 0", 2.0f },
    { 2, "Bajos", "Bajo de onda marcado", "Criaturas de bolsillo: bajo de combate, seco y rápido", "src 1 wave 1 a 0.002 d 0.14 s 0.25 r 0.02 vel 0", 8.2f },
    { 2, "Melodías", "Bola rosa", "Plataformas tiernas y redondas", "src 0 duty 0.5 " DRY "d 0.25 s 0.3 vib 0.15 vibw 0.1 layer 5 steps 1", 8.1f },
    { 2, "Melodías", "Bloques que caen", "Rompecabezas con aire folclórico", "src 0 duty 0.25 " DRY "d 0.35 s 0.4 layer 1 det 5 lvol 0.4 steps 1", 7.4f },
    { 2, "Melodías", "Isla del sueño", "Aventura portátil junto al mar", "src 1 wave 2 a 0.01 d 1.5 s 0.7 r 0.12 vib 0.18 layer 5 lvol 0.5", 2.1f },
    { 2, "Arpegios", "Arpegio portátil", "Acordes en un solo canal", "src 0 duty 0.25 arp 1 arphz 60 d 0.5 s 0.4 steps 1", 6.2f },
    { 2, "Percusión", "Batería portátil", "Criaturas de bolsillo: ruido corto para el ritmo", "src 5 steps 1 s 0.25 spk 0", 6.5f },

    // --- FM 88
    { 3, "Bajos", "Bajo de erizo", "Velocidad y anillos: bajo con chasquido", "src 3 alg 1 fb 0.5 r1 5 r2 1 r3 1 r4 1 l1 0.42 l2 0.4 l3 0.55 l4 1 d1 0.25 d2 0.45 d3 0.6 d4 0.75 r 0.04 s 0.8", 3.5f },
    { 3, "Bajos", "Bajo de calle", "Peleas callejeras con ritmo de club", "src 3 alg 5 fb 0.55 r1 1 r2 1 r3 1 r4 0 l1 0.6 l2 0.9 l3 0.6 l4 0.8 d1 0.4 d2 0.8 d3 0.35 d4 0.8 r 0.05 s 0.8", 7.0f },
    { 3, "Metales", "Metal áspero", "Intros de acción arcade", "src 3 alg 5 fb 0.6 r1 1 r2 1 r3 2 r4 1 l1 0.5 l2 0.9 l3 0.45 l4 0.9 d1 0.9 d2 0.9 d3 1 d4 1 a 0.03 d 0.6 s 0.8 r 0.1 vib 0.12", 3.3f },
    { 3, "Melodías", "Solo de zona", "Melodía brillante de carreras", "src 3 alg 5 fb 0.35 r1 2 r2 1 r3 2 r4 1 l1 0.5 l2 0.9 l3 0.3 l4 0.8 d1 0.8 d2 1 d3 1 d4 1 a 0.008 d 1 s 0.8 r 0.12 vib 0.2 layer 1 lvol 0.2 echo 0.2", 1.0f },
    { 3, "Melodías", "Guitarra eléctrica FM", "Jefe final con mucha distorsión", "src 3 alg 3 fb 0.95 r1 1 r2 3 r3 1 r4 1 l1 0.7 l2 0.45 l3 0.6 l4 1 d1 0.95 d2 0.9 d3 1 d4 1 d 2 s 0.7 r 0.1 vib 0.2 grain 0.4", -0.3f },
    { 3, "Teclas", "Piano eléctrico FM", "Zonas acuáticas y menús", "src 3 alg 5 fb 0.2 r1 14 r2 1 r3 1 r4 1 l1 0.28 l2 0.8 l3 0.6 l4 0.8 d1 0.35 d2 0.85 d3 0.8 d4 0.85 r 0.3 s 0.7 room 0.15", 8.6f },
    { 3, "Teclas", "Campana FM", "Niveles de hielo", "src 3 alg 5 fb 0.1 r1 7 r2 1 r3 4 r4 2 l1 0.4 l2 0.9 l3 0.4 l4 0.4 d1 0.6 d2 0.9 d3 0.6 d4 0.7 r 0.8 s 0 d 2.5 echo 0.3", 5.2f },
    { 3, "Teclas", "Órgano FM", "Mazmorras y casinos", "src 3 alg 8 fb 0.15 r1 1 r2 2 r3 4 r4 0 l1 0.8 l2 0.7 l3 0.5 l4 0.7 d1 1 d2 1 d3 1 d4 1 s 1 r 0.05", 6.7f },
    { 3, "Percusión", "Batería FM", "Bombo y caja de consola de 16 bits", "src 5 grain 0.6 s 0.55", 5.2f },

    // --- 16 bits 90
    { 4, "Orquesta", "Cuerdas de reino", "Juegos de rol con castillos y aeronaves", "src 4 inst 2 a 0.12 d 2 s 0.85 r 0.5 echo 0.35 echot 0.13 echof 0.4", -1.5f },
    { 4, "Orquesta", "Trompeta heroica", "Fanfarria de victoria", "src 4 inst 0 a 0.015 d 0.6 s 0.75 r 0.12 vib 0.12 vibw 0.4 echo 0.3 echot 0.13", 0.8f },
    { 4, "Orquesta", "Coro de la torre", "La mazmorra final", "src 4 inst 8 a 0.18 d 3 s 0.9 r 0.8 echo 0.4 echot 0.2 echof 0.5", -1.3f },
    { 4, "Orquesta", "Flauta del bosque", "Un bosque con niebla", "src 4 inst 6 a 0.04 d 1 s 0.85 r 0.15 vib 0.2 vibw 0.3 echo 0.35 echot 0.2", 2.7f },
    { 4, "Orquesta", "Timbal lejano", "Entrada del jefe", "src 4 inst 17 d 0.9 s 0 r 0.6 sweep 3 swt 0.06 echo 0.3", 4.7f },
    { 4, "Teclas", "Arpa de menú", "Elegir partida en un juego de rol", "src 4 inst 11 d 1.4 s 0 r 0.7 echo 0.4 echot 0.24 echof 0.5", 3.8f },
    { 4, "Teclas", "Marimba de la selva", "Monos, barriles y lianas", "src 4 inst 12 d 0.6 s 0 r 0.3 echo 0.35 echot 0.18", 6.5f },
    { 4, "Teclas", "Bruma submarina", "Fase acuática de ensueño", "src 4 inst 5 a 0.02 d 3 s 0.4 r 1.2 layer 1 det 9 echo 0.5 echot 0.32 echof 0.6 wide 0.8", -0.7f },
    { 4, "Bajos", "Bajo slap de carreras", "Carreras de karts con funk", "src 4 inst 10 " DRY "d 0.6 s 0.3 echo 0.1", 5.5f },
    { 4, "Bajos", "Bajo redondo 16", "Plataformas con dinosaurios", "src 4 inst 9 " DRY "d 0.8 s 0.5", 4.2f },
    { 4, "Melodías", "Tambor y ocarina", "Isla con playas y tortugas", "src 4 inst 7 a 0.01 d 0.6 s 0.6 r 0.1 vib 0.1 layer 3 lvol 0.2 echo 0.3", 3.2f },
    { 4, "Melodías", "Acordeón de pueblo", "Taberna de aventuras", "src 4 inst 16 a 0.03 d 1 s 0.85 r 0.1 vib 0.08 layer 1 det 11 echo 0.2", -0.3f },
    { 4, "Percusión", "Batería de 16 bits", "Golpes redondos con eco corto", "src 5 echo 0.2 echot 0.1 echof 0.3 s 0.6", 4.9f },

    // --- CD 95
    { 5, "Orquesta", "Cuerdas de la ciudad", "Rol de ciudades oscuras y mercenarios", "src 4 inst 2 a 0.2 d 3 s 0.85 r 0.8 room 0.4 wide 0.7", -0.6f },
    { 5, "Orquesta", "Coro del ángel", "Jefe final con coro", "src 4 inst 8 a 0.1 d 3 s 0.9 r 1 room 0.5 layer 2 lvol 0.4", -1.8f },
    { 5, "Orquesta", "Metales de batalla", "Combates por turnos en 3D", "src 4 inst 1 a 0.025 d 0.8 s 0.75 r 0.2 room 0.3", 3.1f },
    { 5, "Melodías", "Ocarina del tiempo pasado", "Aventura en 3D, praderas y templos", "src 4 inst 7 a 0.03 d 1 s 0.9 r 0.25 vib 0.12 vibw 0.45 room 0.4", 2.5f },
    { 5, "Teclas", "Piano de la mansión", "Terror con pasillos y puertas", "src 4 inst 4 d 3 s 0 r 0.6 room 0.45 cut 5000", 3.2f },
    { 5, "Teclas", "Caja de música rota", "Terror con niebla", "src 4 inst 13 d 1.6 s 0 r 1 det 14 layer 1 lvol 0.4 room 0.5 echo 0.2", 2.8f },
    { 5, "Teclas", "Campanitas de estadio", "Criaturas de bolsillo: torneos en 3D", "src 4 inst 13 d 0.9 s 0 r 0.5 room 0.25", 6.2f },
    { 5, "Bajos", "Bajo slap del plomero", "Plataformas en 3D con funk", "src 4 inst 10 " DRY "d 0.7 s 0.35 room 0.12", 5.4f },
    { 5, "Melodías", "Guitarra del desierto", "Vaqueros y ruinas", "src 4 inst 14 d 1.5 s 0.1 r 0.4 room 0.3", 3.8f },
    { 5, "Percusión", "Batería de CD", "Golpes con sala", "src 5 room 0.25 s 0.7", 3.3f },

    // --- Portatil 01
    { 6, "Criaturas", "Trompetas del mar", "Criaturas de bolsillo: las famosas trompetas de la región tropical", "src 4 inst 0 a 0.006 d 0.5 s 0.75 r 0.08 vib 0.1 vibw 0.35 grain 0.45 echo 0.12 echot 0.1", 2.4f },
    { 6, "Criaturas", "Metales de combate", "Criaturas de bolsillo: combate contra un líder", "src 4 inst 1 a 0.004 d 0.4 s 0.65 r 0.06 layer 1 det 8 lvol 0.6 grain 0.5", 2.0f },
    { 6, "Criaturas", "Cuerdas de la ruta", "Criaturas de bolsillo: rutas largas bajo la lluvia", "src 4 inst 2 a 0.06 d 1.5 s 0.8 r 0.25 grain 0.4", 0 },
    { 6, "Criaturas", "Pulso con orquesta", "Criaturas de bolsillo: el pulso antiguo que seguía sonando", "src 0 duty 0.25 " DRY "d 0.6 s 0.5 layer 5 lvol 0.5 vib 0.12 steps 1 grain 0.2", 5.9f },
    { 6, "Criaturas", "Piano del pueblo", "Criaturas de bolsillo: pueblos y laboratorio", "src 4 inst 4 d 1 s 0.1 r 0.2 grain 0.4", 4.3f },
    { 6, "Criaturas", "Marimba de la playa", "Criaturas de bolsillo: ciudad junto al agua", "src 4 inst 12 d 0.5 s 0 r 0.2 grain 0.35", 7.1f },
    { 6, "Bajos", "Bajo slap portátil", "Criaturas de bolsillo: bajo movido de combate", "src 4 inst 10 " DRY "d 0.45 s 0.4 grain 0.4", 5.9f },
    { 6, "Melodías", "Flauta de reinos", "Estrategia por turnos con caballeros", "src 4 inst 6 a 0.02 d 1 s 0.8 r 0.12 vib 0.15 grain 0.4 echo 0.15", 2.7f },
    { 6, "Orquesta", "Pizzicato de misterio", "Abogados y detectives", "src 4 inst 3 d 0.35 s 0 r 0.15 grain 0.4", 8.3f },
    { 6, "Percusión", "Batería de 8 bits con grano", "Criaturas de bolsillo: ritmo con caja crujiente", "src 5 grain 0.7 s 0.55", 6.2f },

    // --- Doble 04
    { 7, "Criaturas", "Nieve del norte", "Criaturas de bolsillo: ruta helada con piano y campanas", "src 4 inst 13 d 1.4 s 0 r 0.8 layer 2 lvol 0.5 room 0.3 echo 0.2", 4.4f },
    { 7, "Criaturas", "Lago legendario", "Criaturas de bolsillo: algo antiguo despierta", "src 4 inst 8 a 0.15 d 3 s 0.85 r 0.9 room 0.4 vib 0.08", -0.7f },
    { 7, "Criaturas", "Combate de campeona", "Criaturas de bolsillo: el piano rápido antes del final", "src 4 inst 4 " DRY "d 0.9 s 0.15 r 0.12 layer 3 lvol 0.35 room 0.15", 5.0f },
    { 7, "Criaturas", "Sinte de la gran ciudad", "Criaturas de bolsillo: ciudad moderna con puentes", "src 0 duty 0.3 dmove 3 d 0.6 s 0.6 r 0.1 layer 1 det 12 cut 6000 room 0.12", 4.3f },
    { 7, "Criaturas", "Acordeón de otoño", "Criaturas de bolsillo: pueblo tranquilo", "src 4 inst 16 a 0.03 d 1 s 0.85 r 0.12 vib 0.08 room 0.2", 2.1f },
    { 7, "Criaturas", "Guitarra de la hoguera", "Criaturas de bolsillo: noche en la ruta", "src 4 inst 14 d 1.3 s 0.05 r 0.4 room 0.25", 4.1f },
    { 7, "Bajos", "Bajo de dos pantallas", "Criaturas de bolsillo: bajo limpio y con golpe", "src 4 inst 9 " DRY "d 0.6 s 0.55 grain 0.1", 4.6f },
    { 7, "Teclas", "Piano eléctrico de menú", "Juegos de entrenar la mente", "src 4 inst 5 d 1.6 s 0.2 r 0.3 room 0.15", 4.1f },
    { 7, "Orquesta", "Cuerdas de aventura", "Exploración con lápiz táctil", "src 4 inst 2 a 0.08 d 2 s 0.85 r 0.35 room 0.25", 0.4f },
    { 7, "Percusión", "Batería de dos pantallas", "Ritmo limpio con algo de sala", "src 5 grain 0.1 room 0.12 s 0.6", 4.2f },
};
#undef DRY
static const int kPresets = (int) (sizeof (presets) / sizeof (presets[0]));
inline bool presetValues (int i, float* out) { if (! readValues (presets[i].text, out)) return false; out[pEra] = (float) presets[i].era; out[pLev] = presets[i].level; return std::abs (presets[i].level) <= 24.f; }
inline int firstOf (int era) { for (int i = 0; i < kPresets; ++i) if (presets[i].era == era) return i; return 0; }
}
