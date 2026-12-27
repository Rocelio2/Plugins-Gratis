#pragma once
#include "Motor.h"
#include <cstring>
#include <map>

namespace hermes
{
inline juce::String tx (const char* s) { return juce::String::fromUTF8 (s); }

enum Unidad { uPor, uSt, uCent, uDb, uMs, uHz, uPan, uCuantos, uLista, uSiNo, uNota, uVel };
enum Hoja { hVoz, hVocoder, hTalk, hNotas, hEfectos, hMezcla, hVoces, hEspacio };
struct Def { const char* id; const char* nombre; float min, max, def, centro; Unidad u; Hoja hoja; const char* grupo; const char* ayuda; const char* lista = ""; };

enum Id {
    iTono, iFino, iFormante, iEnto, iModo, iRobotNota, iVibr, iVibv, iVeloc, iCinta,
    iDoble, iCVoces, iCTipo, iCNivel, iCSep, iCAncho, iAbajo, iArriba,
    iVBandas, iVFormante, iVAtaque, iVSoltar, iVNitidez, iVAire, iVCongela, iVOnda, iVUnison, iVDet, iVSub, iVRuido, iVGlide, iVVib, iVDoble, iVCoro, iVAncho,
    iTOnda, iTPoli, iTGlide, iTVib, iTVibv, iTOctava, iTFormante, iTBoca, iTTubo, iTBocina, iTCons, iTDoble, iTCoro, iTAncho,
    iNModo, iNAcorde, iNTono, iNEscala, iNOct, iNSost,
    iRobot, iRobotHz, iRadio, iSat, iGraves, iAgudos, iComp, iTemb, iTembV, iDMix, iDt, iDfb, iPing, iRMix, iRTam, iRBrillo,
    iLVoz, iLVoc, iLTalk, iLSeca, iPVoz, iPVoc, iPTalk, iPSeca, iVol,
    // Los nuevos, siempre al final: Olimpo recuerda las automatizaciones por su posicion
    iAfina, iAfinaV, iMotor, iVFuerza, iPuerta, iEses, iFiltro, iFiltroM, iBits, iTarta, iTartaV, iChorus, iFlanger, iPhaser, iAnchoE, iRTipo, iRPre, iRBrilla, iRAparta, kParams };

inline const Def kDefs[kParams] {
    { "tono", "Tono", -24, 24, 0, 0, uSt, hVoz, "Voz", "Más grave o más aguda, sin cambiar la velocidad" },
    { "fino", "Tono fino", -100, 100, 0, 0, uCent, hVoz, "Voz", "Ajuste pequeño del tono, en centésimas de semitono" },
    { "formante", "Formante", -12, 12, 0, 0, uSt, hVoz, "Voz", "El tamaño de la garganta. Abajo: gigante. Arriba: pequeñito. La nota no cambia" },
    { "ento", "Entonación", 0, 250, 100, 100, uPor, hVoz, "Voz", "0 % habla plano. Más de 100 % exagera las subidas y bajadas: muy cómico" },
    { "modo", "Nota", 0, 2, 0, 0, uLista, hVoz, "Voz", "Natural: tu entonación. Robot: siempre la misma nota. Teclado: canta la nota que toques", "Natural|Robot|Teclado" },
    { "rnota", "Nota del robot", 24, 72, 45, 0, uNota, hVoz, "Voz", "La nota fija cuando eliges Robot" },
    { "vibr", "Temblor", 0, 100, 0, 0, uPor, hVoz, "Voz", "El tono tiembla, como un cantante o un anciano" },
    { "vibv", "Vel. temblor", 1, 12, 5.5f, 5, uHz, hVoz, "Voz", "Rapidez del temblor" },
    { "veloc", "Velocidad", 25, 400, 100, 100, uVel, hVoz, "Velocidad", "Más rápido o más lento con el mismo tono. Funciona con la voz grabada" },
    { "cinta", "Cinta", 25, 400, 100, 100, uVel, hVoz, "Velocidad", "Como acelerar una cinta: cambian a la vez la velocidad y el tono. Funciona con la voz grabada" },
    { "doble", "Doble voz", 0, 100, 0, 0, uPor, hVoces, "Voces", "Otras dos tomas tuyas, una a cada lado" },
    { "cvoces", "Personas", 1, 8, 4, 0, uCuantos, hVoces, "Voces", "Cuántas voces hay en el coro" },
    { "ctipo", "Coro de", 0, 7, 0, 0, uLista, hVoces, "Voces", "Qué canta cada voz del coro", "Misma nota|Octavas|Quintas|Acorde mayor|Acorde menor|Multitud|Coro del Olimpo|Inframundo" },
    { "cnivel", "Coro", 0, 100, 0, 0, uPor, hVoces, "Voces", "Volumen del coro" },
    { "csep", "Desorden", 0, 100, 40, 0, uPor, hVoces, "Voces", "Cuánto se adelantan, atrasan y desafinan" },
    { "cancho", "Ancho", 0, 100, 80, 0, uPor, hVoces, "Voces", "Reparte las voces a los lados" },
    { "abajo", "Octava abajo", 0, 100, 0, 0, uPor, hVoces, "Voces", "Una sombra grave debajo de tu voz: autoridad divina" },
    { "arriba", "Octava arriba", 0, 100, 0, 0, uPor, hVoces, "Voces", "Un brillo agudo encima de tu voz" },

    { "vbandas", "Bandas", 8, 40, 28, 0, uCuantos, hVocoder, "Vocoder", "Pocas: robot antiguo. Muchas: se entiende mejor" },
    { "vformante", "Formante", -12, 12, 0, 0, uSt, hVocoder, "Vocoder", "Tamaño de la garganta del vocoder" },
    { "vataque", "Ataque", 1, 100, 2, 15, uMs, hVocoder, "Vocoder", "Lo que tarda en abrirse cada sílaba" },
    { "vsoltar", "Soltar", 5, 800, 14, 80, uMs, hVocoder, "Vocoder", "Lo que tarda en cerrarse. Alto: se derrite" },
    { "vnitidez", "Nitidez", 0, 100, 30, 0, uPor, hVocoder, "Vocoder", "Marca más unas vocales de otras" },
    { "vaire", "Eses", 0, 100, 60, 0, uPor, hVocoder, "Vocoder", "Deja pasar las eses y las tes para que se entienda" },
    { "vcongela", "Congelar", 0, 1, 0, 0, uSiNo, hVocoder, "Vocoder", "Se queda con la vocal que suena ahora" },
    { "vonda", "Sonido", 0, 4, 0, 0, uLista, hVocoder, "Sonido del teclado", "La onda que habla", "Sierra|Cuadrada|Pulso fino|Sierra y cuadrada|Órgano" },
    { "vunison", "Capas", 1, 7, 3, 0, uCuantos, hVocoder, "Sonido del teclado", "Copias de cada nota" },
    { "vdet", "Desafinar", 0, 100, 30, 0, uPor, hVocoder, "Sonido del teclado", "Separa las capas. Más grueso" },
    { "vsub", "Octava abajo", 0, 100, 20, 0, uPor, hVocoder, "Sonido del teclado", "Refuerzo grave" },
    { "vruido", "Aire", 0, 100, 5, 0, uPor, hVocoder, "Sonido del teclado", "Añade soplo. Todo aire: susurro" },
    { "vglide", "Deslizar", 0, 800, 0, 120, uMs, hVocoder, "Sonido del teclado", "Pasa de una nota a otra sin saltos" },
    { "vvib", "Vibrato", 0, 100, 0, 0, uPor, hVocoder, "Sonido del teclado", "Las notas ondulan" },
    { "vdoble", "Doble voz", 0, 100, 30, 0, uPor, hVocoder, "Voces", "Dos copias, una a cada lado" },
    { "vcoro", "Coro", 0, 100, 30, 0, uPor, hVocoder, "Voces", "Ancho y brillante, como varias voces" },
    { "vancho", "Ancho", 0, 100, 40, 0, uPor, hVocoder, "Voces", "Reparte las bandas a los lados" },

    { "tonda", "Sonido", 0, 4, 0, 0, uLista, hTalk, "Sonido del teclado", "La onda que sube por el tubo", "Sierra|Cuadrada|Pulso fino|Sierra y cuadrada|Órgano" },
    { "tpoli", "Tocar", 0, 1, 0, 0, uLista, hTalk, "Sonido del teclado", "Una nota: melodías clásicas. Acordes: varias a la vez", "Una nota|Acordes" },
    { "tglide", "Deslizar", 0, 800, 60, 120, uMs, hTalk, "Sonido del teclado", "Pasa de una nota a otra sin saltos. Muy de talk box" },
    { "tvib", "Vibrato", 0, 100, 15, 0, uPor, hTalk, "Sonido del teclado", "Las notas ondulan" },
    { "tvibv", "Vel. vibrato", 1, 12, 5.5f, 5, uHz, hTalk, "Sonido del teclado", "Rapidez del vibrato" },
    { "toctava", "Octava abajo", 0, 100, 15, 0, uPor, hTalk, "Sonido del teclado", "Refuerzo grave" },
    { "tformante", "Tamaño de boca", -12, 12, 0, 0, uSt, hTalk, "Boca y tubo", "Boca grande a la izquierda, pequeña a la derecha" },
    { "tboca", "Resonancia", 0, 100, 65, 0, uPor, hTalk, "Boca y tubo", "Cuánto marca las vocales" },
    { "ttubo", "Tubo", 0, 100, 40, 0, uPor, hTalk, "Boca y tubo", "El color del tubo de plástico" },
    { "tbocina", "Bocina", 0, 100, 35, 0, uPor, hTalk, "Boca y tubo", "Aprieta el altavoz que empuja el sonido por el tubo" },
    { "tcons", "Consonantes", 0, 100, 35, 0, uPor, hTalk, "Boca y tubo", "Deja pasar tus consonantes para que se entienda" },
    { "tdoble", "Doble voz", 0, 100, 0, 0, uPor, hTalk, "Voces", "Dos copias, una a cada lado" },
    { "tcoro", "Coro", 0, 100, 15, 0, uPor, hTalk, "Voces", "Ancho y brillante, como varias voces" },
    { "tancho", "Ancho", 0, 100, 30, 0, uPor, hTalk, "Voces", "Abre el sonido a los lados" },

    { "nmodo", "Notas", 0, 2, 1, 0, uLista, hNotas, "Notas", "De dónde salen las notas del vocoder y del talk box", "Teclado|Siguen mi voz|Acorde fijo" },
    { "nacorde", "Acorde", 0, 9, 1, 0, uLista, hNotas, "Notas", "Qué notas suenan a la vez", "Una nota|Octavas|Quinta|Mayor|Menor|Mayor séptima|Menor séptima|Suspendido|De la escala|Misterioso" },
    { "ntono", "Tono", 0, 11, 0, 0, uLista, hNotas, "Notas", "Tono de la canción", "Do|Do#|Re|Re#|Mi|Fa|Fa#|Sol|Sol#|La|La#|Si" },
    { "nescala", "Escala", 0, 2, 2, 0, uLista, hNotas, "Notas", "Al seguir tu voz, solo usa notas de esta escala", "Todas las notas|Mayor|Menor" },
    { "noct", "Octava", -2, 2, 0, 0, uCuantos, hNotas, "Notas", "Sube o baja el sonido del teclado" },
    { "nsost", "Mantener", 0, 1, 0, 0, uSiNo, hNotas, "Notas", "Las notas del teclado siguen sonando al soltarlas" },

    { "robot", "Metálico", 0, 100, 0, 0, uPor, hEfectos, "Carácter", "Voz de robot de película antigua" },
    { "robothz", "Zumbido", 10, 1000, 60, 120, uHz, hEfectos, "Carácter", "Grave: monstruo. Agudo: campana" },
    { "radio", "Megáfono", 0, 100, 0, 0, uPor, hEfectos, "Carácter", "Como por un altavoz pequeño" },
    { "sat", "Saturación", 0, 100, 0, 0, uPor, hEfectos, "Carácter", "Del calor a la furia" },
    { "graves", "Graves", -18, 18, 0, 0, uDb, hEfectos, "Carácter", "Pecho" },
    { "agudos", "Agudos", -18, 18, 0, 0, uDb, hEfectos, "Carácter", "Claridad" },
    { "comp", "Compresor", 0, 100, 0, 0, uPor, hEfectos, "Carácter", "Iguala lo flojo y lo fuerte" },
    { "temb", "Trémolo", 0, 100, 0, 0, uPor, hEfectos, "Carácter", "El volumen sube y baja" },
    { "tembv", "Vel. trémolo", 0.5f, 20, 5, 5, uHz, hEfectos, "Carácter", "Rapidez del trémolo" },
    { "dmix", "Delay", 0, 100, 0, 0, uPor, hEspacio, "Delay", "Volumen de las repeticiones" },
    { "dt", "Tiempo", 20, 1500, 350, 350, uMs, hEspacio, "Delay", "Separación entre repeticiones" },
    { "dfb", "Repeticiones", 0, 92, 35, 0, uPor, hEspacio, "Delay", "Cuántas veces se repite" },
    { "ping", "De lado a lado", 0, 1, 0, 0, uSiNo, hEspacio, "Delay", "Las repeticiones saltan de izquierda a derecha" },
    { "rmix", "Reverb", 0, 100, 0, 0, uPor, hEspacio, "Reverb", "Cuánta sala se oye" },
    { "rtam", "Tamaño", 0, 100, 50, 0, uPor, hEspacio, "Reverb", "De un cuarto a un templo" },
    { "rbrillo", "Brillo", 0, 100, 45, 0, uPor, hEspacio, "Reverb", "Oscura o brillante" },

    { "lvoz", "Voz", -60, 12, 0, -12, uDb, hMezcla, "", "Volumen de la voz cambiada" },
    { "lvoc", "Vocoder", -60, 12, -60, -12, uDb, hMezcla, "", "Volumen del vocoder" },
    { "ltalk", "Talk box", -60, 12, -60, -12, uDb, hMezcla, "", "Volumen del talk box" },
    { "lseca", "Original", -60, 12, -60, -12, uDb, hMezcla, "", "Tu voz sin cambios" },
    { "pvoz", "Paneo voz", -100, 100, 0, 0, uPan, hMezcla, "", "Paneo de la voz" },
    { "pvoc", "Paneo vocoder", -100, 100, 0, 0, uPan, hMezcla, "", "Paneo del vocoder" },
    { "ptalk", "Paneo talk box", -100, 100, 0, 0, uPan, hMezcla, "", "Paneo del talk box" },
    { "pseca", "Paneo original", -100, 100, 0, 0, uPan, hMezcla, "", "Paneo de la voz original" },
    { "vol", "Salida", -30, 12, 0, 0, uDb, hMezcla, "", "Volumen final" },

    { "afina", "Afinar", 0, 100, 0, 0, uPor, hVoz, "Afinar", "Lleva tu voz a las notas de la escala de abajo" },
    { "afinav", "Tarda", 0, 400, 40, 60, uMs, hVoz, "Afinar", "0: salta de nota en nota, muy robótico. Alto: se nota poco" },
    { "motor", "Tipo de audio", 0, 2, 0, 0, uLista, hVoz, "Afinar", "Una voz sola se cambia mejor de una forma, y una canción o varias voces, de otra", "Automático|Voz sola|Con música" },
    { "vfuerza", "Claridad", 0, 100, 80, 0, uPor, hVocoder, "Entender", "Iguala el sonido del teclado para que se entiendan todas las letras. Bajo: más oscuro y antiguo" },
    { "puerta", "Quitar ruido", 0, 100, 0, 0, uPor, hEfectos, "Limpiar y destrozar", "Calla el ruido de fondo cuando no hablas" },
    { "eses", "Suavizar eses", 0, 100, 0, 0, uPor, hEfectos, "Limpiar y destrozar", "Baja las eses que molestan" },
    { "filtro", "Filtro", -100, 100, 0, 0, uPor, hEfectos, "Limpiar y destrozar", "A la izquierda quita agudos, a la derecha quita graves" },
    { "filtrom", "Mover filtro", 0, 100, 0, 0, uPor, hEfectos, "Limpiar y destrozar", "El filtro va y viene solo" },
    { "bits", "Lo-fi", 0, 100, 0, 0, uPor, hEfectos, "Limpiar y destrozar", "Rompe el sonido como una consola antigua" },
    { "tarta", "Tartamudeo", 0, 100, 0, 0, uPor, hEfectos, "Limpiar y destrozar", "Repite trocitos al azar" },
    { "tartav", "Trozo", 30, 500, 120, 120, uMs, hEfectos, "Limpiar y destrozar", "Lo que dura cada trocito" },
    { "chorus", "Chorus", 0, 100, 0, 0, uPor, hEspacio, "Movimiento", "Ancho y brillante" },
    { "flanger", "Flanger", 0, 100, 0, 0, uPor, hEspacio, "Movimiento", "Como un avión que pasa" },
    { "phaser", "Phaser", 0, 100, 0, 0, uPor, hEspacio, "Movimiento", "Remolino suave" },
    { "anchoe", "Ancho total", 0, 200, 100, 0, uPor, hEspacio, "Movimiento", "0: todo al centro. 200: muy abierto" },
    { "rtipo", "Tipo", 0, 7, 0, 0, uLista, hEspacio, "Color de la reverb", "Qué lugar se oye", "Según tamaño|Sala|Placa|Habitación|Cámara|Catedral|Muelle|Abismo" },
    { "rpre", "Separación", 0, 200, 0, 0, uMs, hEspacio, "Color de la reverb", "La reverb espera un poco y la voz queda delante" },
    { "rshim", "Brillo celestial", 0, 100, 0, 0, uPor, hEspacio, "Color de la reverb", "La cola sube una octava, como un coro lejano" },
    { "rduck", "Apartarse", 0, 100, 0, 0, uPor, hEspacio, "Color de la reverb", "La reverb baja mientras hablas y sale al callar" },
};
inline bool esEntero (Unidad u) { return u == uLista || u == uSiNo || u == uCuantos || u == uNota; }
inline int buscarParam (const juce::String& id) { static const auto m = [] { std::map<juce::String, int> r; for (int i = 0; i < kParams; ++i) r[kDefs[i].id] = i; return r; }(); const auto i = m.find (id); return i == m.end() ? -1 : i->second; }
inline juce::StringArray opciones (int i) { return juce::StringArray::fromTokens (tx (kDefs[i].lista), "|", {}); }
inline juce::String nombreNota (int n) { return tx (kDefs[iNTono].lista).isEmpty() ? juce::String() : opciones (iNTono)[((n % 12) + 12) % 12] + juce::String (n / 12 - 2); }
inline juce::String texto (int i, float v)
{
    using S = juce::String; const auto& d = kDefs[i];
    switch (d.u)
    {
        case uSt: return (v > 0.04f ? "+" : "") + S (v, 1) + " st";
        case uCent: return (v > 0.5f ? "+" : "") + S (juce::roundToInt (v)) + " cent";
        case uDb: return v <= -59.5f ? S ("Apagado") : (v > 0.04f ? "+" : "") + S (v, 1) + " dB";
        case uMs: return v >= 1000 ? S (v / 1000, 2) + " s" : S (v, v < 10 ? 1 : 0) + " ms";
        case uHz: return S (v, v < 20 ? 1 : 0) + " Hz";
        case uPan: { const int n = juce::roundToInt (std::abs (v)); return n == 0 ? S ("Centro") : (v < 0 ? "Izq " : "Der ") + S (n); }
        case uCuantos: return S (juce::roundToInt (v));
        case uLista: return opciones (i)[juce::roundToInt (v)];
        case uSiNo: return v > 0.5f ? tx ("Sí") : S ("No");
        case uNota: return nombreNota (juce::roundToInt (v));
        default: return S (juce::roundToInt (v)) + " %";
    }
}

struct Preset { const char* grupo; const char* nombre; const char* valores; };
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> l {
        { "Dioses", "Dios del trueno", "tono=-5 formante=-3.5 abajo=55 doble=25 graves=5 agudos=2 sat=22 comp=45 rmix=34 rtam=78 rbrillo=40 dmix=14 dt=420 dfb=28" },
        { "Dioses", "Dios que se cree importante", "tono=-4 formante=-4 ento=170 abajo=35 doble=30 graves=4 comp=50 rmix=42 rtam=88 rbrillo=55 dmix=20 dt=520 dfb=35" },
        { "Dioses", "Dios resfriado", "tono=-3 formante=-1.5 ento=130 abajo=30 radio=24 agudos=-7 graves=2 comp=40 vibr=10 rmix=30 rtam=72" },
        { "Dioses", "Dios recién levantado", "tono=-7 formante=-3 ento=45 veloc=82 abajo=25 vibr=8 vibv=2.5 graves=5 agudos=-3 comp=35 rmix=28 rtam=70 rbrillo=25" },
        { "Dioses", "Dios enano con ego gigante", "tono=5 formante=5.5 ento=190 doble=20 agudos=2 comp=45 rmix=46 rtam=92 rbrillo=60 dmix=22 dt=480 dfb=38" },
        { "Dioses", "Dios borracho", "tono=-3 formante=-2 ento=210 veloc=88 vibr=38 vibv=1.6 doble=35 comp=35 rmix=32 rtam=75 dmix=16 dt=300 dfb=30" },
        { "Dioses", "Dios adolescente", "tono=3 formante=1 ento=230 vibr=22 vibv=7 comp=45 agudos=3 rmix=26 rtam=66" },
        { "Dioses", "Voz desde las nubes", "tono=-2 formante=-2 doble=45 cnivel=30 cvoces=5 ctipo=1 csep=45 graves=2 agudos=4 comp=40 rmix=58 rtam=96 rbrillo=70 dmix=25 dt=610 dfb=42 ping=1" },
        { "Dioses", "Coro del Olimpo", "tono=-2 formante=-2.5 cnivel=85 cvoces=8 ctipo=6 csep=45 cancho=100 abajo=30 comp=45 graves=3 rmix=48 rtam=90 rbrillo=50" },
        { "Dioses", "Dios del inframundo", "tono=-9 formante=-6 ento=80 abajo=60 cnivel=45 cvoces=5 ctipo=7 csep=60 sat=35 graves=6 agudos=-2 comp=50 rmix=36 rtam=85 rbrillo=20 vol=-2" },
        { "Dioses", "Oráculo misterioso", "formante=-1 cnivel=60 cvoces=6 ctipo=2 csep=55 lvoc=-9 vruido=80 vsoltar=180 nacorde=9 rmix=52 rtam=88 dmix=24 dt=560 dfb=48 ping=1" },
        { "Dioses", "Dios de la tele", "tono=-3 formante=-2 ento=150 radio=16 comp=70 graves=4 agudos=4 doble=20 dmix=16 dt=180 dfb=18 rmix=18 rtam=45" },
        { "Dioses", "Diosa solemne", "tono=6 formante=2.4 ento=120 doble=30 cnivel=22 cvoces=4 ctipo=1 agudos=3 comp=42 rmix=44 rtam=86 rbrillo=65" },

        { "Cambiar la voz", "De hombre a mujer", "tono=9 formante=2.8 ento=118 agudos=2 graves=-2 comp=20" },
        { "Cambiar la voz", "De mujer a hombre", "tono=-9 formante=-2.8 ento=88 graves=3 comp=20" },
        { "Cambiar la voz", "Niño", "tono=11 formante=5 ento=130 agudos=1 graves=-3 comp=20" },
        { "Cambiar la voz", "Gigante", "tono=-8 formante=-7 veloc=88 graves=5 comp=40 rmix=14 rtam=60" },
        { "Cambiar la voz", "Abuelo", "tono=-2 formante=-1 ento=120 vibr=32 vibv=6 veloc=88 graves=-3 agudos=-2 comp=30" },
        { "Cambiar la voz", "Locutor", "tono=-2 formante=-1.2 graves=5 agudos=4 comp=70 sat=10" },

        { "Personajes", "Ardilla", "cinta=165 agudos=1 comp=30" },
        { "Personajes", "Cámara lenta", "cinta=62 comp=30 rmix=10" },
        { "Personajes", "Robot", "modo=1 rnota=45 ento=0 robot=30 robothz=90 radio=22 comp=50" },
        { "Personajes", "Robot de película antigua", "robot=88 robothz=48 comp=50 radio=20 dmix=10 dt=60 dfb=20" },
        { "Personajes", "Extraterrestre", "tono=4 formante=-5 ento=180 robot=30 robothz=220 vibr=30 vibv=9 rmix=20 vol=6" },
        { "Personajes", "Monstruo", "tono=-10 formante=-8 abajo=60 sat=55 robot=14 robothz=28 graves=6 comp=55 rmix=14 vol=-2.5" },
        { "Personajes", "Megáfono", "radio=95 comp=60 dmix=12 dt=140 dfb=15 vol=-5" },
        { "Personajes", "Gente en la plaza", "cnivel=90 cvoces=8 ctipo=5 csep=100 cancho=100 comp=30 rmix=24 rtam=55" },
        { "Personajes", "Doble voz de estudio", "doble=60 comp=40 agudos=2 rmix=10" },

        { "Vocoder", "Robot funk", "lvoz=-60 lvoc=0 vonda=3 vunison=3 vbandas=22 vcoro=30 nacorde=6 nmodo=1 comp=35 rmix=10" },
        { "Vocoder", "Coro electrónico", "lvoz=-60 lvoc=0 vonda=0 vunison=7 vdet=55 vbandas=32 vcoro=65 vdoble=60 vancho=70 nacorde=8 comp=30 rmix=28 rtam=65" },
        { "Vocoder", "Robot antiguo", "lvoz=-60 lvoc=0 vonda=1 vunison=1 vdet=0 vsub=0 vbandas=10 vnitidez=10 vcoro=0 vdoble=0 vancho=0 nacorde=0 nmodo=2 comp=40" },
        { "Vocoder", "Susurro", "lvoz=-60 lvoc=0 vruido=100 vonda=2 vunison=1 vbandas=36 vsoltar=70 nacorde=0 noct=-2 comp=40 rmix=26 vol=-2" },
        { "Vocoder", "Dios digital", "lvoz=-6 lvoc=-1 tono=-5 formante=-3 abajo=40 vunison=5 vdet=40 vsub=70 vbandas=30 vformante=-2 nacorde=2 noct=-1 comp=45 graves=3 rmix=36 rtam=84" },
        { "Vocoder", "Se derrite", "lvoz=-60 lvoc=0 vsoltar=520 vataque=30 vunison=7 vdet=60 vcoro=60 vbandas=28 nacorde=6 rmix=45 rtam=85 dmix=20" },
        { "Vocoder", "Órgano del templo", "lvoz=-14 lvoc=0 vonda=4 vunison=3 vdet=15 vsub=40 vbandas=34 nacorde=3 vsoltar=90 rmix=50 rtam=94 rbrillo=40" },

        { "Talk box", "Funk de la costa", "lvoz=-60 ltalk=0 tonda=0 tglide=70 tvib=22 tcoro=20 nacorde=0 nmodo=1 comp=40 rmix=8 dmix=8 dt=260" },
        { "Talk box", "Introducción brillante", "lvoz=-60 ltalk=0 tonda=3 tpoli=1 tglide=30 tvib=18 tcoro=45 tdoble=50 tancho=70 nacorde=8 agudos=3 comp=45 rmix=18 rtam=55" },
        { "Talk box", "Grave y lento", "lvoz=-60 ltalk=0 tonda=1 toctava=70 tformante=-3 tglide=140 noct=-1 nacorde=0 graves=4 comp=40 rmix=12" },
        { "Talk box", "Tubo barato", "lvoz=-60 ltalk=0 ttubo=90 tbocina=85 tboca=85 tcons=20 tcoro=0 nacorde=0 radio=20 comp=40" },
        { "Talk box", "Dios del funk", "lvoz=-8 ltalk=0 tono=-4 formante=-3 abajo=30 tonda=3 toctava=50 tvib=25 tcoro=30 nacorde=0 comp=45 graves=3 rmix=30 rtam=80 dmix=14" },

        // Los nuevos, siempre al final: los proyectos recuerdan el numero de su preset
        { "Cantar", "Afinado natural", "afina=70 afinav=90 comp=30 eses=30 agudos=2 rmix=14 rtam=45 rtipo=2" },
        { "Cantar", "Afinado de estadio", "afina=100 afinav=0 doble=35 comp=50 agudos=3 eses=35 dmix=16 dt=375 dfb=30 rmix=20 rtam=60 rtipo=2" },
        { "Cantar", "Balada con lluvia", "afina=60 afinav=120 doble=25 comp=40 rmix=38 rtam=80 rtipo=5 rpre=45 rduck=40" },
        { "Cantar", "Trap nocturno", "afina=100 afinav=8 formante=-0.8 abajo=22 comp=55 sat=12 dmix=18 dt=320 dfb=35 ping=1 rmix=18 rtipo=2" },
        { "Cantar", "Coro de iglesia", "afina=60 afinav=60 cnivel=70 cvoces=8 ctipo=3 csep=40 cancho=100 comp=35 rmix=45 rtam=92 rtipo=5" },
        { "Cantar", "Pop brillante", "afina=80 afinav=35 doble=45 agudos=4 graves=-2 comp=55 eses=45 chorus=18 dmix=12 dt=250 dfb=25 rmix=16 rtipo=2" },
        { "Cantar", "Grito rasgado", "sat=48 comp=65 graves=2 agudos=2 eses=30 doble=30 rmix=14 rtipo=4 vol=-1.5" },
        { "Cantar", "Cantante de los 50", "filtro=12 sat=18 comp=50 agudos=-2 rmix=26 rtipo=6 rtam=40 dmix=14 dt=125 dfb=12" },
        { "Reverb y espacio", "Placa de estudio", "comp=30 eses=25 rmix=34 rtam=55 rtipo=2 rpre=25 rbrillo=60" },
        { "Reverb y espacio", "Catedral vacía", "rmix=62 rtam=96 rtipo=5 rpre=40 rbrillo=40" },
        { "Reverb y espacio", "Muelle viejo", "rmix=45 rtam=50 rtipo=6 sat=8" },
        { "Reverb y espacio", "Nube celestial", "rmix=65 rtam=90 rtipo=1 rshim=70 rbrillo=70 agudos=2 chorus=20" },
        { "Reverb y espacio", "Abismo", "formante=-1.5 rmix=70 rtam=95 rtipo=7 rbrillo=25 graves=3" },
        { "Reverb y espacio", "Baño de azulejos", "rmix=48 rtam=30 rtipo=3 rbrillo=80" },
        { "Reverb y espacio", "Eco del cañón", "dmix=45 dt=620 dfb=55 ping=1 rmix=24 rtam=80 rtipo=5" },
        { "Reverb y espacio", "Reverb que respira", "comp=35 rmix=60 rtam=85 rtipo=2 rduck=85 rpre=30" },
        { "Reverb y espacio", "Remolino", "phaser=70 chorus=25 rmix=24 rtam=60 dmix=14 dt=300" },
        { "Reverb y espacio", "Avión que pasa", "flanger=80 rmix=18 comp=30" },
        { "Aparatos", "Teléfono", "radio=80 comp=65 filtro=25 vol=-3" },
        { "Aparatos", "Radio vieja", "radio=70 sat=20 bits=18 comp=60 rmix=8 rtipo=3 vol=-2" },
        { "Aparatos", "Consola de 8 bits", "bits=72 comp=45 filtro=-12" },
        { "Aparatos", "Llamada sin cobertura", "radio=65 bits=45 tarta=45 tartav=70 comp=55 vol=-2" },
        { "Aparatos", "Disco rayado", "tarta=65 tartav=180 bits=10 comp=30" },
        { "Aparatos", "Debajo del agua", "filtro=-68 filtrom=30 chorus=55 vibr=12 vibv=2 rmix=30 rtam=70 comp=45 vol=6" },
        { "Aparatos", "Altavoz del aeropuerto", "radio=60 comp=65 dmix=22 dt=190 dfb=30 rmix=42 rtam=88 rtipo=5 vol=-2" },
        { "Más personajes", "Voz anónima", "tono=-6 formante=-4 ento=70 comp=45 graves=2" },
        { "Más personajes", "Demonio", "tono=-11 formante=-6 abajo=45 arriba=10 sat=40 robot=10 robothz=33 graves=5 comp=55 rmix=26 rtam=80 rtipo=7 vol=-2" },
        { "Más personajes", "Hada", "tono=10 formante=4 ento=140 chorus=30 agudos=3 graves=-4 rmix=36 rshim=45 rbrillo=75 dmix=14 dt=210" },
        { "Más personajes", "Fantasma", "tono=2 formante=-1 vibr=35 vibv=3.5 cnivel=35 cvoces=5 ctipo=5 csep=70 filtro=22 rmix=58 rtam=92 rtipo=7 dmix=20 dt=540 dfb=45" },
        { "Más personajes", "Inteligencia artificial", "ento=25 afina=100 afinav=0 formante=0.8 doble=30 flanger=18 comp=50 agudos=3 rmix=10 rtipo=3" },
        { "Más personajes", "Insecto", "tono=12 formante=8 robot=38 robothz=180 tarta=20 tartav=45 comp=45" },
        { "Más personajes", "Gemelos", "doble=70 cnivel=50 cvoces=2 ctipo=0 csep=60 cancho=100 comp=35" },
        { "Más personajes", "Ogro con hambre", "tono=-7 formante=-8 ento=150 sat=28 graves=4 comp=50 tarta=0 rmix=12 rtipo=3" },
        { "Más vocoder", "Voces de neón", "lvoz=-60 lvoc=0 vonda=0 vunison=5 vdet=35 vbandas=32 vnitidez=45 vfuerza=90 vcoro=40 vancho=60 nacorde=6 comp=35 rmix=20 rtam=60 rtipo=2 dmix=12 dt=375" },
        { "Más vocoder", "Robot claro", "lvoz=-60 lvoc=0 vonda=0 vunison=1 vdet=0 vsub=10 vbandas=36 vaire=80 vfuerza=100 vcoro=0 vdoble=0 vancho=10 nacorde=0 comp=40" },
        { "Más vocoder", "Banda de androides", "lvoz=-60 lvoc=0 vonda=3 vunison=5 vdet=45 vbandas=30 vsub=35 nacorde=8 vcoro=45 vdoble=50 comp=40 rmix=16 rtipo=2" },
        { "Más vocoder", "Bajo que habla", "lvoz=-60 lvoc=0 vonda=3 vunison=3 vdet=20 vsub=80 vbandas=28 noct=-1 nacorde=0 vcoro=10 graves=4 sat=14 comp=50" },
        { "Más vocoder", "Nube de voces", "lvoz=-60 lvoc=0 vonda=0 vunison=7 vdet=70 vsoltar=180 vataque=12 vbandas=32 nacorde=5 vcoro=70 rmix=52 rtam=90 rshim=40 comp=30" },
        { "Más vocoder", "Robot y persona", "lvoz=-5 lvoc=-3 vonda=0 vunison=3 vbandas=32 nacorde=8 afina=80 afinav=20 comp=45 rmix=14 rtipo=2" },
        { "Más vocoder", "Vocoder de ruido", "lvoz=-60 lvoc=0 vruido=100 vbandas=30 vfuerza=70 filtro=8 flanger=40 comp=40 rmix=20 vol=-1" },
        { "Más talk box", "Funk redondo", "lvoz=-60 ltalk=0 tonda=0 tglide=55 tvib=20 ttubo=45 tbocina=30 tboca=75 tcons=45 nacorde=0 tcoro=10 comp=45 rmix=8 rtipo=3" },
        { "Más talk box", "Fiesta de barrio", "lvoz=-60 ltalk=0 tonda=3 tpoli=1 nacorde=6 tglide=40 tvib=18 tcoro=35 tdoble=35 tcons=45 comp=45 dmix=10 dt=250 rmix=12 rtipo=2" },
        { "Más talk box", "Solo con tubo", "lvoz=-60 ltalk=0 tonda=2 tglide=90 tvib=35 tvibv=6 ttubo=60 tbocina=70 tboca=90 noct=1 nacorde=0 sat=22 dmix=20 dt=380 dfb=32 rmix=14" },
        { "Más talk box", "Tubo suave", "lvoz=-60 ltalk=0 tonda=1 tglide=80 tvib=12 ttubo=30 tbocina=10 tcons=30 tcoro=30 chorus=20 rmix=26 rtam=65 rtipo=2" },
    };
    return l;
}
}
