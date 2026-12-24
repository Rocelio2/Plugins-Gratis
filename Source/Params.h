#pragma once
// Tabla unica de parametros y modulos. La usan el motor, la interfaz, los presets y las pruebas.
#include <array>
#include <cstdint>
#include <cstring>

// Hasta kNumModules forman la fila movil; los 4 ultimos son la pestaña Master, siempre en ese orden
enum Module
{
    mReverb, mDelay, mChorus, mSat, mEq, mComp, mGate, mAuto, mTune, mDist, mNoise, mWobble, mDigital, mMagnet,
    mTrem, mFilter, mSpeaker, mPump, mPhaser, mBrake, mMulti, mPitch, mSampler,
    kNumModules,
    mMRes = kNumModules, mMEq, mMComp, mMLim,
    kAllModules,
    mGlobal = 99
};
enum Kind { kFloat, kStep, kBool, kChoice };

enum Param
{
    pMix, pOut,
    pRType, pDecay, pSize, pPre, pWidth, pAttack, pWarmth, pMotion, pMRate, pLowCut, pHighCut, pShimmer, pShift, pShMode, pShTone, pFreeze,
    pRLowG, pRLowF, pRMidG, pRMidF, pRHighG, pRHighF, pREqModel, pRComp, pRCompModel, pRDuck, pRDuckRel, pRMix,
    pAKey, pAScale, pASpeed, pAAmt, pATrans,
    pTKey, pTScale, pTSpeed, pTTol, pTAmt,
    pXType, pXDrive, pXTone, pXMix, pXLow, pXOut, pXBand, pXBLow, pXBMid, pXBHigh, pXCLow, pXCHigh,
    pNType, pNLevel, pNTone, pNFollow,
    pWRate, pWFlut, pWDepth, pWWidth,
    pBBits, pBRate, pBMix, pBSmooth,
    pMWear, pMDrop, pMRateD,
    pVRate, pVSync, pVDepth, pVShape, pVPan,
    pFType, pFCut, pFRes, pFLfo, pFLRate, pFSync, pFShape, pFStereo, pFEnv, pFRel, pFWord, pFVowel, pFMix,
    pOType, pODrive, pOMix, pOMono,
    pPShape, pPDiv, pPDepth, pPCurve,
    pHRate, pHDepth, pHFb, pHMix,
    pZGo, pZStop, pZStart,
    pJLThr, pJLRat, pJLGain, pJCLow, pJAtk, pJMThr, pJMRat, pJMGain, pJCHigh, pJRel, pJHThr, pJHRat, pJHGain, pJModel, pJAmt,
    pISemi, pIFine, pIMix, pIGlide,
    pYAtk, pYDec, pYSus, pYRel, pYVel, pYVoices, pYGlide, pYLevel, pYPan, pYStart, pYEnd, pYMode, pYLStart, pYLFade, pYRev, pYChop, pYRoot, pYSemi, pYFine, pYFType, pYCut, pYRes, pYFEnv, pYVRate, pYVDepth, pYIn,
    pDTime, pDFb, pSync, pDTone, pDCut, pPing,
    pDLowG, pDLowF, pDMidG, pDMidF, pDHighG, pDHighF, pDEqModel, pDComp, pDCompModel, pDDuck, pDDuckRel, pDLevel,
    pCRate, pCDepth, pCMix, pCWidth,
    pSDrive, pSMix, pSTone, pSType, pSBand, pSBLow, pSBMid, pSBHigh, pSCLow, pSCHigh,
    pEqModel, pLow, pMid, pHigh, pLowF, pMidF, pMidQ, pHighF,
    pCompSrc, pCompModel, pComp, pCAtk, pCRel,
    pGate, pSens, pGRel,
    pRDepth, pRSharp, pRSens, pRSpeed, pRLow, pRHigh, pRMixM, pRDelta,
    pQModel, pQCut, pQLowF, pQLow, pQM1F, pQM1, pQM1Q, pQM2F, pQM2, pQM2Q, pQHighF, pQHigh, pQAna,
    pKModel, pKThr, pKRatio, pKAtk, pKRel, pKMake, pKMix, pKAna,
    pLGain, pLCeil, pLRel,
    pOnReverb, pOnDelay, pOnChorus, pOnSat, pOnEq, pOnComp, pOnGate,
    pOnAuto, pOnTune, pOnDist, pOnNoise, pOnWobble, pOnDigital, pOnMagnet,
    pOnTrem, pOnFilter, pOnSpeaker, pOnPump, pOnPhaser, pOnBrake, pOnMulti, pOnPitch, pOnSampler, pOnMRes, pOnMEq, pOnMComp, pOnMLim,
    kNumParams
};

struct ParamInfo
{
    const char* id; const char* name;
    float min, max, def, centre;
    const char* unit;
    int module;
    int basic;           // pestaña principal: 1 = perilla pequeña, 2 = la grande
    Kind kind = kFloat;
    const char* choices = "";
};

inline constexpr ParamInfo kParams[kNumParams] = {
    { "mix",     "Mezcla",             0, 100, 100, 50, " %", mGlobal, 1 },
    { "out",     "Volumen",            -24, 12, 0, -3, " dB", mGlobal, 1 },

    { "rtype",   "Tipo",               0, 6, 0, 3, "", mReverb, 1, kChoice, "Sala|Plate|Habitaci\xc3\xb3n|C\xc3\xa1mara|Catedral|Muelle|Shimmer" },
    { "decay",   "Duraci\xc3\xb3n",    0.3f, 30, 3, 4, " s", mReverb, 1 },
    { "size",    "Tama\xc3\xb1o",      0, 100, 40, 50, " %", mReverb, 0 },
    { "pre",     "Retraso",            0, 200, 15, 50, " ms", mReverb, 0 },
    { "width",   "Est\xc3\xa9reo",     0, 100, 100, 50, " %", mReverb, 0 },
    { "attack",  "Suavidad",           0, 100, 40, 50, " %", mReverb, 0 },
    { "warmth",  "Calidez",            0, 100, 45, 50, " %", mReverb, 0 },
    { "motion",  "Movimiento",         0, 100, 40, 50, " %", mReverb, 0 },
    { "mrate",   "Velocidad mov.",     0.2f, 3, 1, 1, " x", mReverb, 0 },
    { "lowcut",  "Corte graves",       20, 1000, 120, 180, " Hz", mReverb, 0 },
    { "highcut", "Corte agudos",       1000, 20000, 12000, 6000, " Hz", mReverb, 0 },
    { "shimmer", "Shimmer",            0, 100, 0, 50, " %", mReverb, 0 },
    { "shift",   "Tono shimmer",       -12, 12, 12, 0, " st", mReverb, 0, kStep },
    { "shmode",  "Modo shimmer",       0, 2, 0, 1, "", mReverb, 0, kChoice, "Simple|Doble|Reversa" },
    { "shtone",  "Brillo shimmer",     0, 100, 50, 50, " %", mReverb, 0 },
    { "freeze",  "Congelar",           0, 1, 0, 0.5f, "", mReverb, 0, kBool },
    { "rlow",    "EQ graves",          -12, 12, 0, 0, " dB", mReverb, 0 },
    { "rlowf",   "Punto graves",       60, 500, 200, 200, " Hz", mReverb, 0 },
    { "rmid",    "EQ medios",          -12, 12, 0, 0, " dB", mReverb, 0 },
    { "rmidf",   "Punto medios",       200, 6000, 1000, 1000, " Hz", mReverb, 0 },
    { "rhigh",   "EQ agudos",          -12, 12, 0, 0, " dB", mReverb, 0 },
    { "rhighf",  "Punto agudos",       2000, 12000, 5000, 5000, " Hz", mReverb, 0 },
    { "reqmod", "Modelo de EQ", 0, 4, 0, 2, "", mReverb, 0, kChoice, "Limpio|V\xc3\xa1lvula pasiva|Consola inglesa|Americana|Consola de mezcla" },
    { "rcomp",   "Compresi\xc3\xb3n",  0, 100, 0, 50, " %", mReverb, 0 },
    { "rcmod", "Modelo comp.", 0, 4, 0, 2, "", mReverb, 0, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas" },
    { "rduck",   "Ducking",            0, 100, 0, 50, " %", mReverb, 1 },
    { "rdrel",   "Volver (ducking)",   30, 1500, 250, 250, " ms", mReverb, 0 },
    { "rmix",    "Mezcla",             0, 100, 30, 50, " %", mReverb, 2 },

    { "atkey",   "Nota",               0, 11, 0, 5, "", mAuto, 1, kChoice, "Do|Do#|Re|Re#|Mi|Fa|Fa#|Sol|Sol#|La|La#|Si" },
    { "atscale", "Escala",             0, 5, 0, 2, "", mAuto, 1, kChoice, "Crom\xc3\xa1tica|Mayor|Menor|Pent. mayor|Pent. menor|Blues" },
    { "atspeed", "Velocidad",          0, 200, 0, 60, " ms", mAuto, 1 },
    { "atamt",   "Cantidad",           0, 100, 100, 50, " %", mAuto, 2 },
    { "attrans", "Transponer",         -12, 12, 0, 0, " st", mAuto, 0, kStep },

    { "tukey",   "Nota",               0, 11, 0, 5, "", mTune, 1, kChoice, "Do|Do#|Re|Re#|Mi|Fa|Fa#|Sol|Sol#|La|La#|Si" },
    { "tuscale", "Escala",             0, 5, 0, 2, "", mTune, 1, kChoice, "Crom\xc3\xa1tica|Mayor|Menor|Pent. mayor|Pent. menor|Blues" },
    { "tuspeed", "Velocidad",          20, 400, 90, 120, " ms", mTune, 0 },
    { "tutol",   "Dejar pasar",        0, 50, 6, 20, " cents", mTune, 1 },
    { "tuamt",   "Cantidad",           0, 100, 85, 50, " %", mTune, 2 },

    { "xtype",   "Modo",               0, 5, 0, 2, "", mDist, 1, kChoice, "Overdrive|Fuzz|Metal|Tubo|Pliegue|Octava" },
    { "xdrive",  "Fuerza",             0, 100, 40, 50, " %", mDist, 2 },
    { "xtone",   "Tono",               0, 100, 60, 50, " %", mDist, 0 },
    { "xmix",    "Mezcla",             0, 100, 100, 50, " %", mDist, 1 },
    { "xlow",    "Corte graves",       20, 1000, 60, 180, " Hz", mDist, 0 },
    { "xout",    "Salida",             -24, 12, 0, -3, " dB", mDist, 0 },
    { "xband",   "Trabaja",            0, 1, 0, 0.5f, "", mDist, 0, kChoice, "Todo junto|Por bandas" },
    { "xbl",     "Cantidad graves",    0, 100, 15, 50, " %", mDist, 0 },
    { "xbm",     "Cantidad medios",    0, 100, 100, 50, " %", mDist, 0 },
    { "xbh",     "Cantidad agudos",    0, 100, 60, 50, " %", mDist, 0 },
    { "xcl",     "Cruce graves",       60, 1000, 200, 250, " Hz", mDist, 0 },
    { "xch",     "Cruce agudos",       1000, 10000, 3000, 3000, " Hz", mDist, 0 },

    { "ntype",   "Tipo",               0, 4, 0, 2, "", mNoise, 1, kChoice, "Vinilo|Cinta|Siseo|Lluvia|Zumbido" },
    { "nlevel",  "Nivel",              0, 100, 40, 50, " %", mNoise, 2 },
    { "ntone",   "Tono",               0, 100, 60, 50, " %", mNoise, 0 },
    { "nfollow", "Seguir sonido",      0, 100, 60, 50, " %", mNoise, 1 },

    { "wrate",   "Velocidad",          0.1f, 5, 0.8f, 0.9f, " Hz", mWobble, 1 },
    { "wflut",   "Temblor",            0, 100, 25, 50, " %", mWobble, 1 },
    { "wdepth",  "Profundo",           0, 100, 35, 50, " %", mWobble, 2 },
    { "wwidth",  "Est\xc3\xa9reo",     0, 100, 20, 50, " %", mWobble, 0 },

    { "bbits",   "Bits",               3, 16, 8, 9, " bits", mDigital, 1 },
    { "brate",   "Muestreo",           1000, 48000, 12000, 10000, " Hz", mDigital, 1 },
    { "bmix",    "Mezcla",             0, 100, 80, 50, " %", mDigital, 2 },
    { "bsmooth", "Suavizar",           0, 100, 50, 50, " %", mDigital, 0 },

    { "mwear",   "Desgaste",           0, 100, 40, 50, " %", mMagnet, 2 },
    { "mdrop",   "Ca\xc3\xad" "das",   0, 100, 25, 50, " %", mMagnet, 1 },
    { "mdrate",  "Ritmo ca\xc3\xad" "das", 0.2f, 4, 1, 1, " x", mMagnet, 0 },

    { "vrate",   "Velocidad",          0.1f, 20, 4.5f, 4, " Hz", mTrem, 1 },
    { "vsync",   "Al tempo",           0, 6, 0, 3, "", mTrem, 1, kChoice, "Libre|1/1|1/2|1/4|1/8|1/8 tresillo|1/16" },
    { "vdepth",  "Profundo",           0, 100, 55, 50, " %", mTrem, 2 },
    { "vshape",  "Forma",              0, 2, 0, 1, "", mTrem, 0, kChoice, "Suave|Tri\xc3\xa1ngulo|Cortada" },
    { "vpan",    "Lado a lado",        0, 100, 0, 50, " %", mTrem, 0 },

    { "ftype",   "Tipo",               0, 7, 0, 3, "", mFilter, 1, kChoice, "Quita agudos|Quita graves|Solo medios|Quita una banda|Quita agudos fuerte|Quita graves fuerte|Peine|Vocales y palabras" },
    { "fcut",    "Corte",              60, 18000, 2500, 1500, " Hz", mFilter, 2 },
    { "fres",    "Resonancia",         0, 100, 20, 50, " %", mFilter, 1 },
    { "flfo",    "Movimiento",         0, 100, 0, 50, " %", mFilter, 1 },
    { "flrate",  "Velocidad mov.",     0.02f, 10, 0.3f, 0.8f, " Hz", mFilter, 0 },
    { "fsync",   "Al tempo",           0, 6, 0, 3, "", mFilter, 0, kChoice, "Libre|1/1|1/2|1/4|1/8|1/8 tresillo|1/16" },
    { "fshape",  "Forma mov.",         0, 5, 0, 2, "", mFilter, 0, kChoice, "Suave|Tri\xc3\xa1ngulo|Sube|Baja|Cortada|Al azar" },
    { "fster",   "Est\xc3\xa9reo mov.", 0, 100, 0, 50, " %", mFilter, 0 },
    { "fenv",    "Seguir volumen",     -100, 100, 0, 0, " %", mFilter, 0 },
    { "frel",    "Volver",             5, 1000, 120, 120, " ms", mFilter, 0 },
    { "fword",   "Palabra",            0, 6, 0, 3, "", mFilter, 0, kChoice, "A E I O U|Wow|Ya|Hey|Oye|Ay|Miau" },
    { "fvowel",  "Vocal",              0, 100, 50, 50, " %", mFilter, 0 },
    { "fmix",    "Mezcla",             0, 100, 100, 50, " %", mFilter, 0 },

    { "otype",   "Aparato",            0, 4, 0, 2, "", mSpeaker, 1, kChoice, "Radio|Tel\xc3\xa9" "fono|Tocadiscos|Meg\xc3\xa1" "fono|Altavocito" },
    { "odrive",  "Fuerza",             0, 100, 25, 50, " %", mSpeaker, 1 },
    { "omix",    "Mezcla",             0, 100, 100, 50, " %", mSpeaker, 2 },
    { "omono",   "Mono",               0, 100, 100, 50, " %", mSpeaker, 0 },

    { "pshape",  "Forma",              0, 5, 0, 2, "", mPump, 1, kChoice, "Cl\xc3\xa1sica|Bombeo largo|Corta y seca|Onda suave|Entrecortada|Doble golpe" },
    { "pdiv",    "Cada",               0, 5, 2, 2, "", mPump, 1, kChoice, "1/1|1/2|1/4|1/8|1/8 tresillo|1/16" },
    { "pdepth",  "Cantidad",           0, 100, 70, 50, " %", mPump, 2 },
    { "pcurve",  "Duraci\xc3\xb3n",   0, 100, 65, 50, " %", mPump, 0 },

    { "hrate",   "Velocidad",          0.02f, 8, 0.4f, 0.8f, " Hz", mPhaser, 1 },
    { "hdepth",  "Profundo",           0, 100, 70, 50, " %", mPhaser, 1 },
    { "hfb",     "Realimentar",        0, 85, 35, 45, " %", mPhaser, 0 },
    { "hmix",    "Mezcla",             0, 100, 100, 50, " %", mPhaser, 2 },

    { "zgo",     "Frenar",             0, 1, 0, 0.5f, "", mBrake, 1, kBool },
    { "zstop",   "Tiempo",             0.1f, 3, 0.8f, 1, " s", mBrake, 2 },
    { "zstart",  "Arranque",           0.05f, 2, 0.3f, 0.5f, " s", mBrake, 1 },

    { "jlthr", "Graves: umbral", -60, 0, -24, -24, " dB", mMulti, 0 },
    { "jlrat", "Graves: relaci\xc3\xb3n", 1, 20, 3, 4, " :1", mMulti, 0 },
    { "jlgain", "Graves: nivel", -12, 12, 0, 0, " dB", mMulti, 0 },
    { "jxl",     "Cruce graves",       60, 1000, 200, 250, " Hz", mMulti, 0 },
    { "jatk",    "Ataque",             0.1f, 100, 12, 15, " ms", mMulti, 0 },
    { "jmthr", "Medios: umbral", -60, 0, -24, -24, " dB", mMulti, 0 },
    { "jmrat", "Medios: relaci\xc3\xb3n", 1, 20, 3, 4, " :1", mMulti, 0 },
    { "jmgain", "Medios: nivel", -12, 12, 0, 0, " dB", mMulti, 0 },
    { "jxh",     "Cruce agudos",       1000, 10000, 3000, 3000, " Hz", mMulti, 0 },
    { "jrel",    "Soltar",             20, 1000, 140, 200, " ms", mMulti, 0 },
    { "jhthr", "Agudos: umbral", -60, 0, -24, -24, " dB", mMulti, 0 },
    { "jhrat", "Agudos: relaci\xc3\xb3n", 1, 20, 3, 4, " :1", mMulti, 0 },
    { "jhgain", "Agudos: nivel", -12, 12, 0, 0, " dB", mMulti, 0 },
    { "jmod", "Modelo", 0, 4, 0, 2, "", mMulti, 1, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas" },
    { "jamt",    "Cantidad",           0, 100, 100, 50, " %", mMulti, 2 },

    { "isemi",   "Semitonos",          -24, 24, -5, 0, " st", mPitch, 2, kStep },
    { "ifine",   "Ajuste fino",        -100, 100, 0, 0, " cents", mPitch, 1 },
    { "imix",    "Mezcla",             0, 100, 100, 50, " %", mPitch, 1 },
    { "iglide",  "Deslizar",           1, 2000, 30, 200, " ms", mPitch, 0 },

    { "yatk", "Ataque", 1, 5000, 2, 200, " ms", mSampler, 1 },
    { "ydec", "Decaimiento", 1, 5000, 300, 400, " ms", mSampler, 0 },
    { "ysus", "Sost\xc3\xa9n", 0, 100, 100, 50, " %", mSampler, 0 },
    { "yrel", "Soltar", 1, 8000, 150, 400, " ms", mSampler, 1 },
    { "yvel", "Fuerza de tecla", 0, 100, 60, 50, " %", mSampler, 0 },
    { "yvoi", "Voces", 0, 2, 0, 1, "", mSampler, 0, kChoice, "Acordes|Una nota|Ligado" },
    { "ygli", "Deslizar", 0, 2000, 0, 200, " ms", mSampler, 0 },
    { "ylev", "Nivel", -40, 12, 0, -6, " dB", mSampler, 2 },
    { "ypan", "Lado", -100, 100, 0, 0, " %", mSampler, 0 },
    { "ysta", "Inicio", 0, 100, 0, 50, " %", mSampler, 0 },
    { "yend", "Fin", 0, 100, 100, 50, " %", mSampler, 0 },
    { "ymod", "Modo", 0, 3, 0, 1, "", mSampler, 0, kChoice, "Mientras toco|Una vez|Bucle|Bucle ida y vuelta" },
    { "ylst", "Inicio del bucle", 0, 100, 0, 50, " %", mSampler, 0 },
    { "ylfa", "Fundir bucle", 0, 50, 10, 25, " %", mSampler, 0 },
    { "yrev", "Al rev\xc3\xa9s", 0, 1, 0, 0.5f, "", mSampler, 0, kBool },
    { "ycho", "Cortar en partes", 0, 4, 0, 2, "", mSampler, 0, kChoice, "No|4 partes|8 partes|16 partes|32 partes" },
    { "yroo", "Nota original", 0, 127, 60, 60, " nota", mSampler, 0, kStep },
    { "ysem", "Semitonos", -24, 24, 0, 0, " st", mSampler, 0, kStep },
    { "yfin", "Ajuste fino", -100, 100, 0, 0, " cents", mSampler, 0 },
    { "yfty", "Filtro", 0, 3, 0, 1, "", mSampler, 0, kChoice, "Apagado|Quita agudos|Quita graves|Solo una zona" },
    { "ycut", "Punto del filtro", 20, 20000, 8000, 1000, " Hz", mSampler, 0 },
    { "yres", "Resonancia", 0, 100, 20, 50, " %", mSampler, 0 },
    { "yfen", "ADSR al filtro", -100, 100, 0, 0, " %", mSampler, 0 },
    { "yvra", "Vel. vibrato", 0.1f, 12, 5, 4, " Hz", mSampler, 0 },
    { "yvde", "Vibrato", 0, 100, 0, 30, " cents", mSampler, 0 },
    { "yinp", "Sonido de entrada", 0, 100, 100, 50, " %", mSampler, 0 },

    { "dtime",   "Tiempo",             20, 1500, 375, 375, " ms", mDelay, 1 },
    { "dfb",     "Repetir",            0, 90, 35, 45, " %", mDelay, 1 },
    { "sync",    "Al tempo",           0, 6, 0, 3, "", mDelay, 0, kChoice, "Libre|1/2|1/4|1/8 punto|1/8|1/8 tresillo|1/16" },
    { "dtone",   "Tono",               0, 100, 50, 50, " %", mDelay, 0 },
    { "dcut",    "Corte graves",       20, 1000, 150, 180, " Hz", mDelay, 0 },
    { "ping",    "Ping-pong",          0, 1, 0, 0.5f, "", mDelay, 0, kBool },
    { "dlow",    "EQ graves",          -12, 12, 0, 0, " dB", mDelay, 0 },
    { "dlowf",   "Punto graves",       60, 500, 200, 200, " Hz", mDelay, 0 },
    { "dmid",    "EQ medios",          -12, 12, 0, 0, " dB", mDelay, 0 },
    { "dmidf",   "Punto medios",       200, 6000, 1000, 1000, " Hz", mDelay, 0 },
    { "dhigh",   "EQ agudos",          -12, 12, 0, 0, " dB", mDelay, 0 },
    { "dhighf",  "Punto agudos",       2000, 12000, 5000, 5000, " Hz", mDelay, 0 },
    { "deqmod", "Modelo de EQ", 0, 4, 0, 2, "", mDelay, 0, kChoice, "Limpio|V\xc3\xa1lvula pasiva|Consola inglesa|Americana|Consola de mezcla" },
    { "dcomp",   "Compresi\xc3\xb3n",  0, 100, 0, 50, " %", mDelay, 0 },
    { "dcmod", "Modelo comp.", 0, 4, 0, 2, "", mDelay, 0, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas" },
    { "dduck",   "Ducking",            0, 100, 0, 50, " %", mDelay, 1 },
    { "ddrel",   "Volver (ducking)",   30, 1500, 250, 250, " ms", mDelay, 0 },
    { "dlevel",  "Nivel",              0, 100, 40, 50, " %", mDelay, 2 },

    { "crate",   "Velocidad",          0.05f, 5, 0.6f, 0.8f, " Hz", mChorus, 1 },
    { "cdepth",  "Profundo",           0, 100, 50, 50, " %", mChorus, 1 },
    { "cmix",    "Mezcla",             0, 100, 50, 50, " %", mChorus, 2 },
    { "cwidth",  "Est\xc3\xa9reo",     0, 100, 100, 50, " %", mChorus, 0 },

    { "sdrive",  "Fuerza",             0, 100, 30, 50, " %", mSat, 2 },
    { "smix",    "Mezcla"  ,           0, 100, 60, 50, " %", mSat, 1 },
    { "stone",   "Brillo",             0, 100, 60, 50, " %", mSat, 0 },
    { "stype",   "Tipo",               0, 2, 0, 1, "", mSat, 0, kChoice, "Suave|Cinta|Dura" },
    { "sband",   "Trabaja",            0, 1, 0, 0.5f, "", mSat, 0, kChoice, "Todo junto|Por bandas" },
    { "sbl",     "Cantidad graves",    0, 100, 15, 50, " %", mSat, 0 },
    { "sbm",     "Cantidad medios",    0, 100, 100, 50, " %", mSat, 0 },
    { "sbh",     "Cantidad agudos",    0, 100, 60, 50, " %", mSat, 0 },
    { "scl",     "Cruce graves",       60, 1000, 200, 250, " Hz", mSat, 0 },
    { "sch",     "Cruce agudos",       1000, 10000, 3000, 3000, " Hz", mSat, 0 },


    { "eqmod", "Modelo", 0, 4, 0, 2, "", mEq, 1, kChoice, "Limpio|V\xc3\xa1lvula pasiva|Consola inglesa|Americana|Consola de mezcla" },
    { "low",     "Graves",             -12, 12, 0, 0, " dB", mEq, 1 },
    { "mid",     "Medios",             -12, 12, 0, 0, " dB", mEq, 2 },
    { "high",    "Agudos",             -12, 12, 0, 0, " dB", mEq, 1 },
    { "lowf",    "Punto graves",       60, 500, 200, 200, " Hz", mEq, 0 },
    { "midf",    "Punto medios",       200, 6000, 1000, 1000, " Hz", mEq, 0 },
    { "midq",    "Ancho medios",       0.3f, 4, 0.7f, 1, " Q", mEq, 0 },
    { "highf",   "Punto agudos",       2000, 12000, 5000, 5000, " Hz", mEq, 0 },

    { "compsrc", "Se activa con",      0, 1, 0, 0.5f, "", mComp, 1, kChoice, "Su sonido|Sidechain" },
    { "cmod", "Modelo", 0, 4, 0, 2, "", mComp, 1, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas" },
    { "comp",    "Compresi\xc3\xb3n",  0, 100, 40, 50, " %", mComp, 2 },
    { "catk",    "Ataque",             1, 100, 10, 15, " ms", mComp, 0 },
    { "crel",    "Soltar",             30, 800, 150, 180, " ms", mComp, 0 },

    { "gate",    "Corte",              50, 800, 250, 250, " ms", mGate, 2 },
    { "sens",    "Umbral",             -60, 0, -30, -30, " dB", mGate, 1 },
    { "grel",    "Cierre",             3, 200, 12, 30, " ms", mGate, 0 },

    { "rsdepth", "Cantidad",           0, 100, 50, 50, " %", mMRes, 2 },
    { "rssharp", "Precisi\xc3\xb3n",   0, 100, 50, 50, " %", mMRes, 1 },
    { "rssens",  "Sensibilidad",       0, 100, 50, 50, " %", mMRes, 1 },
    { "rsspeed", "Velocidad",          5, 400, 60, 80, " ms", mMRes, 1 },
    { "rslow",   "Desde",              40, 8000, 200, 600, " Hz", mMRes, 1 },
    { "rshigh",  "Hasta",              1000, 20000, 16000, 6000, " Hz", mMRes, 1 },
    { "rsmix",   "Mezcla",             0, 100, 100, 50, " %", mMRes, 1 },
    { "rsdelta", "O\xc3\xadr lo quitado", 0, 1, 0, 0.5f, "", mMRes, 1, kBool },

    { "qmod", "Modelo", 0, 4, 0, 2, "", mMEq, 1, kChoice, "Limpio|V\xc3\xa1lvula pasiva|Consola inglesa|Americana|Consola de mezcla" },
    { "qcut",    "Corte graves",       10, 400, 10, 60, " Hz", mMEq, 1 },
    { "qlowf",   "Graves Hz",          30, 500, 100, 120, " Hz", mMEq, 1 },
    { "qlow",    "Graves",             -12, 12, 0, 0, " dB", mMEq, 1 },
    { "qm1f",    "Medios 1 Hz",        100, 3000, 400, 500, " Hz", mMEq, 1 },
    { "qm1",     "Medios 1",           -12, 12, 0, 0, " dB", mMEq, 1 },
    { "qm1q",    "Ancho 1",            0.3f, 6, 0.8f, 1.2f, " Q", mMEq, 1 },
    { "qm2f",    "Medios 2 Hz",        800, 10000, 3000, 3000, " Hz", mMEq, 1 },
    { "qm2",     "Medios 2",           -12, 12, 0, 0, " dB", mMEq, 1 },
    { "qm2q",    "Ancho 2",            0.3f, 6, 0.8f, 1.2f, " Q", mMEq, 1 },
    { "qhighf",  "Agudos Hz",          2000, 16000, 10000, 8000, " Hz", mMEq, 1 },
    { "qhigh",   "Agudos",             -12, 12, 0, 0, " dB", mMEq, 1 },
    { "qana",    "Anal\xc3\xb3gico",   0, 100, 0, 50, " %", mMEq, 1 },

    { "kmod", "Modelo", 0, 4, 0, 2, "", mMComp, 1, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas" },
    { "kthr",    "Umbral",             -48, 0, -16, -18, " dB", mMComp, 2 },
    { "kratio",  "Relaci\xc3\xb3n",    1, 20, 2, 4, " :1", mMComp, 1 },
    { "katk",    "Ataque",             0.1f, 100, 20, 15, " ms", mMComp, 1 },
    { "krel",    "Soltar",             20, 1000, 150, 200, " ms", mMComp, 1 },
    { "kmake",   "Compensar",          0, 18, 0, 6, " dB", mMComp, 1 },
    { "kmix",    "Mezcla",             0, 100, 100, 50, " %", mMComp, 1 },
    { "kana",    "Anal\xc3\xb3gico",   0, 100, 0, 50, " %", mMComp, 1 },

    { "lgain",   "Empuje",             0, 18, 0, 6, " dB", mMLim, 2 },
    { "lceil",   "Techo",              -12, 0, -1, -3, " dB", mMLim, 1 },
    { "lrel",    "Soltar",             10, 800, 100, 150, " ms", mMLim, 1 },

    { "onrev",   "Reverb activa",      0, 1, 1, 0.5f, "", mGlobal, 0, kBool },
    { "ondel",   "Delay activo",       0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "oncho",   "Chorus activo",      0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onsat",   "Saturaci\xc3\xb3n activa", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "oneq",    "EQ activo",          0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "oncmp",   "Compresor activo",   0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "ongat", "Puerta activa", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onaut", "Autotune activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "ontun", "Afinador activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "ondis", "Distorsi\xc3\xb3n activa", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onnoi", "Ruido activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onwob", "Vaiv\xc3\xa9n activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "ondig", "Digital activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmag", "Magn\xc3\xa9tico activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "ontre", "Tr\xc3\xa9molo activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onfil", "Filtro activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onspk", "Altavoz activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onpum", "Sidechain activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onpha", "Phaser activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onbrk", "Freno activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmul", "Multibanda activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onpit", "Pitch activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onsam", "Sampler activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmre", "Supresor activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmeq", "EQ m\xc3\xa1ster activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmco", "Compresor m\xc3\xa1ster activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmli", "Limitador activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
};

struct ModuleInfo { char letter; const char* name; std::uint32_t colour; const char* help; };
inline constexpr ModuleInfo kModules[kAllModules] = {
    { 'R', "Reverb",      0xff3f9c86, "Elige el tipo. Ducking baja la cola mientras suena la voz o el instrumento." },
    { 'D', "Delay",       0xff2f7f95, "Repeticiones. Antes de la reverb se funden en ella; despu\xc3\xa9s, la repiten. Ducking les da paso." },
    { 'C', "Chorus",      0xff4a6fa8, "Copias que se mueven y ensanchan el sonido." },
    { 'S', "Satura",      0xffc7622f, "Arm\xc3\xb3nicos c\xc3\xa1lidos y suaves. Por bandas eliges qu\xc3\xa9 zona se calienta." },
    { 'E', "EQ",          0xff6f8f3c, "Tres bandas para todo el sonido. Reverb y Delay ya tienen su propia EQ por dentro." },
    { 'K', "Compresor",   0xff8a5a9e, "Empareja el volumen de todo. En Sidechain lo dispara otra pista, como el bombo sobre el bajo." },
    { 'G', "Puerta 80s",  0xffa8476f, "Corta la cola de golpe con cada ataque. Ponla despu\xc3\xa9s de la reverb." },
    { 'A', "Autotune",    0xffb23a3a, "Afinaci\xc3\xb3n marcada, de efecto. Una sola voz a la vez, sin acordes." },
    { 'T', "Afinador",    0xffb8842b, "Correcci\xc3\xb3n fina que respeta la voz. Una sola voz a la vez, sin acordes." },
    { 'X', "Distorsi\xc3\xb3n", 0xffa33a22, "Seis modos, de un crujido suave a destrozarlo todo. Por bandas dejas zonas limpias." },
    { 'N', "Ruido",       0xff8c3b2e, "Vinilo, cinta o lluvia de fondo. Puede seguir a tu sonido." },
    { 'W', "Vaiv\xc3\xa9n", 0xffc98a1b, "Velocidad inestable de cinta o tocadiscos." },
    { 'B', "Digital",     0xff9a9235, "Pocos bits y muestreo bajo, como los samplers antiguos." },
    { 'M', "Magn\xc3\xa9tico", 0xff5e7189, "Cinta gastada: pierde brillo y se corta a ratos." },
    { 'V', "Tr\xc3\xa9molo", 0xff7d5ba6, "El volumen sube y baja. Con Lado a lado, el sonido pasea entre los altavoces." },
    { 'F', "Filtro",      0xff3d7d6a, "Ocho modos. Mu\xc3\xa9velo solo, al tempo o seg\xc3\xban el volumen. En Vocales, Palabra elige qu\xc3\xa9 dice." },
    { 'O', "Altavoz",     0xff8b6b4a, "Como si sonara en una radio, un tel\xc3\xa9" "fono o un tocadiscos viejo." },
    { 'P', "Sidechain",      0xffb5533c, "Da movimiento a la pista: baja el volumen en cada pulso, al tempo de tu canci\xc3\xb3n." },
    { 'H', "Phaser",      0xff5a63a8, "Barrido suave y giratorio, muy usado en teclas y guitarras." },
    { 'Z', "Freno de cinta", 0xff7a4a4a, "Activa Frenar y la cinta se detiene; desact\xc3\xadvalo y vuelve a arrancar. Se puede automatizar." },
    { 'J', "Multibanda",  0xff4f7f5a, "Compresor por bandas: controla graves, medios y agudos por separado." },
    { 'I', "Pitch",       0xff3f6f9c, "Baja o sube el tono sin cambiar la velocidad. Sirve con voces, acordes y pistas completas." },
    { 'Y', "Sampler",     0xff2f6f7a, "Carga un audio y t\xc3\xb3" "calo con notas MIDI o con el teclado de abajo. Se guarda dentro del proyecto." },
    { 's', "Supresor de resonancias", 0xff3f9c86, "Busca frecuencias \xc3\xa1speras que sobresalen y baja solo esas, solo mientras molestan." },
    { 'q', "Ecualizador", 0xffc98a1b, "Cuatro bandas y corte de graves. Anal\xc3\xb3gico a\xc3\xb1" "ade arm\xc3\xb3nicos, sobre todo en los graves." },
    { 'k', "Compresor",   0xffc7622f, "Une la mezcla. Anal\xc3\xb3gico suelta seg\xc3\xban la m\xc3\xbasica y da calidez al comprimir." },
    { 'l', "Limitador",   0xffb23a3a, "Sube el volumen sin que ninguna muestra pase del techo." },
};

inline constexpr const char* kDefaultOrder = "YTAINXSOFWBMHVCDRGEKJPZ";

inline int moduleFromLetter (char c)
{
    for (int m = 0; m < kAllModules; ++m)
        if (kModules[m].letter == c) return m;
    return -1;
}

// Orden de la cadena: el modulo que va en cada casilla
using OrderList = std::array<int, kNumModules>;
using Order = OrderList;

// Lee letras. Los efectos que no aparezcan (proyectos o presets anteriores) van al final.
inline bool packOrder (const char* text, Order& packed)
{
    if (text == nullptr || *text == 0) return false;
    OrderList list {};
    std::uint32_t seen = 0;
    int n = 0;
    for (const char* t = text; *t != 0; ++t)
    {
        const int m = moduleFromLetter (*t);
        if (m < 0 || m >= kNumModules || (seen & (1u << m)) != 0) return false;
        seen |= 1u << m;
        list[(std::size_t) n++] = m;
    }
    for (const char* t = kDefaultOrder; *t != 0; ++t)
        if (const int m = moduleFromLetter (*t); (seen & (1u << m)) == 0) { seen |= 1u << m; list[(std::size_t) n++] = m; }
    packed = list;
    return n == kNumModules;
}

inline int findParam (const char* id, std::size_t length)
{
    for (int p = 0; p < kNumParams; ++p)
        if (std::strlen (kParams[p].id) == length && std::strncmp (kParams[p].id, id, length) == 0) return p;
    return -1;
}
