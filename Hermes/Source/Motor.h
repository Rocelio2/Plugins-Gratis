#pragma once
#include "Voz.h"
#include "../../Polytheist/Source/ReverbEngine.h"

// El sintetizador que "habla", los efectos y el repaso final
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
    void campana (double hz, double db, double q, double fs) { const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * tope (hz, fs) / fs, a = std::sin (w) / (2 * q), c = std::cos (w); fijar (1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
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

struct Notas { std::array<double, 8> hz {}; std::array<float, 8> vol {}; }; // hasta 8 a la vez; vol 0: soltada

struct Timbre { int onda = 0, unison = 1; float detune = 0.3f, sub = 0, ruido = 0, glide = 0, vibrato = 0, velVib = 5.5f; };

class Portador // El sonido del teclado que luego habla
{
public:
    void preparar (double s) { fs = s; for (auto& v : voces) v = {}; lfo = 0; std::uint32_t r = 7; for (auto& v : voces) for (auto& f : v.fase) { r = r * 1664525u + 1013904223u; f = (r >> 8) / 16777216.0; } }
    void sonar (const Notas& q, const Timbre& t, float* izq, float* der, int n)
    {
        const int u = t.detune < 0.005f ? 1 : juce::jlimit (1, 7, t.unison); const float sube = suave (0.004, fs), baja = suave (0.05, fs), desl = t.glide < 0.002f ? 1.f : suave (t.glide * 0.4, fs); const float norma = 0.5f / std::sqrt ((float) u);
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

// Tanh sin rasgar los agudos: usa la media de la curva entre una muestra y la siguiente
struct Curva
{
    double x1 = 0, F1 = 0; static double F (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }
    float pasar (float x) { const double f = F (x), d = x - x1, y = std::abs (d) < 1e-4 ? std::tanh (0.5 * (x + x1)) : (f - F1) / d; x1 = x; F1 = f; return (float) y; }
};
inline float rodilla (float sobre, float ancha) { return sobre <= -ancha * 0.5f ? 0.f : sobre >= ancha * 0.5f ? sobre : (sobre + ancha * 0.5f) * (sobre + ancha * 0.5f) / (2.f * ancha); }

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
        float puerta = 0, eses = 0, filtro = 0, filtroMueve = 0, bits = 0, tarta = 0, tartaSeg = 0.12f, chorus = 0, flanger = 0, phaser = 0, ancho = 1, rpre = 0, brilla = 0, aparta = 0; int rtipo = 0;
        float mRobot = 1, mRadio = 1, mSat = 1, mEq = 1, mComp = 1, mTemblor = 1, mPuerta = 1, mEses = 1, mFiltro = 1, mBits = 1, mTarta = 1, mChorus = 1, mFlanger = 1, mPhaser = 1; }; // cuanto se oye de cada efecto
    void preparar (double s)
    {
        coros.preparar (s); for (auto& d : flan) { d.allocate ((int) (s * 0.02)); d.clear(); } sube.allocate ((int) (s * 0.12)); sube.clear(); for (auto& t : trozo) t.assign ((size_t) (s * 0.52), 0.f); van = 0; repite = lleno = false; seguidas = 0; abre = 1; oye = ed = et = voz = 0; fz = {}; fl = ff = fm = fs8 = 0; vf = 0; for (int c = 0; c < 2; ++c) { es[c].alto (5200, 0.7, s); fil[c].limpiar(); es[c].limpiar(); } sf.bajo (6500, 0.7, s); sf.limpiar(); sh.alto (250, 0.7, s); sh.limpiar(); brillo = 0;
        fs = s; for (auto& d : eco) { d.allocate ((int) (s * 1.7)); d.clear(); } sala.prepare (s); for (int c = 0; c < 2; ++c) { ra[c].alto (420, 0.8, s); rb[c].bajo (3100, 0.9, s); rc[c].banda (1500, 0.8, s); eh[c].alto (180, 0.7, s); el[c].bajo (5200, 0.7, s); for (auto* q : { &ra[c], &rb[c], &rc[c], &eh[c], &el[c], &bajo[c], &alto[c] }) q->limpiar(); } for (int c = 0; c < 2; ++c) cr[c] = cs[c] = {}; fr = ft = 0; nivel = 0; dt = -1; gAntes = aAntes = -100; }
    void pasar (float* l, float* r, int n, const Ajuste& a)
    {
        if (a.graves != gAntes) { gAntes = a.graves; for (auto& q : bajo) q.estante (190, a.graves, false, fs); } if (a.agudos != aAntes) { aAntes = a.agudos; for (auto& q : alto) q.estante (4200, a.agudos, true, fs); }
        static const int tipos[] { 0, 0, 1, 2, 3, 4, 5, 8 }; ReverbParams p; p.type = a.rtipo > 0 ? tipos[juce::jlimit (1, 7, a.rtipo)] : a.rtam > 0.8f ? 4 : 0; p.size = a.rtam; p.decay = 0.4f + a.rtam * a.rtam * 6.5f; p.preDelayMs = juce::jmin (200.f, 12.f + 30.f * a.rtam + a.rpre); p.warmth = 0.85f - 0.7f * a.rbrillo; p.highCutHz = 3000.f + 11000.f * a.rbrillo; p.lowCutHz = 170; sala.setParams (p);
        const float meta = juce::jlimit (0.01f, 1.6f, a.dt) * (float) fs; if (dt < 0) dt = meta; const float baja = suave (0.12, fs), sube = suave (0.004, fs), sube_ = suave (0.005, fs), aparte = suave (0.35, fs), lento = suave (0.08, fs), empuje = 1.f + 11.f * a.sat * a.sat + 1.5f * a.sat;
        antesDe (l, r, n, a);
        for (int i = 0; i < n; ++i)
        {
            float x[2] { l[i], r[i] }; fr += a.robotHz / fs; if (fr > 1) fr -= 1; ft += a.temblorHz / fs; if (ft > 1) ft -= 1; const float anillo = (float) std::sin (2 * kPi * fr), tr = 1.f - a.mTemblor * a.temblor * (0.5f + 0.5f * (float) std::sin (2 * kPi * ft));
            for (int c = 0; c < 2; ++c)
            {
                float y = x[c]; y += a.mRobot * a.robot * (y * anillo * 1.4f - y); if (a.radio > 0) { const float q = rb[c].pasar (ra[c].pasar (y)); const float z = cr[c].pasar ((q + 0.8f * rc[c].pasar (q)) * (2.f + 5.f * a.radio)) * 0.5f; y += a.mRadio * a.radio * (z - y); }
                if (a.sat > 0) { const float z = (cs[c].pasar (y * empuje + 0.12f * a.sat) - std::tanh (0.12f * a.sat)) / std::pow (empuje, 0.62f); y += a.mSat * juce::jmin (1.f, a.sat * 3.f) * (z - y); } x[c] = y + a.mEq * (alto[c].pasar (bajo[c].pasar (y)) - y);
            }
            const float m = juce::jmax (std::abs (x[0]), std::abs (x[1])); nivel += (m > nivel ? sube : baja) * (m - nivel); if (a.comp > 0) { const float db = juce::Decibels::gainToDecibels (nivel, -80.f), umbral = -14.f - 16.f * a.comp, pasa = rodilla (db - umbral, 10.f), g = 1.f + a.mComp * (juce::Decibels::decibelsToGain (-pasa * (0.35f + 0.45f * a.comp) + 9.f * a.comp) - 1.f); x[0] *= g; x[1] *= g; }
            x[0] *= tr; x[1] *= tr; if (a.flanger > 0 || a.phaser > 0) modula (x, a); if (a.chorus > 0) { const float s0 = x[0], s1 = x[1]; coros.pasar (&x[0], &x[1], 1, 0, a.chorus); x[0] = s0 + a.mChorus * (x[0] - s0); x[1] = s1 + a.mChorus * (x[1] - s1); } dt += lento * (meta - dt); const float e0 = eco[0].read (1.f + dt), e1 = eco[1].read (1.f + dt), entra = a.dmix > 0 ? 1.f : 0.f;
            if (a.ping) { eco[0].push (el[0].pasar (eh[0].pasar (entra * 0.5f * (x[0] + x[1]) + a.dfb * e1))); eco[1].push (el[1].pasar (eh[1].pasar (e0 * juce::jmax (0.3f, a.dfb)))); } else { eco[0].push (el[0].pasar (eh[0].pasar (entra * x[0] + a.dfb * e0))); eco[1].push (el[1].pasar (eh[1].pasar (entra * x[1] + a.dfb * e1))); }
            const float queda_ = 1.f - a.dmix * a.dmix * a.dmix * a.dmix, y0 = x[0] * queda_ + a.dmix * e0, y1 = x[1] * queda_ + a.dmix * e1; float s0 = 0, s1 = 0; sala.process (a.rmix > 0 ? y0 + brillo : 0.f, a.rmix > 0 ? y1 + brillo : 0.f, s0, s1); if (a.brilla > 0) brillo = std::tanh (octava (0.5f * (s0 + s1))) * 0.55f * a.brilla; else brillo = 0; if (a.aparta > 0) { voz += (std::abs (x[0]) + std::abs (x[1]) > voz ? sube_ : aparte) * (std::abs (x[0]) + std::abs (x[1]) - voz); const float q = 1.f - a.aparta * 0.9f * juce::jmin (1.f, voz * 3.f); s0 *= q; s1 *= q; } const float seco = 1.f - a.rmix * a.rmix * a.rmix * a.rmix; l[i] = y0 * seco + s0 * a.rmix * 1.3f; r[i] = y1 * seco + s1 * a.rmix * 1.3f;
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
            float x[2] { l[i], r[i] }; if (a.puerta > 0) { const float m = juce::jmax (std::abs (x[0]), std::abs (x[1])); oye = juce::jmax (m, oye * (1.f - oir)); const float q = oye > umbral ? 1.f : 0.04f; abre += (q > abre ? abrir : cerrar) * (q - abre); const float g = 1.f + a.mPuerta * (abre - 1.f); x[0] *= g; x[1] *= g; }
            if (a.eses > 0) { const float h[2] { es[0].pasar (x[0]), es[1].pasar (x[1]) }; ed += agil * (h[0] * h[0] + h[1] * h[1] - ed); et += agil * (x[0] * x[0] + x[1] * x[1] - et); const float q = a.mEses * a.eses * 0.9f * juce::jlimit (0.f, 1.f, (ed / (et + 1e-9f) - 0.2f) / 0.35f); x[0] -= q * h[0]; x[1] -= q * h[1]; }
            if (a.tarta > 0)
            {
                if (van >= largo) { van = 0; azar = azar * 1664525u + 1013904223u; const bool otra = lleno && seguidas < 4 && (float) (azar >> 8) / 16777216.f < a.tarta; seguidas = otra ? seguidas + 1 : 0; repite = otra; if (! otra) lleno = true; } const auto k = (size_t) van; const float borde = juce::jmin (1.f, (float) juce::jmin (van, largo - 1 - van) / (float) rampa);
                for (int c = 0; c < 2; ++c) { const float s = x[c]; if (repite) x[c] = trozo[(size_t) c][k] * borde; else { trozo[(size_t) c][k] = x[c]; if (seguidas == 0 && lleno && van < rampa) x[c] *= borde; } x[c] = s + a.mTarta * (x[c] - s); } ++van;
            }
            if (a.bits > 0) { fs8 += 1.f; if (fs8 >= cada) { fs8 -= cada; for (int c = 0; c < 2; ++c) queda[c] = std::round (x[c] * pasos) / pasos; } for (int c = 0; c < 2; ++c) x[c] += a.mBits * tapa * (queda[c] - x[c]); }
            if (filtra) for (int c = 0; c < 2; ++c) x[c] += a.mFiltro * (fil[c].pasar (x[c]) - x[c]); l[i] = x[0]; r[i] = x[1];
        }
    }
    void modula (float* x, const Ajuste& a)
    {
        fl += 0.23 / fs; if (fl > 1) fl -= 1; ff += 0.37 / fs; if (ff > 1) ff -= 1;
        for (int c = 0; c < 2; ++c)
        {
            const double lado = c * 0.25; if (a.flanger > 0) { const float ms = (float) (fs * 0.001 * (3.2 + 2.7 * std::sin (2 * kPi * (fl + lado)))), q = flan[(size_t) c].read (ms); flan[(size_t) c].push (std::tanh (x[c] + 0.6f * a.flanger * q)); x[c] += a.mFlanger * ((x[c] + 0.8f * a.flanger * q) / (1.f + 0.4f * a.flanger) - x[c]); }
            if (a.phaser > 0) { const float t = (float) std::tan (kPi * juce::jmin (0.4, 700.0 * std::pow (2.0, 1.7 * std::sin (2 * kPi * (ff + lado))) / fs)), k = (t - 1.f) / (t + 1.f); auto& z = fz[(size_t) c]; float y = x[c] + 0.45f * a.phaser * z[6]; for (int e = 0; e < 6; ++e) { const float s = k * y + z[(size_t) e]; z[(size_t) e] = y - k * s; y = s; } z[6] = std::tanh (y); x[c] += a.mPhaser * ((x[c] + 0.9f * a.phaser * y) / (1.f + 0.35f * a.phaser) - x[c]); }
        }
    }
    // Una octava arriba, con dos lecturas que se turnan
    float octava (float x)
    {
        sube.push (sh.pasar (x)); const double largo = fs * 0.09; ft8 += 1.0 / largo; if (ft8 >= 1) ft8 -= 1; float y = 0; for (int k = 0; k < 2; ++k) { double q = ft8 + 0.5 * k; if (q >= 1) q -= 1; y += sube.read (2.f + (float) ((1.0 - q) * largo)) * (float) std::sin (kPi * q); } return sf.pasar (y);
    }
    Grupo coros; std::array<ReverbEngine::Delay, 2> flan; ReverbEngine::Delay sube; std::array<std::vector<float>, 2> trozo; std::array<std::array<float, 7>, 2> fz {}; Biq es[2], fil[2], sf, sh; float queda[2] { 0, 0 }, abre = 1, oye = 0, ed = 0, et = 0, voz = 0, vf = 0, brillo = 0, fs8 = 0; double fl = 0, ff = 0, fm = 0, ft8 = 0; int van = 0, seguidas = 0; bool repite = false, lleno = false; std::uint32_t azar = 21;
    double fs = 48000, fr = 0, ft = 0; ReverbEngine sala; std::array<ReverbEngine::Delay, 2> eco; Curva cr[2], cs[2]; Biq ra[2], rb[2], rc[2], eh[2], el[2], bajo[2], alto[2]; float nivel = 0, dt = -1, gAntes = -100, aAntes = -100;
};

// El repaso final: un ecualizador de cinco mandos y un compresor suave, pensado para voz. Nunca aprieta mas de 6 dB
class Pulir
{
public:
    struct Ajuste { bool eq = false, comp = false; float corte = 20, cuerpo = 0, caja = 0, presencia = 0, aire = 0, mEq = 1, cuanto = 0, rapido = 0.5f, sube = 0, mComp = 1; };
    void preparar (double s) { fs = s; hecho = {}; hecho.corte = -1; for (auto& c : f) for (auto& q : c) q.limpiar(); nivel = 0; baja = 0; }
    void pasar (float* l, float* r, int n, const Ajuste& a)
    {
        const bool eq = a.eq && a.mEq > 0 && (a.corte > 21 || a.cuerpo != 0 || a.caja != 0 || a.presencia != 0 || a.aire != 0); if (eq)
        {
            if (a.corte != hecho.corte || a.cuerpo != hecho.cuerpo || a.caja != hecho.caja || a.presencia != hecho.presencia || a.aire != hecho.aire) { hecho = a; for (auto& c : f) { if (a.corte > 21) c[0].alto (a.corte, 0.707, fs); else c[0].fijar (1, 0, 0, 1, 0, 0); c[1].campana (170, a.cuerpo, 0.8, fs); c[2].campana (380, a.caja, 1.1, fs); c[3].campana (3200, a.presencia, 0.8, fs); c[4].estante (9500, a.aire, true, fs); } }
            float* x[2] { l, r }; for (size_t c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { float y = x[c][i]; for (auto& q : f[c]) y = q.pasar (y); x[c][i] += a.mEq * (y - x[c][i]); }
        }
        if (! a.comp || a.cuanto <= 0) { baja = 0; nivel = 0; return; }
        const float umbral = -18.f - 12.f * a.cuanto, pende = 1.f - 1.f / (1.5f + a.cuanto), entra = suave (0.012, fs), suelta = suave (0.25 - 0.17 * a.rapido, fs), compensa = juce::Decibels::decibelsToGain (0.7f * tope (rodilla (-14.f - umbral, 10.f) * pende) + a.sube); float mas = 0;
        for (int i = 0; i < n; ++i)
        {
            const float m = juce::jmax (std::abs (l[i]), std::abs (r[i])); pico = juce::jmax (m, pico * cae()); const float quita = tope (rodilla (juce::Decibels::gainToDecibels (pico, -90.f) - umbral, 10.f) * pende); nivel += (quita > nivel ? entra : suelta) * (quita - nivel); mas = juce::jmax (mas, nivel);
            const float g = 1.f + a.mComp * (std::exp (-0.1151293f * nivel) * compensa - 1.f); l[i] *= g; r[i] *= g;
        }
        baja = mas;
    }
    std::atomic<float> baja { 0 }; // cuantos dB aprieta ahora, para dibujarlo
private:
    static float tope (float db) { return 6.f * std::tanh (db / 6.f); } float cae() const { return (float) (1.0 - 1.0 / (0.02 * fs)); }
    std::array<std::array<Biq, 5>, 2> f; Ajuste hecho; double fs = 48000; float nivel = 0, pico = 0;
};
}
