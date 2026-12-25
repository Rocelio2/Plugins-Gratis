#pragma once
// Que controles tiene cada modelo de EQ y de compresor, en que posiciones se mueven y como se llaman.
// Lo usan el motor y la ventana: lo que se ve es exactamente lo que suena.
#include "Params.h"
#include <cmath>

enum EqModel { eqClean, eqPassive, eqBritish, eqAmerican, eqConsole, kEqModels };
enum CompKind { cmClean, cmFet, cmOpto, cmConsole, cmTube, cmPunch, cmDiode, cmTubeOpto, cmMulti, cmBus, kCompKinds };

enum Role
{
    roNone, eHp, eHpFree, eLp, eLowF, eLowG, eLowAtt, eBell, eMidF, eMidG, eMidQ, eExtraF, eExtraG, eExtraQ, eHighF, eHighG, eHighQ, eHighAtt, eHighAttF, eBandpass, ePreamp, eDynamic,
    cRatio, cRatioAuto, cAttack, cRelease, cAllIn, cSide
};
struct ModelLink { Role role; int model; }; // model: parametro que elige el modelo

inline constexpr ModelLink modelLink (int p)
{
    switch (p)
    {
        case pEqHp: return { eHp, pEqModel };            case pEqLp: return { eLp, pEqModel };
        case pLowF: return { eLowF, pEqModel };          case pLow: return { eLowG, pEqModel };
        case pEqAttLow: return { eLowAtt, pEqModel };    case pEqLowBell: case pEqHighBell: return { eBell, pEqModel };
        case pMidF: return { eMidF, pEqModel };          case pMid: return { eMidG, pEqModel };        case pMidQ: return { eMidQ, pEqModel };
        case pEqM2F: return { eExtraF, pEqModel };       case pEqM2: return { eExtraG, pEqModel };     case pEqM2Q: return { eExtraQ, pEqModel };
        case pHighF: return { eHighF, pEqModel };        case pHigh: return { eHighG, pEqModel };      case pEqHighQ: return { eHighQ, pEqModel };
        case pEqAttHigh: return { eHighAtt, pEqModel };  case pEqAttHighF: return { eHighAttF, pEqModel };
        case pEqBand: return { eBandpass, pEqModel };    case pEqDrive: return { ePreamp, pEqModel };

        case pQCut: return { eHpFree, pQModel };         case pQLp: return { eLp, pQModel };
        case pQLowF: return { eLowF, pQModel };          case pQLow: return { eLowG, pQModel };
        case pQAttLow: return { eLowAtt, pQModel };      case pQLowBell: case pQHighBell: return { eBell, pQModel };
        case pQM1F: case pQM2F: return { eMidF, pQModel }; case pQM1: case pQM2: return { eMidG, pQModel }; case pQM1Q: case pQM2Q: return { eMidQ, pQModel };
        case pQHighF: return { eHighF, pQModel };        case pQHigh: return { eHighG, pQModel };      case pQHighQ: return { eHighQ, pQModel };
        case pQAttHigh: return { eHighAtt, pQModel };    case pQAttHighF: return { eHighAttF, pQModel };
        case pQBand: return { eBandpass, pQModel };      case pQDyn1: case pQDyn2: return { eDynamic, pQModel };

        case pRHp: return { eHp, pREqModel };            case pRLp: return { eLp, pREqModel };
        case pDHp: return { eHp, pDEqModel };            case pDLp: return { eLp, pDEqModel };
        case pRLowF: return { eLowF, pREqModel };        case pRLowG: return { eLowG, pREqModel };
        case pRMidF: return { eMidF, pREqModel };        case pRMidG: return { eMidG, pREqModel };
        case pRHighF: return { eHighF, pREqModel };      case pRHighG: return { eHighG, pREqModel };
        case pDLowF: return { eLowF, pDEqModel };        case pDLowG: return { eLowG, pDEqModel };
        case pDMidF: return { eMidF, pDEqModel };        case pDMidG: return { eMidG, pDEqModel };
        case pDHighF: return { eHighF, pDEqModel };      case pDHighG: return { eHighG, pDEqModel };

        case pCRatio: return { cRatioAuto, pCompModel }; case pCAtk: return { cAttack, pCompModel };   case pCRel: return { cRelease, pCompModel };
        case pCAll: return { cAllIn, pCompModel };       case pCSide: return { cSide, pCompModel };
        case pKRatio: return { cRatio, pKModel };        case pKAtk: return { cAttack, pKModel };      case pKRel: return { cRelease, pKModel };
        case pKAll: return { cAllIn, pKModel };          case pKSide: return { cSide, pKModel };
        case pJLRat: case pJMRat: case pJHRat: return { cRatio, pJModel }; case pJAtk: return { cAttack, pJModel }; case pJRel: return { cRelease, pJModel };
        default: return { roNone, -1 };
    }
}

// Controles que tiene de verdad cada equipo. Los que no aparecen no actuan.
inline constexpr bool modelShows (Role r, int m)
{
    switch (r)
    {
        // Paso alto y paso bajo estan en todos, aunque el equipo original no los tuviera
        case eLowAtt: case eHighAtt: case eHighAttF: case eHighQ: return m == eqPassive;
        case eBell:     return m == eqAmerican || m == eqConsole;
        case eMidQ:     return m == eqClean || m == eqConsole;
        case eExtraF: case eExtraG: case eExtraQ: return m == eqClean || m == eqConsole;
        case eHighF:    return m != eqBritish; // fijo en 12 kHz
        case eBandpass: return m == eqAmerican;
        case ePreamp:   return m == eqBritish || m == eqPassive;
        case eDynamic:  return m == eqClean;
        case cRatio: case cRatioAuto: return m != cmTube;
        case cAttack:   return m != cmOpto && m != cmTube && m != cmPunch && m != cmDiode;
        case cRelease:  return m != cmOpto && m != cmPunch;
        case cAllIn:    return m == cmFet;
        default:        return true;
    }
}

struct Steps { const float* values = nullptr; int count = 0; };
template <int N> constexpr Steps steps (const float (&v)[N]) { return { v, N }; }
inline Steps modelSteps (Role r, int m)
{
    static constexpr float passiveLow[] = { 20, 30, 60, 100 }, passiveMid[] = { 200, 300, 500, 700, 1000, 1500, 2000, 3000, 4000, 5000, 7000 }, passiveHigh[] = { 3000, 4000, 5000, 8000, 10000, 12000, 16000 }, passiveCut[] = { 5000, 10000, 20000 };
    static constexpr float britishHp[] = { 10, 50, 80, 160, 300 }, britishLow[] = { 35, 60, 110, 220 }, britishMid[] = { 360, 700, 1600, 3200, 4800, 7200 }, britishHigh[] = { 12000 };
    static constexpr float americanLow[] = { 50, 100, 200, 300, 400 }, americanMid[] = { 400, 800, 1500, 3000, 5000 }, americanHigh[] = { 5000, 7000, 10000, 12500, 15000 }, americanGain[] = { -12, -9, -6, -4, -2, 0, 2, 4, 6, 9, 12 };
    static constexpr float fetRatio[] = { 4, 8, 12, 20 }, optoRatio[] = { 3, 20 }, busRatio[] = { 2, 4, 10 }, tubeRatio[] = { 4 }, diodeRatio[] = { 1.5f, 2, 3, 4, 6 }, multiRatio[] = { 1, 2, 3, 4, 6, 10, 20 }, americanRatio[] = { 1.5f, 2, 3, 4, 6, 10, 20 };
    static constexpr float busAttack[] = { 0.1f, 0.3f, 1, 3, 10, 30 }, americanAttack[] = { 0.05f, 0.1f, 0.3f, 1, 3, 10, 30 };
    static constexpr float busRelease[] = { 100, 300, 600, 1200, 2000 }, tubeRelease[] = { 300, 800, 2000 }, diodeRelease[] = { 100, 400, 800, 1500, 2000 }, americanRelease[] = { 50, 100, 200, 500, 1000, 2000 };
    switch (r)
    {
        case eHp: case eHpFree: return m == eqBritish ? steps (britishHp) : Steps {};
        case eLowF:     return m == eqPassive ? steps (passiveLow) : m == eqBritish ? steps (britishLow) : m == eqAmerican ? steps (americanLow) : Steps {};
        case eMidF:     return m == eqPassive ? steps (passiveMid) : m == eqBritish ? steps (britishMid) : m == eqAmerican ? steps (americanMid) : Steps {};
        case eHighF:    return m == eqPassive ? steps (passiveHigh) : m == eqBritish ? steps (britishHigh) : m == eqAmerican ? steps (americanHigh) : Steps {};
        case eHighAttF: return steps (passiveCut);
        case eLowG: case eMidG: case eHighG: return m == eqAmerican ? steps (americanGain) : Steps {};
        case cRatio: case cRatioAuto:
            return m == cmFet ? steps (fetRatio) : m == cmOpto ? steps (optoRatio) : m == cmConsole ? steps (busRatio) : m == cmTube ? steps (tubeRatio) : m == cmDiode ? steps (diodeRatio)
                 : m == cmMulti ? steps (multiRatio) : m == cmBus ? steps (americanRatio) : Steps {};
        case cAttack:   return m == cmConsole ? steps (busAttack) : m == cmBus ? steps (americanAttack) : Steps {};
        case cRelease:  return m == cmConsole ? steps (busRelease) : m == cmTube ? steps (tubeRelease) : m == cmDiode ? steps (diodeRelease) : m == cmBus ? steps (americanRelease) : Steps {};
        default:        return {};
    }
}
inline float modelSnap (Role r, int m, float v)
{
    const auto s = modelSteps (r, m);
    if (s.count == 0 || (r == cRatioAuto && v < 1.05f)) return v; // 1 en la fila: automatica
    const bool linear = r == eLowG || r == eMidG || r == eHighG;
    float best = s.values[0], distance = 1.0e9f;
    for (int i = 0; i < s.count; ++i)
    {
        const float d = linear ? std::abs (v - s.values[i]) : std::abs (std::log (v / s.values[i]));
        if (d < distance) { distance = d; best = s.values[i]; }
    }
    return best;
}
// En la ultima posicion, la consola y el puente de diodos sueltan solos segun la musica
inline bool autoRelease (int m, float ms) { return (m == cmConsole || m == cmDiode) && ms > 1900.f; }
// Los FET son tan rapidos que la perilla recorre de 0.02 a 0.8 ms
inline float realAttack (int m, float ms) { return m == cmFet ? std::fmin (0.8f, std::fmax (0.02f, 0.05f * ms)) : m == cmMulti ? std::fmin (30.f, std::fmax (0.05f, 0.3f * ms)) : ms; }

inline const char* eqModelHelp (int m)
{
    static const char* const text[] = {
        "Cuatro bandas libres con corte de graves y de agudos.",
        "Graves: sube y Aten\xc3\xba" "a a la vez en la misma frecuencia para dar peso sin barro. Frecuencias por pasos.",
        "Frecuencias por pasos, agudos fijos en 12 kHz, corte de 18 dB por octava y Previo para calentar.",
        "Sube y baja por pasos de 2, 4, 6, 9 y 12 dB. Cuanto m\xc3\xa1s mueves, m\xc3\xa1s estrecha es la campana.",
        "Cuatro bandas libres, medios con ancho, extremos en estante o campana y dos filtros." };
    return text[m];
}
inline const char* compModelHelp (int m)
{
    static const char* const text[] = {
        "Transparente, con todos los controles libres.",
        "Ataque en microsegundos y relaciones 4, 8, 12 y 20. Todos los botones: explosivo.",
        "Ataque fijo; suelta la mitad r\xc3\xa1pido y el resto despacio. Solo eliges Comprimir o Limitar.",
        "Ataque y Soltar por pasos. La \xc3\xbaltima posici\xc3\xb3n de Soltar es autom\xc3\xa1tica.",
        "Sin relaci\xc3\xb3n fija: cuanto m\xc3\xa1s entra, m\xc3\xa1s aprieta. Soltar tiene tres posiciones lentas.",
        "Aprieta de golpe al pasar el umbral. Decide solo el ataque y suelta a ritmo constante: mucha pegada.",
        "Suave y grueso, con cuerpo en los medios. La \xc3\xbaltima posici\xc3\xb3n de Soltar es autom\xc3\xa1tica.",
        "\xc3\x93ptico con ataque y soltar a tu gusto. Muy suave en voces y bajos.",
        "La curva cambia con la relaci\xc3\xb3n: 2 es muy suave, 10 parece \xc3\xb3ptico y M\xc3\xa1ximo lo aplasta.",
        "Firme y con golpe. Ignorar graves evita que el bombo lo dispare todo." };
    return text[m];
}
