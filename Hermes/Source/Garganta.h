#pragma once
#include "Espectro.h"

// El motor del vocoder y del talk box. En vez de unas pocas bandas, mira la forma entera de la garganta sin los armonicos de la voz,
// la pone sobre un sonido de teclado al que antes le quita su propio color, y donde la voz es soplo (eses, tes, efes) usa soplo.
namespace hermes
{
class Garganta
{
public:
    struct Ajuste { float bandas = 32, atacar = 0.002f, soltar = 0.005f, realce = 0.1f, aire = 1, plano = 0.96f, letra = 0.3f, tubo = 0, ancho = 0, formante = 1, graveHz = 100, vozHz = 0; bool congela = false; };
    void preparar (double s)
    {
        fs = s; N = s > 100000 ? 4096 : s > 50000 ? 2048 : 1024; H = N / 4; M = N / 2; fft.preparar (N); const auto z = (size_t) N, k = (size_t) M + 1; ventana.resize (z); for (int i = 0; i < N; ++i) ventana[(size_t) i] = (float) std::sqrt (0.5 - 0.5 * std::cos (2 * kPi * i / N));
        for (auto* v : { &voz, &ti, &td, &si, &sd, &vr, &vi, &cr, &ci, &yr, &yi }) v->assign (z, 0.f); for (auto* v : { &P, &C, &e1, &ex, &ec, &es, &eg, &an, &lado, &ax, &ax2, &ac, &ag, &tu, &alto }) v->assign (k, 0.f); cum.assign (k + 1, 0.0); bandas = -1; tuboDe = -1; graveDe = vozDe = 0;
        for (int q = 0; q <= M; ++q) { const double f = q * fs / N; alto[(size_t) q] = (float) juce::jlimit (0.0, 1.0, (f - 1500) / 2500); const int zona = (int) (21.4 * std::log10 (1 + 0.00437 * f)); lado[(size_t) q] = f < 250 ? 0.f : zona & 1 ? 1.f : -1.f; ag[(size_t) q] = (float) (juce::jmax (700.0, 4 * erb (f)) * N / fs); } reiniciar();
    }
    void reiniciar() { for (auto* v : { &voz, &ti, &td, &si, &sd, &es, &an }) std::fill (v->begin(), v->end(), 0.f); w = cuenta = 0; nivelEs = 0; soplo = 0; }
    int retraso() const { return N; }
    // voz: adelantada lo que dice retraso(). l y r: el sonido del teclado, que sale hablando
    void pasar (const float* v, float* l, float* r, int n, const Ajuste& a)
    {
        for (int i = 0; i < n; ++i) { const auto k = (size_t) w; voz[k] = v[i]; ti[k] = l[i]; td[k] = r[i]; l[i] = si[k]; r[i] = sd[k]; si[k] = sd[k] = 0; w = (w + 1) & (N - 1); if (++cuenta >= H) { cuenta = 0; trama (a); } }
    }
    void adelantar (float v, int i) { voz[(size_t) ((w + i) & (N - 1))] = v; } // al empezar o saltar: la voz que ya tendria que estar dentro
private:
    static double erb (double f) { return 24.7 * (1 + 0.00437 * f); }
    void medidas (const Ajuste& a)
    {
        if (a.bandas != bandas || std::abs (a.graveHz - graveDe) > 0.04f * graveDe || std::abs (a.vozHz - vozDe) > 0.06f * vozDe)
        {
            bandas = a.bandas; graveDe = a.graveHz; vozDe = a.vozHz; const double porHz = N / fs, minimo = juce::jmax (180.0, 0.9 * juce::jmin (250.f, a.vozHz)) * juce::jmax (1.0, 22.0 / bandas), oido = 38.0 / bandas, base = juce::jmax (420.0, 1.2 * juce::jmin (900.f, a.graveHz));
            for (int k = 0; k <= M; ++k) { const double b = erb (k * fs / N); ax[(size_t) k] = (float) (juce::jmax (minimo, b * oido) * porHz); ax2[(size_t) k] = ax[(size_t) k] * 0.5f; ac[(size_t) k] = (float) (juce::jmax (base, 2 * b) * porHz); }
        }
        if (a.tubo != tuboDe) { tuboDe = a.tubo; for (int k = 0; k <= M; ++k) { const double f = juce::jmax (1.0, k * fs / N); auto pico = [f] (double en, double q) { const double x = q * (f / en - en / f); return 1.0 / (1.0 + x * x); }; tu[(size_t) k] = (float) (1 + a.tubo * (1.1 * pico (650, 2) + 1.6 * pico (1900, 2.2) + 1.1 * pico (3100, 2.6) - 0.35)); } }
    }
    void suavizar (const std::vector<float>& p, const std::vector<float>& ancho, std::vector<float>& o)
    {
        for (int k = 0; k <= M; ++k) cum[(size_t) k + 1] = cum[(size_t) k] + p[(size_t) k]; auto hasta = [this] (double q) { const int i = (int) q; return i >= M + 1 ? cum[(size_t) M + 1] : cum[(size_t) i] + (q - i) * (cum[(size_t) i + 1] - cum[(size_t) i]); };
        for (int k = 0; k <= M; ++k) { const double h = ancho[(size_t) k] * 0.5, a = juce::jmax (0.0, k - h), b = juce::jmin (M + 1.0, k + h + 1); o[(size_t) k] = (float) (juce::jmax (0.0, hasta (b) - hasta (a)) / (b - a)); }
    }
    void trama (const Ajuste& a)
    {
        medidas (a); for (int i = 0; i < N; ++i) { const auto k = (size_t) ((w + i) & (N - 1)), j = (size_t) i; const float q = ventana[j]; semilla = semilla * 1664525u + 1013904223u; vr[j] = voz[k] * q; vi[j] = ((float) (semilla >> 8) / 8388608.f - 1.f) * q; cr[j] = ti[k] * q; ci[j] = td[k] * q; }
        fft.hacer (vr.data(), vi.data(), false); fft.hacer (cr.data(), ci.data(), false); double fuerte = 0, agudo = 0, grave = 0; const double hz = fs / N;
        for (int k = 0; k <= M; ++k) { const auto x = (size_t) k, y = (size_t) ((N - k) & (N - 1)); const float r = 0.5f * (vr[x] + vr[y]), i = 0.5f * (vi[x] - vi[y]); P[x] = r * r + i * i; C[x] = 0.25f * (cr[x] * cr[x] + ci[x] * ci[x] + cr[y] * cr[y] + ci[y] * ci[y]); fuerte += C[x]; const double f = k * hz; if (f > 3000) agudo += P[x]; else if (f > 90 && f < 1200) grave += P[x]; }
        const float suena = (float) juce::jmin (1.0, 25.0 * std::sqrt (4 * fuerte) / N); suavizar (C, ac, ec); double nivel = 0; for (float v : ec) nivel += v; const bool golpe = nivel > nivelEs * 4; const float lento = (float) (1 - std::exp (-H / fs / 0.05)); for (size_t k = 0; k <= (size_t) M; ++k) es[k] += (golpe ? 1.f : lento) * (ec[k] - es[k]); nivelEs = golpe ? nivel : nivelEs + lento * (nivel - nivelEs);
        if (! a.congela)
        {
            soplo = (float) juce::jlimit (0.0, 1.0, (agudo / (agudo + grave + 1e-9) - 0.35) / 0.35); suavizar (P, ax, e1); suavizar (e1, ax2, ex); const float cae = (float) (1 - std::exp (-H / fs / juce::jmax (0.003f, a.soltar))), sube = a.atacar <= 0.003f ? 1.f : (float) (1 - std::exp (-H / fs / a.atacar));
            for (int k = 0; k <= M; ++k) { const double q = k / (double) a.formante; const int i = (int) q; const float f = (float) (q - i), e = i >= M ? 0.f : std::sqrt (ex[(size_t) i] + f * (ex[(size_t) i + 1] - ex[(size_t) i])); an[(size_t) k] += (e > an[(size_t) k] ? sube : cae) * (e - an[(size_t) k]); }
        }
        const float ss = a.congela ? 0.f : soplo; if (a.realce > 0.001f) { for (size_t k = 0; k <= (size_t) M; ++k) ex[k] = an[k] * an[k]; suavizar (ex, ag, eg); } const float dePlano = (1.f - a.plano) * 0.02f * (float) N + 1e-5f, norma = 1.f / std::sqrt ((float) N * 0.5f / 3.f);
        for (int k = 0; k <= M; ++k)
        {
            const auto x = (size_t) k, y = (size_t) ((N - k) & (N - 1)); if (k == 0 || k == M) { yr[x] = yi[x] = 0; continue; } float g = an[x]; if (a.realce > 0.001f) g *= juce::jlimit (0.2f, 2.2f, std::pow ((g * g + 1e-12f) / (eg[x] + 1e-12f), a.realce * 0.5f)); const double f = k * hz; if (f < 80) g *= (float) (f * f / 6400);
            const float mz = juce::jlimit (0.f, 1.f, (ss * (0.4f + 1.6f * alto[x]) + 0.12f * alto[x]) * a.aire * 1.3f), raiz = std::sqrt (mz), gc = g / std::sqrt (es[x] * a.plano + dePlano) * std::sqrt (1.f - mz) * tu[x], gr = g * norma * (1.f - a.letra) * raiz * tu[x], lz = a.letra * raiz * suena;
            const float V1 = 0.5f * (vr[x] + vr[y]), V2 = 0.5f * (vi[x] - vi[y]), q1 = 0.5f * (vi[x] + vi[y]), q2 = 0.5f * (vr[y] - vr[x]), s1 = q1 * gr * suena + V1 * lz, s2 = q2 * gr * suena + V2 * lz, pan = lado[x] * a.ancho * 0.6f, pi = 1.f - pan, pd = 1.f + pan, gi = gc * suena;
            const float Lr = (0.5f * (cr[x] + cr[y]) * gi + s1) * pi, Li = (0.5f * (ci[x] - ci[y]) * gi + s2) * pi, Rr = (0.5f * (ci[x] + ci[y]) * gi + s1) * pd, Ri = (0.5f * (cr[y] - cr[x]) * gi + s2) * pd; yr[x] = Lr - Ri; yi[x] = Li + Rr; yr[y] = Lr + Ri; yi[y] = Rr - Li;
        }
        fft.hacer (yr.data(), yi.data(), true); for (int i = 0; i < N; ++i) { const auto k = (size_t) ((w + i) & (N - 1)); const float q = 0.5f * ventana[(size_t) i]; si[k] += yr[(size_t) i] * q; sd[k] += yi[(size_t) i] * q; }
    }
    Fft fft; double fs = 48000, nivelEs = 0; int N = 1024, H = 256, M = 512, w = 0, cuenta = 0; float bandas = -1, tuboDe = -1, graveDe = 0, vozDe = 0, soplo = 0; std::uint32_t semilla = 9; std::vector<double> cum;
    std::vector<float> ventana, voz, ti, td, si, sd, vr, vi, cr, ci, yr, yi, P, C, e1, ex, ec, es, eg, an, lado, ax, ax2, ac, ag, tu, alto;
};
}
