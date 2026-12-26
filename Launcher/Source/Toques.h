#pragma once
#include "../../Comun/Base.h"

namespace olimpo
{
// Los seis mandos grandes del plugin. Van al final de todo, asi que sirven igual para cualquier instrumento.
// En su sitio de partida no tocan el sonido
struct InfoToque { const char* id; const char* nombre; const char* ayuda; float parte; };
enum { tqBrillo, tqCuerpo, tqCalor, tqMovimiento, tqEco, tqEspacio, kToques };
inline const InfoToque& toque (int i)
{
    static const InfoToque l[kToques] {
        { "brillo", "Brillo", "A la izquierda suena oscuro y lejano; a la derecha, abierto y brillante", 0.5f },
        { "cuerpo", "Cuerpo", "Quita o pone graves", 0.5f },
        { "calor", "Calor", "Satura un poco, como un equipo analógico", 0 },
        { "movimiento", "Movimiento", "Ensancha el sonido y lo mece", 0 },
        { "eco", "Eco", "Repeticiones de un lado a otro, al tempo de tu DAW", 0 },
        { "espacio", "Espacio", "Lo mete en una sala, cada vez más grande", 0 },
    };
    return l[i];
}

class Toques
{
public:
    void preparar (double s)
    {
        sr = s; suave = (float) (1.0 - std::exp (-1.0 / (0.02 * sr))); for (int i = 0; i < kToques; ++i) v[(size_t) i] = toque (i).parte;
        eco.assign ((size_t) (sr * 2.5) * 2, 0.f); coro.assign ((size_t) (sr * 0.05) * 2, 0.f); previo.assign ((size_t) (sr * 0.018) + 1, 0.f);
        static const double ms[8] { 38.3, 47.9, 53.1, 57.7, 68.9, 77.3, 87.1, 94.7 }; static const double dif[4] { 4.7, 3.6, 12.7, 9.3 };
        for (int i = 0; i < 8; ++i) { auto& l = lineas[(size_t) i]; l.largo = (int) (ms[i] * 0.001 * sr); l.x.assign ((size_t) l.largo + 32, 0.f); const double w = juce::MathConstants<double>::twoPi * (0.31 + 0.083 * i) / sr; l.cw = (float) std::cos (w); l.sw = (float) std::sin (w); l.c = (float) std::cos (0.9 * i); l.s = (float) std::sin (0.9 * i); }
        for (int i = 0; i < 4; ++i) difusores[(size_t) i].x.assign ((size_t) (dif[i] * 0.001 * sr) + 1, 0.f);
        limpiar();
    }
    void procesar (juce::AudioBuffer<float>& b, const std::array<float, kToques>& meta, double bpm)
    {
        if (b.getNumChannels() < 2 || sr <= 0) return; bool nada = true; for (int i = 0; i < kToques; ++i) nada = nada && std::abs (v[(size_t) i] - toque (i).parte) < 1.0e-4f && std::abs (meta[(size_t) i] - toque (i).parte) < 1.0e-4f;
        if (nada) { if (! limpio) limpiar(); return; } limpio = false;
        auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); const int n = b.getNumSamples(); const float fsr = (float) sr, pi = juce::MathConstants<float>::pi;
        const float kGrave = 1.f - std::exp (-2.f * pi * 190.f / fsr), kAgudo = 1.f - std::exp (-2.f * pi * 3800.f / fsr), kCorta = 1.f - std::exp (-2.f * pi * 180.f / fsr), kTapa = 1.f - std::exp (-2.f * pi * juce::jmin (6200.f, fsr * 0.4f) / fsr);
        const double paso = juce::jlimit (0.05, 2.4, 45.0 / juce::jlimit (30.0, 300.0, bpm)) * sr; if (retraso <= 0) retraso = paso; const float w = 2.f * pi * 0.55f / fsr, cw = std::cos (w), sw = std::sin (w);
        for (int d = 0; d < n; d += 16)
        {
            const int m = juce::jmin (16, n - d); const float oscuro = juce::jmax (0.f, 0.5f - v[tqBrillo]) * 2.f; const float hz = juce::jmin (fsr * 0.45f, 18000.f * std::pow (0.017f, oscuro)), g = std::tan (pi * hz / fsr), k = 1.3f, a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            const float mezclaOsc = juce::jmin (1.f, oscuro * 12.f), agudo = std::pow (10.f, juce::jmax (0.f, v[tqBrillo] - 0.5f) * 2.f * 10.f / 20.f) - 1.f, grave = std::pow (10.f, (v[tqCuerpo] - 0.5f) * 2.f * 9.f / 20.f) - 1.f;
            const float drive = 1.f + v[tqCalor] * 6.f, baja = std::pow (drive, -0.62f), sat = juce::jmin (1.f, v[tqCalor] * 5.f), t60 = 1.1f + 3.6f * v[tqEspacio]; for (auto& l : lineas) l.g = std::pow (10.f, -3.f * (float) l.largo / (fsr * t60));
            for (int i = d; i < d + m; ++i)
            {
                for (int j = 0; j < kToques; ++j) v[(size_t) j] += suave * (meta[(size_t) j] - v[(size_t) j]);
                float x[2] { L[i], R[i] };
                for (int c = 0; c < 2; ++c)
                {
                    auto& e = est[(size_t) c]; float y = x[c]; { const float v3 = y - e.b, v1 = a1 * e.a + a2 * v3, v2 = e.b + a2 * e.a + a3 * v3; e.a = 2.f * v1 - e.a; e.b = 2.f * v2 - e.b; y += mezclaOsc * (v2 - y); }
                    e.gra += kGrave * (y - e.gra); y += grave * e.gra; e.agu += kAgudo * (y - e.agu); y += agudo * (y - e.agu); y += sat * (std::tanh (y * drive) * baja - y); x[c] = y;
                }
                // Coro: dos copias que se atrasan y adelantan al reves una de otra
                { const float nc = oc * cw - os * sw; os = oc * sw + os * cw; oc = nc; const int tam = (int) coro.size() / 2; const float mv = v[tqMovimiento] * 0.62f; coro[(size_t) ec * 2] = x[0]; coro[(size_t) ec * 2 + 1] = x[1];
                  const float q0 = leer (coro, tam, ec, (0.013f + 0.0042f * oc) * fsr, 0), q1 = leer (coro, tam, ec, (0.016f - 0.0042f * oc) * fsr, 1); if (++ec >= tam) ec = 0; const float seco = 1.f - mv * 0.35f; x[0] = x[0] * seco + mv * q0; x[1] = x[1] * seco + mv * q1; }
                float ex[2] { 0, 0 };
                { const int tam = (int) eco.size() / 2; retraso += 0.0004 * (paso - retraso); const float q0 = leer (eco, tam, ee, (float) retraso, 0), q1 = leer (eco, tam, ee, (float) retraso, 1); tapa[0] += 0.32f * (q0 - tapa[0]); tapa[1] += 0.32f * (q1 - tapa[1]); const float vuelve = 0.3f + 0.38f * v[tqEco];
                  eco[(size_t) ee * 2] = (x[0] + x[1]) * 0.5f + vuelve * tapa[1]; eco[(size_t) ee * 2 + 1] = 0.85f * tapa[0]; if (++ee >= tam) ee = 0; ex[0] = v[tqEco] * 0.7f * q0; ex[1] = v[tqEco] * 0.7f * q1; }
                x[0] += ex[0]; x[1] += ex[1];
                { // Sala: ocho lineas cruzadas que se mueven despacio, para que la cola no suene a metal
                  float in = (x[0] + x[1]) * 0.5f; corta += kCorta * (in - corta); in -= corta; { const float s = previo[(size_t) ep]; previo[(size_t) ep] = in; if (++ep >= (int) previo.size()) ep = 0; in = s; }
                  for (int j = 0; j < 4; ++j) { auto& q = difusores[(size_t) j]; const float s = q.x[(size_t) q.e], gg = j < 2 ? 0.7f : 0.6f, y = s - gg * in; q.x[(size_t) q.e] = in + gg * y; if (++q.e >= (int) q.x.size()) q.e = 0; in = y; }
                  float s[8]; for (int j = 0; j < 8; ++j) { auto& l = lineas[(size_t) j]; const float nc = l.c * l.cw - l.s * l.sw; l.s = l.c * l.sw + l.s * l.cw; l.c = nc; const int tam = (int) l.x.size(); float p = (float) l.e - (float) l.largo - 9.f + 8.f * l.c; while (p < 0) p += (float) tam; const int k0 = (int) p; const float f = p - (float) k0, y = l.x[(size_t) (k0 % tam)] * (1.f - f) + l.x[(size_t) ((k0 + 1) % tam)] * f; l.lp += kTapa * (y - l.lp); s[j] = l.lp * l.g; }
                  const float izq = (s[0] - s[2] + s[4] - s[6]) * 0.62f, der = (s[1] - s[3] + s[5] - s[7]) * 0.62f;
                  for (int paso2 = 1; paso2 < 8; paso2 *= 2) for (int j = 0; j < 8; j += paso2 * 2) for (int q = j; q < j + paso2; ++q) { const float a = s[q], z = s[q + paso2]; s[q] = a + z; s[q + paso2] = a - z; }
                  for (int j = 0; j < 8; ++j) { auto& l = lineas[(size_t) j]; l.x[(size_t) l.e] = s[j] * 0.35355339f + ((j & 2) ? -in : in) * 0.36f; if (++l.e >= (int) l.x.size()) l.e = 0; }
                  const float mz = v[tqEspacio]; x[0] = x[0] * (1.f - 0.25f * mz) + mz * izq; x[1] = x[1] * (1.f - 0.25f * mz) + mz * der; }
                L[i] = x[0]; R[i] = x[1];
            }
        }
    }
private:
    static float leer (const std::vector<float>& x, int tam, int en, float atras, int c) { float p = (float) en - juce::jmin (atras, (float) tam - 2.f); while (p < 0) p += (float) tam; const int k = (int) p; const float f = p - (float) k; return x[(size_t) (k % tam) * 2 + (size_t) c] * (1.f - f) + x[(size_t) ((k + 1) % tam) * 2 + (size_t) c] * f; }
    void limpiar()
    {
        for (auto* q : { &eco, &coro, &previo }) std::fill (q->begin(), q->end(), 0.f); for (auto& l : lineas) { std::fill (l.x.begin(), l.x.end(), 0.f); l.e = 0; l.lp = 0; } for (auto& d : difusores) { std::fill (d.x.begin(), d.x.end(), 0.f); d.e = 0; }
        est = {}; ec = ee = ep = 0; oc = 1; os = 0; corta = 0; tapa[0] = tapa[1] = 0; retraso = 0; limpio = true;
    }
    struct Estado { float a = 0, b = 0, gra = 0, agu = 0; }; struct Linea { std::vector<float> x; int e = 0, largo = 1; float lp = 0, g = 0, c = 1, s = 0, cw = 1, sw = 0; }; struct Difusor { std::vector<float> x; int e = 0; };
    double sr = 0, retraso = 0; float suave = 0, oc = 1, os = 0, corta = 0, tapa[2] {}; std::array<float, kToques> v {}; std::array<Estado, 2> est; std::vector<float> eco, coro, previo; std::array<Linea, 8> lineas; std::array<Difusor, 4> difusores; int ec = 0, ee = 0, ep = 0; bool limpio = true;
};
}
