#pragma once
#include "Voz.h"
#include "../../Polytheist/Source/ReverbEngine.h"

// El sintetizador que "habla", el vocoder, el talk box y los efectos
namespace hermes
{
inline double aHz (double nota) { return 440.0 * std::pow (2.0, (nota - 69.0) / 12.0); }
inline float suave (double seg, double fs) { return (float) (1.0 - std::exp (-1.0 / juce::jmax (1.0, seg * fs))); }

struct Biq // filtro de segundo orden
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float pasar (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void limpiar() { z1 = z2 = 0; }
    void fijar (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0); }
    static double tope (double hz, double fs) { return juce::jlimit (10.0, fs * 0.45, hz); }
    void banda (double hz, double q, double fs) { const double w = 2 * kPi * tope (hz, fs) / fs, a = std::sin (w) / (2 * q); fijar (a, 0, -a, 1 + a, -2 * std::cos (w), 1 - a); }
    void bajo (double hz, double q, double fs) { const double w = 2 * kPi * tope (hz, fs) / fs, a = std::sin (w) / (2 * q), c = std::cos (w); fijar ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void alto (double hz, double q, double fs) { const double w = 2 * kPi * tope (hz, fs) / fs, a = std::sin (w) / (2 * q), c = std::cos (w); fijar ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void estante (double hz, double db, bool arriba, double fs)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * tope (hz, fs) / fs, c = std::cos (w) * (arriba ? -1 : 1), s = std::sin (w) * 0.7071 * 2 * std::sqrt (A), k = arriba ? -1 : 1;
        fijar (A * ((A + 1) - (A - 1) * c + s), k * 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - s), (A + 1) + (A - 1) * c + s, k * -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - s);
    }
};

// Iguala el volumen de lo que sale al de la voz que lo mueve
struct Igualar
{
    double a = 0, b = 0; float g = 1; float paso = 0.0002f, lento = 0.0005f;
    void preparar (double fs) { paso = suave (0.35, fs); lento = suave (0.06, fs); a = b = 0; g = 1; }
    float seguir (float voz, float sale) { if (std::abs (voz) > 0.0008f || a > 1e-6) { a += paso * (voz * voz - a); b += paso * (sale * sale - b); } if (a > 2e-7 && b > 1e-12 && b > a * 6e-4) g += lento * ((float) juce::jlimit (0.02, 40.0, std::sqrt (a / b)) - g); return g; }
};

struct Notas { std::array<double, 8> hz {}; std::array<float, 8> vol {}; }; // hasta 8 a la vez; vol 0: soltada

struct Timbre { int onda = 0, unison = 1; float detune = 0.3f, sub = 0, ruido = 0, glide = 0, vibrato = 0, velVib = 5.5f; };

class Portador // El sonido del teclado que luego habla
{
public:
    void preparar (double s) { fs = s; for (auto& v : voces) v = {}; lfo = 0; std::uint32_t r = 7; for (auto& v : voces) for (auto& f : v.fase) { r = r * 1664525u + 1013904223u; f = (r >> 8) / 16777216.0; } }
    void sonar (const Notas& q, const Timbre& t, float* izq, float* der, int n)
    {
        const int u = juce::jlimit (1, 7, t.unison); const float sube = suave (0.004, fs), baja = suave (0.05, fs), desl = t.glide < 0.002f ? 1.f : suave (t.glide * 0.4, fs); const float norma = 0.5f / std::sqrt ((float) u);
        for (int i = 0; i < n; ++i)
        {
            lfo += t.velVib / fs; if (lfo > 1) lfo -= 1; const double vib = t.vibrato > 0 ? 1.0 + t.vibrato * 0.035 * std::sin (2 * kPi * lfo) : 1.0; float l = 0, r = 0;
            for (int k = 0; k < 8; ++k)
            {
                auto& v = voces[(size_t) k]; const float quiere = q.vol[(size_t) k]; if (quiere <= 0 && v.nivel < 1e-4f) { v.nivel = 0; continue; }
                if (v.nivel < 1e-4f && t.glide < 0.002f) v.hz = q.hz[(size_t) k]; if (v.hz < 1) v.hz = q.hz[(size_t) k]; if (q.hz[(size_t) k] > 1) v.hz += desl * (q.hz[(size_t) k] - v.hz); v.nivel += (quiere > v.nivel ? sube : baja) * (quiere - v.nivel);
                float vl = 0, vr = 0;
                for (int j = 0; j < u; ++j)
                {
                    const double lado = u == 1 ? 0.0 : 2.0 * j / (u - 1) - 1.0, dt = juce::jmin (0.45, v.hz * vib * (1.0 + lado * t.detune * 0.022) / fs); auto& f = v.fase[(size_t) j]; f += dt; if (f >= 1) f -= 1;
                    const float o = onda (t.onda, f, dt), pan = (float) lado * 0.7f; vl += o * juce::jmin (1.f, 1.f - pan); vr += o * juce::jmin (1.f, 1.f + pan);
                }
                if (t.sub > 0) { const double dt = juce::jmin (0.45, v.hz * vib * 0.5 / fs); v.bajo += dt; if (v.bajo >= 1) v.bajo -= 1; const float o = onda (1, v.bajo, dt) * t.sub * std::sqrt ((float) u); vl += o; vr += o; }
                l += vl * v.nivel; r += vr * v.nivel;
            }
            if (t.ruido > 0) { semilla = semilla * 1664525u + 1013904223u; const float x = ((float) (semilla >> 8) / 8388608.f - 1.f) * t.ruido * 0.7f; l += x; r += x; }
            izq[i] = l * norma; der[i] = r * norma;
        }
    }
private:
    static double pulir (double f, double dt) { if (f < dt) { f /= dt; return f + f - f * f - 1; } if (f > 1 - dt) { f = (f - 1) / dt; return f * f + f + f + 1; } return 0; }
    static double sierra (double f, double dt) { return 2 * f - 1 - pulir (f, dt); }
    static float onda (int cual, double f, double dt)
    {
        double g = f + 0.5; if (g >= 1) g -= 1; double h = f + 0.18; if (h >= 1) h -= 1;
        switch (cual)
        {
            case 1: return (float) (0.8 * (sierra (f, dt) - sierra (g, dt)));  // cuadrada
            case 2: return (float) (0.9 * (sierra (f, dt) - sierra (h, dt)));  // pulso fino
            case 3: return (float) (0.7 * sierra (f, dt) + 0.4 * (sierra (f, dt) - sierra (g, dt))); // sierra y cuadrada
            case 4: { double o = 0; static const double a[] { 1, 0.8, 0.6, 0.5, 0.3, 0.35, 0.2, 0.3 }; for (int k = 0; k < 8; ++k) if (dt * (k + 1) < 0.45) o += a[k] * std::sin (2 * kPi * f * (k + 1)); return (float) (0.45 * o); } // organo
            default: return (float) sierra (f, dt);
        }
    }
    struct Una { std::array<double, 7> fase {}; double bajo = 0, hz = 0; float nivel = 0; }; std::array<Una, 8> voces; double fs = 48000, lfo = 0; std::uint32_t semilla = 99;
};

// Vocoder. Las bandas van a la distancia a la que oye el oido y se tocan sin huecos. El sonido del teclado llega igual de fuerte
// a todas, y donde la voz es soplo (eses, tes, efes) habla un ruido en lugar del teclado: por eso se entiende
class Vocoder
{
public:
    void preparar (double s) { fs = s; bandas = 0; igual.preparar (s); quita.alto (80, 0.7, s); alta.alto (3000, 0.7, s); baja.bajo (1200, 0.7, s); eses1.alto (4800, 0.7, s); eses2.alto (4800, 0.7, s); for (auto* q : { &quita, &alta, &baja, &eses1, &eses2 }) q->limpiar(); soplo = ea = eb = hay = 0; cuenta = 0; for (auto& b : b_) b = {}; }
    struct Ajuste { int bandas = 28; float ataque = 0.002f, soltar = 0.014f, nitidez = 0.3f, aire = 0.5f, ancho = 0.5f, fuerza = 0.8f; bool congela = false; };
    // voz: la que habla. pi/pd: el sonido del teclado, que sale ya hablando
    void pasar (const float* voz, float* pi, float* pd, int n, const Ajuste& a)
    {
        if (a.bandas != bandas) repartir (juce::jlimit (4, (int) kMax, a.bandas)); if (a.ataque != ataque || a.soltar != soltar) { ataque = a.ataque; soltar = a.soltar; for (int k = 0; k < bandas; ++k) tiempos (b_[(size_t) k]); }
        const float lento = suave (0.05, fs), agil = suave (0.008, fs);
        for (int i = 0; i < n; ++i)
        {
            const float x = quita.pasar (voz[i]), h = alta.pasar (x), g = baja.pasar (x); ea += agil * (h * h - ea); eb += agil * (g * g - eb); const float parte = ea / (ea + eb + 1e-9f); soplo += agil * (juce::jlimit (0.f, 1.f, (parte - 0.35f) / 0.35f) - soplo);
            semilla = semilla * 1664525u + 1013904223u; const float ruido = (float) (semilla >> 8) / 8388608.f - 1.f; hay += lento * (juce::jmax (std::abs (pi[i]), std::abs (pd[i])) - hay); const float suena = juce::jmin (1.f, hay * 25.f);
            if (! a.congela) for (int k = 0; k < bandas; ++k) { auto& b = b_[(size_t) k]; const float m = std::abs (b.m2.pasar (b.m1.pasar (x))); b.e += (m > b.e ? b.sube : b.cae) * (m - b.e); b.nivel += juce::jmin (1.f, b.sube * 1.5f) * (b.e - b.nivel); }
            if (cuenta == 0) for (int k = 0; k < bandas; ++k) { auto n_ = [this] (int q) { return b_[(size_t) juce::jlimit (0, bandas - 1, q)].nivel; }; auto& b = b_[(size_t) k]; const float vecinas = 0.25f * (n_ (k - 2) + n_ (k - 1) + n_ (k + 1) + n_ (k + 2)); b.quiere = b.nivel * juce::jlimit (0.12f, 2.5f, std::pow ((b.nivel + 1e-7f) / (vecinas + 1e-7f), a.nitidez * 0.9f)); } cuenta = (cuenta + 1) & 15;
            float l = 0, r = 0; for (int k = 0; k < bandas; ++k)
            {
                auto& b = b_[(size_t) k]; b.g += 0.12f * (b.quiere - b.g); const float wi = b.i2.pasar (b.i1.pasar (pi[i])), wd = b.d2.pasar (b.d1.pasar (pd[i])), q = b.r2.pasar (b.r1.pasar (ruido)); b.lleva += lento * (0.5f * (std::abs (wi) + std::abs (wd)) - b.lleva); b.roza += lento * (std::abs (q) - b.roza);
                const float iguala = a.fuerza / juce::jmax (b.lleva, 0.0025f) + (1.f - a.fuerza) * 12.f, mezcla = juce::jmin (1.f, (soplo * 2.f + 0.25f) * a.aire * b.aguda), fino = q * mezcla * suena / juce::jmax (0.01f, b.roza), lado = ((k >> 1) & 1 ? 1.f : -1.f) * a.ancho * 0.6f, signo = k & 1 ? -b.g : b.g;
                l += signo * (wi * iguala * (1.f - mezcla) + fino) * (1.f - lado); r += signo * (wd * iguala * (1.f - mezcla) + fino) * (1.f + lado);
            }
            const float ig = a.congela ? igual.g : igual.seguir (voz[i], 0.5f * (l + r)), letra = eses2.pasar (eses1.pasar (voz[i])) * a.aire * soplo * 0.5f * suena; pi[i] = l * ig + letra; pd[i] = r * ig + letra;
        }
    }
private:
    enum { kMax = 40 };
    struct Banda { Biq m1, m2, i1, i2, d1, d2, r1, r2; float e = 0, nivel = 0, quiere = 0, g = 0, lleva = 0, roza = 0, sube = 0, cae = 0, aguda = 0; double hz = 100; };
    void tiempos (Banda& b) const { b.sube = suave (juce::jmax ((double) ataque, 0.6 / b.hz), fs); b.cae = suave (juce::jmax ((double) soltar, 2.2 / b.hz), fs); }
    void repartir (int n)
    {
        bandas = n; auto oido = [] (double f) { return 21.4 * std::log10 (1 + 0.00437 * f); }; auto deOido = [] (double e) { return (std::pow (10.0, e / 21.4) - 1) / 0.00437; }; const double a = oido (90), z = oido (juce::jmin (12000.0, fs * 0.42));
        for (int k = 0; k < n; ++k) { auto& b = b_[(size_t) k]; b = {}; const double de = deOido (a + (z - a) * k / n), hasta = deOido (a + (z - a) * (k + 1) / n), q = std::sqrt (de * hasta) / (hasta - de), s = 0.36 / q; b.hz = std::sqrt (de * hasta); b.aguda = (float) juce::jlimit (0.0, 1.0, (b.hz - 1500) / 2500); for (auto* x : { &b.m1, &b.i1, &b.d1, &b.r1 }) x->banda (b.hz * (1 - s), q * 1.42, fs); for (auto* x : { &b.m2, &b.i2, &b.d2, &b.r2 }) x->banda (b.hz * (1 + s), q * 1.42, fs); tiempos (b); }
    }
    std::array<Banda, kMax> b_; int bandas = 0, cuenta = 0; double fs = 48000; float ataque = 0.002f, soltar = 0.014f, soplo = 0, ea = 0, eb = 0, hay = 0; Igualar igual; Biq quita, alta, baja, eses1, eses2; std::uint32_t semilla = 5;
};

// Talk box: el sonido del teclado sube por un tubo hasta la boca, y la boca le da forma.
// La forma de la boca se saca de la voz (prediccion lineal) y se aplica como el conducto vocal de verdad: un tubo de 26 tramos
class TalkBox
{
public:
    struct Ajuste { float boca = 0.5f, tubo = 0.4f, bocina = 0.3f, consonantes = 0.3f; };
    void preparar (double s)
    {
        fs = s; D = juce::jmax (1, (int) std::lround (s / 24000.0)); lento = s / D; largo = (int) (lento * 0.025); salto = (int) (lento * 0.005); taps = 12 * D + 1; fir.resize ((size_t) taps); double suma = 0;
        for (int i = 0; i < taps; ++i) { const double x = i - (taps - 1) * 0.5, c = 0.44 / D; fir[(size_t) i] = (float) ((std::abs (x) < 1e-9 ? 2 * c : std::sin (2 * kPi * c * x) / (kPi * x)) * (0.5 - 0.5 * std::cos (2 * kPi * (i + 0.5) / taps))); suma += fir[(size_t) i]; } for (auto& v : fir) v /= (float) suma;
        ventana.resize ((size_t) largo); peso = 0; for (int i = 0; i < largo; ++i) { ventana[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * (i + 0.5) / largo)); peso += ventana[(size_t) i] * ventana[(size_t) i]; }
        voz.assign (4096, 0.f); entra.assign (512, 0.f); vozRapida.assign (512, 0.f); sale.assign (64, 0.f); w = wl = ws = 0; fase = 0; cuenta = 0; previa = 0; k.fill (0); kq.fill (0); b.fill (0); g = gq = 0; corta.alto (90, 0.7, lento); tubo1.banda (650, 2, lento); tubo2.banda (1900, 2.5, lento); tubo3.banda (3100, 3, lento); alta.alto (3000, 0.7, s); baja.bajo (1200, 0.7, s); for (auto* q : { &corta, &tubo1, &tubo2, &tubo3, &alta, &baja, &aire, &aire2 }) q->limpiar(); ea = eb = soplo = 0; igual.preparar (s); aire.alto (3800, 0.7, s); aire2.alto (3800, 0.7, s);
    }
    int retraso() const { return taps - 1; }
    void pasar (const float* voces, float* x, int n, const Ajuste& a)
    {
        const float agil = suave (0.008, fs);
        for (int i = 0; i < n; ++i)
        {
            w = (w + 1) & 511; vozRapida[(size_t) w] = voces[i]; entra[(size_t) w] = x[i];
            if (++fase >= D) { fase = 0; float v = 0, e = 0; for (int j = 0; j < taps; ++j) { v += fir[(size_t) j] * vozRapida[(size_t) ((w - j) & 511)]; e += fir[(size_t) j] * entra[(size_t) ((w - j) & 511)]; } ws = (ws + 1) & 63; sale[(size_t) ws] = boca (v, e, a); }
            float y = 0; for (int j = fase, q = 0; j < taps; j += D, ++q) y += fir[(size_t) j] * sale[(size_t) ((ws - q) & 63)]; y *= (float) D;
            const float ig = igual.seguir (voces[i], y), h = aire2.pasar (aire.pasar (voces[i])), p = alta.pasar (voces[i]), q = baja.pasar (voces[i]); ea += agil * (p * p - ea); eb += agil * (q * q - eb); soplo += agil * (juce::jlimit (0.f, 1.f, (ea / (ea + eb + 1e-9f) - 0.35f) / 0.35f) - soplo);
            x[i] = y * ig + a.consonantes * h * (0.25f + 2.f * soplo); // las letras sin voz las pone el microfono, como en uno de verdad
        }
    }
private:
    enum { kOrden = 26 };
    float boca (float v, float e, const Ajuste& a)
    {
        const float realzada = v - 0.95f * previa; previa = v; wl = (wl + 1) & 4095; voz[(size_t) wl] = realzada; if (++cuenta >= salto) { cuenta = 0; escuchar (a.boca); }
        // La bocina y el tubo de plastico
        e = corta.pasar (e); const float dentro = 1.f + a.bocina * 4.f, torcida = 0.15f * a.bocina; e = (std::tanh (e * dentro + torcida) - std::tanh (torcida)) / std::sqrt (dentro);
        e += a.tubo * (0.35f * tubo1.pasar (e) + 0.5f * tubo2.pasar (e) + 0.35f * tubo3.pasar (e));
        // Cada tramo del conducto vocal
        const float s = 1.6f / (float) salto; g += s * (gq - g); float f = e * g; for (int i = kOrden; i >= 1; --i) { auto& c = k[(size_t) i]; c += s * (kq[(size_t) i] - c); f -= c * b[(size_t) i - 1]; b[(size_t) i] = b[(size_t) i - 1] + c * f; } b[0] = f; if (! std::isfinite (f) || std::abs (f) > 1.0e4f) { b.fill (0); return 0; } return f;
    }
    void escuchar (float resonancia)
    {
        std::array<double, kOrden + 1> r {}, A {}, B {}; for (int i = 0; i < largo; ++i) tramo[(size_t) i] = voz[(size_t) ((wl - largo + 1 + i) & 4095)] * ventana[(size_t) i];
        for (int j = 0; j <= kOrden; ++j) { double s = 0; for (int i = j; i < largo; ++i) s += (double) tramo[(size_t) i] * tramo[(size_t) (i - j)]; r[(size_t) j] = s; } const double potencia = r[0] / peso;
        if (potencia < 1.0e-9) { gq = 0; return; } r[0] = r[0] * 1.0005 + 1e-12; for (int j = 1; j <= kOrden; ++j) { const double x = 2 * kPi * 20.0 * j / lento; r[(size_t) j] *= std::exp (-0.5 * x * x); }
        A[0] = 1; double err = r[0]; for (int i = 1; i <= kOrden; ++i) { double s = r[(size_t) i]; for (int j = 1; j < i; ++j) s += A[(size_t) j] * r[(size_t) (i - j)]; const double q = -s / err; B = A; for (int j = 1; j < i; ++j) A[(size_t) j] = B[(size_t) j] + q * B[(size_t) (i - j)]; A[(size_t) i] = q; err *= 1 - q * q; }
        // Mas o menos resonancia: acerca o aleja los polos
        const double cerca = 0.975 + 0.025 * resonancia; double c = 1; for (int i = 1; i <= kOrden; ++i) { c *= cerca; A[(size_t) i] *= c; }
        for (int i = kOrden; i >= 1; --i) { const double q = juce::jlimit (-0.995, 0.995, A[(size_t) i]); kq[(size_t) i] = (float) q; B = A; for (int j = 1; j < i; ++j) A[(size_t) j] = (B[(size_t) j] - q * B[(size_t) (i - j)]) / (1 - q * q); }
        gq = (float) std::sqrt (juce::jmax (0.0, err / peso));
    }
    double fs = 48000, lento = 16000, peso = 1; int D = 2, taps = 25, largo = 600, salto = 120, w = 0, wl = 0, ws = 0, fase = 0, cuenta = 0; std::vector<float> fir, ventana, voz, vozRapida, entra, sale; std::array<float, 2048> tramo {}; std::array<float, kOrden + 1> k {}, kq {}, b {};
    float previa = 0, g = 0, gq = 0, ea = 0, eb = 0, soplo = 0; Biq corta, tubo1, tubo2, tubo3, alta, baja, aire, aire2; Igualar igual;
};

class Grupo // Doble voz y coro en estereo
{
public:
    void preparar (double s) { fs = s; for (auto& d : linea) d.allocate ((int) (s * 0.06)); f = 0; }
    void pasar (float* l, float* r, int n, float doble, float coro)
    {
        if (doble < 0.001f && coro < 0.001f && ! sonaba) return; sonaba = doble >= 0.001f || coro >= 0.001f; const float baja = 1.f / std::sqrt (1.f + doble * doble * 0.9f + coro * coro * 0.8f);
        for (int i = 0; i < n; ++i)
        {
            linea[0].push (l[i]); linea[1].push (r[i]); f += 1.0 / fs; if (f > 1000) f -= 1000; auto o = [this] (double hz, double fase) { return (float) std::sin (2 * kPi * (f * hz + fase)); }; const float ms = (float) fs * 0.001f;
            float a = 0, b = 0; if (doble > 0) { a = linea[0].read (ms * (17.f + 1.9f * o (0.31, 0.1) + 0.7f * o (0.83, 0.4))); b = linea[1].read (ms * (27.f + 2.2f * o (0.23, 0.6) + 0.8f * o (0.71, 0.2))); }
            float c = 0, d = 0; if (coro > 0) { c = linea[0].read (ms * (9.f + 3.f * o (0.55, 0))) + 0.7f * linea[1].read (ms * (14.f + 3.6f * o (0.37, 0.33))); d = linea[1].read (ms * (10.f + 3.f * o (0.55, 0.5))) + 0.7f * linea[0].read (ms * (15.f + 3.6f * o (0.37, 0.83))); }
            l[i] = (l[i] + doble * (a + 0.15f * b) + 0.65f * coro * c) * baja; r[i] = (r[i] + doble * (b + 0.15f * a) + 0.65f * coro * d) * baja;
        }
    }
private: std::array<ReverbEngine::Delay, 2> linea; double fs = 48000, f = 0; bool sonaba = false;
};

class Efectos
{
public:
    struct Ajuste { float robot = 0, robotHz = 60, radio = 0, sat = 0, graves = 0, agudos = 0, comp = 0, temblor = 0, temblorHz = 5, dt = 0.35f, dfb = 0.35f, dmix = 0, rtam = 0.5f, rbrillo = 0.5f, rmix = 0; bool ping = false;
        float puerta = 0, eses = 0, filtro = 0, filtroMueve = 0, bits = 0, tarta = 0, tartaSeg = 0.12f, chorus = 0, flanger = 0, phaser = 0, ancho = 1, rpre = 0, brilla = 0, aparta = 0; int rtipo = 0; };
    void preparar (double s)
    {
        coros.preparar (s); for (auto& d : flan) { d.allocate ((int) (s * 0.02)); d.clear(); } sube.allocate ((int) (s * 0.12)); sube.clear(); for (auto& t : trozo) t.assign ((size_t) (s * 0.52), 0.f); van = 0; repite = lleno = false; seguidas = 0; abre = 1; oye = ed = et = voz = 0; fz = {}; fl = ff = fm = fs8 = 0; vf = 0; for (int c = 0; c < 2; ++c) { es[c].alto (5200, 0.7, s); fil[c].limpiar(); es[c].limpiar(); } sf.bajo (6500, 0.7, s); sf.limpiar(); sh.alto (250, 0.7, s); sh.limpiar(); brillo = 0;
        fs = s; for (auto& d : eco) { d.allocate ((int) (s * 1.7)); d.clear(); } sala.prepare (s); for (int c = 0; c < 2; ++c) { ra[c].alto (420, 0.8, s); rb[c].bajo (3100, 0.9, s); rc[c].banda (1500, 0.8, s); eh[c].alto (180, 0.7, s); el[c].bajo (5200, 0.7, s); for (auto* q : { &ra[c], &rb[c], &rc[c], &eh[c], &el[c], &bajo[c], &alto[c] }) q->limpiar(); } fr = ft = 0; nivel = 0; dt = -1; gAntes = aAntes = -100; }
    void pasar (float* l, float* r, int n, const Ajuste& a)
    {
        if (a.graves != gAntes) { gAntes = a.graves; for (auto& q : bajo) q.estante (190, a.graves, false, fs); } if (a.agudos != aAntes) { aAntes = a.agudos; for (auto& q : alto) q.estante (4200, a.agudos, true, fs); }
        static const int tipos[] { 0, 0, 1, 2, 3, 4, 5, 8 }; ReverbParams p; p.type = a.rtipo > 0 ? tipos[juce::jlimit (1, 7, a.rtipo)] : a.rtam > 0.8f ? 4 : 0; p.size = a.rtam; p.decay = 0.4f + a.rtam * a.rtam * 6.5f; p.preDelayMs = juce::jmin (200.f, 12.f + 30.f * a.rtam + a.rpre); p.warmth = 0.85f - 0.7f * a.rbrillo; p.highCutHz = 3000.f + 11000.f * a.rbrillo; p.lowCutHz = 170; sala.setParams (p);
        const float meta = juce::jlimit (0.01f, 1.6f, a.dt) * (float) fs; if (dt < 0) dt = meta; const float baja = suave (0.12, fs), sube = suave (0.004, fs), sube_ = suave (0.005, fs), aparte = suave (0.35, fs), lento = suave (0.08, fs), empuje = 1.f + 11.f * a.sat * a.sat + 1.5f * a.sat;
        antesDe (l, r, n, a);
        for (int i = 0; i < n; ++i)
        {
            float x[2] { l[i], r[i] }; fr += a.robotHz / fs; if (fr > 1) fr -= 1; ft += a.temblorHz / fs; if (ft > 1) ft -= 1; const float anillo = (float) std::sin (2 * kPi * fr), tr = 1.f - a.temblor * (0.5f + 0.5f * (float) std::sin (2 * kPi * ft));
            for (int c = 0; c < 2; ++c)
            {
                float y = x[c]; y += a.robot * (y * anillo * 1.4f - y); if (a.radio > 0) { const float q = rb[c].pasar (ra[c].pasar (y)); const float z = std::tanh ((q + 0.8f * rc[c].pasar (q)) * (2.f + 5.f * a.radio)) * 0.5f; y += a.radio * (z - y); }
                if (a.sat > 0) { const float z = (std::tanh (y * empuje + 0.12f * a.sat) - std::tanh (0.12f * a.sat)) / std::pow (empuje, 0.62f); y += juce::jmin (1.f, a.sat * 3.f) * (z - y); } x[c] = alto[c].pasar (bajo[c].pasar (y));
            }
            const float m = juce::jmax (std::abs (x[0]), std::abs (x[1])); nivel += (m > nivel ? sube : baja) * (m - nivel); if (a.comp > 0) { const float db = juce::Decibels::gainToDecibels (nivel, -80.f), umbral = -14.f - 16.f * a.comp, pasa = juce::jmax (0.f, db - umbral), g = juce::Decibels::decibelsToGain (-pasa * (0.35f + 0.45f * a.comp) + 9.f * a.comp); x[0] *= g; x[1] *= g; }
            x[0] *= tr; x[1] *= tr; if (a.flanger > 0 || a.phaser > 0) modula (x, a); if (a.chorus > 0) { coros.pasar (&x[0], &x[1], 1, 0, a.chorus); } dt += lento * (meta - dt); const float e0 = eco[0].read (1.f + dt), e1 = eco[1].read (1.f + dt), entra = a.dmix > 0 ? 1.f : 0.f;
            if (a.ping) { eco[0].push (el[0].pasar (eh[0].pasar (entra * 0.5f * (x[0] + x[1]) + a.dfb * e1))); eco[1].push (el[1].pasar (eh[1].pasar (e0 * juce::jmax (0.3f, a.dfb)))); } else { eco[0].push (el[0].pasar (eh[0].pasar (entra * x[0] + a.dfb * e0))); eco[1].push (el[1].pasar (eh[1].pasar (entra * x[1] + a.dfb * e1))); }
            const float y0 = x[0] + a.dmix * e0, y1 = x[1] + a.dmix * e1; float s0 = 0, s1 = 0; sala.process (a.rmix > 0 ? y0 + brillo : 0.f, a.rmix > 0 ? y1 + brillo : 0.f, s0, s1); if (a.brilla > 0) brillo = std::tanh (octava (0.5f * (s0 + s1))) * 0.55f * a.brilla; else brillo = 0; if (a.aparta > 0) { voz += (std::abs (x[0]) + std::abs (x[1]) > voz ? sube_ : aparte) * (std::abs (x[0]) + std::abs (x[1]) - voz); const float q = 1.f - a.aparta * 0.9f * juce::jmin (1.f, voz * 3.f); s0 *= q; s1 *= q; } const float seco = 1.f - 0.45f * a.rmix * a.rmix; l[i] = y0 * seco + s0 * a.rmix * 1.3f; r[i] = y1 * seco + s1 * a.rmix * 1.3f;
            if (a.ancho != 1.f) { const float m2 = 0.5f * (l[i] + r[i]), d2 = 0.5f * (l[i] - r[i]) * a.ancho; l[i] = m2 + d2; r[i] = m2 - d2; }
        }
    }
private:
    // Limpieza y destrozos: van antes que todo lo demas
    void antesDe (float* l, float* r, int n, const Ajuste& a)
    {
        const bool filtra = std::abs (a.filtro) > 0.005f || std::abs (vf) > 0.005f; if (filtra) { vf += 0.12f * (a.filtro - vf); fm += 0.4 * n / fs; if (fm > 1) fm -= 1; const double mueve = std::pow (2.0, 1.6 * a.filtroMueve * std::sin (2 * kPi * fm)); for (auto& q : fil) if (vf < 0) q.bajo (18000 * std::pow (0.012, (double) -vf) * mueve, 1.2, fs); else q.alto (20 * std::pow (200.0, (double) vf) * mueve, 1.2, fs); }
        const float umbral = juce::Decibels::decibelsToGain (-64.f + 34.f * a.puerta), abrir = suave (0.002, fs), cerrar = suave (0.09, fs), oir = suave (0.02, fs), agil = suave (0.004, fs); const int largo = juce::jlimit (64, (int) trozo[0].size(), (int) (a.tartaSeg * fs)), rampa = juce::jmax (8, (int) (fs * 0.002)); const float cada = 1.f + 22.f * a.bits * a.bits, pasos = std::pow (2.f, 13.f - 9.f * a.bits), tapa = juce::jmin (1.f, a.bits * 5.f);
        for (int i = 0; i < n; ++i)
        {
            float x[2] { l[i], r[i] }; if (a.puerta > 0) { const float m = juce::jmax (std::abs (x[0]), std::abs (x[1])); oye = juce::jmax (m, oye * (1.f - oir)); const float q = oye > umbral ? 1.f : 0.04f; abre += (q > abre ? abrir : cerrar) * (q - abre); x[0] *= abre; x[1] *= abre; }
            if (a.eses > 0) { const float h[2] { es[0].pasar (x[0]), es[1].pasar (x[1]) }; ed += agil * (h[0] * h[0] + h[1] * h[1] - ed); et += agil * (x[0] * x[0] + x[1] * x[1] - et); const float q = a.eses * 0.9f * juce::jlimit (0.f, 1.f, (ed / (et + 1e-9f) - 0.2f) / 0.35f); x[0] -= q * h[0]; x[1] -= q * h[1]; }
            if (a.tarta > 0)
            {
                if (van >= largo) { van = 0; azar = azar * 1664525u + 1013904223u; const bool otra = lleno && seguidas < 4 && (float) (azar >> 8) / 16777216.f < a.tarta; seguidas = otra ? seguidas + 1 : 0; repite = otra; if (! otra) lleno = true; } const auto k = (size_t) van; const float borde = juce::jmin (1.f, (float) juce::jmin (van, largo - 1 - van) / (float) rampa);
                for (int c = 0; c < 2; ++c) if (repite) x[c] = trozo[(size_t) c][k] * borde; else { trozo[(size_t) c][k] = x[c]; if (seguidas == 0 && lleno && van < rampa) x[c] *= borde; } ++van;
            }
            if (a.bits > 0) { fs8 += 1.f; if (fs8 >= cada) { fs8 -= cada; for (int c = 0; c < 2; ++c) queda[c] = std::round (x[c] * pasos) / pasos; } for (int c = 0; c < 2; ++c) x[c] += tapa * (queda[c] - x[c]); }
            if (filtra) for (int c = 0; c < 2; ++c) x[c] = fil[c].pasar (x[c]); l[i] = x[0]; r[i] = x[1];
        }
    }
    void modula (float* x, const Ajuste& a)
    {
        fl += 0.23 / fs; if (fl > 1) fl -= 1; ff += 0.37 / fs; if (ff > 1) ff -= 1;
        for (int c = 0; c < 2; ++c)
        {
            const double lado = c * 0.25; if (a.flanger > 0) { const float ms = (float) (fs * 0.001 * (3.2 + 2.7 * std::sin (2 * kPi * (fl + lado)))), q = flan[(size_t) c].read (ms); flan[(size_t) c].push (std::tanh (x[c] + 0.6f * a.flanger * q)); x[c] = (x[c] + 0.8f * a.flanger * q) / (1.f + 0.4f * a.flanger); }
            if (a.phaser > 0) { const float t = (float) std::tan (kPi * juce::jmin (0.4, 700.0 * std::pow (2.0, 1.7 * std::sin (2 * kPi * (ff + lado))) / fs)), k = (t - 1.f) / (t + 1.f); auto& z = fz[(size_t) c]; float y = x[c] + 0.45f * a.phaser * z[6]; for (int e = 0; e < 6; ++e) { const float s = k * y + z[(size_t) e]; z[(size_t) e] = y - k * s; y = s; } z[6] = std::tanh (y); x[c] = (x[c] + 0.9f * a.phaser * y) / (1.f + 0.35f * a.phaser); }
        }
    }
    // Una octava arriba, con dos lecturas que se turnan
    float octava (float x)
    {
        sube.push (sh.pasar (x)); const double largo = fs * 0.09; ft8 += 1.0 / largo; if (ft8 >= 1) ft8 -= 1; float y = 0; for (int k = 0; k < 2; ++k) { double q = ft8 + 0.5 * k; if (q >= 1) q -= 1; y += sube.read (2.f + (float) ((1.0 - q) * largo)) * (float) std::sin (kPi * q); } return sf.pasar (y);
    }
    Grupo coros; std::array<ReverbEngine::Delay, 2> flan; ReverbEngine::Delay sube; std::array<std::vector<float>, 2> trozo; std::array<std::array<float, 7>, 2> fz {}; Biq es[2], fil[2], sf, sh; float queda[2] { 0, 0 }, abre = 1, oye = 0, ed = 0, et = 0, voz = 0, vf = 0, brillo = 0, fs8 = 0; double fl = 0, ff = 0, fm = 0, ft8 = 0; int van = 0, seguidas = 0; bool repite = false, lleno = false; std::uint32_t azar = 21;
    double fs = 48000, fr = 0, ft = 0; ReverbEngine sala; std::array<ReverbEngine::Delay, 2> eco; Biq ra[2], rb[2], rc[2], eh[2], el[2], bajo[2], alto[2]; float nivel = 0, dt = -1, gAntes = -100, aAntes = -100;
};
}
