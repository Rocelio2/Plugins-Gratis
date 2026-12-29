#pragma once
#include "../../Comun/Base.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <cmath>

// Percusion sintetizada y secuenciador de pasos. Tambien va dentro de Olimpo.
namespace hefesto
{
using ::tx;

constexpr int kPads = 8, kPatrones = 8, kPasos = 32;
constexpr int kNotaPad = 36, kNotaPatron = 60; // C1 en adelante: sonidos. C3 en adelante: patrones

enum Tipo { tKick, tCaja, tClap, tHat, tHatAbierto, tTom, tSubida, tBajada, tSample, kTipos };
enum Ajuste { aTipo, aTono, aCaida, aGolpe, aTiempoGolpe, aAtaque, aRuido, aBrillo, aSat, aParalela, aReverb, aVol, aPan, aLargo, aCuerpo, aAguante, aClicTono, aMadera, aSinGrave, aNivel,
    // Modo detallado: cada capa del golpe con sus propias perillas
    aDetalle, aOctava, aGolpe2, aTGolpe2, aForma, aNTono, aArm2, aNArm2, aArm3, aNArm3, aCaeArm, aGraveRuido, aResRuido, aCaeRuido, aCierre, aFormaRuido, aMetal, aGolpes, aEntre, aCola, aCaeCola, aBrilloCola, aLargoClic, aEq, aEqHz, aSube, aPulso, aHondo, kAjustes };
constexpr int kDetalles = kAjustes - aDetalle;
enum General { gTempo, gSwing, gReverb, gCorte, gModo, gVol, kGenerales };

struct Def { const char* id; const char* nombre; float min, max, def, centro; };
inline const Def kDefs[kAjustes] {
    { "tipo", "Tipo", 0, kTipos - 1, 0, 0 },
    { "tono", "Tono", -24, 24, 0, 0 },
    { "caida", "Caída", 0.02f, 4.f, 0.4f, 0.4f },
    { "golpe", "Golpe", 0, 100, 40, 0 },
    { "tgolpe", "Tiempo golpe", 3, 200, 30, 30 },
    { "ataque", "Clic", 0, 100, 30, 0 },
    { "ruido", "Ruido", 0, 100, 20, 0 },
    { "brillo", "Brillo", 200, 16000, 5000, 2500 },
    { "sat", "Saturación", 0, 100, 10, 0 },
    { "paralela", "Comp. paralela", 0, 100, 0, 0 },
    { "reverb", "Reverb 80s", 0, 100, 0, 0 },
    { "vol", "Volumen", -40, 6, -6, -8 },
    { "pan", "Paneo", -100, 100, 0, 0 },
    { "largo", "Largo", 0, 4, 1, 0 },
    { "cuerpo", "Cuerpo", 0, 100, 0, 0 },
    { "aguante", "Aguante", 0, 400, 0, 0 },
    { "tclic", "Tono del clic", 300, 9000, 1500, 1800 },
    { "madera", "Golpe seco", 0, 100, 0, 0 },
    { "singrave", "Quitar grave", 20, 400, 20, 90 },
    { "nivel", "Volumen de la pista", -40, 6, 0, -8 }, // no lo tocan los sonidos ni los kits
    { "detalle", "Detallado", 0, 1, 0, 0 },
    { "octava", "Octava", -2, 5, 0, 0 },
    { "golpe2", "Golpe lento", -100, 100, 0, 0 },
    { "tgolpe2", "Tiempo lento", 10, 800, 120, 120 },
    { "forma", "Forma", 0, 100, 0, 0 },
    { "ntono", "Nivel del tono", 0, 100, 100, 0 },
    { "arm2", "Tono 2", 0.5f, 12, 2, 2.5f },
    { "narm2", "Nivel tono 2", 0, 100, 0, 0 },
    { "arm3", "Tono 3", 0.5f, 16, 3, 3 },
    { "narm3", "Nivel tono 3", 0, 100, 0, 0 },
    { "caearm", "Caída tonos 2 y 3", 0.01f, 4, 0.2f, 0.2f },
    { "graveruido", "Ruido desde", 20, 12000, 200, 500 },
    { "resruido", "Resonancia", 0, 100, 0, 0 },
    { "caeruido", "Caída ruido", 0.005f, 4, 0.15f, 0.15f },
    { "cierre", "Se apaga", 0, 100, 0, 0 },
    { "formaruido", "Corte ruido", 0, 100, 0, 0 },
    { "metal", "Metal", 0, 100, 0, 0 },
    { "golpes", "Palmadas", 1, 8, 1, 0 },
    { "entre", "Entre palmadas", 2, 60, 10, 11 },
    { "cola", "Cola", 0, 100, 0, 0 },
    { "caecola", "Caída cola", 0.02f, 6, 0.5f, 0.35f },
    { "brillocola", "Brillo cola", 200, 16000, 6000, 1800 },
    { "largoclic", "Largo del clic", 1, 60, 5, 8 },
    { "eq", "Realce", -18, 18, 0, 0 },
    { "eqhz", "Tono del realce", 60, 14000, 1000, 900 },
    { "sube", "Entrada suave", 0, 200, 0, 40 },
    { "pulso", "Pulsos por compás", 0, 16, 0, 0 }, // solo en subidas y bajadas
    { "hondo", "Fuerza del pulso", 0, 100, 0, 0 },
};
inline const Def kGen[kGenerales] {
    { "tempo", "Tempo", 60, 200, 120, 0 },
    { "swing", "Swing", 0, 100, 0, 0 },
    { "sala", "Tamaño reverb", 0, 100, 70, 0 },
    { "corte", "Corte reverb", 60, 1500, 260, 300 },
    { "modo", "Secuenciador", 0, 1, 0, 0 },
    { "general", "Volumen", -30, 6, 0, -8 },
};
inline const float kCompases[5] { 0.5f, 1.f, 2.f, 4.f, 8.f };
inline bool esBarrido (int tipo) { return tipo == tSubida || tipo == tBajada; }

struct Filtro // Estado variable: grave, banda y agudo a la vez
{
    float a = 0, b = 0, g = 0.1f, k = 1.f, d = 1.f;
    void poner (double sr, float hz, float q)
    {
        g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (20.f, (float) sr * 0.45f, hz) / (float) sr);
        k = 1.f / q; d = 1.f / (1.f + g * (g + k));
    }
    struct Salida { float grave, banda, agudo; };
    Salida paso (float x)
    {
        const float h = (x - (g + k) * a - b) * d, v1 = g * h, bp = v1 + a; a = v1 + bp;
        const float v2 = g * bp, lp = v2 + b; b = v2 + lp;
        return { lp, bp, h };
    }
    void limpiar() { a = b = 0; }
};

struct Muestra // Un sample cargado en un sonido
{
    juce::AudioBuffer<float> audio; double sr = 44100; juce::String nombre;
};

struct Voz
{
    std::array<float, kAjustes> v {};
    bool activa = false; int t = 0, total = 0; float vel = 1, fase = 0, fase2 = 0, corte = 1, env = 0, ultima = 0, resto = 0;
    float ampK = 0, golpeK = 0, clicK = 0, cuerpoK = 0, amp = 1, golpe = 1, clic = 1, cuerpo = 1;
    float seco = 1, secoK = 0, faseSeco = 0; int aguanta = 0;
    std::array<float, 6> metal {}; Filtro f1, f2, f3; std::shared_ptr<Muestra> muestra; double pos = 0;
    juce::Random azar { 7 };
    // Modo detallado
    bool detalle = false; Filtro alto, bajo, cola, click, realce; int golpeN = 0, desde = 0, entre = 1; double p1 = 0, p2 = 0, p3 = 0;
    float eTono = 1, eArm = 1, eRuido = 1, eCola = 1, eClic = 1, g1 = 1, g2 = 1, entra = 1, inc = 0, kTono = 0, kArm = 0, kRuido = 0, kCorta = 0, kCola = 0, kClic = 0, k1 = 0, k2 = 0, kEntra = 0, ganEq = 0;

    static float baja (double sr, float s) { return std::exp (-6.9f / (juce::jmax (0.001f, s) * (float) sr)); }

    void tocar (double sr, const std::array<float, kAjustes>& ajustes, float velocidad, double bpm, std::shared_ptr<Muestra> m)
    {
        resto = activa ? ultima : 0.f; // el golpe anterior se apaga en vez de cortarse
        v = ajustes; vel = velocidad; activa = true; t = 0; fase = fase2 = 0; corte = 1; env = 0; pos = 0; muestra = std::move (m);
        amp = golpe = clic = cuerpo = 1;
        ampK = baja (sr, v[aCaida]); cuerpoK = baja (sr, v[aCaida] * 0.65f);
        golpeK = std::exp (-1000.f / (v[aTiempoGolpe] * (float) sr)); clicK = baja (sr, 0.012f);
        f1.limpiar(); f2.limpiar(); f3.limpiar(); f3.poner (sr, v[aSinGrave], 0.7f); seco = 1; faseSeco = 0; secoK = baja (sr, 0.03f);
        const int tipo = (int) v[aTipo];
        const bool conCuerpo = tipo == tKick || tipo == tTom || tipo == tCaja; aguanta = conCuerpo ? (int) (v[aAguante] * 0.001f * (float) sr) : 0;
        const float seg = esBarrido (tipo) ? (float) (kCompases[(int) v[aLargo]] * 240.0 / bpm) : v[aCaida] * 1.2f + 0.05f + (float) aguanta / (float) sr;
        total = (int) (seg * sr);
        detalle = v[aDetalle] > 0.5f && tipo != tSample; if (detalle) { if (esBarrido (tipo)) prepararBarrido (sr); else prepararDetalle (sr); return; }
        if (tipo == tSample) total = muestra != nullptr ? (int) juce::jmin ((double) seg * sr, muestra->audio.getNumSamples() * sr / muestra->sr / razon()) : 0;
        if (tipo == tHat || tipo == tHatAbierto) f1.poner (sr, juce::jlimit (3000.f, 12000.f, v[aBrillo]), 0.8f);
        else if (tipo == tClap) f1.poner (sr, juce::jlimit (500.f, 5000.f, v[aBrillo] * 0.4f), 1.4f);
        else f1.poner (sr, v[aBrillo], 0.7f);
        f2.poner (sr, tipo == tCaja ? 700.f : tipo == tKick || tipo == tTom ? v[aClicTono] : 1500.f, 0.7f);
    }
    static float base (int tipo) { return tipo == tKick ? 48.f : tipo == tTom ? 110.f : tipo == tCaja || tipo == tClap ? 185.f : 328.f; }
    static float baja2 (double sr, float s) { return std::exp (-6.9f / (juce::jmax (0.0005f, s) * (float) sr)); }
    void prepararDetalle (double sr)
    {
        const float ms = 0.001f * (float) sr, q = 0.7f + v[aResRuido] * 0.073f; const int n = juce::roundToInt (v[aGolpes]);
        alto.poner (sr, v[aGraveRuido], q); bajo.poner (sr, v[aBrillo], q); cola.poner (sr, v[aBrilloCola], 0.6f); click.poner (sr, v[aClicTono], 0.7f); realce.poner (sr, v[aEqHz], 1.1f); for (auto* f : { &alto, &bajo, &cola, &click, &realce }) f->limpiar();
        golpeN = desde = 0; p1 = p2 = p3 = 0; eTono = eArm = eRuido = eCola = eClic = g1 = g2 = entra = 1; entre = juce::jmax (1, juce::roundToInt (v[aEntre] * ms)); aguanta = (int) (v[aAguante] * ms);
        kTono = baja2 (sr, v[aCaida]); kArm = baja2 (sr, v[aCaeArm]); kRuido = baja2 (sr, v[aCaeRuido]); kCorta = baja2 (sr, juce::jmin (v[aCaeRuido], v[aEntre] * 0.0016f)); kCola = baja2 (sr, v[aCaeCola]); kClic = baja2 (sr, v[aLargoClic] * 0.001f);
        k1 = std::exp (-1.f / (v[aTiempoGolpe] * ms)); k2 = std::exp (-1.f / (v[aTGolpe2] * ms)); kEntra = v[aSube] > 0.01f ? std::exp (-3.f / (v[aSube] * ms)) : 0.f; ganEq = juce::Decibels::decibelsToGain (v[aEq]) - 1.f;
        const float largo = juce::jmax (juce::jmax (v[aNTono] > 0.5f ? v[aCaida] + v[aAguante] * 0.001f : 0.f, juce::jmax (v[aNArm2], v[aNArm3]) > 0.5f ? v[aCaeArm] : 0.f, v[aRuido] > 0.5f ? v[aCaeRuido] + (float) (n - 1) * v[aEntre] * 0.001f : 0.f), v[aCola] > 0.5f ? v[aCaeCola] : 0.f, v[aAtaque] > 0.5f ? v[aLargoClic] * 0.001f : 0.f, 0.03f);
        total = (int) ((0.02f + largo) * (float) sr);
    }
    // Tono con dos caidas de altura y dos tonos mas, ruido con sus dos filtros, cola, clic y golpe seco; luego la salida
    float pasoDetallado (float sr)
    {
        const float dosPi = juce::MathConstants<float>::twoPi, w = azar.nextFloat() * 2.f - 1.f; float x = 0; auto fase01 = [] (double& p, float d) { p += d; p -= std::floor (p); return (float) p; };
        const float nt = v[aNTono] * 0.01f, n2 = v[aNArm2] * 0.01f, n3 = v[aNArm3] * 0.01f, hz = base ((int) v[aTipo]) * std::exp2 (v[aTono] / 12.f + v[aOctava]);
        if (nt > 0.004f || n2 > 0.004f || n3 > 0.004f)
        {
            if ((t & 7) == 0) inc = juce::jmin (0.45f, hz * std::exp2 (v[aGolpe] * 0.05f * g1 + v[aGolpe2] * 0.03f * g2) / sr);
            float a = eTono; if (const float f = v[aForma] * 0.01f; f > 0) { const float l = t < aguanta ? 1.f : juce::jmax (0.f, 1.f - (float) (t - aguanta) / (v[aCaida] * sr)); a += f * (l * std::sqrt (l) - eTono); }
            const float s = fase01 (p1, inc) * dosPi; float onda = std::sin (s); if (const float c = v[aCuerpo] * 0.01f; c > 0) onda += c * (std::tanh (onda * 3.5f) * 0.8f + 0.3f * std::sin (2 * s) - onda);
            x += onda * a * nt; if (n2 > 0.004f) x += n2 * std::sin (dosPi * fase01 (p2, inc * v[aArm2])) * eArm; if (n3 > 0.004f) x += n3 * std::sin (dosPi * fase01 (p3, inc * v[aArm3])) * eArm;
            if (t >= aguanta) eTono *= kTono; eArm *= kArm; g1 *= k1; g2 *= k2;
        }
        auto cuadrado = [] (float p) { return p * p * 0.0001f; };
        if (const float n = cuadrado (v[aRuido]) * 4.f; n > 1e-4f)
        {
            float q = w; if (const float me = v[aMetal] * 0.01f; me > 0) { static const float razones[6] { 1.f, 1.482708f, 1.800292f, 2.546030f, 2.630297f, 3.896736f }; float m = 0; for (size_t i = 0; i < 6; ++i) { metal[i] += juce::jmin (0.45f, razones[i] * hz / sr); metal[i] -= std::floor (metal[i]); m += metal[i] < 0.5f ? 1.f : -1.f; } q = w * (1.f - me) + m * 0.28f * me; }
            const int ultima_ = juce::roundToInt (v[aGolpes]) - 1; if (golpeN < ultima_ && t >= (golpeN + 1) * entre) { ++golpeN; eRuido = 1; desde = t; }
            if (v[aCierre] > 0 && (t & 15) == 0) bajo.poner (sr, juce::jmax (60.f, v[aBrillo] * std::exp2 (-0.06f * v[aCierre] * (1.f - eRuido))), 0.7f + v[aResRuido] * 0.073f);
            float a = eRuido; if (v[aFormaRuido] > 0 && golpeN == ultima_) { const float l = juce::jmax (0.f, 1.f - (float) (t - desde) / (v[aCaeRuido] * sr)); a += v[aFormaRuido] * 0.01f * (l * std::sqrt (l) - eRuido); }
            x += bajo.paso (alto.paso (q).agudo).grave * n * a; eRuido *= golpeN < ultima_ ? kCorta : kRuido;
        }
        if (const float n = cuadrado (v[aCola]) * 4.f; n > 1e-4f) { x += cola.paso (w).grave * n * eCola; eCola *= kCola; }
        if (const float n = cuadrado (v[aAtaque]) * 3.f; n > 1e-4f && eClic > 1e-4f) { x += click.paso (w).agudo * n * eClic; eClic *= kClic; }
        if (const float n = cuadrado (v[aMadera]) * 1.5f; n > 1e-4f && seco > 5e-4f) { faseSeco += v[aClicTono] * (0.6f + 0.4f * seco) / sr; faseSeco -= std::floor (faseSeco); x += std::sin (dosPi * faseSeco) * seco * n; seco *= secoK; }
        x *= juce::jmin (1.f, (float) (t + 1) / juce::jmax (1.f, 0.0003f * sr)); if (kEntra > 0) { entra *= kEntra; x *= 1.f - entra; }
        if (v[aSat] > 0.1f) { const float s = v[aSat] * 0.01f, d = 1.f + s * s * 40.f; x = std::tanh (x * d) / std::tanh (juce::jmin (d, 1.f + s * 3.f)); }
        if (v[aSinGrave] > 21.f) x = f3.paso (x).agudo;
        if (ganEq != 0) x += ganEq * realce.k * realce.paso (x).banda;
        if (v[aParalela] > 0.1f) { const float n = std::abs (x); env += (n - env) * (n > env ? 1.f - std::exp (-1.f / (0.001f * sr)) : 1.f - std::exp (-1.f / (0.09f * sr))); x += x * (env > 0.05f ? std::pow (env / 0.05f, -0.88f) : 1.f) * 7.f * v[aParalela] * 0.01f; }
        return x * juce::jmin (1.f, (float) (total - t) / (0.004f * sr));
    }
    void prepararBarrido (double sr)
    {
        for (auto* f : { &alto, &bajo, &realce }) f->limpiar(); realce.poner (sr, v[aEqHz], 1.1f); ganEq = juce::Decibels::decibelsToGain (v[aEq]) - 1.f; p1 = p2 = p3 = 0; inc = 0; eTono = 0;
    }
    // Ruido y dos tonos por dos filtros que se abren o se cierran, con pulso al compas
    float barridoDetallado (float sr)
    {
        const float dosPi = juce::MathConstants<float>::twoPi, w = azar.nextFloat() * 2.f - 1.f; auto fase01 = [] (double& p, float d) { p += d; p -= std::floor (p); return (float) p; };
        if ((t & 15) == 0)
        {
            const float avance = (float) t / (float) juce::jmax (1, total), u = (int) v[aTipo] == tBajada ? 1.f - avance : avance, q = 0.7f + v[aResRuido] * 0.073f;
            bajo.poner (sr, v[aBrillo] * std::exp2 (-0.08f * v[aCierre] * (1.f - u)), q); alto.poner (sr, v[aGraveRuido] * std::exp2 (0.06f * v[aGolpe2] * (1.f - u)), q);
            inc = juce::jmin (0.45f, 110.f * std::exp2 (v[aTono] / 12.f + v[aOctava] + u * 0.03f * v[aGolpe]) / sr); eTono = std::pow (u, 0.3f + v[aForma] * 0.04f);
            if (v[aHondo] > 0 && v[aPulso] > 0.05f) { const float p = avance * kCompases[(int) v[aLargo]] * v[aPulso]; eTono *= 1.f - v[aHondo] * 0.01f * (p - std::floor (p)); }
        }
        const float c = v[aCuerpo] * 0.01f, a = fase01 (p1, inc), b = fase01 (p2, inc * 1.006f);
        float x = w * v[aRuido] * v[aRuido] * 0.0004f + v[aNTono] * 0.01f * ((a + b - 1.f) * 0.7f * c + (1.f - c) * std::sin (dosPi * a)) + v[aNArm2] * 0.01f * std::sin (dosPi * fase01 (p3, inc * v[aArm2]));
        x = bajo.paso (alto.paso (x).agudo).grave * eTono * juce::jmin (1.f, (float) t / (juce::jmax (4.f, v[aSube]) * 0.001f * sr), (float) (total - t) / (0.01f * sr));
        if (v[aSat] > 0.1f) { const float s = v[aSat] * 0.01f, d = 1.f + s * s * 40.f; x = std::tanh (x * d) / std::tanh (juce::jmin (d, 1.f + s * 3.f)); }
        return ganEq != 0 ? x + ganEq * realce.k * realce.paso (x).banda : x;
    }
    float razon() const { return std::exp2 (v[aTono] / 12.f); }

    // Un toque corto con tono, como la maza en el parche o un palo
    float golpeSeco (float sr) { if (v[aMadera] < 0.1f || seco < 0.0005f) return 0; faseSeco += v[aClicTono] * (0.6f + 0.4f * seco) / sr; faseSeco -= std::floor (faseSeco); return std::sin (juce::MathConstants<float>::twoPi * faseSeco) * seco * v[aMadera] * 0.007f; }
    float paso (double srD)
    {
        if (detalle) return salir (esBarrido ((int) v[aTipo]) ? barridoDetallado ((float) srD) : pasoDetallado ((float) srD), (float) srD);
        const float sr = (float) srD, r = juce::MathConstants<float>::twoPi, blanco = azar.nextFloat() * 2.f - 1.f, seg = (float) t / sr;
        const float mezcla = v[aRuido] * 0.01f, cl = v[aAtaque] * 0.01f, fuerza = v[aGolpe] * 0.01f;
        float x = 0;
        switch ((int) v[aTipo])
        {
            case tKick: case tTom:
            {
                const bool tom = (int) v[aTipo] == tTom;
                const float hz = (tom ? 110.f : 48.f) * razon() * (1.f + golpe * fuerza * (tom ? 2.f : 9.f));
                fase += hz / sr; fase -= std::floor (fase);
                const auto n = f1.paso (blanco);
                float onda = std::sin (r * fase); if (const float c = v[aCuerpo] * 0.01f; c > 0) onda += c * (std::tanh (onda * 3.5f) * 0.8f + 0.3f * std::sin (2 * r * fase) - onda); // armonicos: se oye en altavoces pequenos
                x = onda * amp + golpeSeco (sr) + n.grave * amp * amp * mezcla * 0.6f + f2.paso (blanco).agudo * clic * cl * 0.8f;
                break;
            }
            case tCaja:
            {
                const float hz = 185.f * razon() * (1.f + golpe * fuerza * 1.6f);
                fase += hz / sr; fase2 += hz * 1.78f / sr; fase -= std::floor (fase); fase2 -= std::floor (fase2);
                const float tono = (std::sin (r * fase) + 0.55f * std::sin (r * fase2)) * cuerpo * 0.75f;
                const float alto = f2.paso (blanco).agudo;
                x = tono * (1.f - mezcla * 0.7f) + golpeSeco (sr) + f1.paso (alto).grave * amp * mezcla * 1.3f + alto * clic * cl;
                break;
            }
            case tClap:
            {
                float e = 0;
                for (int i = 0; i < 4; ++i) { const float d = seg - (float) i * (0.007f + 0.008f * fuerza); if (d >= 0) e = juce::jmax (e, std::exp (-d * (i == 3 ? 6.9f / v[aCaida] : 190.f)) * (i == 3 ? 0.8f : 1.f)); }
                const auto n = f1.paso (blanco);
                x = (n.banda * 1.6f + n.agudo * 0.35f * mezcla) * e + blanco * clic * cl * 0.4f;
                break;
            }
            case tHat: case tHatAbierto:
            {
                static const float hz[6] { 205.3f, 304.4f, 369.6f, 522.7f, 540.f, 800.f };
                float m = 0;
                for (size_t i = 0; i < 6; ++i) { metal[i] += hz[i] * 1.6f * razon() / sr; metal[i] -= std::floor (metal[i]); m += metal[i] < 0.5f ? 1.f : -1.f; }
                x = f1.paso (m * 0.28f * (1.f - mezcla) + blanco * mezcla).agudo * amp * 1.1f + f2.paso (blanco).agudo * clic * cl * 0.5f;
                break;
            }
            case tSubida: case tBajada:
            {
                float u = (float) t / (float) juce::jmax (1, total); if ((int) v[aTipo] == tBajada) u = 1.f - u;
                if ((t & 15) == 0) f1.poner (srD, 250.f * std::pow (juce::jmax (1.f, v[aBrillo] / 250.f), u), 1.2f + 2.5f * cl);
                const float hz = 110.f * razon() * std::exp2 (u * 3.f * fuerza);
                fase += hz / sr; fase2 += hz * 1.006f / sr; fase -= std::floor (fase); fase2 -= std::floor (fase2);
                const float bordes = juce::jmin (1.f, (float) t / (0.004f * sr), (float) (total - t) / (0.01f * sr));
                x = f1.paso ((blanco * mezcla + (fase + fase2 - 1.f) * 0.7f * (1.f - mezcla))).grave * std::pow (u, 1.4f) * bordes;
                break;
            }
            case tSample:
            {
                const auto& a = muestra->audio; const int i = (int) pos, n = a.getNumSamples();
                if (i + 1 < n)
                {
                    const float q = (float) (pos - i); float s = 0;
                    for (int c = 0; c < a.getNumChannels(); ++c) s += a.getSample (c, i) + q * (a.getSample (c, i + 1) - a.getSample (c, i));
                    x = f1.paso (s / (float) a.getNumChannels()).grave * juce::jmin (1.f, (float) (total - t) / (0.01f * sr));
                }
                pos += muestra->sr / srD * razon();
                break;
            }
        }
        if (t >= aguanta) { amp *= ampK; cuerpo *= cuerpoK; } golpe *= golpeK; clic *= clicK; seco *= secoK;
        x *= juce::jmin (1.f, (float) (t + 1) / (0.0007f * sr));
        if (v[aSat] > 0.1f) { const float s = v[aSat] * 0.01f, d = 1.f + s * s * 40.f; x = std::tanh (x * d) / std::tanh (juce::jmin (d, 1.f + s * 3.f)); }
        if (v[aSinGrave] > 21.f) x = f3.paso (x).agudo;
        if (v[aParalela] > 0.1f) // Copia muy comprimida que se suma a la original
        {
            const float n = std::abs (x); env += (n - env) * (n > env ? 1.f - std::exp (-1.f / (0.001f * sr)) : 1.f - std::exp (-1.f / (0.09f * sr)));
            const float umbral = 0.05f, gan = env > umbral ? std::pow (env / umbral, -0.88f) : 1.f;
            x += x * gan * 7.f * v[aParalela] * 0.01f;
        }
        return salir (x, sr);
    }
    float salir (float x, float sr)
    {
        x *= vel * corte;
        if (corte < 1.f) corte *= std::exp (-1.f / (0.004f * sr));
        if (std::abs (resto) > 1.0e-5f) { x += resto; resto *= std::exp (-1.f / (0.0015f * sr)); } else resto = 0;
        ultima = x;
        if (++t >= total || corte < 0.001f) { activa = false; }
        return x;
    }
};

using Patron = std::array<std::array<std::atomic<juce::uint8>, kPasos>, kPads>;

struct Motor
{
    double sr = 44100; std::array<Voz, kPads + 1> voces; // la ultima es para escuchar sonidos de la lista
    juce::Reverb sala;
    float puerta = 0; int abierta = 0; juce::AudioBuffer<float> envio, seco;
    std::array<std::atomic<float>, kPads + 1> luz {}; std::array<float, kPads + 1> nivel {}, nivelAhora {}; // el volumen de cada pista, en vivo
    Motor() { nivel.fill (1.f); nivelAhora.fill (1.f); }

    void preparar (double s, int bloque)
    {
        sr = s; envio.setSize (2, juce::jmax (32, bloque)); seco.setSize (2, juce::jmax (32, bloque)); sala.setSampleRate (s); parar();
    }
    void parar() { for (auto& v : voces) { v.activa = false; v.resto = 0; } sala.reset(); puerta = 0; abierta = 0; }

    void tocar (int pad, const std::array<float, kAjustes>& a, float vel, double bpm, float corteMs, std::shared_ptr<Muestra> m)
    {
        const int tipo = (int) a[aTipo];
        if (tipo == tSample && m == nullptr) return;
        if (tipo == tHat) for (auto& v : voces) if (v.activa && (int) v.v[aTipo] == tHatAbierto) v.corte = 0.999f;
        if (! voces[(size_t) pad].activa) nivelAhora[(size_t) pad] = nivel[(size_t) pad]; // en silencio no hace falta ir poco a poco
        voces[(size_t) pad].tocar (sr, a, vel, bpm, std::move (m));
        if (a[aReverb] > 0.1f) abierta = (int) (corteMs * 0.001f * (float) sr);
        luz[(size_t) pad].store (1.f);
    }
    // Suma n muestras a la salida
    void render (float* L, float* R, int n, float tamano, float corteMs)
    {
        envio.clear (0, n);
        auto* el = envio.getWritePointer (0); auto* er = envio.getWritePointer (1);
        const float lento = 1.f - std::exp (-1.f / (0.008f * (float) sr));
        for (size_t q = 0; q < voces.size(); ++q)
        {
            auto& voz = voces[q]; auto& z = nivelAhora[q]; const float meta = nivel[q]; if (! voz.activa) { z = meta; continue; }
            const float g = juce::Decibels::decibelsToGain (voz.v[aVol], -39.9f), p = (voz.v[aPan] * 0.01f + 1.f) * juce::MathConstants<float>::pi * 0.25f;
            const float gl = g * std::cos (p) * 1.4142f, gr = g * std::sin (p) * 1.4142f, s = voz.v[aReverb] * 0.01f;
            for (int i = 0; i < n && voz.activa; ++i) { z += (meta - z) * lento; const float x = voz.paso (sr) * z; L[i] += x * gl; R[i] += x * gr; el[i] += x * gl * s; er[i] += x * gr * s; }
        }
        juce::Reverb::Parameters q; q.roomSize = 0.4f + 0.55f * tamano * 0.01f; q.damping = 0.25f; q.wetLevel = 0.55f; q.dryLevel = 0; q.width = 1;
        sala.setParameters (q); sala.processStereo (el, er, n);
        const float sube = 1.f - std::exp (-1.f / (0.002f * (float) sr)), corta = 1.f - std::exp (-1.f / (0.012f * (float) sr)), libre = 1.f - std::exp (-1.f / (1.2f * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            const bool on = abierta > 0; if (on) --abierta;
            puerta += ((on ? 1.f : 0.f) - puerta) * (on ? sube : corteMs > 1450.f ? libre : corta); // al maximo la cola queda natural
            L[i] += std::tanh (el[i] * 1.6f) * puerta; R[i] += std::tanh (er[i] * 1.6f) * puerta;
        }
    }
};
}
