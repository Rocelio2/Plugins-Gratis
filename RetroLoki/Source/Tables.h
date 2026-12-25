#pragma once
// Ondas e instrumentos calculados al abrir el plugin. No hay ninguna grabacion.
// Cada onda se guarda en diez versiones con cada vez menos armonicos, para que ninguna nota se doble (aliasing).
#include "Defs.h"
#include <complex>
#include <vector>

namespace sr
{
static const int kSize = 4096, kLevels = 10;
struct Table
{
    std::vector<float> data;    // kLevels tramos de kSize + 1
    const float* level (int l) const { return data.data() + l * (kSize + 1); }
};
inline void fourier (std::vector<std::complex<float>>& a, bool back)
{
    const int n = (int) a.size();
    for (int i = 1, j = 0; i < n; ++i) { int bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[(size_t) i], a[(size_t) j]); }
    for (int len = 2; len <= n; len <<= 1)
    {
        std::vector<std::complex<float>> w ((size_t) len / 2);
        for (int k = 0; k < len / 2; ++k) { const double t = 6.283185307179586 * k / len * (back ? 1 : -1); w[(size_t) k] = { (float) std::cos (t), (float) std::sin (t) }; }
        for (int i = 0; i < n; i += len) for (int k = 0; k < len / 2; ++k) { const auto u = a[(size_t) (i + k)], v = a[(size_t) (i + k + len / 2)] * w[(size_t) k]; a[(size_t) (i + k)] = u + v; a[(size_t) (i + k + len / 2)] = u - v; }
    }
}
// h[k]: armonico k. Se iguala el volumen (valor eficaz 0.35) salvo que se pida lo contrario
inline Table build (const std::vector<std::complex<float>>& h, bool even = true)
{
    double power = 0; for (size_t k = 1; k < h.size(); ++k) power += std::norm (h[k]);
    const float g = even ? 0.35f / (float) std::sqrt (std::max (1e-9, power * 0.5)) : 1.f;
    Table t; t.data.resize ((size_t) (kLevels * (kSize + 1)));
    for (int l = 0; l < kLevels; ++l)
    {
        std::vector<std::complex<float>> a ((size_t) kSize);
        for (int k = 1; k <= (512 >> l) && k < (int) h.size(); ++k) a[(size_t) k] = h[(size_t) k] * g;
        fourier (a, true);
        for (int i = 0; i <= kSize; ++i) t.data[(size_t) (l * (kSize + 1) + i)] = a[(size_t) (i & (kSize - 1))].real();
    }
    return t;
}
inline float hash (int n) { unsigned x = (unsigned) n * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float) (x & 0xffff) / 65536.f; }

struct Bank
{
    Table saw, sine, waves[kWaves], bright[kInsts], dark[kInsts];

    // 32 puntos de 4 bits, como la memoria de onda de la portatil de 1989
    static Table steps (float (*shape) (float))
    {
        std::vector<std::complex<float>> a ((size_t) kSize);
        for (int i = 0; i < kSize; ++i) { const int s = i * 32 / kSize; a[(size_t) i] = std::floor (std::min (15.f, std::max (0.f, 7.5f + 7.5f * shape (((float) s + 0.5f) / 32.f))) + 0.5f) / 7.5f - 1.f; }
        fourier (a, false); a.resize (513); a[0] = 0;
        return build (a);
    }
    // Resonancia que realza una zona del timbre
    static float bump (float k, float centre, float wide) { const float d = std::log2 (k / centre) / wide; return std::exp (-d * d); }
    static float spectrum (int inst, int k, bool soft)
    {
        const float n = (float) k, odd = k & 1 ? 1.f : 0.f;
        auto fall = [&] (float power, float limit) { return std::pow (n, -power) * std::exp (-n / limit); };
        switch (inst)
        {
            case 0:  return soft ? fall (0.9f, 7) + 0.25f * bump (n, 3, 0.8f) : 0.35f * fall (0.3f, 14) + 0.5f * bump (n, 4, 1.1f);        // trompeta
            case 1:  return soft ? fall (1.f, 6) : fall (0.55f, 13);                                                                    // metales
            case 2:  return soft ? fall (1.1f, 14) : fall (0.95f, 28);                                                                  // cuerdas
            case 3:  return soft ? fall (1.8f, 4) : fall (0.8f, 14);                                                                    // pizzicato
            case 4:  return soft ? fall (1.6f, 6) : fall (0.95f, 16) * (k % 8 == 0 ? 0.2f : 1.f);                                        // piano
            case 5:  return soft ? (k == 1 ? 1.f : k == 2 ? 0.12f : 0.f) : (k == 1 ? 1.f : 0) + (k == 2 ? 0.3f : 0) + (k == 14 ? 0.35f : 0) + 0.1f * fall (1.5f, 5); // piano electrico
            case 6:  return k == 1 ? 1.f : k == 2 ? (soft ? 0.22f : 0.4f) : k == 3 ? 0.12f : 0.05f * fall (1, 6);                        // flauta
            case 7:  return k == 1 ? 1.f : k == 3 ? 0.06f : k == 2 ? 0.05f : 0.f;                                                       // ocarina
            case 8:  return fall (1.f, 18) * (0.15f + bump (n, 2.6f, 0.5f) + (soft ? 0.25f : 0.6f) * bump (n, 9, 0.35f));                 // coro
            case 9:  return soft ? fall (1.7f, 5) : fall (1.1f, 9);                                                                     // bajo
            case 10: return soft ? fall (1.3f, 7) : 0.6f * fall (0.35f, 22);                                                            // bajo slap
            case 11: return soft ? fall (2.f, 4) : fall (1.25f, 10);                                                                    // arpa
            case 12: return k == 1 ? 1.f : k == 4 ? (soft ? 0.05f : 0.55f) : k == 10 ? (soft ? 0.f : 0.25f) : 0.f;                       // marimba
            case 13: return k == 1 ? 1.f : k == 3 ? (soft ? 0.08f : 0.3f) : k == 6 ? (soft ? 0.02f : 0.35f) : k == 11 && ! soft ? 0.2f : 0.f; // caja de musica
            case 14: return soft ? fall (1.4f, 9) : fall (0.75f, 20) * (0.35f + 0.65f * std::abs (std::sin (3.1416f * n * 0.13f)));       // guitarra
            case 15: return k == 1 ? 1.f : k == 2 ? 0.8f : k == 3 ? 0.55f : k == 4 ? 0.5f : k == 6 ? 0.3f : k == 8 ? 0.35f : 0.f;           // organo
            case 16: return fall (0.55f, 16) * (0.45f + 0.55f * odd);                                                                    // acordeon
            default: return k == 1 ? 1.f : k == 2 ? (soft ? 0.2f : 0.6f) : k == 3 ? (soft ? 0.05f : 0.35f) : 0.1f * fall (1.2f, soft ? 3.f : 9.f); // timbal
        }
    }
    Bank()
    {
        std::vector<std::complex<float>> h (513);
        for (int k = 1; k < 513; ++k) h[(size_t) k] = { 0, -1.f / (3.14159265f * (float) k) * 1.f };
        saw = build (h, false);     // sierra de -0.5 a 0.5: dos restadas dan un pulso de cualquier ancho
        std::fill (h.begin(), h.end(), 0.f); h[1] = { 0, -1 }; sine = build (h, false);
        static float (*const shapes[kWaves]) (float) = {
            [] (float x) { return x < 0.5f ? 4 * x - 1 : 3 - 4 * x; },
            [] (float x) { return 1 - 2 * x; },
            [] (float x) { return std::sin (6.2831853f * x); },
            [] (float x) { return 0.45f * std::sin (6.2831853f * x) + 0.35f * std::sin (12.566371f * x) + 0.3f * std::sin (25.132741f * x); },
            [] (float x) { return 0.8f * std::sin (6.2831853f * x) + 0.3f * std::sin (12.566371f * x + 0.6f); },
            [] (float x) { return 2.f * hash ((int) (x * 32) + 7) - 1.f; },
            [] (float x) { return x < 0.2f ? 1.f : x < 0.35f ? -1.f : 0.5f * std::sin (18.849556f * x); },
            [] (float x) { return 0.5f * std::sin (6.2831853f * x) + 0.5f * std::sin (43.982297f * x); },
            [] (float x) { return x < 0.25f ? 1.f : x < 0.5f ? 0.35f : x < 0.75f ? -1.f : -0.35f; },
            [] (float x) { return std::exp (-3.f * x) * std::sin (25.132741f * x) * 1.2f; } };
        for (int w = 0; w < kWaves; ++w) waves[w] = steps (shapes[w]);
        for (int i = 0; i < kInsts; ++i) for (int soft = 0; soft < 2; ++soft)
        {
            h[0] = 0;
            // La misma fase en las dos versiones: al mezclarlas nada se cancela
            for (int k = 1; k < 513; ++k) { const float m = spectrum (i, k, soft != 0), a = 6.2831853f * hash (97 * i + k); h[(size_t) k] = { m * std::cos (a), m * std::sin (a) }; }
            (soft ? dark : bright)[i] = build (h);
        }
    }
};
inline const Bank& bank() { static const Bank b; return b; }
}
