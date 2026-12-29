#pragma once
// Piezas de sonido: osciladores sin aliasing, filtros con el caracter de cada circuito y envolventes. Sin JUCE.
#include "Defs.h"
#include <algorithm>
#include <cstdint>

namespace ss
{
struct Noise
{
    uint32_t s = 0x9E3779B9u;
    float b0 = 0, b1 = 0, b2 = 0;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * 4.6566129e-10f; }
    float pink()
    {
        const float w = next();
        b0 = 0.99765f * b0 + w * 0.0990460f; b1 = 0.96300f * b1 + w * 0.2965164f; b2 = 0.57000f * b2 + w * 1.0526913f;
        return 0.35f * (b0 + b1 + b2 + w * 0.1848f);
    }
};
inline float satRatio (float x) { const float q = std::min (x * x, 40.f); return (27.f + q) / (27.f + 9.f * q); } // tanh(x)/x
inline float softTop (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.f), x); }
// Saturacion algo distinta por arriba y por abajo: da armonicos pares e impares
inline float satura (float x, float d) { const float u = x * d + 0.22f; return u * satRatio (u) - 0.21689513f; }
inline float clamp01 (float x) { return std::min (1.f, std::max (0.f, x)); }
// 2^x con menos de 0.01 centesimas de error
inline float pow2 (float x)
{
    x = std::min (30.f, std::max (-60.f, x));
    const int i = (int) (x + (x < 0.f ? -0.5f : 0.5f));
    const float f = x - (float) i;
    const float m = 1.f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * 0.00133336f))));
    union { uint32_t u; float v; } e; e.u = (uint32_t) (i + 127) << 23;
    return m * e.v;
}
inline float tanFast (float x) { const float q = x * x; return x * (15.f - q) / (15.f - 6.f * q); } // hasta 1.35

// Oscilador con varias ondas a la vez sobre la misma fase. Cada salto y cada esquina se reparten en cuatro
// muestras con un B-spline cubico: lo que doblaria por encima de la mitad del muestreo queda muy abajo.
struct Osc
{
    struct Waves { float tri = 0, saw = 0, pulse = 0, sub = 0; };
    double phase = 0;
    bool high = true, low = false;
    float a = 0, b = 0, c = 0, d = 0, wrapAgo = -1;
    float curva = 0, tiembla = 0, jit = 0; Noise azar; // rampa algo doblada, como la carga de un condensador, y ciclos que no duran todos lo mismo

    void start (float p) { phase = p; high = p < 0.5f; }
    static float ends (float u) { const float q = u * u; return q * q * (1.f / 24.f); }
    static float mid (float u) { return 1.f / 24.f + u * (1.f / 6.f + u * (0.25f + u * (1.f / 6.f - u * 0.125f))); }
    void edge (float h, float ago) { const float v = 1.f - ago; a += h * ends (ago); b += h * mid (ago); c -= h * mid (v); d -= h * ends (v); }
    static float bend1 (float u) { const float q = u * u; return q * q * u * (1.f / 120.f); }
    static float bend2 (float u) { return 1.f / 120.f + u * (1.f / 24.f + u * (1.f / 12.f + u * (1.f / 12.f + u * (1.f / 24.f - u * 0.025f)))); }
    void corner (float s, float ago) { const float v = 1.f - ago; a += s * bend1 (ago); b += s * bend2 (ago); c += s * bend2 (v); d += s * bend1 (v); }

    float naive (const Waves& w, float pw) const
    {
        const float p = (float) phase;
        return w.tri * (p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p) + w.saw * (1.f - 2.f * p + curva * (4.f * p * (1.f - p) - 0.6666667f)) + w.pulse * ((high ? 2.f : 0.f) - 2.f * pw) + w.sub * (low ? 1.f : -1.f);
    }
    void advance (const Waves& w, float inc, float pw, float len, float after)
    {
        const double p0 = phase;
        double p1 = p0 + (double) inc * len;
        auto ago = [&] (double at) { return std::min (1.f, after + std::min (len, std::max (0.f, (float) ((p1 - at) / inc)))); };
        if (high && p1 >= pw) { high = false; edge (-2.f * w.pulse, ago (pw)); }
        if (p0 < 0.5 && p1 >= 0.5) corner (-8.f * inc * w.tri, ago (0.5));
        if (p1 >= 1.0)
        {
            const float t = ago (1.0);
            wrapAgo = t;
            low = ! low; high = true;
            edge (2.f * (w.saw + w.pulse + (low ? w.sub : -w.sub)), t);
            corner (8.f * inc * (w.tri + curva * w.saw), t);
            p1 -= 1.0;
            if (p1 >= pw) { high = false; edge (-2.f * w.pulse, ago (pw)); }
        }
        phase = p1;
    }
    float tick (const Waves& w, float inc, float pw, float syncAgo = -1.f)
    {
        inc = std::min (0.45f, std::max (1e-7f, inc * (1.f + jit)));
        wrapAgo = -1;
        if (syncAgo >= 0.f)
        {
            advance (w, inc, pw, 1.f - syncAgo, syncAgo);
            const float before = naive (w, pw);
            if (phase >= 0.5) corner (8.f * inc * w.tri, syncAgo);
            corner (8.f * inc * curva * w.saw * (float) phase, syncAgo);
            phase = 0; high = true;
            edge (naive (w, pw) - before, syncAgo);
            advance (w, inc, pw, syncAgo, 0.f);
        }
        else advance (w, inc, pw, 1.f, 0.f);
        if (tiembla > 0.f && wrapAgo >= 0.f) jit = tiembla * azar.next();
        c += naive (w, pw);
        const float out = a;
        a = b; b = c; c = d; d = 0;
        return out;
    }
};

// Curvas de carga de condensador, como los circuitos originales
struct Envelope
{
    enum Stage { off, attack, decay, release };
    float v = 0;
    Stage stage = off;
    float ca = 1, cd = 1, cr = 1;
    void setTimes (float a, float d, float r, float fs)
    {
        ca = 1.f - std::exp (-1.4663371f / (a * fs));   // llega a 1 justo en el tiempo marcado, apuntando a 1.3
        cd = 1.f - std::exp (-4.f / (d * fs));
        cr = 1.f - std::exp (-4.f / (r * fs));
    }
    float tick (float sustain)
    {
        switch (stage)
        {
            case attack:  v += (1.3f - v) * ca; if (v >= 1.f) { v = 1.f; stage = decay; } break;
            case decay:   v += (sustain - v) * cd; break;
            case release: v -= v * cr; break;
            default: break;
        }
        return v;
    }
};

// Escalera de transistores: cada etapa satura por separado y los graves bajan con el enfasis
struct Ladder
{
    float s[4] {}, y[4] {};
    float tick (float in, float g, float k)
    {
        const float t0 = satRatio (in - k * y[3]), t1 = satRatio (y[0]), t2 = satRatio (y[1]), t3 = satRatio (y[2]), t4 = satRatio (y[3]);
        const float d0 = 1.f / (1.f + g * t1), d1 = 1.f / (1.f + g * t2), d2 = 1.f / (1.f + g * t3), d3 = 1.f / (1.f + g * t4);
        const float g0 = g * t0 * d0, g1 = g * t1 * d1, g2 = g * t2 * d2, g3 = g * t3 * d3;
        const float rest = d3 * s[3] + g3 * (d2 * s[2] + g2 * (d1 * s[1] + g1 * d0 * s[0]));
        const float u = (in - k * rest) / (1.f + k * g0 * g1 * g2 * g3);
        y[0] = d0 * s[0] + g0 * u; y[1] = d1 * s[1] + g1 * y[0]; y[2] = d2 * s[2] + g2 * y[1]; y[3] = d3 * s[3] + g3 * y[2];
        for (int i = 0; i < 4; ++i) s[i] = 2.f * y[i] - s[i];
        return y[3];
    }
};
// Cuatro integradores OTA en cascada. drive: cuanto satura cada etapa; keep: graves que conserva al resonar
struct Ota
{
    float s[4] {}, y[4] {};
    float tick (float in, float g, float k, float drive, float keep)
    {
        const float r = satRatio (y[3] * 1.2f);
        float G[4], S[4], prev = in - k * r * y[3];
        for (int i = 0; i < 4; ++i)
        {
            const float gi = g * satRatio (drive * (prev - y[i])), d = 1.f / (1.f + gi);
            G[i] = gi * d; S[i] = s[i] * d; prev = y[i];
        }
        const float g34 = G[3] * G[2], g234 = g34 * G[1];
        const float rest = S[3] + G[3] * S[2] + g34 * S[1] + g234 * S[0];
        float u = (in * (1.f + keep * k) - k * r * rest) / (1.f + k * r * g234 * G[0]);
        for (int i = 0; i < 4; ++i)
        {
            const float v = G[i] * u + S[i];
            s[i] = 2.f * v - s[i];
            y[i] = v; u = v;
        }
        return y[3];
    }
};

// Paso bajo para volver de 2x a la frecuencia del proyecto
struct Halver
{
    static const int kTaps = 63;
    float fir[kTaps] {}, line[2][2 * kTaps] {};
    int at = 0;
    static double bessel (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0 * k * k); s += t; } return s; }
    Halver()
    {
        double sum = 0;
        for (int i = 0; i < kTaps; ++i)
        {
            const double x = i - (kTaps - 1) * 0.5, a = 2.0 * x / (kTaps - 1), w = bessel (8.0 * std::sqrt (std::max (0.0, 1.0 - a * a))) / bessel (8.0);
            fir[i] = (float) (w * (x == 0 ? 0.46 : std::sin (3.14159265358979 * 0.46 * x) / (3.14159265358979 * x)));
            sum += fir[i];
        }
        for (auto& f : fir) f = (float) (f / sum);
    }
    void clear() { for (auto& l : line) std::fill (std::begin (l), std::end (l), 0.f); }
    void push (float l, float r) { line[0][at] = line[0][at + kTaps] = l; line[1][at] = line[1][at + kTaps] = r; at = at + 1 == kTaps ? 0 : at + 1; }
    void pull (float& l, float& r) const
    {
        const float *x = line[0] + at, *y = line[1] + at;
        l = fir[kTaps / 2] * x[kTaps / 2]; r = fir[kTaps / 2] * y[kTaps / 2];
        for (int i = 0; i < kTaps / 2; ++i) { l += fir[i] * (x[i] + x[kTaps - 1 - i]); r += fir[i] * (y[i] + y[kTaps - 1 - i]); }
    }
};

// Chorus de los 80 con dos lineas de cubetas: velocidades y retardos medidos en un polifonico japones de 1982.
struct PolyChorus
{
    float fs = 48000, phase = 0, lp[2] {}, mix = 0, rate = 0.513f, centre = 0.003505f, depth = 0.001845f, line[2048] {};
    int at = 0, mode = 0;
    void prepare (float f) { fs = f; clear(); }
    void clear() { std::fill (std::begin (line), std::end (line), 0.f); lp[0] = lp[1] = 0; mix = 0; }
    float read (float samples) const
    {
        const int i = (int) samples; const float t = samples - (float) i;
        const float p0 = line[(at - i + 1) & 2047], p1 = line[(at - i) & 2047], p2 = line[(at - i - 1) & 2047], p3 = line[(at - i - 2) & 2047];
        return p1 + 0.5f * t * (p2 - p0 + t * (2.f * p0 - 5.f * p1 + 4.f * p2 - p3 + t * (3.f * (p1 - p2) + p3 - p0)));
    }
    // wanted: 0 = no, 1 = I, 2 = II, 3 = los dos
    void process (float* l, float* r, int n, int wanted)
    {
        const float k = 1.f - std::exp (-1.f / (0.008f * fs)), tone = 1.f - std::exp (-6.2831853f * std::min (0.45f * fs, 9500.f) / fs);
        if (wanted > 0) mode = wanted;
        else if (mix < 1e-4f) { mix = 0; for (int i = 0; i < n; ++i) { at = (at + 1) & 2047; line[at] = 0.5f * (l[i] + r[i]); } return; }
        const bool both = mode == 3;
        const float hz = both ? 9.75f : mode == 2 ? 0.863f : 0.513f, c = both ? 0.0035f : 0.003505f, d = both ? 0.0002f : 0.001845f;
        for (int i = 0; i < n; ++i)
        {
            mix += k * ((wanted > 0 ? 1.f : 0.f) - mix);
            centre += k * (c - centre); depth += k * (d - depth);
            phase += hz / fs; if (phase >= 1.f) phase -= 1.f;
            const float tri = 1.f - 4.f * std::abs (phase - 0.5f);
            at = (at + 1) & 2047;
            const float mono = 0.5f * (l[i] + r[i]);
            line[at] = mono;
            const float w0 = read ((centre + depth * tri) * fs), w1 = read ((centre + (both ? depth : -depth) * tri) * fs);
            lp[0] += tone * (w0 - lp[0]); lp[1] += tone * (w1 - lp[1]);
            l[i] += mix * (0.75f * (l[i] + lp[0] * satRatio (0.5f * lp[0])) - l[i]);
            r[i] += mix * (0.75f * (r[i] + lp[1] * satRatio (0.5f * lp[1])) - r[i]);
        }
    }
};
}
