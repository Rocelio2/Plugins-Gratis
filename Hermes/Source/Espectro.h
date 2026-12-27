#pragma once
#include "Voz.h"

// Cambio de tono para audios con mas de una cosa sonando (una cancion, acordes, voces con musica).
// Aqui no se puede cortar por golpes de garganta: se trabaja con el espectro, y cada pico arrastra a sus vecinos para que no suene a cuerda floja.
namespace hermes
{
class Fft
{
public:
    void preparar (int cuantos) { n = cuantos; co.resize ((size_t) n / 2); si.resize ((size_t) n / 2); for (int i = 0; i < n / 2; ++i) { co[(size_t) i] = (float) std::cos (2 * kPi * i / n); si[(size_t) i] = (float) std::sin (2 * kPi * i / n); } vuelta.assign ((size_t) n, 0); for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; vuelta[(size_t) i] = j; } }
    void hacer (float* re, float* im, bool inversa) const
    {
        for (int i = 1; i < n; ++i) if (const int j = vuelta[(size_t) i]; i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); } const float s = inversa ? 1.f : -1.f;
        for (int l = 2; l <= n; l <<= 1) { const int h = l / 2, paso = n / l; for (int i = 0; i < n; i += l) for (int k = 0; k < h; ++k) { const float c = co[(size_t) (k * paso)], d = s * si[(size_t) (k * paso)]; const int a = i + k, b = a + h; const float r = re[b] * c - im[b] * d, m = re[b] * d + im[b] * c; re[b] = re[a] - r; im[b] = im[a] - m; re[a] += r; im[a] += m; } }
        if (inversa) for (int i = 0; i < n; ++i) { re[i] /= (float) n; im[i] /= (float) n; }
    }
private: int n = 0; std::vector<float> co, si; std::vector<int> vuelta;
};

class Espectro
{
public:
    void preparar (double s)
    {
        fs = s; const int cuantos = s > 100000 ? 8192 : s > 50000 ? 4096 : 2048; if (cuantos != N) { N = cuantos; H = N / 4; fft.preparar (N); const auto z = (size_t) N; ventana.resize (z); for (int i = 0; i < N; ++i) ventana[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * i / N)); for (auto* v : { &re, &im, &r0, &i0, &cr, &ci }) v->assign (z, 0.f); for (auto* v : { &mag, &ang, &fase, &gira, &env }) v->assign (z / 2 + 1, 0.f); for (auto& c : mezcla) c.assign (kAnillo, 0.f); picos.reserve (z / 2); } reiniciar();
    }
    void reiniciar() { for (auto& c : mezcla) std::fill (c.begin(), c.end(), 0.f); lista = false; }
    // tono y formante en veces; lo demas, como en Cabeza
    template <class Lee> void sumar (const Lee& c, double p0, double v, const Orden& o, float* izq, float* der, int n)
    {
        const double t0 = (double) reloj; if (! lista) { lista = true; siguiente = reloj; nueva = true; }
        while (siguiente - N / 2 < reloj + n) { trama (c, p0 + ((double) siguiente - t0 - o.retraso) * v, juce::jlimit (0.2, 5.0, o.tono), juce::jlimit (0.3, 3.5, o.formante), o.ganancia * o.izq, o.ganancia * o.der); siguiente += H; }
        for (int i = 0; i < n; ++i) { const auto k = (size_t) ((reloj + i) & (kAnillo - 1)); izq[i] += mezcla[0][k]; der[i] += mezcla[1][k]; mezcla[0][k] = mezcla[1][k] = 0.f; } reloj += n;
    }
private:
    enum { kAnillo = 1 << 14 };
    template <class Lee> void trama (const Lee& c, double p, double r, double f, float gi, float gd)
    {
        const int M = N / 2; for (int i = 0; i < N; ++i) { const auto k = (size_t) i; const double q = p + (i - M) * r, a = q - H * r; const float w = ventana[k]; re[k] = w * c.leer (0, q); im[k] = w * c.leer (1, q); r0[k] = 0.5f * w * (c.leer (0, a) + c.leer (1, a)); i0[k] = 0.f; }
        fft.hacer (re.data(), im.data(), false); fft.hacer (r0.data(), i0.data(), false); float suma = 0;
        for (int k = 0; k <= M; ++k) { const auto a = (size_t) k, b = (size_t) ((N - k) & (N - 1)); const float lr = 0.5f * (re[a] + re[b]), li = 0.5f * (im[a] - im[b]), dr = 0.5f * (im[a] + im[b]), di = 0.5f * (re[b] - re[a]), x = 0.5f * (lr + dr), y = 0.5f * (li + di); mag[a] = std::sqrt (x * x + y * y); ang[a] = std::atan2 (y, x); suma += mag[a]; }
        // En un golpe se empieza de nuevo, para que siga siendo un golpe
        if (nueva || suma > 2.2f * antes + 1e-4f) std::fill (gira.begin(), gira.end(), 0.f);
        else
        {
            picos.clear(); for (int k = 2; k < M - 1; ++k) { const auto a = (size_t) k; const float m = mag[a]; if (m > mag[a - 1] && m >= mag[a + 1] && m > mag[a - 2] && m >= mag[a + 2]) picos.push_back (k); } if (picos.empty()) picos.push_back (1); int de = 0;
            for (size_t j = 0; j < picos.size(); ++j) { const int k = picos[j]; int hasta = M + 1; if (j + 1 < picos.size()) { hasta = k; for (int q = k; q <= picos[j + 1]; ++q) if (mag[(size_t) q] < mag[(size_t) hasta]) hasta = q; } const float g = fase[(size_t) k] - std::atan2 (i0[(size_t) k], r0[(size_t) k]); for (; de < hasta; ++de) gira[(size_t) de] = g; }
        }
        antes = suma; nueva = false; for (int k = 0; k <= M; ++k) fase[(size_t) k] = (float) std::remainder ((double) ang[(size_t) k] + gira[(size_t) k], 2 * kPi);
        // La garganta: se separa el dibujo suave del espectro y se deja donde toca
        const double mueve = r / f; const bool cambia = std::abs (mueve - 1) > 1e-4; if (cambia)
        {
            for (int k = 0; k <= M; ++k) { const float l = std::log (mag[(size_t) k] + 1e-4f); cr[(size_t) k] = l; if (k > 0 && k < M) cr[(size_t) (N - k)] = l; } std::fill (ci.begin(), ci.end(), 0.f); fft.hacer (cr.data(), ci.data(), true);
            const int corte = juce::jlimit (16, N / 8, (int) (fs * 0.0018 / juce::jmax (0.7, r))); for (int i = 0; i < N; ++i) { const int d = juce::jmin (i, N - i); cr[(size_t) i] *= d >= corte ? 0.f : (float) (0.5 + 0.5 * std::cos (kPi * d / corte)); ci[(size_t) i] = 0.f; }
            fft.hacer (cr.data(), ci.data(), false); for (int k = 0; k <= M; ++k) env[(size_t) k] = cr[(size_t) k];
        }
        for (int k = 0; k <= M; ++k)
        {
            const auto a = (size_t) k, b = (size_t) ((N - k) & (N - 1)); float g = 1; if (cambia) { const double q = k * mueve; const int i = juce::jmin (M - 1, (int) q); const float quiere = q >= M ? -20.f : env[(size_t) i] + (float) (q - i) * (env[(size_t) i + 1] - env[(size_t) i]); g = std::exp (juce::jlimit (-3.5f, 2.3f, quiere - env[a])); }
            const float cc = g * std::cos (gira[a]), s = (k == 0 || k == M) ? 0.f : g * std::sin (gira[a]), lr = 0.5f * (re[a] + re[b]), li = 0.5f * (im[a] - im[b]), dr = 0.5f * (im[a] + im[b]), di = 0.5f * (re[b] - re[a]); const float x = lr * cc - li * s, y = lr * s + li * cc, z = dr * cc - di * s, w = dr * s + di * cc;
            re[a] = x - w; im[a] = y + z; if (a != b) { re[b] = x + w; im[b] = z - y; }
        }
        fft.hacer (re.data(), im.data(), true); for (int i = 0; i < N; ++i) { const auto en = siguiente - M + i; if (en < reloj) continue; const auto k = (size_t) (en & (kAnillo - 1)); const float w = ventana[(size_t) i] / 1.5f; mezcla[0][k] += w * gi * re[(size_t) i]; mezcla[1][k] += w * gd * im[(size_t) i]; }
    }
    Fft fft; int N = 0, H = 512; double fs = 48000; std::vector<float> ventana, re, im, r0, i0, cr, ci, mag, ang, fase, gira, env; std::vector<int> picos; std::array<std::vector<float>, 2> mezcla; juce::int64 reloj = 0, siguiente = 0; float antes = 0; bool lista = false, nueva = true;
};
}
