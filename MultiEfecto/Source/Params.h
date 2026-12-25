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
    mOtt, mWide, mAir, mDeEss, mCrush, mCrystal,
    kNumModules,
    mMRes = kNumModules, mMEq, mMComp, mMLim,
    kAllModules,
    mGlobal = 99
};
enum Kind { kFloat, kStep, kBool, kChoice };

enum Param
{
    pMix, pOut,
    pRType, pRVMode, pRVEra, pDecay, pSize, pPre, pWidth, pAttack, pWarmth, pMotion, pMRate, pLowCut, pHighCut, pShimmer, pShift, pShMode, pShTone, pFreeze, pRVBass, pRVBassF, pRVDifE, pRVDifL,
    pRLowG, pRLowF, pRMidG, pRMidF, pRHighG, pRHighF, pREqModel, pRComp, pRCompModel, pRDuck, pRDuckRel, pRDry, pRMix,
    pAKey, pAScale, pASpeed, pAAmt, pATrans, pAForm,
    pTKey, pTScale, pTSpeed, pTTol, pTAmt,
    pXType, pXDrive, pXTone, pXDry, pXMix, pXLow, pXOut, pXBand, pXBLow, pXBMid, pXBHigh, pXCLow, pXCHigh,
    pNType, pNLevel, pNTone, pNFollow,
    pWType, pWRate, pWFlut, pWDepth, pWWidth,
    pBType, pBBits, pBRate, pBDry, pBMix, pBSmooth,
    pMType, pMWear, pMDrop, pMRateD,
    pVType, pVRate, pVSync, pVDepth, pVShape, pVPan,
    pFType, pFCut, pFRes, pFLfo, pFLRate, pFSync, pFShape, pFStereo, pFEnv, pFRel, pFWord, pFVowel, pFDry, pFMix,
    pOType, pODrive, pODry, pOMix, pOMono,
    pPShape, pPDiv, pPDepth, pPCurve,
    pHType, pHRate, pHDepth, pHFb, pHDry, pHMix, pHStage, pHSync,
    pZGo, pZStop, pZStart,
    pJLThr, pJLRat, pJLGain, pJCLow, pJAtk, pJMThr, pJMRat, pJMGain, pJCHigh, pJRel, pJHThr, pJHRat, pJHGain, pJModel, pJAmt,
    pISemi, pIFine, pIDry, pIMix, pIGlide, pIMode, pIForm, pIRobot,
    pYAtk, pYDec, pYSus, pYRel, pYVel, pYVoices, pYGlide, pYLevel, pYPan, pYStart, pYEnd, pYMode, pYLStart, pYLFade, pYRev, pYChop, pYRoot, pYSemi, pYFine, pYFType, pYCut, pYRes, pYFEnv, pYVRate, pYVDepth, pYIn,
    pDTime, pDFb, pSync, pDTone, pDCut, pPing, pDStyle, pDColor, pDDif,
    pDLowG, pDLowF, pDMidG, pDMidF, pDHighG, pDHighF, pDEqModel, pDComp, pDCompModel, pDDuck, pDDuckRel, pDDry, pDLevel,
    pCRate, pCDepth, pCDry, pCMix, pCWidth, pCMode,
    pSDrive, pSDry, pSMix, pSTone, pSType, pSPunish, pSDyn, pSBand, pSBLow, pSBMid, pSBHigh, pSCLow, pSCHigh,
    pEqModel, pLow, pMid, pHigh, pLowF, pMidF, pMidQ, pHighF,
    pEqHp, pEqLp, pEqAttLow, pEqLowBell, pEqM2F, pEqM2, pEqM2Q, pEqHighQ, pEqAttHighF, pEqAttHigh, pEqHighBell, pEqBand, pEqDrive,
    pCompSrc, pCompModel, pComp, pCAtk, pCRel, pCRatio, pCMake, pCDryC, pCPar, pCSide, pCAll,
    pGate, pSens, pGRel,
    pRDepth, pRSharp, pRSens, pRSpeed, pRLow, pRHigh, pRMixM, pRDelta,
    pQModel, pQCut, pQLowF, pQLow, pQM1F, pQM1, pQM1Q, pQM2F, pQM2, pQM2Q, pQHighF, pQHigh, pQAna, pQDyn1, pQDyn2, pQLp, pQAttLow, pQLowBell, pQHighQ, pQAttHighF, pQAttHigh, pQHighBell, pQBand,
    pKModel, pKThr, pKRatio, pKAtk, pKRel, pKMake, pKMix, pKAna, pKSide, pKAll,
    pLGain, pLCeil, pLRel, pLStyle, pLTrue,
    pUDepth, pUTime, pUUp, pUDown, pULow, pUMid, pUHigh, pUOut,
    pWiWidth, pWiSide, pWiLow, pWiMono,
    pAiMid, pAiHigh, pAiTrim,
    pSsHz, pSsThr, pSsAmt, pSsWide, pSsHear,
    pCrCrush, pCrCrunch, pCrDark, pCrSlow, pCrDry, pCrMix,
    pGrPitch, pGrSplice, pGrSync, pGrDelay, pGrFb, pGrBack, pGrTone, pGrDuck, pGrDry, pGrMix,
    pOnReverb, pOnDelay, pOnChorus, pOnSat, pOnEq, pOnComp, pOnGate,
    pOnAuto, pOnTune, pOnDist, pOnNoise, pOnWobble, pOnDigital, pOnMagnet,
    pOnTrem, pOnFilter, pOnSpeaker, pOnPump, pOnPhaser, pOnBrake, pOnMulti, pOnPitch, pOnSampler, pOnOtt, pOnWide, pOnAir, pOnDeEss, pOnCrush, pOnCrystal, pOnMRes, pOnMEq, pOnMComp, pOnMLim,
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

    { "rtype",   "Tipo",               0, 8, 0, 3, "", mReverb, 1, kChoice, "Sala|Plate|Habitaci\xc3\xb3n|C\xc3\xa1mara|Catedral|Muelle|Shimmer|Vintage 70s-80s|Agujero negro" },
    { "rvmode",  "Modo vintage",       0, 21, 0, 10, "", mReverb, 0, kChoice, "Sala de conciertos|Sala brillante|Plate|Habitaci\xc3\xb3n|C\xc3\xa1mara|Espacio aleatorio|Espacio con chorus|Ambiente|Santuario|Sala sucia|Plate sucio|Plate liso|Habitaci\xc3\xb3n lisa|Aleatoria lisa|No lineal (puerta y reversa)|Sala ca\xc3\xb3tica|C\xc3\xa1mara ca\xc3\xb3tica|Neutra ca\xc3\xb3tica|Catedral|Palacio|C\xc3\xa1mara 1979|Sala 1984" },
    { "rvera",   "\xc3\x89poca",      0, 2, 1, 1, "", mReverb, 0, kChoice, "A\xc3\xb1os 70|A\xc3\xb1os 80|Actual" },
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
    { "rvbass",  "Graves duran",       0.25f, 4, 1, 1, " x", mReverb, 0 },
    { "rvbf",    "Graves hasta",       100, 2000, 400, 450, " Hz", mReverb, 0 },
    { "rvdife",  "Difusi\xc3\xb3n inicial", 0, 100, 100, 50, " %", mReverb, 0 },
    { "rvdifl",  "Difusi\xc3\xb3n de cola", 0, 100, 100, 50, " %", mReverb, 0 },
    { "rlow",    "EQ graves",          -12, 12, 0, 0, " dB", mReverb, 0 },
    { "rlowf",   "Punto graves",       60, 500, 200, 200, " Hz", mReverb, 0 },
    { "rmid",    "EQ medios",          -12, 12, 0, 0, " dB", mReverb, 0 },
    { "rmidf",   "Punto medios",       200, 6000, 1000, 1000, " Hz", mReverb, 0 },
    { "rhigh",   "EQ agudos",          -12, 12, 0, 0, " dB", mReverb, 0 },
    { "rhighf",  "Punto agudos",       2000, 12000, 5000, 5000, " Hz", mReverb, 0 },
    { "reqmod", "Modelo de EQ", 0, 4, 0, 2, "", mReverb, 0, kChoice, "Limpio|V\xc3\xa1lvula pasiva|Consola inglesa|Americana|Consola de mezcla" },
    { "rcomp",   "Compresi\xc3\xb3n",  0, 100, 0, 50, " %", mReverb, 0 },
    { "rcmod", "Modelo comp.", 0, 9, 0, 4, "", mReverb, 0, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas|VCA de golpe|Puente de diodos|\xc3\x93ptico de v\xc3\xa1lvulas|Multicar\xc3\xa1" "cter|Bus americano" },
    { "rduck",   "Ducking",            0, 100, 0, 50, " %", mReverb, 1 },
    { "rdrel",   "Volver (ducking)",   30, 1500, 250, 250, " ms", mReverb, 0 },
    { "rdry", "Seco", 0, 100, 100, 50, " %", mReverb, 1 },
    { "rmix",    "Efecto",             0, 100, 30, 50, " %", mReverb, 2 },

    { "atkey",   "Nota",               0, 11, 0, 5, "", mAuto, 1, kChoice, "Do|Do#|Re|Re#|Mi|Fa|Fa#|Sol|Sol#|La|La#|Si" },
    { "atscale", "Escala",             0, 5, 0, 2, "", mAuto, 1, kChoice, "Crom\xc3\xa1tica|Mayor|Menor|Pent. mayor|Pent. menor|Blues" },
    { "atspeed", "Velocidad",          0, 200, 0, 60, " ms", mAuto, 1 },
    { "atamt",   "Cantidad",           0, 100, 100, 50, " %", mAuto, 2 },
    { "attrans", "Transponer",         -12, 12, 0, 0, " st", mAuto, 0, kStep },
    { "atform",  "Garganta",           -12, 12, 0, 0, " st", mAuto, 0 },

    { "tukey",   "Nota",               0, 11, 0, 5, "", mTune, 1, kChoice, "Do|Do#|Re|Re#|Mi|Fa|Fa#|Sol|Sol#|La|La#|Si" },
    { "tuscale", "Escala",             0, 5, 0, 2, "", mTune, 1, kChoice, "Crom\xc3\xa1tica|Mayor|Menor|Pent. mayor|Pent. menor|Blues" },
    { "tuspeed", "Velocidad",          20, 400, 90, 120, " ms", mTune, 0 },
    { "tutol",   "Dejar pasar",        0, 50, 6, 20, " cents", mTune, 1 },
    { "tuamt",   "Cantidad",           0, 100, 85, 50, " %", mTune, 2 },

    { "xtype",   "Modo",               0, 10, 0, 5, "", mDist, 1, kChoice, "Overdrive|Fuzz|Metal|Tubo|Pliegue|Octava|Pedal verde (medios)|Pedal rata|Muro de fuzz|Pedal naranja|Fuzz roto" },
    { "xdrive",  "Fuerza",             0, 100, 40, 50, " %", mDist, 2 },
    { "xtone",   "Tono",               0, 100, 60, 50, " %", mDist, 0 },
    { "xdry", "Seco", 0, 100, 0, 50, " %", mDist, 1 },
    { "xmix",    "Efecto",             0, 100, 100, 50, " %", mDist, 1 },
    { "xlow",    "Corte graves",       20, 1000, 60, 180, " Hz", mDist, 0 },
    { "xout",    "Salida",             -24, 12, 0, -3, " dB", mDist, 0 },
    { "xband",   "Trabaja",            0, 1, 0, 0.5f, "", mDist, 0, kChoice, "Todo junto|Por bandas" },
    { "xbl",     "Cantidad graves",    0, 100, 15, 50, " %", mDist, 0 },
    { "xbm",     "Cantidad medios",    0, 100, 100, 50, " %", mDist, 0 },
    { "xbh",     "Cantidad agudos",    0, 100, 60, 50, " %", mDist, 0 },
    { "xcl",     "Cruce graves",       60, 1000, 200, 250, " Hz", mDist, 0 },
    { "xch",     "Cruce agudos",       1000, 10000, 3000, 3000, " Hz", mDist, 0 },

    { "ntype",   "Tipo",               0, 6, 0, 3, "", mNoise, 1, kChoice, "Vinilo|Cinta|Siseo|Lluvia|Zumbido|Disco de 78|Radio sin sintonizar" },
    { "nlevel",  "Nivel",              0, 100, 40, 50, " %", mNoise, 2 },
    { "ntone",   "Tono",               0, 100, 60, 50, " %", mNoise, 0 },
    { "nfollow", "Seguir sonido",      0, 100, 60, 50, " %", mNoise, 1 },

    { "wtype",   "Origen",             0, 3, 0, 1.5f, "", mWobble, 1, kChoice, "Cinta|Tocadiscos|V\xc3\xad" "deo VHS|Altavoz giratorio" },
    { "wrate",   "Velocidad",          0.1f, 5, 0.8f, 0.9f, " Hz", mWobble, 1 },
    { "wflut",   "Temblor",            0, 100, 25, 50, " %", mWobble, 1 },
    { "wdepth",  "Profundo",           0, 100, 35, 50, " %", mWobble, 2 },
    { "wwidth",  "Est\xc3\xa9reo",     0, 100, 20, 50, " %", mWobble, 0 },

    { "btype",   "Aparato",            0, 4, 0, 2, "", mDigital, 1, kChoice, "Libre|Sampler de 12 bits|Consola de 8 bits|Consola de 16 bits|Llamada digital" },
    { "bbits",   "Bits",               3, 16, 8, 9, " bits", mDigital, 1 },
    { "brate",   "Muestreo",           1000, 48000, 12000, 10000, " Hz", mDigital, 1 },
    { "bdry", "Seco", 0, 100, 20, 50, " %", mDigital, 1 },
    { "bmix",    "Efecto",             0, 100, 80, 50, " %", mDigital, 2 },
    { "bsmooth", "Suavizar",           0, 100, 50, 50, " %", mDigital, 0 },

    { "mtype",   "Formato",            0, 2, 0, 1, "", mMagnet, 1, kChoice, "Carrete|Casete|Microcasete" },
    { "mwear",   "Desgaste",           0, 100, 40, 50, " %", mMagnet, 2 },
    { "mdrop",   "Ca\xc3\xad" "das",   0, 100, 25, 50, " %", mMagnet, 1 },
    { "mdrate",  "Ritmo ca\xc3\xad" "das", 0.2f, 4, 1, 1, " x", mMagnet, 0 },

    { "vtype",   "Tipo",               0, 3, 0, 1.5f, "", mTrem, 1, kChoice, "Limpio|V\xc3\xa1lvula|Arm\xc3\xb3nico|\xc3\x93ptico" },
    { "vrate",   "Velocidad",          0.1f, 20, 4.5f, 4, " Hz", mTrem, 1 },
    { "vsync",   "Al tempo",           0, 6, 0, 3, "", mTrem, 1, kChoice, "Libre|1/1|1/2|1/4|1/8|1/8 tresillo|1/16" },
    { "vdepth",  "Profundo",           0, 100, 55, 50, " %", mTrem, 2 },
    { "vshape",  "Forma",              0, 2, 0, 1, "", mTrem, 0, kChoice, "Suave|Tri\xc3\xa1ngulo|Cortada" },
    { "vpan",    "Lado a lado",        0, 100, 0, 50, " %", mTrem, 0 },

    { "ftype",   "Tipo",               0, 10, 0, 5, "", mFilter, 1, kChoice, "Quita agudos|Quita graves|Solo medios|Quita una banda|Quita agudos fuerte|Quita graves fuerte|Peine|Vocales y palabras|Escalera de los 70|Japon\xc3\xa9s que grita|\xc3\x81" "cido" },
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
    { "fdry", "Seco", 0, 100, 0, 50, " %", mFilter, 0 },
    { "fmix",    "Efecto",             0, 100, 100, 50, " %", mFilter, 0 },

    { "otype",   "Aparato",            0, 8, 0, 4, "", mSpeaker, 1, kChoice, "Radio|Tel\xc3\xa9" "fono|Tocadiscos|Meg\xc3\xa1" "fono|Altavocito|Ampli de guitarra|Walkie-talkie|Tele de los 70|Detr\xc3\xa1s de la pared" },
    { "odrive",  "Fuerza",             0, 100, 25, 50, " %", mSpeaker, 1 },
    { "odry", "Seco", 0, 100, 0, 50, " %", mSpeaker, 1 },
    { "omix",    "Efecto",             0, 100, 100, 50, " %", mSpeaker, 2 },
    { "omono",   "Mono",               0, 100, 100, 50, " %", mSpeaker, 0 },

    { "pshape",  "Forma",              0, 5, 0, 2, "", mPump, 1, kChoice, "Cl\xc3\xa1sica|Bombeo largo|Corta y seca|Onda suave|Entrecortada|Doble golpe" },
    { "pdiv",    "Cada",               0, 5, 2, 2, "", mPump, 1, kChoice, "1/1|1/2|1/4|1/8|1/8 tresillo|1/16" },
    { "pdepth",  "Cantidad",           0, 100, 70, 50, " %", mPump, 2 },
    { "pcurve",  "Duraci\xc3\xb3n",   0, 100, 65, 50, " %", mPump, 0 },

    { "htype",   "Tipo",               0, 5, 0, 2, "", mPhaser, 1, kChoice, "Moderno|Naranja de los 70|Color de los 70|Vibe de los 60|Flanger el\xc3\xa9" "ctrico|Flanger de cinta" },
    { "hrate",   "Velocidad",          0.02f, 8, 0.4f, 0.8f, " Hz", mPhaser, 1 },
    { "hdepth",  "Profundo",           0, 100, 70, 50, " %", mPhaser, 1 },
    { "hfb",     "Realimentar",        0, 85, 35, 45, " %", mPhaser, 0 },
    { "hdry", "Seco", 0, 100, 50, 50, " %", mPhaser, 1 },
    { "hmix",    "Efecto",             0, 100, 100, 50, " %", mPhaser, 2 },
    { "hstage",  "Etapas",             0, 3, 1, 1, "", mPhaser, 0, kChoice, "4|6|8|12" },
    { "hsync",   "Al tempo",           0, 6, 0, 3, "", mPhaser, 0, kChoice, "Libre|4 compases|2 compases|1/1|1/2|1/4|1/8" },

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
    { "jmod", "Modelo", 0, 9, 0, 4, "", mMulti, 1, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas|VCA de golpe|Puente de diodos|\xc3\x93ptico de v\xc3\xa1lvulas|Multicar\xc3\xa1" "cter|Bus americano" },
    { "jamt",    "Cantidad",           0, 100, 100, 50, " %", mMulti, 2 },

    { "isemi",   "Semitonos",          -24, 24, -5, 0, " st", mPitch, 2, kStep },
    { "ifine",   "Ajuste fino",        -100, 100, 0, 0, " cents", mPitch, 1 },
    { "idry", "Seco", 0, 100, 0, 50, " %", mPitch, 1 },
    { "imix",    "Efecto",             0, 100, 100, 50, " %", mPitch, 1 },
    { "iglide",  "Deslizar",           1, 2000, 30, 200, " ms", mPitch, 0 },
    { "imode",   "Modo",               0, 2, 0, 1, "", mPitch, 0, kChoice, "Todo tipo de sonido|Una voz (con garganta)|Robot" },
    { "iform",   "Garganta",           -12, 12, 0, 0, " st", mPitch, 0 },
    { "irobot",  "Nota del robot",     24, 72, 45, 48, " nota", mPitch, 0, kStep },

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
    { "dstyle",  "Estilo",             0, 6, 0, 3, "", mDelay, 0, kChoice, "Limpio|Cinta de estudio|Eco espacial (3 cabezales)|Anal\xc3\xb3gico oscuro|Lata de aceite|Digital viejo|Delay primitivo" },
    { "dcolor",  "Color del estilo",   0, 100, 50, 50, " %", mDelay, 0 },
    { "ddif",    "Difusi\xc3\xb3n",   0, 100, 0, 50, " %", mDelay, 0 },
    { "dlow",    "EQ graves",          -12, 12, 0, 0, " dB", mDelay, 0 },
    { "dlowf",   "Punto graves",       60, 500, 200, 200, " Hz", mDelay, 0 },
    { "dmid",    "EQ medios",          -12, 12, 0, 0, " dB", mDelay, 0 },
    { "dmidf",   "Punto medios",       200, 6000, 1000, 1000, " Hz", mDelay, 0 },
    { "dhigh",   "EQ agudos",          -12, 12, 0, 0, " dB", mDelay, 0 },
    { "dhighf",  "Punto agudos",       2000, 12000, 5000, 5000, " Hz", mDelay, 0 },
    { "deqmod", "Modelo de EQ", 0, 4, 0, 2, "", mDelay, 0, kChoice, "Limpio|V\xc3\xa1lvula pasiva|Consola inglesa|Americana|Consola de mezcla" },
    { "dcomp",   "Compresi\xc3\xb3n",  0, 100, 0, 50, " %", mDelay, 0 },
    { "dcmod", "Modelo comp.", 0, 9, 0, 4, "", mDelay, 0, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas|VCA de golpe|Puente de diodos|\xc3\x93ptico de v\xc3\xa1lvulas|Multicar\xc3\xa1" "cter|Bus americano" },
    { "dduck",   "Ducking",            0, 100, 0, 50, " %", mDelay, 1 },
    { "ddrel",   "Volver (ducking)",   30, 1500, 250, 250, " ms", mDelay, 0 },
    { "dldry", "Seco", 0, 100, 100, 50, " %", mDelay, 1 },
    { "dlevel",  "Efecto",              0, 100, 40, 50, " %", mDelay, 2 },

    { "crate",   "Velocidad",          0.05f, 5, 0.6f, 0.8f, " Hz", mChorus, 1 },
    { "cdepth",  "Profundo",           0, 100, 50, 50, " %", mChorus, 1 },
    { "cdry", "Seco", 0, 100, 80, 50, " %", mChorus, 1 },
    { "cmix",    "Efecto",             0, 100, 50, 50, " %", mChorus, 2 },
    { "cwidth",  "Est\xc3\xa9reo",     0, 100, 100, 50, " %", mChorus, 0 },
    { "cmode",   "Modo",               0, 6, 0, 3, "", mChorus, 1, kChoice, "Cl\xc3\xa1sico|Dimensi\xc3\xb3n|80s I|80s II|80s I + II|Pedal de 1976|Conjunto de cuerdas" },

    { "sdrive",  "Fuerza",             0, 100, 30, 50, " %", mSat, 2 },
    { "sdry", "Seco", 0, 100, 40, 50, " %", mSat, 1 },
    { "smix",    "Efecto"  ,           0, 100, 60, 50, " %", mSat, 1 },
    { "stone",   "Brillo",             0, 100, 60, 50, " %", mSat, 0 },
    { "stype",   "Tipo",               0, 7, 0, 3, "", mSat, 0, kChoice, "Suave|Cinta|Dura|Consola brit\xc3\xa1nica|Previo de los 50|V\xc3\xa1lvula triodo|V\xc3\xa1lvula pentodo|Ampli de guitarra" },
    { "spun",    "Castigar",           0, 1, 0, 0.5f, "", mSat, 0, kBool },
    { "sdyn",    "Din\xc3\xa1mica",   -100, 100, 0, 0, " %", mSat, 0 },
    { "sband",   "Trabaja",            0, 1, 0, 0.5f, "", mSat, 0, kChoice, "Todo junto|Por bandas" },
    { "sbl",     "Cantidad graves",    0, 100, 15, 50, " %", mSat, 0 },
    { "sbm",     "Cantidad medios",    0, 100, 100, 50, " %", mSat, 0 },
    { "sbh",     "Cantidad agudos",    0, 100, 60, 50, " %", mSat, 0 },
    { "scl",     "Cruce graves",       60, 1000, 200, 250, " Hz", mSat, 0 },
    { "sch",     "Cruce agudos",       1000, 10000, 3000, 3000, " Hz", mSat, 0 },


    { "eqmod", "Modelo", 0, 4, 0, 2, "", mEq, 0, kChoice, "Limpio|V\xc3\xa1lvula pasiva|Consola inglesa|Americana|Consola de mezcla" },
    { "low",     "Graves",             -12, 12, 0, 0, " dB", mEq, 1 },
    { "mid",     "Medios",             -12, 12, 0, 0, " dB", mEq, 2 },
    { "high",    "Agudos",             -12, 12, 0, 0, " dB", mEq, 1 },
    { "lowf",    "Punto graves",       20, 500, 200, 200, " Hz", mEq, 0 },
    { "midf",    "Punto medios",       200, 8000, 1000, 1000, " Hz", mEq, 0 },
    { "midq",    "Ancho medios",       0.3f, 4, 0.7f, 1, " Q", mEq, 0 },
    { "highf",   "Punto agudos",       1500, 16000, 5000, 5000, " Hz", mEq, 0 },
    { "eqhp",    "Corte graves",       10, 400, 10, 60, " Hz", mEq, 0 },
    { "eqlp",    "Corte agudos",       3000, 22000, 22000, 10000, " Hz", mEq, 0 },
    { "eqlatt",  "Aten\xc3\xba" "a graves", 0, 18, 0, 6, " dB", mEq, 0 },
    { "eqlbell", "Graves en",          0, 1, 0, 0.5f, "", mEq, 0, kChoice, "Estante|Campana" },
    { "eqm2f",   "Punto medios 2",     100, 3000, 400, 500, " Hz", mEq, 0 },
    { "eqm2",    "Medios 2",           -12, 12, 0, 0, " dB", mEq, 0 },
    { "eqm2q",   "Ancho medios 2",     0.3f, 4, 0.7f, 1, " Q", mEq, 0 },
    { "eqhq",    "Ancho agudos",       0, 100, 50, 50, " %", mEq, 0 },
    { "eqhattf", "Punto aten\xc3\xba" "a", 5000, 20000, 20000, 10000, " Hz", mEq, 0 },
    { "eqhatt",  "Aten\xc3\xba" "a agudos", 0, 16, 0, 6, " dB", mEq, 0 },
    { "eqhbell", "Agudos en",          0, 1, 0, 0.5f, "", mEq, 0, kChoice, "Estante|Campana" },
    { "eqband",  "Filtro 50-15k",      0, 1, 0, 0.5f, "", mEq, 0, kBool },
    { "eqpre",   "Previo",             0, 100, 0, 50, " %", mEq, 0 },

    { "compsrc", "Se activa con",      0, 1, 0, 0.5f, "", mComp, 1, kChoice, "Su sonido|Sidechain" },
    { "cmod", "Modelo", 0, 9, 0, 4, "", mComp, 1, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas|VCA de golpe|Puente de diodos|\xc3\x93ptico de v\xc3\xa1lvulas|Multicar\xc3\xa1" "cter|Bus americano" },
    { "comp",    "Compresi\xc3\xb3n",  0, 100, 40, 50, " %", mComp, 2 },
    { "catk",    "Ataque",             0.05f, 100, 10, 15, " ms", mComp, 0 },
    { "crel",    "Soltar",             30, 2000, 150, 180, " ms", mComp, 0 },
    { "cratio",  "Relaci\xc3\xb3n",   1, 20, 1, 4, " :1", mComp, 0 },
    { "cmake",   "Salida",             -18, 18, 0, 0, " dB", mComp, 0 },
    { "cpdry", "Seco", 0, 100, 0, 50, " %", mComp, 0 },
    { "cpar",    "Efecto",             0, 100, 100, 50, " %", mComp, 0 },
    { "cside",   "Ignorar graves",     20, 500, 20, 100, " Hz", mComp, 0 },
    { "call",    "Todos los botones",  0, 1, 0, 0.5f, "", mComp, 0, kBool },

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
    { "qdyn1",   "Din\xc3\xa1mica 1", 0, 100, 0, 50, " %", mMEq, 1 },
    { "qdyn2",   "Din\xc3\xa1mica 2", 0, 100, 0, 50, " %", mMEq, 1 },
    { "qlp",     "Corte agudos",       3000, 22000, 22000, 10000, " Hz", mMEq, 1 },
    { "qlatt",   "Aten\xc3\xba" "a graves", 0, 18, 0, 6, " dB", mMEq, 1 },
    { "qlbell",  "Graves en",          0, 1, 0, 0.5f, "", mMEq, 1, kChoice, "Estante|Campana" },
    { "qhq",     "Ancho agudos",       0, 100, 50, 50, " %", mMEq, 1 },
    { "qhattf",  "Punto aten\xc3\xba" "a", 5000, 20000, 20000, 10000, " Hz", mMEq, 1 },
    { "qhatt",   "Aten\xc3\xba" "a agudos", 0, 16, 0, 6, " dB", mMEq, 1 },
    { "qhbell",  "Agudos en",          0, 1, 0, 0.5f, "", mMEq, 1, kChoice, "Estante|Campana" },
    { "qband",   "Filtro 50-15k",      0, 1, 0, 0.5f, "", mMEq, 1, kBool },

    { "kmod", "Modelo", 0, 9, 0, 4, "", mMComp, 1, kChoice, "Limpio|FET r\xc3\xa1pido|\xc3\x93ptico|Consola|V\xc3\xa1lvulas|VCA de golpe|Puente de diodos|\xc3\x93ptico de v\xc3\xa1lvulas|Multicar\xc3\xa1" "cter|Bus americano" },
    { "kthr",    "Umbral",             -48, 0, -16, -18, " dB", mMComp, 2 },
    { "kratio",  "Relaci\xc3\xb3n",    1, 20, 2, 4, " :1", mMComp, 1 },
    { "katk",    "Ataque",             0.05f, 100, 20, 15, " ms", mMComp, 1 },
    { "krel",    "Soltar",             20, 2000, 150, 200, " ms", mMComp, 1 },
    { "kmake",   "Compensar",          0, 18, 0, 6, " dB", mMComp, 1 },
    { "kmix",    "Mezcla",             0, 100, 100, 50, " %", mMComp, 1 },
    { "kana",    "Anal\xc3\xb3gico",   0, 100, 0, 50, " %", mMComp, 1 },
    { "kside",   "Ignorar graves",     20, 500, 20, 100, " Hz", mMComp, 1 },
    { "kall",    "Todos los botones",  0, 1, 0, 0.5f, "", mMComp, 1, kBool },

    { "lgain",   "Empuje",             0, 18, 0, 6, " dB", mMLim, 2 },
    { "lceil",   "Techo",              -12, 0, -1, -3, " dB", mMLim, 1 },
    { "lrel",    "Soltar",             10, 800, 100, 150, " ms", mMLim, 1 },
    { "lstyle",  "Estilo",             0, 3, 0, 1, "", mMLim, 1, kChoice, "Limpio|Con pegada|Agresivo|Seguro" },
    { "ltrue",   "Pico real",          0, 1, 0, 0.5f, "", mMLim, 1, kBool },

    { "udepth",  "Profundidad",        0, 100, 35, 50, " %", mOtt, 2 },
    { "utime",   "Tiempo",             10, 1000, 100, 100, " %", mOtt, 1 },
    { "uup",     "Subir lo flojo",     0, 100, 100, 50, " %", mOtt, 1 },
    { "udown",   "Bajar lo fuerte",    0, 100, 100, 50, " %", mOtt, 1 },
    { "ulow",    "Graves",             -12, 12, 0, 0, " dB", mOtt, 0 },
    { "umid",    "Medios",             -12, 12, 0, 0, " dB", mOtt, 0 },
    { "uhigh",   "Agudos",             -12, 12, 0, 0, " dB", mOtt, 0 },
    { "uout",    "Salida",             -24, 12, -4, -3, " dB", mOtt, 1 },

    { "lwid",    "Ancho",              0, 200, 100, 100, " %", mWide, 2 },
    { "lside",   "Lados originales",   0, 200, 100, 100, " %", mWide, 0 },
    { "llow",    "Graves al centro",   20, 600, 140, 140, " Hz", mWide, 1 },
    { "lmono",   "Escuchar en mono",   0, 1, 0, 0.5f, "", mWide, 1, kBool },

    { "airmid",  "Aire medio",         0, 100, 20, 50, " %", mAir, 1 },
    { "airhigh", "Aire alto",          0, 100, 35, 50, " %", mAir, 2 },
    { "airout",  "Salida",             -12, 6, 0, -3, " dB", mAir, 1 },

    { "esshz",   "Frecuencia",         2000, 12000, 5500, 5500, " Hz", mDeEss, 1 },
    { "essthr",  "Umbral",             -30, 0, -9, -12, " dB", mDeEss, 1 },
    { "essamt",  "Bajar hasta",        0, 24, 10, 10, " dB", mDeEss, 2 },
    { "esswide", "Act\xc3\xba" "a en", 0, 1, 0, 0.5f, "", mDeEss, 0, kChoice, "Solo agudos|Todo el sonido" },
    { "esshear", "O\xc3\xadr lo quitado", 0, 1, 0, 0.5f, "", mDeEss, 0, kBool },

    { "crush",   "Aplastar",           0, 100, 45, 50, " %", mCrush, 2 },
    { "crunch",  "Crujir",             0, 100, 25, 50, " %", mCrush, 1 },
    { "crdark",  "Oscuridad",          0, 100, 25, 50, " %", mCrush, 1 },
    { "crslow",  "Soltar",             0, 1, 0, 0.5f, "", mCrush, 0, kChoice, "R\xc3\xa1pido|Lento" },
    { "crdry", "Seco", 0, 100, 0, 50, " %", mCrush, 1 },
    { "crmix",   "Efecto",             0, 100, 100, 50, " %", mCrush, 1 },

    { "grpit",   "Tono",               -24, 24, 12, 0, " st", mCrystal, 1, kStep },
    { "grspl",   "Trozo",              40, 1500, 300, 300, " ms", mCrystal, 1 },
    { "grsync",  "Trozo al tempo",     0, 5, 0, 2, "", mCrystal, 0, kChoice, "Libre|1/2|1/4|1/8|1/8 tresillo|1/16" },
    { "grdel",   "Retraso",            0, 1500, 60, 300, " ms", mCrystal, 0 },
    { "grfb",    "Reciclar",           0, 90, 40, 45, " %", mCrystal, 1 },
    { "grback",  "Sentido",            0, 1, 0, 0.5f, "", mCrystal, 0, kChoice, "Al rev\xc3\xa9s|Hacia delante" },
    { "grtone",  "Brillo",             0, 100, 70, 50, " %", mCrystal, 0 },
    { "grduck",  "Ducking",            0, 100, 0, 50, " %", mCrystal, 0 },
    { "grdry", "Seco", 0, 100, 100, 50, " %", mCrystal, 1 },
    { "grmix",   "Efecto",             0, 100, 35, 50, " %", mCrystal, 2 },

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
    { "onott", "OTT activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onwid", "Ensanchador activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onair", "Aire activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "oness", "De-esser activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "oncru", "Aplastador activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "oncry", "Cristales activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmre", "Supresor activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmeq", "EQ m\xc3\xa1ster activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmco", "Compresor m\xc3\xa1ster activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
    { "onmli", "Limitador activo", 0, 1, 0, 0.5f, "", mGlobal, 0, kBool },
};

struct ModuleInfo { char letter; const char* name; std::uint32_t colour; const char* help; };
inline constexpr ModuleInfo kModules[kAllModules] = {
    { 'R', "Reverb",      0xff3f9c86, "Elige el tipo. En Vintage aparecen 22 modos y tres \xc3\xa9pocas. Ducking baja la cola mientras suena la voz." },
    { 'D', "Delay",       0xff2f7f95, "Repeticiones. Antes de la reverb se funden en ella; despu\xc3\xa9s, la repiten. Ducking les da paso." },
    { 'C', "Chorus",      0xff4a6fa8, "Copias que se mueven y ensanchan. 80s I, II e I + II copian los botones del sinte: d\xc3\xa9jalo como viene y suena igual." },
    { 'S', "Satura",      0xffc7622f, "Arm\xc3\xb3nicos c\xc3\xa1lidos y suaves. Por bandas eliges qu\xc3\xa9 zona se calienta." },
    { 'E', "EQ",          0xff6f8f3c, "Cuatro bandas y dos cortes para todo el sonido. Reverb y Delay ya tienen su propia EQ por dentro." },
    { 'K', "Compresor",   0xff8a5a9e, "Empareja el volumen de todo. En Sidechain lo dispara otra pista, como el bombo sobre el bajo." },
    { 'G', "Puerta 80s",  0xffa8476f, "Corta la cola de golpe con cada ataque. Ponla despu\xc3\xa9s de la reverb." },
    { 'A', "Autotune",    0xffb23a3a, "Afinaci\xc3\xb3n marcada, de efecto. Una sola voz a la vez, sin acordes." },
    { 'T', "Afinador",    0xffb8842b, "Correcci\xc3\xb3n fina que respeta la voz. Una sola voz a la vez, sin acordes." },
    { 'X', "Distorsi\xc3\xb3n", 0xffa33a22, "Seis modos y cinco pedales cl\xc3\xa1sicos. Por bandas dejas zonas limpias." },
    { 'N', "Ruido",       0xff8c3b2e, "Vinilo, cinta o lluvia de fondo. Puede seguir a tu sonido." },
    { 'W', "Vaiv\xc3\xa9n", 0xffc98a1b, "Velocidad inestable de cinta, tocadiscos o v\xc3\xad" "deo. Altavoz giratorio: el de los \xc3\xb3rganos." },
    { 'B', "Digital",     0xff9a9235, "Pocos bits y muestreo bajo. Elige el aparato: sampler, consola o tel\xc3\xa9" "fono." },
    { 'M', "Magn\xc3\xa9tico", 0xff5e7189, "Cinta gastada: pierde brillo y se corta a ratos. En carrete, casete o microcasete." },
    { 'V', "Tr\xc3\xa9molo", 0xff7d5ba6, "El volumen sube y baja. Arm\xc3\xb3nico turna graves y agudos. Lado a lado lo pasea." },
    { 'F', "Filtro",      0xff3d7d6a, "Once modos. Mu\xc3\xa9velo solo, al tempo o seg\xc3\xban el volumen. En Vocales, Palabra elige qu\xc3\xa9 dice." },
    { 'O', "Altavoz",     0xff8b6b4a, "Como si sonara en una radio, un ampli de guitarra, una tele vieja o en la casa de al lado." },
    { 'P', "Sidechain",      0xffb5533c, "Da movimiento a la pista: baja el volumen en cada pulso, al tempo de tu canci\xc3\xb3n." },
    { 'H', "Phaser",      0xff5a63a8, "Barrido giratorio. Adem\xc3\xa1s del moderno trae pedales de los 60 y 70 y dos flangers." },
    { 'Z', "Freno de cinta", 0xff7a4a4a, "Activa Frenar y la cinta se detiene; desact\xc3\xadvalo y vuelve a arrancar. Se puede automatizar." },
    { 'J', "Multibanda",  0xff4f7f5a, "Compresor por bandas: controla graves, medios y agudos por separado." },
    { 'I', "Pitch",       0xff3f6f9c, "Baja o sube el tono sin cambiar la velocidad. Sirve con voces, acordes y pistas completas." },
    { 'Y', "Sampler",     0xff2f6f7a, "Carga un audio y t\xc3\xb3" "calo con notas MIDI o con el teclado de abajo. Se guarda dentro del proyecto." },
    { 'U', "OTT",         0xff5a8f7a, "Tres bandas: sube lo flojo y baja lo fuerte. Da brillo y densidad; con poca Profundidad basta." },
    { 'L', "Ensanchador", 0xff3a8a9e, "Abre un sonido estrecho o en mono. En mono desaparece sin dejar rastro." },
    { '1', "Aire",        0xff6c9fc4, "Brillo sedoso: sube los agudos flojos y respeta los que ya brillan." },
    { '2', "De-esser",    0xffb0607a, "Baja las eses y los silbidos de la voz solo cuando aparecen." },
    { '3', "Aplastador",  0xff8f2f2f, "Compresi\xc3\xb3n salvaje con crujido. Enorme en bater\xc3\xad" "as; m\xc3\xa9zclala para no perder el golpe." },
    { 'Q', "Cristales",   0xff6a5fb0, "Eco hecho de trozos al rev\xc3\xa9s y en otro tono. Reciclar hace que sigan subiendo." },
    { 's', "Supresor de resonancias", 0xff3f9c86, "Busca frecuencias \xc3\xa1speras que sobresalen y baja solo esas, solo mientras molestan." },
    { 'q', "Ecualizador", 0xffc98a1b, "Cuatro bandas y corte de graves. Anal\xc3\xb3gico a\xc3\xb1" "ade arm\xc3\xb3nicos, sobre todo en los graves." },
    { 'k', "Compresor",   0xffc7622f, "Une la mezcla. Anal\xc3\xb3gico suelta seg\xc3\xban la m\xc3\xbasica y da calidez al comprimir." },
    { 'l', "Limitador",   0xffb23a3a, "Sube el volumen sin que ninguna muestra pase del techo." },
};

inline constexpr const char* kDefaultOrder = "YTA2INXS3OFWBMHVCQDRGEKJU1LPZ";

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
