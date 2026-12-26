#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

// Cambia el tono, la formante y la velocidad de una voz, cada cosa por separado.
// La voz se corta en golpes de garganta (un trozo por cada vibracion) y se vuelve a montar: mas juntos sube el tono,
// mas estirados cambia la formante, repetidos o saltados cambia la velocidad.
namespace hermes
{
constexpr double kPi = juce::MathConstants<double>::pi;

struct Marca { double pos = 0; float antes = 0, despues = 0, periodo = 0; bool sonora = false; };

// Sonido con sus marcas. Como cinta sin fin (microfono) o entero (grabacion)
class Cinta
{
public:
    void sinFin (int muestras) { int n = 1; while (n < muestras) n *= 2; for (auto& c : x) c.assign ((size_t) n, 0.f); marcas.assign (8192, {}); mascara = n - 1; mascaraMarcas = 8191; escritas = 0; cuantas = 0; }
    void entera (const juce::AudioBuffer<float>& b) { for (int k = 0; k < 2; ++k) { const auto* p = b.getReadPointer (juce::jmin (k, b.getNumChannels() - 1)); x[(size_t) k].assign (p, p + b.getNumSamples()); } mascara = mascaraMarcas = -1; escritas = b.getNumSamples(); marcas.clear(); cuantas = 0; }
    void escribir (float i, float d) { const auto k = (size_t) (escritas & mascara); x[0][k] = i; x[1][k] = d; ++escritas; }

    float en (int canal, juce::int64 i) const { return i < 0 || i >= escritas || (mascara >= 0 && i < escritas - mascara) ? 0.f : x[(size_t) canal][(size_t) (mascara < 0 ? i : (i & mascara))]; }
    float mono (juce::int64 i) const { return 0.5f * (en (0, i) + en (1, i)); }
    float leer (int canal, double p) const // interpolacion cubica
    {
        const auto i = (juce::int64) std::floor (p); const float f = (float) (p - (double) i), b = en (canal, i); if (f < 1e-6f) return b;
        const float a = en (canal, i - 1), c = en (canal, i + 1), d = en (canal, i + 2), c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.f * c - 0.5f * d, c3 = 0.5f * (d - a) + 1.5f * (b - c);
        return ((c3 * f + c2) * f + c1) * f + b;
    }
    void marcar (const Marca& m) { if (mascaraMarcas < 0) marcas.push_back (m); else marcas[(size_t) (cuantas & mascaraMarcas)] = m; ++cuantas; }
    const Marca& marca (juce::int64 k) const { return marcas[(size_t) (mascaraMarcas < 0 ? k : (k & mascaraMarcas))]; }
    juce::int64 primera() const { return mascaraMarcas < 0 ? 0 : juce::jmax ((juce::int64) 0, cuantas - mascaraMarcas); }
    const Marca* cercana (double p) const
    {
        juce::int64 a = primera(), z = cuantas - 1; if (z < a) return nullptr;
        while (z - a > 1) { const auto m = (a + z) / 2; (marca (m).pos <= p ? a : z) = m; }
        return std::abs (marca (a).pos - p) <= std::abs (marca (z).pos - p) ? &marca (a) : &marca (z);
    }
    juce::int64 escritas = 0, cuantas = 0;
private:
    std::array<std::vector<float>, 2> x; std::vector<Marca> marcas; juce::int64 mascara = 0, mascaraMarcas = 0;
};

// Busca el tono (YIN sobre una copia a 12 kHz) y va dejando las marcas
class Analizador
{
public:
    void preparar (double fs)
    {
        sr = fs; paso = juce::jmax (1, (int) std::lround (fs / 12000.0)); srLento = fs / paso; hueco = juce::jmax (16, (int) (fs * 0.005));
        const double w = std::tan (kPi * 2200.0 / fs), q = 0.7071, n = 1.0 / (1.0 + w / q + w * w); fb0 = w * w * n; fa1 = 2.0 * (w * w - 1.0) * n; fa2 = (1.0 - w / q + w * w) * n;
        maxTau = (int) (srLento / 62.0); minTau = juce::jmax (4, (int) (srLento / 900.0)); lento.assign (4096, 0.f); dif.assign ((size_t) maxTau + 2, 0.f); reiniciar();
    }
    void reiniciar() { z1 = z2 = z3 = z4 = 0; leidas = 0; lentas = 0; proximo = 0; periodos.assign (4096, 0.f); hechos = 0; hay = false; ultima = {}; pendiente = false; std::fill (lento.begin(), lento.end(), 0.f); }

    // Avanza todo lo que se pueda con lo escrito. fin: ya no llegara mas sonido
    void avanzar (Cinta& c, bool fin)
    {
        while (leidas < c.escritas || (fin && (double) leidas < (double) c.escritas + sr * 0.1))
        {
            const double v = c.mono (leidas); const double a = fb0 * v + z1; z1 = 2 * fb0 * v - fa1 * a + z2; z2 = fb0 * v - fa2 * a; const double b = fb0 * a + z3; z3 = 2 * fb0 * a - fa1 * b + z4; z4 = fb0 * a - fa2 * b;
            if (leidas % paso == 0) { lento[(size_t) (lentas & 4095)] = (float) b; ++lentas; if (lentas - proximo >= kVentana + maxTau) { periodos[(size_t) (hechos & 4095)] = estimar (proximo) * (float) paso; ++hechos; proximo += kSalto; } }
            ++leidas; if ((leidas & 63) == 0 || leidas >= c.escritas) poner (c, false);
        }
        if (fin) { poner (c, true); if (pendiente) { ultima.despues = juce::jmax (16.f, (float) ((double) c.escritas - ultima.pos)); c.marcar (ultima); pendiente = false; } }
    }
    // Periodo en muestras en ese punto; 0 si no hay tono
    float periodoEn (double pos) const { if (hechos == 0) return 0; const auto k = juce::jlimit (juce::jmax ((juce::int64) 0, hechos - 4000), hechos - 1, (juce::int64) std::floor ((pos / paso - (kVentana + maxTau) * 0.5) / kSalto + 0.5)); return periodos[(size_t) (k & 4095)]; }

private:
    enum { kVentana = 260, kSalto = 48 };
    float estimar (juce::int64 desde)
    {
        auto v = [this] (juce::int64 i) { return lento[(size_t) (i & 4095)]; }; double energia = 0; for (int i = 0; i < kVentana + maxTau; i += 2) { const double q = v (desde + i); energia += q * q; }
        if (energia / (0.5 * (kVentana + maxTau)) < 1.0e-7) return 0; // silencio
        double suma = 0; dif[0] = 1; for (int t = 1; t <= maxTau; ++t) { const juce::int64 a = desde + (maxTau - t) / 2; double d = 0; for (int i = 0; i < kVentana; ++i) { const double q = v (a + i) - v (a + i + t); d += q * q; } suma += d; dif[(size_t) t] = (float) (suma > 0 ? d * t / suma : 1.0); }
        int mejor = -1; for (int t = minTau; t < maxTau; ++t) if (dif[(size_t) t] < 0.16f) { while (t + 1 < maxTau && dif[(size_t) t + 1] < dif[(size_t) t]) ++t; mejor = t; break; }
        if (mejor < 0) { int m = minTau; for (int t = minTau; t < maxTau; ++t) if (dif[(size_t) t] < dif[(size_t) m]) m = t; if (dif[(size_t) m] < 0.36f) mejor = m; }
        if (mejor <= minTau || mejor >= maxTau - 1) return 0;
        const float a = dif[(size_t) mejor - 1], b = dif[(size_t) mejor], c = dif[(size_t) mejor + 1], q = a - 2 * b + c; return (float) mejor + (q > 1e-9f ? juce::jlimit (-0.5f, 0.5f, 0.5f * (a - c) / q) : 0.f);
    }
    void poner (Cinta& c, bool fin)
    {
        for (;;)
        {
            const double base = hay ? ultima.pos : 0.0; if (! fin && hechos == 0) return;
            const double limite = ((double) (hechos - 1) * kSalto + (kVentana + maxTau) * 0.5) * paso; // hasta aqui se conoce el tono
            const double mira = base + (hay && ultima.sonora ? ultima.periodo : hueco); if (! fin && mira > limite) return;
            if (mira >= (double) c.escritas) return;
            const float t = periodoEn (mira); Marca m; m.sonora = t > 0; m.periodo = t;
            if (! m.sonora) m.pos = base + hueco;
            else
            {
                const int largo = (int) t; if (! fin && mira + 1.8 * t + 4 >= (double) c.escritas) return;
                if (hay && ultima.sonora && std::abs (t - ultima.periodo) < 0.35f * t) m.pos = seguir (c, ultima.pos, t);
                else { double mejor = -1; m.pos = mira; const auto a = (juce::int64) (base + 0.35 * t); for (int i = 0; i < largo; ++i) { float s = 0; for (int k = -8; k <= 8; k += 4) s += c.mono (a + i + k); if (std::abs (s) > mejor) { mejor = std::abs (s); m.pos = (double) (a + i); } } }
            }
            if (m.pos <= base) m.pos = base + 16;
            if (pendiente) { ultima.despues = (float) (m.pos - ultima.pos); c.marcar (ultima); }
            m.antes = hay ? (float) (m.pos - ultima.pos) : (float) juce::jmax (16.0, m.pos); ultima = m; hay = true; pendiente = true;
        }
    }
    // La siguiente vibracion es la que mas se parece a la anterior
    double seguir (const Cinta& c, double de, float t) const
    {
        const int largo = juce::jmax (24, (int) t), salto = juce::jmax (1, largo / 96), margen = juce::jmax (3, (int) (t * 0.18f)), grueso = juce::jmax (1, margen / 12); const auto a = (juce::int64) std::llround (de) - largo / 2; const double centro = de + t;
        auto parecido = [&] (juce::int64 d) { double xy = 0, xx = 1e-9, yy = 1e-9; for (int i = 0; i < largo; i += salto) { const double p = c.mono (a + i), q = c.mono (a + i + d); xy += p * q; xx += p * p; yy += q * q; } return xy / std::sqrt (xx * yy); };
        const auto d0 = (juce::int64) std::llround (t); juce::int64 mejor = d0; double nota = -2; for (int k = -margen; k <= margen; k += grueso) { const double r = parecido (d0 + k) - 0.02 * std::abs (k) / margen; if (r > nota) { nota = r; mejor = d0 + k; } }
        if (grueso > 1) { const auto m = mejor; for (int k = -grueso + 1; k < grueso; ++k) { const double r = parecido (m + k); if (r > nota) { nota = r; mejor = m + k; } } }
        if (nota < 0.3) return centro; const double p = parecido (mejor - 1), q = parecido (mejor), s = parecido (mejor + 1), e = p - 2 * q + s; const double fino = e < -1e-9 ? juce::jlimit (-0.5, 0.5, 0.5 * (p - s) / e) : 0.0;
        return de + (double) mejor + fino;
    }

    double sr = 48000, srLento = 12000, fb0 = 0, fa1 = 0, fa2 = 0, z1 = 0, z2 = 0, z3 = 0, z4 = 0; int paso = 4, maxTau = 190, minTau = 13, hueco = 240;
    std::vector<float> lento, dif, periodos; juce::int64 leidas = 0, lentas = 0, proximo = 0, hechos = 0; Marca ultima; bool hay = false, pendiente = false;
};

// Lo que tiene que hacer una voz en cada momento
struct Orden
{
    double tono = 1, formante = 1; // veces
    double fijo = 0;               // Hz. Si no es 0, todas las vibraciones salen a esta nota (robot o teclado)
    double entonacion = 1, media = 150; // cuanto sube y baja al hablar, alrededor de su nota media
    float ganancia = 1, izq = 1, der = 1; double retraso = 0; // retraso en muestras
};

// Una voz montada con los trozos de la cinta. Todas comparten la cinta, asi que tener muchas cuesta poco
class Cabeza
{
public:
    Cabeza() { for (auto& c : mezcla) c.assign (kAnillo, 0.f); }
    void reiniciar() { for (auto& c : mezcla) std::fill (c.begin(), c.end(), 0.f); lista = false; anterior = -1; ultimo = -1e9; vuelta = false; }

    // Suma n muestras. p0: punto de la cinta que corresponde a la primera; v: cuanto avanza la cinta por muestra
    void sumar (const Cinta& c, double p0, double v, const Orden& o, float* izq, float* der, int n, juce::Random& azar)
    {
        const double t0 = (double) reloj; const float tope = (float) fs * 0.0053f;
        const bool neutra = v == 1.0 && o.tono == 1.0 && o.fijo <= 0 && o.entonacion == 1.0; if (! lista) { lista = true; siguiente = t0 + 32; }
        for (int seguro = 0; seguro < 4096; ++seguro)
        {
            const double p = p0 + (siguiente - t0 - o.retraso) * v; const auto* m = c.cercana (p);
            if (m == nullptr || p < -64 || p >= (double) c.escritas) { if (siguiente - 200 >= t0 + n) break; siguiente += 240; continue; }
            // Sin cambios de tono ni velocidad, los trozos caen justo donde estaban y la voz sale identica
            if (neutra) if (const double justo = t0 + o.retraso + (m->pos - p0); justo > t0 + 1 && justo > ultimo + 8) siguiente = justo;
            const double f = juce::jlimit (0.3, 3.5, m->sonora ? o.formante : 1.0 + (o.formante - 1.0) * 0.7); double a = juce::jmin (6000.0, juce::jmin (m->antes, m->sonora ? juce::jmax (m->periodo * 1.5f, tope) : m->antes) / f), z = juce::jmin (6000.0, juce::jmin (m->despues, m->sonora ? juce::jmax (m->periodo * 1.5f, tope) : m->despues) / f);
            if (siguiente - a >= t0 + n) break; a = juce::jmax (16.0, juce::jmin (a, siguiente - t0)); z = juce::jmax (16.0, z);
            double avance = m->despues; if (m->sonora) { double r = o.tono; if (o.entonacion != 1.0) r *= std::pow (fs / juce::jmax (1.0, (double) m->periodo) / o.media, o.entonacion - 1.0); avance = o.fijo > 0 ? fs / (o.fijo * o.tono) : m->despues / r; avance = juce::jlimit (fs / 2400.0, fs / 22.0, avance); }
            else if (! neutra || f != 1.0) avance = juce::jmax (48.0, m->despues / f * (0.9 + 0.2 * azar.nextDouble()));
            const bool repetida = m->pos == anterior; anterior = m->pos; vuelta = repetida && ! m->sonora ? ! vuelta : false; // un ruido repetido sonaria a zumbido: se da la vuelta
            const float g = o.ganancia * (m->sonora ? (float) juce::jlimit (0.55, 1.7, std::sqrt (avance * f / juce::jmax (16.0, (double) m->despues))) : 1.f); if (g > 1e-5f) trozo (c, m->pos, vuelta ? -f : f, siguiente, a, z, g * o.izq, g * o.der);
            ultimo = siguiente; siguiente += avance;
        }
        for (int i = 0; i < n; ++i) { const auto k = (size_t) ((reloj + i) & (kAnillo - 1)); izq[i] += mezcla[0][k]; der[i] += mezcla[1][k]; mezcla[0][k] = mezcla[1][k] = 0.f; }
        reloj += n;
    }
    void preparar (double frecuencia) { fs = frecuencia; reiniciar(); }

private:
    enum { kAnillo = 1 << 14 };
    static float campana (double x) { static const auto t = [] { std::array<float, 1026> r {}; for (int i = 0; i < 1026; ++i) r[(size_t) i] = (float) (0.5 - 0.5 * std::cos (kPi * juce::jmin (1.0, i / 1024.0))); return r; }(); const double q = juce::jlimit (0.0, 1.0, x) * 1024.0; const int i = (int) q; return t[(size_t) i] + (float) (q - i) * (t[(size_t) i + 1] - t[(size_t) i]); }
    void trozo (const Cinta& c, double pos, double f, double en, double a, double z, float gi, float gd)
    {
        const auto desde = (juce::int64) std::ceil (en - a), hasta = (juce::int64) std::floor (en + z);
        for (auto i = desde; i <= hasta; ++i)
        {
            const double d = (double) i - en, p = pos + d * f; const float w = d < 0 ? campana (1.0 + d / a) : campana (1.0 - d / z); const auto k = (size_t) (i & (kAnillo - 1));
            // Al quitar decimales sobrantes, sin cambios la voz sale identica
            const double r = std::round (p), q = std::abs (p - r) < 1e-7 ? r : p; mezcla[0][k] += w * gi * c.leer (0, q); mezcla[1][k] += w * gd * c.leer (1, q);
        }
    }
    std::array<std::vector<float>, 2> mezcla; juce::int64 reloj = 0; double siguiente = 0, ultimo = -1e9, fs = 48000, anterior = -1; bool lista = false, vuelta = false;
};
}
