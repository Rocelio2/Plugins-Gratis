#pragma once
#include "Voz.h"
#include "../../Comun/Notas.h"

// Oir donde estan los golpes, calcular el tempo y repartir los trozos. Todo esto pasa al cargar, no al sonar
namespace dioniso
{
enum Corte { cGolpes, cTempo, cPartes, cMano, kCortes };
struct Division { const char* nombre; double negras; };
inline const std::vector<Division>& divisiones() { static const std::vector<Division> d { { "4 compases", 16 }, { "2 compases", 8 }, { "1 compás", 4 }, { "1/2", 2 }, { "1/4", 1 }, { "1/4 tresillo", 2.0 / 3 }, { "1/8", 0.5 }, { "1/8 tresillo", 1.0 / 3 }, { "1/16", 0.25 } }; return d; }

// Mueve un corte al cruce por cero mas cercano, para que no haga clic
inline double alCero (const Muestra& m, double en, int radio)
{
    const auto *a = m.canal (0), *b = m.canal (1); const int c = juce::jlimit (0, juce::jmax (0, m.n - 2), (int) en); if (c == 0) return 0; int mejor = c; float menos = 1e9f;
    for (int d = 0; d <= radio; ++d) for (int s : { -1, 1 }) { const int k = c + s * d; if (k < 1 || k >= m.n - 1) continue; const float x = a[k] + b[k], y = a[k - 1] + b[k - 1], v = std::abs (x) + (x * y <= 0 ? 0.f : 0.05f) + 0.02f * (float) d / (float) radio; if (v < menos) { menos = v; mejor = k; } } return mejor;
}

inline void analizar (Muestra& m) // golpes, tempo y dibujo
{
    const int q = juce::jlimit (1, 6000, m.n / 32); m.dibujo.assign ((size_t) q, 0.f); const auto *a = m.canal (0), *b = m.canal (1); float tope = 0; for (int i = 0; i < q; ++i) { const int d = (int) ((juce::int64) i * m.n / q), h = juce::jmin (m.n, juce::jmax (d + 1, (int) ((juce::int64) (i + 1) * m.n / q))); float v = 0; for (int k = d; k < h; ++k) v = juce::jmax (v, std::abs (a[k]), std::abs (b[k])); m.dibujo[(size_t) i] = v; tope = juce::jmax (tope, v); } m.golpes.clear(); if (m.n < 2048 || tope < 1e-4f) return;
    const int tam = m.sr > 60000 ? 2048 : 1024, salto = tam / 4, cuadros = m.n / salto + 1; Fft f; f.preparar (tam); std::vector<float> re ((size_t) tam), im ((size_t) tam), antes ((size_t) (tam / 2), 0.f), v ((size_t) tam), flujo ((size_t) cuadros, 0.f); for (int i = 0; i < tam; ++i) v[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * i / tam)); const float esc = 60.f / (tope * (float) tam * 0.25f); float fuerte = 0;
    for (int c = 0; c < cuadros; ++c)
    {
        const int d = c * salto - tam / 2; for (int i = 0; i < tam; ++i) { const int k = d + i; re[(size_t) i] = k >= 0 && k < m.n ? 0.5f * (a[k] + b[k]) * v[(size_t) i] : 0.f; im[(size_t) i] = 0; } f.directa (re.data(), im.data()); float s = 0; for (int i = 0; i < tam; ++i) { const int k = d + i; if (k >= 0 && k < m.n) { const float x = 0.5f * (a[k] + b[k]) * v[(size_t) i]; s += x * x; } } const float ahora = std::log (1.f + 30.f * std::sqrt (s / (float) tam) / tope), sube = juce::jmax (0.f, ahora - fuerte); fuerte = ahora; s = 0;
        for (int k = 1; k < tam / 2; ++k) { const auto i = (size_t) k; const float g = std::log (1.f + esc * std::sqrt (re[i] * re[i] + im[i] * im[i])); s += juce::jmax (0.f, g - antes[i]); antes[i] = g; } flujo[(size_t) c] = s / (float) (tam / 2) + 0.5f * sube; // cambio de color y subida de volumen
    }
    // Un golpe es un pico que sobresale de lo que tiene cerca
    const double fps = m.sr / salto; const int cerca = (int) (fps * 0.12), hueco = juce::jmax (2, (int) (fps * 0.05)); std::vector<float> limpio (flujo.size(), 0.f); float mayor = 1e-6f; for (int c = 0; c < cuadros; ++c) { float s = 0; int n = 0; for (int k = juce::jmax (0, c - cerca); k <= juce::jmin (cuadros - 1, c + cerca); ++k) { s += flujo[(size_t) k]; ++n; } limpio[(size_t) c] = juce::jmax (0.f, flujo[(size_t) c] - 1.15f * s / (float) n); mayor = juce::jmax (mayor, limpio[(size_t) c]); }
    for (int c = 0; c < cuadros; ++c)
    {
        const float x = limpio[(size_t) c] / mayor; if (x < 0.02f) continue; bool pico = true; for (int k = juce::jmax (0, c - hueco); k <= juce::jmin (cuadros - 1, c + hueco) && pico; ++k) pico = k < c ? limpio[(size_t) k] < limpio[(size_t) c] : limpio[(size_t) k] <= limpio[(size_t) c]; if (! pico) continue;
        // Afinar: el momento en que la energia arranca, no el centro del cuadro
        const int paso = juce::jmax (8, (int) (m.sr * 0.001)), d = juce::jmax (0, c * salto - tam / 2), h = juce::jmin (m.n, c * salto + tam / 2); std::vector<float> e; for (int k = d; k + paso <= h; k += paso) { float s = 0; for (int i = 0; i < paso; ++i) { const float y = a[k + i] + b[k + i], z = k + i > 0 ? a[k + i - 1] + b[k + i - 1] : 0.f; s += (y - z) * (y - z) + 0.05f * y * y; } e.push_back (s); }
        int cual = 0; float sube = 0; for (int k = 0; k < (int) e.size(); ++k) { float base = 0; int n = 0; for (int j = juce::jmax (0, k - 4); j < k; ++j) { base += e[(size_t) j]; ++n; } const float w = e[(size_t) k] - (n > 0 ? base / (float) n : 0.f); if (w > sube) { sube = w; cual = k; } } while (cual > 0 && e[(size_t) cual - 1] > 0.25f * e[(size_t) cual] && e[(size_t) cual - 1] < e[(size_t) cual]) --cual;
        const double en = alCero (m, juce::jmax (0, d + cual * paso - paso / 2), paso); if (m.golpes.empty() || en - m.golpes.back().en > 0.045 * m.sr) m.golpes.push_back ({ en, x });
    }
    // Tempo: por el nombre del archivo, o por como se repiten los golpes. Un bucle suele durar un numero redondo de pulsos
    const auto bajo = m.nombre.toLowerCase(); if (const int k = bajo.indexOf ("bpm"); k >= 0) { auto izq = bajo.substring (0, k).trimCharactersAtEnd (" _-"), n = izq.fromLastOccurrenceOf (" ", false, false).fromLastOccurrenceOf ("_", false, false).fromLastOccurrenceOf ("-", false, false).retainCharacters ("0123456789."); if (n.getDoubleValue() >= 40 && n.getDoubleValue() <= 240) { m.bpm = n.getDoubleValue(); return; } }
    auto parecido = [&] (double lag) { double s = 0; int n = 0; const int k = (int) lag; const float g = (float) (lag - k); for (int c = 0; c + k + 1 < cuadros; ++c) { s += limpio[(size_t) c] * ((1 - g) * limpio[(size_t) (c + k)] + g * limpio[(size_t) (c + k + 1)]); ++n; } return n > 0 ? s / n : 0.0; }; auto nota = [&] (double bpm) { const double l = fps * 60 / bpm, w = std::log2 (bpm / 115) / 0.75; return (parecido (l) + 0.6 * parecido (l * 2) + 0.4 * parecido (l * 4) + 0.25 * parecido (l * 0.5)) * std::exp (-0.5 * w * w); };
    double mejor = -1, bpm = 120; for (double x = 70; x < 180; x *= 1.004) if (const double s = nota (x); s > mejor) { mejor = s; bpm = x; } const double dura = m.segundos(); if (dura < 45) for (int n = 1; n <= 128; ++n) { const double x = 60 * n / dura; if (x < 70 || x > 180) continue; const double s = nota (x) * (n % 16 == 0 ? 1.4 : n % 8 == 0 ? 1.35 : n % 4 == 0 ? 1.25 : 0.95) + 1e-12 * n; if (s >= mejor) { mejor = s; bpm = x; } } m.bpm = std::round (bpm * 100) / 100;
}

inline std::vector<Trozo> cortar (const Muestra& m, int como, float sensibilidad, int division, int partes)
{
    std::vector<double> en; const int radio = juce::jmax (4, (int) (m.sr * 0.0015)); if (como == cGolpes) { const float tope = std::pow (1.f - juce::jlimit (0.f, 100.f, sensibilidad) * 0.01f, 2.f) * 0.85f + 0.02f; for (auto& g : m.golpes) if (g.fuerza >= tope) en.push_back (g.en); while ((int) en.size() > kMaxTrozos) { size_t flojo = 1; float v = 9; for (size_t i = 1; i < en.size(); ++i) for (auto& g : m.golpes) if (g.en == en[i] && g.fuerza < v) { v = g.fuerza; flojo = i; } en.erase (en.begin() + (int) flojo); } }
    else if (como == cTempo) { const double paso = divisiones()[(size_t) juce::jlimit (0, (int) divisiones().size() - 1, division)].negras * 60 / m.bpm * m.sr; double ini = 0; for (auto& g : m.golpes) if (g.fuerza > 0.25f) { ini = g.en; break; } if (ini > 0.12 * m.sr) { while (ini >= paso) ini -= paso; if (ini > paso * 0.9) ini = 0; } else ini = 0; if (paso > 64) for (double x = ini; x < m.n - paso * 0.2 && (int) en.size() < kMaxTrozos; x += paso) en.push_back (x < 1 ? 0 : alCero (m, x, radio)); }
    else if (como == cPartes) { const int p = juce::jlimit (1, kMaxTrozos, partes); for (int i = 0; i < p; ++i) en.push_back (i == 0 ? 0 : alCero (m, (double) i * m.n / p, radio)); }
    if (en.empty()) en.push_back (0); std::vector<Trozo> t; for (size_t i = 0; i < en.size(); ++i) { Trozo x; x.ini = en[i]; x.fin = i + 1 < en.size() ? en[i + 1] : m.n; if (x.fin - x.ini >= 32) t.push_back (x); } return t;
}

// Una voz hecha con ruido y filtros, para probar sin buscar un audio
inline std::shared_ptr<Muestra> vozDeEjemplo()
{
    const double sr = 48000; const int n = 48000 * 4; juce::AudioBuffer<float> b (2, n); b.clear(); static const int tonos[8] { 57, 60, 64, 62, 60, 55, 57, 52 }; static const double voc[5][3] { { 800, 1200, 2700 }, { 450, 1900, 2600 }, { 320, 2300, 3100 }, { 480, 850, 2500 }, { 350, 750, 2400 } }; static const int cual[8] { 0, 3, 1, 0, 4, 1, 0, 3 }; juce::Random r (7);
    for (int s = 0; s < 8; ++s)
    {
        const double f0 = 440 * std::pow (2.0, (tonos[s] - 69) / 12.0), dur = s % 4 == 3 ? 0.44 : 0.36; double fase = 0; struct Res { double b0 = 0, a1 = 0, a2 = 0, y1 = 0, y2 = 0; } f[4]; const double fr[4] { voc[cual[s]][0], voc[cual[s]][1], voc[cual[s]][2], 3600 }, an[4] { 80, 100, 140, 220 }, pe[4] { 1, 0.6, 0.35, 0.12 }; for (int k = 0; k < 4; ++k) { const double q = std::exp (-kPi * an[k] / sr); f[k].a1 = 2 * q * std::cos (2 * kPi * fr[k] / sr); f[k].a2 = -q * q; f[k].b0 = (1 - q) * pe[k] * 2; }
        double antes = 0; for (int i = 0; i < (int) (dur * sr); ++i) { const double t = i / sr, env = juce::jmin (1.0, t / 0.012) * juce::jmin (1.0, (dur - t) / 0.06), vib = 1 + 0.008 * std::sin (2 * kPi * 5.5 * t) * juce::jmin (1.0, t * 5); fase += f0 * vib / sr; fase -= std::floor (fase); const double g = fase < 0.6 ? 0.5 * (1 - std::cos (kPi * fase / 0.6)) : juce::jmax (0.0, std::cos (kPi * (fase - 0.6) / 0.32) * (fase < 0.76 ? 1 : 0)), exc = (g - antes) * 10 + (r.nextDouble() - 0.5) * 0.05; antes = g; double y = 0; for (auto& q : f) { const double v = q.b0 * exc + q.a1 * q.y1 + q.a2 * q.y2; q.y2 = q.y1; q.y1 = v; y += v; } const double soplo = t < 0.03 ? (r.nextDouble() - 0.5) * 0.5 * (1 - t / 0.03) : 0; const int en = s * 24000 + i; for (int c = 0; c < 2; ++c) b.setSample (c, en, (float) (y * env + soplo * 0.35)); }
    }
    b.applyGain (0.7f / juce::jmax (0.001f, b.getMagnitude (0, n))); auto m = std::make_shared<Muestra>(); m->poner (b, sr); m->nombre = "Voz de ejemplo"; analizar (*m); m->bpm = 120; return m;
}

// Los trozos escritos como notas, en su sitio o jugando con ellos
enum Orden { oIgual, oAzar, oRepetir, oTartamudeo, oReves, oSaltos, kOrdenes };
inline const char* nombreOrden (int o) { static const char* n[] { "En su orden", "Al azar", "Repetir cada trozo", "Tartamudeo al final", "Del final al principio", "Uno sí y uno no" }; return n[juce::jlimit (0, (int) kOrdenes - 1, o)]; }
inline std::vector<olimpo::Nota> escribir (const Muestra& m, const std::vector<Trozo>& t, int orden, double& largo, int semilla)
{
    std::vector<olimpo::Nota> n; const double negra = 60 / m.bpm * m.sr, todo = m.n / negra; largo = std::abs (todo - std::round (todo)) < 0.05 && std::round (todo) >= 1 ? std::round (todo) : std::ceil (todo); largo = juce::jlimit (1.0, 256.0, largo); if (t.empty()) return n; for (size_t i = 0; i < t.size(); ++i) { const double a = t[i].ini / negra, z = t[i].fin / negra; if (a < largo - 0.01) n.push_back ({ a, juce::jmax (0.05, juce::jmin (z, largo) - a), t[i].nota >= 0 ? t[i].nota : kNotaTrozo + (int) i, 0.8f }); }
    juce::Random r (semilla); std::vector<int> tonos; for (auto& x : n) tonos.push_back (x.tono); const int k = (int) tonos.size(); if (orden == oAzar) for (int i = k; --i > 0;) std::swap (tonos[(size_t) i], tonos[(size_t) r.nextInt (i + 1)]); if (orden == oReves) std::reverse (tonos.begin(), tonos.end()); if (orden == oSaltos) for (int i = 0; i < k; ++i) tonos[(size_t) i] = n[(size_t) (i % 2 ? (i * 5 + 2) % k : i)].tono; for (int i = 0; i < k; ++i) n[(size_t) i].tono = tonos[(size_t) i];
    auto partir = [] (std::vector<olimpo::Nota>& s, const olimpo::Nota& x, int veces) { for (int i = 0; i < veces; ++i) s.push_back ({ x.inicio + x.largo * i / veces, x.largo / veces, x.tono, juce::jlimit (0.3f, 1.f, x.vel - 0.05f * (float) (i % 2)) }); }; if (orden == oRepetir) { std::vector<olimpo::Nota> s; for (int i = 0; i < k; ++i) partir (s, n[(size_t) (i - i % 2)].tono == n[(size_t) i].tono ? n[(size_t) i] : olimpo::Nota { n[(size_t) i].inicio, n[(size_t) i].largo, n[(size_t) (i - 1)].tono, 0.75f }, i % 4 == 3 ? 2 : 1); n = s; } if (orden == oTartamudeo) { std::vector<olimpo::Nota> s; for (int i = 0; i < k; ++i) partir (s, n[(size_t) i], i % 8 == 7 || i == k - 1 ? 4 : i % 4 == 3 ? 2 : 1); n = s; } return n;
}
}
