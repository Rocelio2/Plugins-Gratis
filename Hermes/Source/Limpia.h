#pragma once
#include "Espectro.h"

// Limpiador de ruido de fondo. Mide el ruido en los huecos, decide en cada zona si lo que suena es voz o no, y baja solo lo que no lo es.
// Metodo: estimador de Ephraim y Malah con la probabilidad de voz de Cohen (OM-LSA). "Cuidar agudos" devuelve a cada zona alta la fuerza que tenia la voz.
namespace hermes
{
inline int marcoPara (double fs, int base) { return fs > 100000 ? base * 4 : fs > 50000 ? base * 2 : base; }

class Rebaja // Cuanto se deja pasar de cada frecuencia
{
public:
    void preparar (int n, double s)
    {
        N = n; M = n / 2; H = n / 4; fs = s; const auto z = (size_t) M + 1; for (auto* v : { &xi, &ga, &antes, &ze, &pr }) v->assign (z, 0.f); cum.assign (z + 1, 0.0); zonas.clear();
        for (double f = 60; f < fs / 2;) { zonas.push_back ({ juce::jmin (M, (int) std::lround (f * N / fs)), 0, 1.f }); f += 24.7 * (1 + 0.00437 * f) * 1.3; } for (size_t i = 0; i < zonas.size(); ++i) zonas[i].hasta = i + 1 < zonas.size() ? juce::jmax (zonas[i].de + 1, zonas[i + 1].de) : M + 1;
    }
    void reiniciar() { std::fill (antes.begin(), antes.end(), 0.f); std::fill (ze.begin(), ze.end(), 0.f); for (auto& z : zonas) z.recupera = 1; }
    // p: lo que suena. r: el ruido. s y agudos: de 0 a 1. G: cuanto pasa
    void calcular (const float* p, const float* r, float s, float agudos, float* G)
    {
        const float mas = 0.75f + 0.7f * s, suelo = std::pow (10.f, -(8.f + 24.f * s) / 20.f), suelo2 = suelo * suelo, logSuelo = std::log (suelo), ad = (float) std::exp (-H / fs / 0.15); double total = 0;
        for (int k = 0; k <= M; ++k)
        {
            const auto i = (size_t) k; const float n = r[k] * mas + 1e-12f, g = juce::jmin (p[k] / n, 1.0e4f), ml = juce::jmax (0.f, g - 1.f); float x = juce::jmax (suelo2, ad * antes[i] / n + (1.f - ad) * ml); const float w = x / (1.f + x); x = juce::jmax (x, juce::jmin (w * w * g, ml));
            ze[i] = 0.7f * ze[i] + 0.3f * x; ga[i] = g; xi[i] = x; cum[i + 1] = cum[i] + ze[i]; if (k >= 2 && k < M * 0.8) total += ze[i];
        }
        total /= M * 0.8; auto nivel = [] (double v, double a, double b) { return v <= a ? 0.0 : v >= b ? 1.0 : std::log (v / a) / std::log (b / a); }; auto media = [this] (int k, int h) { const int a = juce::jmax (0, k - h), b = juce::jmin (M, k + h); return (cum[(size_t) b + 1] - cum[(size_t) a]) / (b - a + 1); }; const double pf = nivel (total, 0.04, 0.25);
        for (int k = 0; k <= M; ++k)
        {
            const auto i = (size_t) k; const double pl = nivel (media (k, 1), 0.1, 0.6), pg = nivel (media (k, juce::jmax (6, (int) std::lround (k * 0.08))), 0.1, 0.5); const float q = (float) juce::jmin (0.95, 1.0 - juce::jmax (pl * pg, pg * 0.8) * juce::jmin (1.0, pf + pg * 0.5)), x = xi[i], w = x / (1.f + x), v = ga[i] * w;
            const float pp = 1.f / (1.f + q / (1.f - q) * (1.f + x) * std::exp (-juce::jmin (v, 50.f))), gl = juce::jmin (1.f, w * std::exp (0.5f * juce::jmin (e1 (juce::jmax (v, 1e-6f)), 20.f))); antes[i] = gl * gl * p[k]; pr[i] = pp; G[k] = std::exp (pp * std::log (juce::jmax (gl, 1e-4f)) + (1.f - pp) * logSuelo);
        }
        if (agudos > 0) for (auto& z : zonas)
        {
            const double peso = agudos * juce::jlimit (0.0, 1.0, (z.de * fs / N - 1500) / 2500); if (peso <= 0 || z.hasta <= z.de) continue; double e = 0, n = 0, q = 0; for (int k = z.de; k < z.hasta; ++k) { e += p[k]; n += r[k]; q += (double) G[k] * G[k] * p[k]; }
            const double debe = juce::jmax (0.0, e - n * (1 + 0.35 * s)), seguro = juce::jlimit (0.0, 1.0, (e / (n + 1e-12) - 1.35) / 1.2); const float g = (float) (1 + (juce::jlimit (1.0, 4.0, std::sqrt (debe / (q + 1e-12))) - 1) * peso * seguro); z.recupera += (g > z.recupera ? 0.7f : 0.35f) * (g - z.recupera); if (z.recupera > 1.001f) for (int k = z.de; k < z.hasta; ++k) G[k] = juce::jmin (1.f, G[k] * z.recupera);
        }
        // Donde no hay voz, cada frecuencia se parece a sus vecinas: sin esto quedan pajaritos
        for (int k = 0; k <= M; ++k) cum[(size_t) k + 1] = cum[(size_t) k] + std::log (juce::jmax (G[k], 1e-6f)); for (int k = 0; k <= M; ++k) if (const int h = (int) std::lround (2 * (1.f - pr[(size_t) k]) * (4 + k * 0.03f)); h > 0) G[k] = (float) std::exp (media (k, h));
    }
private:
    static float e1 (float x) { if (x < 1) { float s = -0.5772157f - std::log (x), t = 1; for (int k = 1; k < 10; ++k) { t *= -x / (float) k; s -= t / (float) k; } return s; } return std::exp (-x) / x * ((x * x + 2.334733f * x + 0.250621f) / (x * x + 3.330657f * x + 1.681534f)); }
    struct Zona { int de = 0, hasta = 0; float recupera = 1; }; int N = 1024, M = 512, H = 256; double fs = 48000; std::vector<float> xi, ga, antes, ze, pr; std::vector<double> cum; std::vector<Zona> zonas;
};

class Marco // Un trozo de sonido estereo pasado a frecuencias y de vuelta
{
public:
    void preparar (int n) { N = n; fft.preparar (n); const auto z = (size_t) n; ventana.resize (z); for (int i = 0; i < n; ++i) ventana[(size_t) i] = (float) std::sqrt (0.5 - 0.5 * std::cos (2 * kPi * i / n)); re.assign (z, 0.f); im.assign (z, 0.f); p.assign (z / 2 + 1, 0.f); G.assign (z / 2 + 1, 1.f); }
    void aFrecuencias() { for (int i = 0; i < N; ++i) { re[(size_t) i] *= ventana[(size_t) i]; im[(size_t) i] *= ventana[(size_t) i]; } fft.hacer (re.data(), im.data(), false); for (int k = 0; k <= N / 2; ++k) { const auto a = (size_t) k, b = (size_t) ((N - k) & (N - 1)); p[a] = 0.25f * (re[a] * re[a] + im[a] * im[a] + re[b] * re[b] + im[b] * im[b]); } }
    void deVuelta() { for (int k = 0; k <= N / 2; ++k) { const auto a = (size_t) k, b = (size_t) ((N - k) & (N - 1)); re[a] *= G[a]; im[a] *= G[a]; if (a != b) { re[b] *= G[a]; im[b] *= G[a]; } } fft.hacer (re.data(), im.data(), true); for (int i = 0; i < N; ++i) { re[(size_t) i] *= 0.5f * ventana[(size_t) i]; im[(size_t) i] *= 0.5f * ventana[(size_t) i]; } }
    int N = 0; std::vector<float> ventana, re, im, p, G;
private: Fft fft;
};

// El ruido de una grabacion entera, medido en todo el audio: puede ir cambiando
struct Perfil
{
    int N = 0, H = 0, B = 1; juce::int64 tramas = 0; std::vector<std::vector<float>> ruido;
    static void leer (const Cinta& c, Marco& m, juce::int64 t, int H) { const auto de = t * H - m.N + H; for (int i = 0; i < m.N; ++i) { m.re[(size_t) i] = c.en (0, de + i); m.im[(size_t) i] = c.en (1, de + i); } m.aFrecuencias(); }
    bool medir (const Cinta& c, double fs, const std::function<bool()>& sigue)
    {
        enum { kLejos = 15 }; N = marcoPara (fs, 2048); H = N / 4; const int M = N / 2; B = juce::jmax (1, (int) std::lround (0.2 * fs / H)); tramas = (c.escritas + N + H - 1) / H + 1; const int nb = (int) ((tramas + B - 1) / B); const auto z = (size_t) M + 1; const float al = (float) std::exp (-H / fs / 0.06); Marco m; m.preparar (N);
        std::vector<std::vector<float>> minimos ((size_t) nb, std::vector<float> (z, 1e30f)), suma ((size_t) nb, std::vector<float> (z, 0.f)), cuenta ((size_t) nb, std::vector<float> (z, 0.f)); std::vector<float> S (z), base (z);
        for (int vuelta = 0; vuelta < 2; ++vuelta) for (juce::int64 t = 0; t < tramas; ++t)
        {
            if ((t & 63) == 0 && ! sigue()) return false; leer (c, m, t, H); for (size_t k = 0; k < z; ++k) S[k] = t < 5 ? m.p[k] : al * S[k] + (1.f - al) * m.p[k]; const int b = (int) (t / B); const bool vale = t >= 6 && t < tramas - 6;
            if (vuelta == 0) { if (vale) for (size_t k = 0; k < z; ++k) if (S[k] > 1e-9f) minimos[(size_t) b][k] = juce::jmin (minimos[(size_t) b][k], S[k]); continue; }
            if (t % B == 0) aproximar (minimos, b, nb, kLejos, base); if (vale) for (int k = 0; k <= M; ++k) { float q = 0, r = 0; for (int j = juce::jmax (0, k - 2); j <= juce::jmin (M, k + 2); ++j) { q += S[(size_t) j]; r += base[(size_t) j]; } if (q < r * 2.3f && S[(size_t) k] > 1e-9f) { suma[(size_t) b][(size_t) k] += m.p[(size_t) k]; cuenta[(size_t) b][(size_t) k] += 1; } }
        }
        ruido.assign ((size_t) nb, std::vector<float> (z)); for (int b = 0; b < nb; ++b) { if (! sigue()) return false; aproximar (minimos, b, nb, kLejos, base); for (size_t k = 0; k < z; ++k) { float q = base[k] * 4, n = 4; for (int d = juce::jmax (0, b - kLejos); d <= juce::jmin (nb - 1, b + kLejos); ++d) { q += suma[(size_t) d][k]; n += cuenta[(size_t) d][k]; } ruido[(size_t) b][k] = 1.12f * q / n; } }
        return true;
    }
    void en (juce::int64 t, std::vector<float>& r) const { const int nb = (int) ruido.size(); const double b = juce::jlimit (0.0, nb - 1.0, (t - B * 0.5) / B); const auto i = (size_t) b, j = juce::jmin ((size_t) nb - 1, i + 1); const float f = (float) (b - (double) i); for (size_t k = 0; k < r.size(); ++k) r[k] = ruido[i][k] * (1.f - f) + ruido[j][k] * f; }
private:
    static void aproximar (const std::vector<std::vector<float>>& m, int b, int nb, int lejos, std::vector<float>& o) { std::fill (o.begin(), o.end(), 1e30f); for (int d = juce::jmax (0, b - lejos); d <= juce::jmin (nb - 1, b + lejos); ++d) for (size_t k = 0; k < o.size(); ++k) o[k] = juce::jmin (o[k], m[(size_t) d][k]); for (auto& v : o) v = v > 1e29f ? 1e-9f : v * 2.2f; }
};

inline bool limpiar (const Cinta& c, const Perfil& q, double fs, float s, float agudos, juce::AudioBuffer<float>& o, const std::function<bool()>& sigue)
{
    const int n = (int) c.escritas; o.setSize (2, n); o.clear(); Marco m; m.preparar (q.N); Rebaja g; g.preparar (q.N, fs); g.reiniciar(); std::vector<float> r ((size_t) q.N / 2 + 1); float* w[2] { o.getWritePointer (0), o.getWritePointer (1) };
    for (juce::int64 t = 0; t < q.tramas; ++t) { if ((t & 63) == 0 && ! sigue()) return false; Perfil::leer (c, m, t, q.H); q.en (t, r); g.calcular (m.p.data(), r.data(), s, agudos, m.G.data()); m.deVuelta(); const auto de = t * q.H - q.N + q.H; for (int i = juce::jmax (0, (int) -de); i < q.N && de + i < n; ++i) { w[0][de + i] += m.re[(size_t) i]; w[1][de + i] += m.im[(size_t) i]; } } return true;
}

// El mismo, para lo que entra por el microfono: aprende el ruido sobre la marcha
class LimpiaVivo
{
public:
    void preparar (double s) { fs = s; N = marcoPara (s, 1024); H = N / 4; m.preparar (N); g.preparar (N, s); const auto z = (size_t) N; for (auto& c : entra) c.assign (z, 0.f); for (auto& c : sale) c.assign (z, 0.f); const auto k = z / 2 + 1; S.assign (k, 0.f); ru.assign (k, 0.f); ya.assign (k, 1e30f); for (auto& c : cola) c.assign (k, 1e30f); B = juce::jmax (1, (int) std::lround (0.2 * s / H)); reiniciar(); }
    void reiniciar() { g.reiniciar(); for (auto& c : entra) std::fill (c.begin(), c.end(), 0.f); for (auto& c : sale) std::fill (c.begin(), c.end(), 0.f); std::fill (S.begin(), S.end(), 0.f); std::fill (ru.begin(), ru.end(), 0.f); std::fill (ya.begin(), ya.end(), 1e30f); for (auto& c : cola) std::fill (c.begin(), c.end(), 1e30f); w = cuenta = enBloque = turno = 0; t = 0; }
    int retraso() const { return N; }
    // a y b: cuanto se oye de lo limpio y de lo que entro
    void pasar (float* l, float* r, int n, float s, float agudos, float a, float b)
    {
        for (int i = 0; i < n; ++i)
        {
            const auto k = (size_t) w; const float dl = entra[0][k], dr = entra[1][k]; entra[0][k] = l[i]; entra[1][k] = r[i]; l[i] = a * sale[0][k] + b * dl; r[i] = a * sale[1][k] + b * dr; sale[0][k] = sale[1][k] = 0; w = (w + 1) & (N - 1);
            if (++cuenta >= H) { cuenta = 0; trama (s, agudos); }
        }
    }
private:
    void trama (float s, float agudos)
    {
        for (int i = 0; i < N; ++i) { const auto k = (size_t) ((w + i) & (N - 1)); m.re[(size_t) i] = entra[0][k]; m.im[(size_t) i] = entra[1][k]; } m.aFrecuencias(); const int M = N / 2; const float al = (float) std::exp (-H / fs / 0.06), an = (float) std::exp (-H / fs / 0.35), sesgo = 1.15f + 1.05f * (float) juce::jmin (1.0, (double) t * H / fs / 2); auto& act = cola[(size_t) turno];
        for (size_t k = 0; k <= (size_t) M; ++k) { S[k] = t < 5 ? juce::jmax (S[k], m.p[k]) : al * S[k] + (1.f - al) * m.p[k]; if (t >= 6 && S[k] > 1e-9f) act[k] = juce::jmin (act[k], S[k]); }
        if (++enBloque >= B) { enBloque = 0; std::fill (ya.begin(), ya.end(), 1e30f); for (auto& c : cola) for (size_t k = 0; k <= (size_t) M; ++k) ya[k] = juce::jmin (ya[k], c[k]); turno = (turno + 1) % kCola; std::fill (cola[(size_t) turno].begin(), cola[(size_t) turno].end(), 1e30f); } auto& hoy = cola[(size_t) turno];
        for (int k = 0; k <= M; ++k) { const auto i = (size_t) k; const float menos = juce::jmin (ya[i], hoy[i]); if (menos > 1e29f) continue; const float rg = menos * sesgo; float q = 0, r = 0; for (int j = juce::jmax (0, k - 2); j <= juce::jmin (M, k + 2); ++j) { q += S[(size_t) j]; r += juce::jmin (ya[(size_t) j], hoy[(size_t) j]) * sesgo; } if (ru[i] == 0) ru[i] = rg; if (q < r * 1.9f) ru[i] = an * ru[i] + (1.f - an) * m.p[i]; ru[i] = juce::jlimit (rg * 0.8f, rg * 1.5f, ru[i]); }
        ++t; g.calcular (m.p.data(), ru.data(), s, agudos, m.G.data()); m.deVuelta(); for (int i = 0; i < N; ++i) { const auto k = (size_t) ((w + i) & (N - 1)); sale[0][k] += m.re[(size_t) i]; sale[1][k] += m.im[(size_t) i]; }
    }
    enum { kCola = 11 }; double fs = 48000; int N = 1024, H = 256, B = 38, w = 0, cuenta = 0, enBloque = 0, turno = 0; juce::int64 t = 0; Marco m; Rebaja g; std::array<std::vector<float>, 2> entra, sale; std::vector<float> S, ru, ya; std::array<std::vector<float>, kCola> cola;
};

// Lo que lee cada cabeza: la grabacion, la limpia o una mezcla de las dos
struct Fuente
{
    const Cinta* c = nullptr; const Cinta* otra = nullptr; float a = 1, b = 0; juce::int64 escritas = 0;
    void poner (const Cinta& x) { c = &x; otra = nullptr; escritas = x.escritas; }
    void poner (const Cinta& limpia, const Cinta& sucia, float cuantoLimpia, float cuantoSucia) { c = &limpia; otra = cuantoSucia == 0 ? nullptr : &sucia; a = cuantoLimpia; b = cuantoSucia; if (cuantoLimpia == 1 && otra == nullptr) a = 1; escritas = limpia.escritas; }
    float leer (int canal, double p) const { const float x = c->leer (canal, p); return otra == nullptr ? x : a * x + b * otra->leer (canal, p); }
    float mono (double p) const { return 0.5f * (leer (0, p) + leer (1, p)); }
    const Marca* cercana (double p) const { return c->cercana (p); }
};
}
