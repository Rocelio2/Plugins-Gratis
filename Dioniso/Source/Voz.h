#pragma once
#include "../../Comun/Aspecto.h"
#include <array>
#include <atomic>
#include <cmath>
#include <emmintrin.h>
#include <memory>

// Como suena un trozo: se lee tal cual cuando no hay nada que cambiar, y con un vocoder de fase cuando hay que
// alargarlo sin mover el tono, o mover el tono sin mover la voz. Los dos caminos encajan sin salto
namespace dioniso
{
using juce::String; using ::tx; namespace col = hefesto::col;
constexpr int kMaxTrozos = 64, kNotaTrozo = 36, kNotaMelodia = 60, kVoces = 16, kMargen = 48;
constexpr double kPi = juce::MathConstants<double>::pi;

struct Muestra // no cambia una vez hecha
{
    std::vector<float> x[2]; int n = 0; double sr = 48000, bpm = 120; String nombre; // x lleva kMargen ceros a cada lado
    struct Golpe { double en; float fuerza; }; std::vector<Golpe> golpes; std::vector<float> dibujo; mutable juce::MemoryBlock guardada;
    double segundos() const { return n / sr; }
    void poner (const juce::AudioBuffer<float>& b, double s) { n = b.getNumSamples(); sr = s; for (int c = 0; c < 2; ++c) { x[c].assign ((size_t) (n + 2 * kMargen), 0.f); std::copy_n (b.getReadPointer (juce::jmin (c, b.getNumChannels() - 1)), n, x[c].data() + kMargen); } }
    const float* canal (int c) const { return x[c].data() + kMargen; }
};
using MuestraPtr = std::shared_ptr<const Muestra>;

struct Trozo { double ini = 0, fin = 0; float tono = 0, formante = 0, largo = 100, vol = 0, pan = 0; bool reves = false; int nota = -1, tecla = 0; };
enum Modo { mGolpe, mMantener, mAlargar, mContinuar, kModos };

// Transformada rapida de Fourier, compleja, de cuatro en cuatro
class Fft
{
public:
    void preparar (int tam) { if (n == tam) return; n = tam; cr.resize ((size_t) n); ci.resize ((size_t) n); wr.resize ((size_t) n); wi.resize ((size_t) n); for (int i = 0; i < n; ++i) { const double a = -2 * kPi * i / n; wr[(size_t) i] = (float) std::cos (a); wi[(size_t) i] = (float) std::sin (a); } }
    void directa (float* re, float* im) { hacer (re, im); }
    void inversa (float* re, float* im) { hacer (im, re); } // sin dividir por n
    int n = 0;
private:
    void hacer (float* re, float* im)
    {
        float *xr = re, *xi = im, *yr = cr.data(), *yi = ci.data(); int m = n, s = 1;
        while (m >= 4)
        {
            const int q = m / 4;
            for (int p = 0; p < q; ++p)
            {
                const float ar = wr[(size_t) (p * s)], ai = wi[(size_t) (p * s)], br = wr[(size_t) (2 * p * s)], bi = wi[(size_t) (2 * p * s)], dr = wr[(size_t) (3 * p * s)], di = wi[(size_t) (3 * p * s)];
                const float *r0 = xr + s * p, *i0 = xi + s * p, *r1 = r0 + s * q, *i1 = i0 + s * q, *r2 = r1 + s * q, *i2 = i1 + s * q, *r3 = r2 + s * q, *i3 = i2 + s * q; float *o = yr + 4 * s * p, *u = yi + 4 * s * p;
                auto uno = [&] (int k) { const float sr0 = r0[k] + r2[k], si0 = i0[k] + i2[k], sr1 = r0[k] - r2[k], si1 = i0[k] - i2[k], sr2 = r1[k] + r3[k], si2 = i1[k] + i3[k], sr3 = r1[k] - r3[k], si3 = i1[k] - i3[k]; const float a1 = sr1 + si3, b1 = si1 - sr3, a2 = sr0 - sr2, b2 = si0 - si2, a3 = sr1 - si3, b3 = si1 + sr3; o[k] = sr0 + sr2; u[k] = si0 + si2; o[k + s] = a1 * ar - b1 * ai; u[k + s] = a1 * ai + b1 * ar; o[k + 2 * s] = a2 * br - b2 * bi; u[k + 2 * s] = a2 * bi + b2 * br; o[k + 3 * s] = a3 * dr - b3 * di; u[k + 3 * s] = a3 * di + b3 * dr; };
                int k = 0;
                for (; k + 4 <= s; k += 4)
                {
                    using V = __m128; const V R0 = _mm_loadu_ps (r0 + k), R1 = _mm_loadu_ps (r1 + k), R2 = _mm_loadu_ps (r2 + k), R3 = _mm_loadu_ps (r3 + k), I0 = _mm_loadu_ps (i0 + k), I1 = _mm_loadu_ps (i1 + k), I2 = _mm_loadu_ps (i2 + k), I3 = _mm_loadu_ps (i3 + k);
                    const V a = _mm_add_ps (R0, R2), b = _mm_add_ps (I0, I2), c = _mm_sub_ps (R0, R2), d = _mm_sub_ps (I0, I2), e = _mm_add_ps (R1, R3), f = _mm_add_ps (I1, I3), g = _mm_sub_ps (R1, R3), h = _mm_sub_ps (I1, I3);
                    _mm_storeu_ps (o + k, _mm_add_ps (a, e)); _mm_storeu_ps (u + k, _mm_add_ps (b, f));
                    auto giro = [&] (V x, V y, float wx, float wy, int en) { const V p1 = _mm_set1_ps (wx), p2 = _mm_set1_ps (wy); _mm_storeu_ps (o + k + en, _mm_sub_ps (_mm_mul_ps (x, p1), _mm_mul_ps (y, p2))); _mm_storeu_ps (u + k + en, _mm_add_ps (_mm_mul_ps (x, p2), _mm_mul_ps (y, p1))); };
                    giro (_mm_add_ps (c, h), _mm_sub_ps (d, g), ar, ai, s); giro (_mm_sub_ps (a, e), _mm_sub_ps (b, f), br, bi, 2 * s); giro (_mm_sub_ps (c, h), _mm_add_ps (d, g), dr, di, 3 * s);
                }
                for (; k < s; ++k) uno (k);
            }
            std::swap (xr, yr); std::swap (xi, yi); m /= 4; s *= 4;
        }
        if (m == 2) { for (int k = 0; k < s; ++k) { const float a = xr[k], b = xi[k], c = xr[k + s], d = xi[k + s]; yr[k] = a + c; yi[k] = b + d; yr[k + s] = a - c; yi[k + s] = b - d; } std::swap (xr, yr); std::swap (xi, yi); }
        if (xr != re) { std::copy_n (xr, n, re); std::copy_n (xi, n, im); }
    }
    std::vector<float> cr, ci, wr, wi;
};

// Leer entre muestras con un filtro largo: al subir el tono no se cuelan agudos falsos
struct Lector
{
    static constexpr int kTaps = 32, kFases = 256, kTablas = 9; std::vector<float> h;
    Lector() : h ((size_t) (kTablas * (kFases + 1) * kTaps))
    {
        for (int t = 0; t < kTablas; ++t) { const double corte = 0.97 * std::pow (2.0, -t / 4.0); for (int f = 0; f <= kFases; ++f) { double suma = 0; float* q = fila (t, f); for (int k = 0; k < kTaps; ++k) { const double x = k - (kTaps / 2 - 1) - (double) f / kFases, w = x / (kTaps / 2), p = kPi * x * corte, v = std::abs (w) >= 1 ? 0 : (std::abs (p) < 1e-9 ? 1.0 : std::sin (p) / p) * (0.42 + 0.5 * std::cos (kPi * w) + 0.08 * std::cos (2 * kPi * w)); q[k] = (float) v; suma += v; } for (int k = 0; k < kTaps; ++k) q[k] /= (float) suma; } }
    }
    float* fila (int t, int f) { return h.data() + ((size_t) (t * (kFases + 1) + f)) * kTaps; } const float* fila (int t, int f) const { return h.data() + ((size_t) (t * (kFases + 1) + f)) * kTaps; }
    static const Lector& uno() { static const Lector l; return l; }

    // u: donde empieza, en muestras del trozo; paso: cuanto avanza por cada muestra de salida. Al reves se lee como en un espejo
    void leer (const Muestra& m, double u, double paso, int n, double tope, double espejo, bool reves, float* L, float* R) const
    {
        const float *a = m.canal (0), *b = m.canal (1); const double fin = m.n + 8;
        if (! reves && std::abs (paso - 1) < 1e-9 && std::abs (u - std::round (u)) < 1e-6) { const auto d = (juce::int64) std::llround (u); const auto t = (juce::int64) std::ceil (tope - 1e-6); for (int i = 0; i < n; ++i) { const auto k = d + i; const bool si = k >= t && k >= 0 && k < m.n; L[i] = si ? a[k] : 0.f; R[i] = si ? b[k] : 0.f; } return; }
        if (reves && std::abs (paso - 1) < 1e-9 && std::abs (espejo - u - std::round (espejo - u)) < 1e-6) { const auto d = (juce::int64) std::llround (espejo - u); const auto t = (juce::int64) std::floor (espejo - tope + 1e-6); for (int i = 0; i < n; ++i) { const auto k = d - i; const bool si = k <= t && k >= 0 && k < m.n; L[i] = si ? a[k] : 0.f; R[i] = si ? b[k] : 0.f; } return; }
        const int tabla = juce::jlimit (0, kTablas - 1, (int) std::ceil (4 * std::log2 (juce::jmax (1.0, paso)) - 0.02)); if (reves) paso = -paso; double p = reves ? espejo - u : u; const double limite = reves ? espejo - tope : tope;
        for (int i = 0; i < n; ++i, p += paso)
        {
            if (p < -8 || p >= fin || (reves ? p > limite : p < limite)) { L[i] = R[i] = 0.f; continue; } const double s = std::floor (p); const int k = (int) s; const double f = (p - s) * kFases; const int j = juce::jmin (kFases - 1, (int) f); const __m128 g = _mm_set1_ps ((float) (f - j)); const float *h0 = fila (tabla, j), *h1 = h0 + kTaps, *x = a + k - (kTaps / 2 - 1), *y = b + k - (kTaps / 2 - 1); __m128 sa = _mm_setzero_ps(), sb = sa;
            for (int q = 0; q < kTaps; q += 4) { const __m128 c0 = _mm_loadu_ps (h0 + q), c = _mm_add_ps (c0, _mm_mul_ps (g, _mm_sub_ps (_mm_loadu_ps (h1 + q), c0))); sa = _mm_add_ps (sa, _mm_mul_ps (c, _mm_loadu_ps (x + q))); sb = _mm_add_ps (sb, _mm_mul_ps (c, _mm_loadu_ps (y + q))); }
            alignas (16) float v[4], w[4]; _mm_store_ps (v, sa); _mm_store_ps (w, sb); L[i] = v[0] + v[1] + v[2] + v[3]; R[i] = w[0] + w[1] + w[2] + w[3];
        }
    }
};

struct Giro { double tono = 1, formante = 1, largo = 1; bool vinilo = false; }; // cuanto se cambia ahora mismo

struct Taller // memoria de trabajo, una para todas las voces
{
    Fft fft; int n = 0, h = 0; std::vector<float> ventana, zr, zi, pr, pi, lr, li, rr, ri, ql, qi, qr, qk, mag, env; double sr = 48000;
    void preparar (double s) { sr = s; n = s > 60000 ? 4096 : 2048; if (s > 120000) n = 8192; h = n / 4; fft.preparar (n); ventana.resize ((size_t) n); for (int i = 0; i < n; ++i) ventana[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * i / n)); for (auto* v : { &zr, &zi, &pr, &pi, &lr, &li, &rr, &ri, &ql, &qi, &qr, &qk, &mag, &env }) v->assign ((size_t) n + 4, 0.f); }
    // Dos canales viajan en una sola transformada: aqui se separan
    void separar (const std::vector<float>& zr_, const std::vector<float>& zi_, std::vector<float>& a, std::vector<float>& b, std::vector<float>& c, std::vector<float>& d) const { for (int k = 0; k <= n / 2; ++k) { const auto i = (size_t) k, j = (size_t) ((n - k) & (n - 1)); a[i] = 0.5f * (zr_[i] + zr_[j]); b[i] = 0.5f * (zi_[i] - zi_[j]); c[i] = 0.5f * (zi_[i] + zi_[j]); d[i] = 0.5f * (zr_[j] - zr_[i]); } }
};

class Voz
{
public:
    bool viva = false, abajo = false; int nota = -1, trozo = -1; juce::uint32 orden = 0; double donde = 0; // donde: por donde va, en el audio original

    void preparar (const Taller& t) { const auto n = (size_t) t.n; for (auto* v : { &yl, &yi, &yr, &yk }) v->assign (n / 2 + 1, 0.f); for (int c = 0; c < 2; ++c) { suma[c].assign (n, 0.f); sale[c].assign ((size_t) t.h, 0.f); } viva = false; m = nullptr; }
    void empezar (MuestraPtr x, const Trozo& t, double hasta, int modo_, int nota_, int cual, float vel, double tonoNota, float ataqueMs, double sr)
    {
        m = std::move (x); a = t.ini; b = hasta; reves = t.reves; espejo = a + b - 1; modo = modo_; nota = nota_; trozo = cual; propio = t; tonoMelodia = tonoNota; pos = a; viva = abajo = true; fase = false; gan = 0; sube = (float) (1.0 / juce::jmax (1.0, ataqueMs * 0.001 * sr)); baja = 0; const float g = juce::Decibels::decibelsToGain (t.vol) * vel; const float w = (t.pan * 0.01f + 1.f) * 0.7853982f; gl = g * juce::jmin (1.f, 1.41421356f * std::cos (w)); gr = g * juce::jmin (1.f, 1.41421356f * std::sin (w)); donde = reves ? espejo - pos : pos;
    }
    void soltar (float ms, double sr) { abajo = false; if (modo != mGolpe) callar (ms, sr); }
    void callar (float ms, double sr) { const float v = (float) (1.0 / juce::jmax (1.0, ms * 0.001 * sr)); baja = juce::jmax (baja, v); }
    void parar() { viva = false; m = nullptr; }

    void sumar (Taller& t, const Giro& todo, float* L, float* R, int n)
    {
        const double r = juce::jlimit (0.1, 8.0, todo.tono * std::pow (2.0, (propio.tono + tonoMelodia) / 12.0)), f = juce::jlimit (0.25, 4.0, todo.formante * std::pow (2.0, propio.formante / 12.0)), largo = juce::jlimit (0.1, 12.0, todo.largo * propio.largo * 0.01), q = m->sr / t.sr;
        paso = r * q; ritmo = todo.vinilo ? paso : q / largo; formante = todo.vinilo ? 1.0 : f / r; tonoYa = r; const bool cambia = std::abs (ritmo / paso - 1) > 1e-3 || std::abs (formante - 1) > 1e-3;
        while (n > 0 && viva)
        {
            if (! fase && (cambia || (modo == mAlargar && abajo && pos >= vuelta1()))) entrar (t);
            int k = juce::jmin (n, 256); float bl[256], br[256];
            if (! fase)
            {
                if (modo == mAlargar && abajo) k = juce::jlimit (1, k, (int) ((vuelta1() - pos) / paso) + 1); Lector::uno().leer (*m, pos, paso, k, a, espejo, reves, bl, br); aplicar (bl, br, L, R, k, pos, paso, t.sr); pos += paso * k;
            }
            else
            {
                if (leido >= t.h) otra (t); k = juce::jmin (k, t.h - leido); std::copy_n (sale[0].data() + leido, k, bl); std::copy_n (sale[1].data() + leido, k, br); const double va = (centro[1] - centro[0]) / t.h; aplicar (bl, br, L, R, k, centro[0] + va * leido, va, t.sr); leido += k;
            }
            L += k; R += k; n -= k;
        }
    }
private:
    double vuelta0() const { return a + (b - a) * 0.42; } double vuelta1() const { return a + (b - a) * 0.72; }
    void aplicar (const float* x, const float* y, float* L, float* R, int n, double desde, double va, double sr)
    {
        const double corta = 0.004 * sr * juce::jmax (1e-6, std::abs (va)); // el final del trozo se cierra en 4 ms
        for (int i = 0; i < n; ++i)
        {
            const double p = desde + va * i; if (p >= b - corta && baja < 1.f / (0.004f * (float) sr)) baja = 1.f / (0.004f * (float) sr);
            if (baja > 0) { gan -= baja; if (gan <= 0) { parar(); return; } } else if (gan < 1) gan = juce::jmin (1.f, gan + sube);
            L[i] += x[i] * gan * gl; R[i] += y[i] * gan * gr;
        }
        const double p = desde + va * n; donde = juce::jlimit (0.0, (double) m->n, reves ? espejo - p : p);
    }
    // Pasa al vocoder. Mientras los centros avanzan al paso natural reconstruye lo mismo que se oia, asi que el cambio no se nota
    void entrar (Taller& t)
    {
        fase = true; primera = true; leido = 0; for (auto& s : suma) std::fill (s.begin(), s.end(), 0.f); hechas = 0; lado = 1; const double ini = pos;
        for (int j = -1; j <= 2; ++j) { const double c = ini + j * t.h * paso; cuadro (t, c, (j - 2) * t.h); if (j == 0) centro[0] = c; if (j == 1) centro[1] = c; if (j == 2) centro[2] = c; } origen = ini; hechas = 2; emitir (t);
    }
    void otra (Taller& t)
    {
        double c = centro[2]; const double salto = t.h * ritmo; ++hechas; const double ideal = origen + hechas * salto; double va = salto;
        if (modo == mAlargar && abajo && (lado < 0 || c >= vuelta1())) { if (c >= vuelta1()) lado = -1; else if (c <= vuelta0()) lado = 1; va = lado * juce::jmin (salto, juce::jmax (1.0, (vuelta1() - vuelta0()) * 0.5)); origen = c + va - hechas * salto; }
        else
        {
            if (lado < 0) { lado = 1; origen = c + salto - hechas * salto; } const double natural = t.h * paso; // los golpes de dentro pasan a su paso natural, y la diferencia se reparte en lo que sigue
            if (std::abs (salto / natural - 1) > 1e-3) { va = juce::jlimit (salto * 0.4, salto * 2.5, salto + (ideal - c - salto) * 0.25); double antes = -1e18; for (auto& g : m->golpes) { const double o = reves ? espejo - g.en : g.en; if (o <= a + 1 || o >= b || g.fuerza < 0.15f || std::abs (o - antes) < 6 * t.h * juce::jmax (natural, salto) / t.h) continue; antes = o; if (c > o - 2 * natural && c < o + 2 * natural) { va = natural; break; } } }
        }
        c += va; for (auto& s : suma) { std::copy (s.begin() + t.h, s.end(), s.begin()); std::fill (s.end() - t.h, s.end(), 0.f); } cuadro (t, c, 0); centro[0] = centro[1]; centro[1] = centro[2]; centro[2] = c; emitir (t);
    }
    void emitir (Taller& t) { for (int c = 0; c < 2; ++c) std::copy_n (suma[c].data(), t.h, sale[c].data()); leido = 0; }
    void cuadro (Taller& t, double c, int en)
    {
        const int n = t.n, mitad = n / 2; auto& w = t.ventana; const auto& l = Lector::uno(); l.leer (*m, c - mitad * paso, paso, n, a, espejo, reves, t.zr.data(), t.zi.data()); for (int i = 0; i < n; ++i) { t.zr[(size_t) i] *= w[(size_t) i]; t.zi[(size_t) i] *= w[(size_t) i]; } t.fft.directa (t.zr.data(), t.zi.data()); t.separar (t.zr, t.zi, t.lr, t.li, t.rr, t.ri);
        auto &lr = t.lr, &li = t.li, &rr = t.rr, &ri = t.ri, &mag = t.mag; for (int k = 0; k <= mitad; ++k) { const auto i = (size_t) k; mag[i] = lr[i] * lr[i] + li[i] * li[i] + rr[i] * rr[i] + ri[i] * ri[i]; }
        if (! primera)
        {
            l.leer (*m, c - (mitad + t.h) * paso, paso, n, a, espejo, reves, t.pr.data(), t.pi.data()); for (int i = 0; i < n; ++i) { t.pr[(size_t) i] *= w[(size_t) i]; t.pi[(size_t) i] *= w[(size_t) i]; } t.fft.directa (t.pr.data(), t.pi.data()); t.separar (t.pr, t.pi, t.ql, t.qi, t.qr, t.qk);
            // Cada pico manda sobre los que tiene alrededor: las partes de un sonido no se separan. Los dos canales giran a la vez
            int desde = 0, pico = -1; auto girar = [&] (int hasta) { float x = 1, y = 0; if (pico >= 0) { const auto k = (size_t) pico; x = yl[k] * t.ql[k] + yi[k] * t.qi[k] + yr[k] * t.qr[k] + yk[k] * t.qk[k]; y = yi[k] * t.ql[k] - yl[k] * t.qi[k] + yk[k] * t.qr[k] - yr[k] * t.qk[k]; const float g = std::sqrt (x * x + y * y); if (g > 1e-20f) { x /= g; y /= g; } else { x = 1; y = 0; } } for (int k = desde; k < hasta; ++k) { const auto i = (size_t) k; const float p = lr[i], q = li[i], r = rr[i], s = ri[i]; lr[i] = p * x - q * y; li[i] = p * y + q * x; rr[i] = r * x - s * y; ri[i] = r * y + s * x; } desde = hasta; };
            for (int k = 0; k <= mitad; ++k) { const float v = mag[(size_t) k]; auto en_ = [&] (int j) { return j < 0 || j > mitad ? -1.f : mag[(size_t) j]; }; if (! (v > en_ (k - 1) && v >= en_ (k + 1) && v > en_ (k - 2) && v >= en_ (k + 2))) continue; if (pico >= 0) { int corte = pico + 1; for (int j = pico + 1; j < k; ++j) if (mag[(size_t) j] < mag[(size_t) corte]) corte = j; girar (corte); } pico = k; } girar (mitad + 1);
        }
        primera = false; for (int k = 0; k <= mitad; ++k) { const auto i = (size_t) k; yl[i] = lr[i]; yi[i] = li[i]; yr[i] = rr[i]; yk[i] = ri[i]; }
        if (std::abs (formante - 1) > 1e-3) mover (t);
        for (int k = 0; k <= mitad; ++k) { const auto i = (size_t) k, j = (size_t) ((n - k) & (n - 1)); t.zr[i] = lr[i] - ri[i]; t.zi[i] = li[i] + rr[i]; if (j != i) { t.zr[j] = lr[i] + ri[i]; t.zi[j] = rr[i] - li[i]; } }
        t.fft.inversa (t.zr.data(), t.zi.data()); const float g = 1.f / (1.5f * (float) n); for (int i = juce::jmax (0, -en); i < n; ++i) { const float v = w[(size_t) i] * g; suma[0][(size_t) (i + en)] += t.zr[(size_t) i] * v; suma[1][(size_t) (i + en)] += t.zi[(size_t) i] * v; }
    }
    // Mueve el "cuerpo" de la voz (la boca) sin mover las notas
    void mover (Taller& t)
    {
        const int n = t.n, mitad = n / 2; auto &x = t.pr, &y = t.pi; for (int k = 0; k <= mitad; ++k) { const float v = 0.5f * std::log (t.mag[(size_t) k] + 1e-9f); x[(size_t) k] = v; if (k > 0 && k < mitad) x[(size_t) (n - k)] = v; } std::fill (y.begin(), y.begin() + n, 0.f); t.fft.directa (x.data(), y.data()); const int corte = juce::jmin (mitad - 1, (int) (t.sr * 0.0018));
        for (int k = 1; k <= mitad; ++k) { const float v = k >= corte ? 0.f : 0.5f + 0.5f * (float) std::cos (kPi * k / corte); x[(size_t) k] *= v; y[(size_t) k] *= v; if (k < mitad) { x[(size_t) (n - k)] *= v; y[(size_t) (n - k)] *= v; } } t.fft.inversa (x.data(), y.data());
        const float de = 1.f / (float) n; double antes = 0, luego = 0; for (int k = 0; k <= mitad; ++k) { const double v = k / formante; const int j = juce::jmin (mitad - 1, (int) v); const float s = v >= mitad ? 0.f : (float) (v - j), e = x[(size_t) j] + s * (x[(size_t) j + 1] - x[(size_t) j]), g = std::exp (juce::jlimit (-3.5f, 2.1f, (e - x[(size_t) k]) * de)); for (auto* q : { &t.lr, &t.li, &t.rr, &t.ri }) (*q)[(size_t) k] *= g; antes += t.mag[(size_t) k]; luego += t.mag[(size_t) k] * g * g; }
        if (luego > 1e-12) { const float g = (float) juce::jlimit (0.25, 34.0, std::sqrt (antes / luego)); for (auto* q : { &t.lr, &t.li, &t.rr, &t.ri }) for (int k = 0; k <= mitad; ++k) (*q)[(size_t) k] *= g; } // el volumen no cambia
    }
    MuestraPtr m; Trozo propio; double a = 0, b = 0, espejo = 0, pos = 0, paso = 1, ritmo = 1, formante = 1, tonoYa = 1, tonoMelodia = 0, origen = 0, centro[3] {}; int modo = 0, leido = 0, lado = 1; juce::int64 hechas = 0; bool reves = false, fase = false, primera = true; float gan = 0, sube = 1, baja = 0, gl = 1, gr = 1;
    std::vector<float> yl, yi, yr, yk, suma[2], sale[2];
};
}
