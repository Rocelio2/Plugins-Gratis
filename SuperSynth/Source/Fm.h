#pragma once
// FM de seis operadores como el de 1983: algoritmos, curvas de nivel y tiempos del aparato original.
// Las tablas y formulas salen de la documentacion y el codigo de "music-synthesizer-for-android"
// (Google, licencia Apache 2.0): https://github.com/google/music-synthesizer-for-android
#include "Dsp.h"

namespace ss
{
// Por operador, del 6 al 1. Bits 0-1: salida (0 = sonido, 1 y 2 = modula por ese carril); 4: suma;
// 16 y 32: lo modula el carril 1 o 2; 64 y 128: entra y sale la realimentacion
static const unsigned char kAlgorithms[32][6] =
{
    { 0xc1, 0x11, 0x11, 0x14, 0x01, 0x14 }, { 0x01, 0x11, 0x11, 0x14, 0xc1, 0x14 }, { 0xc1, 0x11, 0x14, 0x01, 0x11, 0x14 }, { 0x41, 0x11, 0x94, 0x01, 0x11, 0x14 },
    { 0xc1, 0x14, 0x01, 0x14, 0x01, 0x14 }, { 0x41, 0x94, 0x01, 0x14, 0x01, 0x14 }, { 0xc1, 0x11, 0x05, 0x14, 0x01, 0x14 }, { 0x01, 0x11, 0xc5, 0x14, 0x01, 0x14 },
    { 0x01, 0x11, 0x05, 0x14, 0xc1, 0x14 }, { 0x01, 0x05, 0x14, 0xc1, 0x11, 0x14 }, { 0xc1, 0x05, 0x14, 0x01, 0x11, 0x14 }, { 0x01, 0x05, 0x05, 0x14, 0xc1, 0x14 },
    { 0xc1, 0x05, 0x05, 0x14, 0x01, 0x14 }, { 0xc1, 0x05, 0x11, 0x14, 0x01, 0x14 }, { 0x01, 0x05, 0x11, 0x14, 0xc1, 0x14 }, { 0xc1, 0x11, 0x02, 0x25, 0x05, 0x14 },
    { 0x01, 0x11, 0x02, 0x25, 0xc5, 0x14 }, { 0x01, 0x11, 0x11, 0xc5, 0x05, 0x14 }, { 0xc1, 0x14, 0x14, 0x01, 0x11, 0x14 }, { 0x01, 0x05, 0x14, 0xc1, 0x14, 0x14 },
    { 0x01, 0x14, 0x14, 0xc1, 0x14, 0x14 }, { 0xc1, 0x14, 0x14, 0x14, 0x01, 0x14 }, { 0xc1, 0x14, 0x14, 0x01, 0x14, 0x04 }, { 0xc1, 0x14, 0x14, 0x14, 0x04, 0x04 },
    { 0xc1, 0x14, 0x14, 0x04, 0x04, 0x04 }, { 0xc1, 0x05, 0x14, 0x01, 0x14, 0x04 }, { 0x01, 0x05, 0x14, 0xc1, 0x14, 0x04 }, { 0x04, 0xc1, 0x11, 0x14, 0x01, 0x14 },
    { 0xc1, 0x14, 0x01, 0x14, 0x04, 0x04 }, { 0x04, 0xc1, 0x11, 0x14, 0x04, 0x04 }, { 0xc1, 0x14, 0x04, 0x04, 0x04, 0x04 }, { 0xc4, 0x04, 0x04, 0x04, 0x04, 0x04 },
};
inline bool isCarrier (int alg, int op) { return (kAlgorithms[alg][5 - op] & 3) == 0; }   // op 0 = operador 1
inline int carriers (int alg) { int c = 0; for (int i = 0; i < 6; ++i) c += isCarrier (alg, i); return c; }

struct SineTable
{
    float v[4097];
    SineTable() { for (int i = 0; i <= 4096; ++i) v[i] = (float) std::sin (6.283185307179586 * i / 4096.0); }
    float at (uint32_t p) const { const uint32_t i = p >> 20; const float f = (float) (p & 0xfffffu) * 9.5367432e-7f; return v[i] + f * (v[i + 1] - v[i]); }
};
inline const SineTable& sines() { static const SineTable t; return t; }
inline uint32_t turns (float cycles) { return (uint32_t) (int32_t) (cycles * 67108864.f) << 6; }

inline int fmLevel (int x)
{
    static const int low[] = { 0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46 };
    return x >= 20 ? 28 + x : low[std::max (0, x)];
}
inline int fmVelocity (int velocity, int sensitivity)
{
    static const unsigned char t[64] = { 0, 70, 86, 97, 106, 114, 121, 126, 132, 138, 142, 148, 152, 156, 160, 163, 166, 170, 173, 174, 178, 181, 184, 186, 189, 190, 194, 196, 198, 200, 202, 205,
        206, 209, 211, 214, 216, 218, 220, 222, 224, 225, 227, 229, 230, 232, 233, 235, 237, 238, 240, 241, 242, 243, 244, 246, 246, 248, 249, 250, 251, 252, 253, 254 };
    return ((sensitivity * ((int) t[velocity >> 1] - 239) + 7) >> 3) * 16;
}
inline int fmCurve (int group, int depth, int curve)
{
    static const unsigned char e[33] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 27, 33, 39, 47, 56, 66, 80, 94, 110, 126, 142, 158, 174, 190, 206, 222, 238, 250 };
    const int s = curve == 0 || curve == 3 ? (group * depth * 329) >> 12 : ((int) e[std::min (group, 32)] * depth * 329) >> 15;
    return curve < 2 ? -s : s;
}

struct FmOp
{
    uint32_t phase = 0;
    float level = 0, amp = 0;   // level: pasos de 0.0235 dB
    int stage = 4;

    // o: los controles del operador. Devuelve el volumen al final del tramo.
    void run (const float* o, int note, int velocity, bool gate, float seconds, float duck)
    {
        const int offset = note - (int) o[oBp] - 17;
        int out = fmLevel ((int) o[oLvl]) + (offset >= 0 ? fmCurve (offset / 3, (int) o[oRd], (int) o[oRc]) : fmCurve (-offset / 3, (int) o[oLd], (int) o[oLc]));
        out = std::max (0, std::min (127, out) * 32 + fmVelocity (velocity, (int) o[oVel]));
        const int faster = ((int) o[oRs] * std::min (31, std::max (0, note / 3 - 7))) >> 3;
        for (int guard = 0; guard < 5 && stage < 4; ++guard)
        {
            const float goal = (float) std::max (16, (fmLevel ((int) o[oL1 + (stage == 3 && gate ? 2 : stage)]) >> 1) * 64 + out - 4256);
            if (stage == 3 && gate) { level += (goal - level) * std::min (1.f, 200.f * seconds); break; }
            const int q = std::min (63, (((int) o[oR1 + stage] * 41) >> 6) + faster);
            const float rate = 11.986f * (float) (1 << (q >> 2)) * (1.f + 0.25f * (float) (q & 3)) * seconds;
            if (goal > level)
            {
                if (level < 1716.f) level = std::min (goal, 1716.f);
                level += rate * (17.f - std::floor (level / 256.f));
                if (level < goal) break;
            }
            else if (goal < level) { level -= rate; if (level > goal) break; }
            else { ++stage; continue; }
            level = goal; ++stage;
            break;
        }
        if (stage == 4 && gate) stage = 3;
        amp = std::max (0.f, pow2 ((level - duck) / 256.f - 14.f) - 1.2e-4f);
    }
};
}
