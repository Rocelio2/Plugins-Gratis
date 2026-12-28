#pragma once
#include "Teoria.h"
#include <map>
#include <set>

// Lo que se puede hacer con las notas sin mirar la ventana: divisiones, arpegios, azar y ritmos ya hechos
namespace olimpo
{
struct Compas
{
    int num = 4, den = 4;
    double negras() const { return num * 4.0 / den; } double pulso() const { return 4.0 / den; }
    bool operator== (const Compas& o) const { return num == o.num && den == o.den; } bool operator!= (const Compas& o) const { return ! (*this == o); }
    String texto() const { return String (num) + "/" + String (den); }
    static Compas valido (int n, int d) { return { juce::jlimit (1, 16, n), d == 2 || d == 8 || d == 16 ? d : 4 }; }
    static Compas leer (const String& s) { return valido (s.upToFirstOccurrenceOf ("/", false, false).getIntValue(), s.fromFirstOccurrenceOf ("/", false, false).getIntValue()); }
};
inline const juce::StringArray& compases() { static const juce::StringArray l { "4/4", "3/4", "2/4", "5/4", "6/4", "7/4", "3/8", "5/8", "6/8", "7/8", "9/8", "12/8" }; return l; }

struct Division { const char* nombre; double negras; };
inline const std::vector<Division>& divisiones()
{
    static const std::vector<Division> l { { "1/1", 4 }, { "1/2", 2 }, { "1/2 tresillo", 4.0 / 3 }, { "1/4 puntillo", 1.5 }, { "1/4", 1 }, { "1/4 tresillo", 2.0 / 3 }, { "1/8 puntillo", 0.75 }, { "1/8", 0.5 },
        { "1/8 tresillo", 1.0 / 3 }, { "1/16", 0.25 }, { "1/16 tresillo", 1.0 / 6 }, { "1/32", 0.125 }, { "1/32 tresillo", 1.0 / 12 }, { "1/64", 0.0625 } };
    return l;
}
inline int divisionDe (double negras) { int c = 0; double d = 1e9; for (int i = 0; i < (int) divisiones().size(); ++i) if (const double x = std::abs (divisiones()[(size_t) i].negras - negras); x < d) { d = x; c = i; } return c; }

//==== Arpegiador. El numero de cada forma se guarda en los proyectos: las nuevas, siempre al final
enum ModoArpegio { arpSube, arpBaja, arpSubeBaja, arpBajaSube, arpDentro, arpFuera, arpPedal, arpAzar, arpAcorde,
    arpSaltos, arpEscalera, arpCascada, arpRepetidas, arpAgudo, arpAlberti, arpOctavas, arpPares, arpGalope, arpTres, arpSilencios, arpSincopa, arpRafaga, arpVals, arpBajoAcorde, arpCortado, arpAzarSilencios, kArpegios };
struct FormaArpegio { const char* grupo; const char* nombre; };
inline const FormaArpegio& formaArpegio (int m)
{
    static const FormaArpegio f[] { { "Clásicas", "Sube" }, { "Clásicas", "Baja" }, { "Clásicas", "Sube y baja" }, { "Clásicas", "Baja y sube" }, { "Clásicas", "De fuera a dentro" }, { "Clásicas", "De dentro a fuera" }, { "Clásicas", "Bajo fijo" }, { "Clásicas", "Al azar" }, { "Con acordes", "Acorde repetido" },
        { "Dibujos", "A saltos" }, { "Dibujos", "Escalera que sube" }, { "Dibujos", "Escalera que baja" }, { "Dibujos", "Cada nota dos veces" }, { "Dibujos", "Agudo fijo" }, { "Dibujos", "Piano clásico" }, { "Dibujos", "Con salto de octava" }, { "Con acordes", "Notas de dos en dos" },
        { "Con ritmo", "Galope" }, { "Con ritmo", "Tres, tres, dos" }, { "Con ritmo", "Con silencios" }, { "Con ritmo", "A contratiempo" }, { "Con ritmo", "Ráfagas" }, { "Con acordes", "Vals: bajo y dos acordes" }, { "Con acordes", "Bajo y acorde" }, { "Con acordes", "Acorde a cortes" }, { "Con ritmo", "Al azar con silencios" } };
    static_assert (sizeof (f) / sizeof (f[0]) == kArpegios, "falta el nombre de una forma"); return f[juce::jlimit (0, (int) kArpegios - 1, m)];
}
inline const char* nombreArpegio (int m) { return formaArpegio (m).nombre; }

inline std::vector<Nota> arpegiar (std::vector<Nota> in, int modo, double paso, int octavas, double puerta, int semilla = 1)
{
    std::vector<Nota> r; if (in.empty() || paso < 0.01) return in; std::sort (in.begin(), in.end(), [] (auto& a, auto& b) { return a.inicio < b.inicio || (a.inicio == b.inicio && a.tono < b.tono); }); juce::Random azar (semilla);
    for (size_t i = 0; i < in.size();)
    {
        // Un acorde son las notas que empiezan casi a la vez
        size_t z = i; const double ini = in[i].inicio; double fin = ini; std::vector<Nota> acorde; while (z < in.size() && in[z].inicio < ini + 0.06) { fin = juce::jmax (fin, in[z].inicio + in[z].largo); acorde.push_back (in[z]); ++z; }
        if (z < in.size()) fin = juce::jmin (fin, in[z].inicio); i = z;
        std::sort (acorde.begin(), acorde.end(), [] (auto& a, auto& b) { return a.tono < b.tono; }); std::vector<Nota> s; for (int o = 0; o < juce::jlimit (1, 4, octavas); ++o) for (auto n : acorde) if ((n.tono += 12 * o) < 128) s.push_back (n);
        // orden: lo que suena en cada golpe. ritmo: cuantos pasos dura cada uno, y en negativo los silencios
        const int n = (int) s.size(); std::vector<std::vector<int>> orden; std::vector<int> ritmo { 1 }; auto una = [&] (int k) { orden.push_back ({ juce::jlimit (0, n - 1, k) }); }; auto sube = [&] { for (int k = 0; k < n; ++k) una (k); }; auto baja = [&] { for (int k = n; --k >= 0;) una (k); }; std::vector<int> todo; for (int k = 0; k < n; ++k) todo.push_back (k); auto sinBajo = todo; if (n > 1) sinBajo.erase (sinBajo.begin());
        switch (modo)
        {
            case arpBaja: baja(); break;
            case arpSubeBaja: sube(); for (int k = n - 1; --k > 0;) una (k); break;
            case arpBajaSube: baja(); for (int k = 1; k < n - 1; ++k) una (k); break;
            case arpDentro: case arpFuera: for (int a = 0, b = n - 1; a <= b; ++a, --b) { una (a); if (b != a) una (b); } if (modo == arpFuera) std::reverse (orden.begin(), orden.end()); break;
            case arpPedal: if (n == 1) una (0); for (int k = 1; k < n; ++k) { una (0); una (k); } break;
            case arpAgudo: if (n == 1) una (0); for (int k = 0; k < n - 1; ++k) { una (k); una (n - 1); } break;
            case arpAcorde: orden.push_back (todo); break;
            case arpSaltos: if (n < 3) sube(); else for (int k = 0; k + 2 < n; ++k) { una (k); una (k + 2); } if (n >= 3) una (1); break;
            case arpEscalera: if (n < 3) sube(); else for (int k = 0; k + 2 < n; ++k) for (int q = 0; q < 3; ++q) una (k + q); if (n == 3) { una (1); } break;
            case arpCascada: if (n < 3) baja(); else for (int k = n - 1; k >= 2; --k) for (int q = 0; q < 3; ++q) una (k - q); if (n == 3) { una (1); } break;
            case arpRepetidas: for (int k = 0; k < n; ++k) { una (k); una (k); } break;
            case arpAlberti: una (0); una (n - 1); una (n / 2); una (n - 1); break;
            case arpOctavas: { const auto t = s; for (auto x : t) { x.tono = juce::jmin (127, x.tono + 12); s.push_back (x); } for (int k = 0; k < n; ++k) { orden.push_back ({ k }); orden.push_back ({ k + n }); } break; }
            case arpPares: if (n < 3) orden.push_back (todo); else for (int k = 0; k + 1 < n; ++k) orden.push_back ({ k, k + 1 }); break;
            case arpGalope: sube(); ritmo = { 2, 1, 1 }; break;
            case arpTres: sube(); ritmo = { 3, 3, 2 }; break;
            case arpSilencios: sube(); ritmo = { 1, 1, -1, 1, 1, -1, 1, -1 }; break;
            case arpSincopa: sube(); ritmo = { 1, -1, -1, 1, -1, 1, 1, -1 }; break;
            case arpRafaga: sube(); ritmo = { 1, 1, 1, 1, -4 }; break;
            case arpVals: una (0); orden.push_back (sinBajo); orden.push_back (sinBajo); break;
            case arpBajoAcorde: una (0); orden.push_back (sinBajo); break;
            case arpCortado: orden.push_back (todo); ritmo = { 1, -1, 1, 1, -1, 1, 1, -1 }; break;
            case arpAzarSilencios: sube(); break;
            default: sube(); break;
        }
        int k = 0, antes = -1; size_t golpe = 0; for (double t = ini; t < fin - 1e-6; ++golpe)
        {
            const int d = ritmo[golpe % ritmo.size()]; const double dura = paso * std::abs (d), en = t; t += dura; if (d < 0 || (modo == arpAzarSilencios && golpe > 0 && azar.nextInt (100) < 35)) continue;
            auto suenan = orden[(size_t) (k++ % (int) orden.size())]; if ((modo == arpAzar || modo == arpAzarSilencios) && n > 1) { int q; do q = azar.nextInt (n); while (q == antes); antes = q; suenan = { q }; }
            const double l = juce::jmax (0.02, juce::jmin (dura * puerta, fin - en)); for (int q : suenan) { auto x = s[(size_t) q]; x.inicio = en; x.largo = l; r.push_back (x); }
        }
    }
    return r;
}

// Cada arpegio recuerda los acordes de los que salio y sus mandos, para cambiarlo o deshacerlo cuando se quiera.
// Las notas solo llevan su numero. Un arpegio cambiado recibe un numero nuevo, asi que deshacer y rehacer siempre encuentran el suyo
struct Arpegio { std::vector<Nota> acordes; int modo = 0; double paso = 0.25; int octavas = 1; double puerta = 0.85; int semilla = 1; };
struct Arpegios
{
    static Arpegios& uno() { static Arpegios a; return a; }
    int nuevo (Arpegio a) { for (auto& n : a.acordes) n.arp = 0; const juce::ScopedLock l (cerrojo); lista[++ultimo] = std::move (a); return ultimo; }
    void poner (int id, Arpegio a) { for (auto& n : a.acordes) n.arp = 0; const juce::ScopedLock l (cerrojo); lista[id] = std::move (a); }
    bool dar (int id, Arpegio& a) const { if (id == 0) return false; const juce::ScopedLock l (cerrojo); const auto i = lista.find (id); if (i == lista.end()) return false; a = i->second; return true; }
private:
    std::map<int, Arpegio> lista; int ultimo = 0; juce::CriticalSection cerrojo;
};
inline std::set<int> arpegiosEn (const std::vector<Nota>& v, const std::set<int>& cuales = {}) { std::set<int> s; Arpegio a; for (int i = 0; i < (int) v.size(); ++i) if ((cuales.empty() || cuales.count (i)) && s.count (v[(size_t) i].arp) == 0 && Arpegios::uno().dar (v[(size_t) i].arp, a)) s.insert (v[(size_t) i].arp); return s; }
// Notas copiadas a otro sitio o a otro clip: su arpegio pasa a ser uno aparte, solo con los acordes de ese trozo
inline void separarArpegios (std::vector<Nota>& v, double mueve)
{
    for (int id : arpegiosEn (v))
    {
        Arpegio a; Arpegios::uno().dar (id, a); double lo = kEterno, hi = 0; for (auto& n : v) if (n.arp == id) { lo = juce::jmin (lo, n.inicio); hi = juce::jmax (hi, n.inicio + n.largo); }
        std::vector<Nota> c; for (auto n : a.acordes) { n.inicio += mueve; if (n.inicio >= hi - 1e-6 || n.inicio + n.largo <= lo + 1e-6) continue; if (n.inicio < lo) { n.largo -= lo - n.inicio; n.inicio = lo; } c.push_back (n); } a.acordes = c; const int otro = c.empty() ? 0 : Arpegios::uno().nuevo (a); for (auto& n : v) if (n.arp == id) n.arp = otro;
    }
}
// Un arpegio entero que se mueve o cambia de tono: sus acordes van con el. Las dos listas llevan las mismas notas en el mismo orden
inline bool seguirArpegios (const std::vector<Nota>& antes, std::vector<Nota>& ahora)
{
    if (antes.size() != ahora.size()) return false; bool algo = false;
    for (int id : arpegiosEn (antes))
    {
        double dx = 0; int dy = 0; bool primera = true, igual = true; for (size_t i = 0; i < antes.size(); ++i) if (antes[i].arp == id) { const double x = ahora[i].inicio - antes[i].inicio; const int y = ahora[i].tono - antes[i].tono; if (primera) { dx = x; dy = y; primera = false; } else if (std::abs (x - dx) > 1e-6 || y != dy) igual = false; }
        if (! igual || (std::abs (dx) < 1e-6 && dy == 0)) continue; Arpegio a; Arpegios::uno().dar (id, a); for (auto& n : a.acordes) { n.inicio = juce::jmax (0.0, n.inicio + dx); n.tono = juce::jlimit (0, 127, n.tono + dy); } const int otro = Arpegios::uno().nuevo (a); for (size_t i = 0; i < ahora.size(); ++i) if (antes[i].arp == id) ahora[i].arp = otro; algo = true;
    }
    return algo;
}
// En los proyectos van aparte de las notas: mandos ; que notas son suyas ; acordes
inline String guardarArpegios (const std::vector<Nota>& v)
{
    String s; for (int id : arpegiosEn (v)) { Arpegio a; Arpegios::uno().dar (id, a); s << a.modo << " " << a.paso << " " << a.octavas << " " << a.puerta << " " << a.semilla << ";"; for (size_t i = 0; i < v.size(); ++i) if (v[i].arp == id) s << (int) i << " "; s << ";"; for (auto& n : a.acordes) s << n.inicio << " " << n.largo << " " << n.tono << " " << n.vel << ","; s << "|"; } return s;
}
inline void leerArpegios (const String& s, std::vector<Nota>& v)
{
    if (s.isEmpty()) return; for (auto& g : juce::StringArray::fromTokens (s, "|", ""))
    {
        const auto p = juce::StringArray::fromTokens (g, ";", ""); if (p.size() != 3) continue; const auto m = juce::StringArray::fromTokens (p[0], " ", ""); if (m.size() != 5) continue; Arpegio a; a.modo = juce::jlimit (0, (int) kArpegios - 1, m[0].getIntValue()); a.paso = juce::jlimit (0.05, 16.0, m[1].getDoubleValue()); a.octavas = juce::jlimit (1, 4, m[2].getIntValue()); a.puerta = juce::jlimit (0.05, 1.0, m[3].getDoubleValue()); a.semilla = m[4].getIntValue();
        for (auto& t : juce::StringArray::fromTokens (p[2], ",", "")) { const auto x = juce::StringArray::fromTokens (t, " ", ""); if (x.size() == 4 && a.acordes.size() < 20000) a.acordes.push_back ({ juce::jmax (0.0, x[0].getDoubleValue()), juce::jmax (0.01, x[1].getDoubleValue()), juce::jlimit (0, 127, x[2].getIntValue()), juce::jlimit (0.01f, 1.f, x[3].getFloatValue()) }); }
        if (a.acordes.empty()) continue; const int id = Arpegios::uno().nuevo (a); for (auto& t : juce::StringArray::fromTokens (p[1], " ", "")) if (t.isNotEmpty()) if (const int i = t.getIntValue(); i >= 0 && i < (int) v.size()) v[(size_t) i].arp = id;
    }
}
// Para notas sueltas que ya no recuerdan de donde salieron: las de cada compas, juntas en un acorde
inline std::vector<Nota> juntarEnAcordes (const std::vector<Nota>& v, double compas)
{
    std::map<int, std::map<int, Nota>> c; std::map<int, std::pair<double, double>> donde; for (auto n : v) { const int q = (int) std::floor (n.inicio / compas + 1e-6); auto& d = donde.try_emplace (q, std::make_pair (n.inicio, n.inicio + n.largo)).first->second; d.first = juce::jmin (d.first, n.inicio); d.second = juce::jmax (d.second, n.inicio + n.largo); n.arp = 0; c[q].try_emplace (n.tono, n); }
    std::vector<Nota> r; for (auto& q : c) { const auto d = donde[q.first]; const double fin = juce::jmin ((q.first + 1) * compas, std::ceil (d.second * 2 - 1e-6) * 0.5); for (auto& x : q.second) { auto n = x.second; n.inicio = d.first; n.largo = juce::jmax (0.05, fin - d.first); r.push_back (n); } } return r;
}

//==== Humanizar: ninguna mano toca dos notas igual. En un acorde una nota cae a tiempo y las demas llegan un poco despues; todas se sueltan donde estaba escrito
inline std::vector<Nota> alAzar (std::vector<Nota> n, const std::set<int>& cuales, double fuerza, double tiempo, int semilla, double largoClip = kEterno)
{
    const auto antes = n; juce::Random r (semilla); for (int i = 0; i < (int) n.size(); ++i)
    {
        const double a = r.nextDouble() * 2 - 1, b = r.nextDouble() * 2 - 1; if (! cuales.empty() && cuales.count (i) == 0) continue; auto& x = n[(size_t) i];
        x.vel = juce::jlimit (0.05f, 1.f, x.vel + (float) (a * fuerza * 0.6)); x.inicio = juce::jlimit (0.0, juce::jmax (0.0, largoClip - 0.02), x.inicio + b * tiempo * 0.12);
    }
    if (tiempo <= 0) return n; std::vector<int> orden; for (int i = 0; i < (int) n.size(); ++i) if (cuales.empty() || cuales.count (i)) orden.push_back (i);
    std::stable_sort (orden.begin(), orden.end(), [&] (int a, int b) { return antes[(size_t) a].inicio < antes[(size_t) b].inicio; });
    for (size_t i = 0, z = 0; i < orden.size(); i = z)
    {
        const double en = antes[(size_t) orden[i]].inicio; for (z = i + 1; z < orden.size() && antes[(size_t) orden[z]].inicio - en < 0.02;) ++z; if (z - i < 2) continue;
        const size_t fija = i + (size_t) r.nextInt ((int) (z - i)); for (size_t k = i; k < z; ++k) { const auto& o = antes[(size_t) orden[k]]; const double tarde = k == fija ? 0.0 : juce::jmin ((0.15 + 0.85 * r.nextDouble()) * tiempo * 0.25, o.largo * 0.5); auto& x = n[(size_t) orden[k]]; x.inicio = o.inicio + tarde; x.largo = o.largo - tarde; }
    }
    return n;
}

//==== Ritmos melodicos. Una letra por semicorchea: r raiz, o octava, q quinta, t tercera, s septima, a acorde entero. Mayuscula: fuerte. - alarga y . calla
struct RitmoNotas { const char* grupo; const char* nombre; const char* pasos; };
inline const std::vector<RitmoNotas>& ritmosNotas()
{
    static const std::vector<RitmoNotas> l {
        { "Bajo", "Negras", "R---R---R---R---" }, { "Bajo", "Corcheas seguidas", "R-r-r-r-R-r-r-r-" }, { "Bajo", "Reguetón", "R--r--r-R--r--r-" }, { "Bajo", "Reguetón profundo", "R-----r-R-----r-" },
        { "Bajo", "House, a contratiempo", "..R-..R-..R-..R-" }, { "Bajo", "Octavas disco", "R-o-R-o-R-o-R-o-" }, { "Bajo", "Techno rodante", ".Rrr.Rrr.Rrr.Rrr" }, { "Bajo", "Galope synthwave", "R.rrR.rrR.rrR.rr" },
        { "Bajo", "Funk", "R..r..o.r..rq.o." }, { "Bajo", "Funk con slap", "R.oR..o.r.R.o.s." }, { "Bajo", "808 trap", "R-------..r-r---" }, { "Bajo", "Boom bap", "R--...r-R..q--.." },
        { "Bajo", "Rock", "R-r-r-r-R-r-q-s-" }, { "Bajo", "Caminante", "R---t---q---s---" }, { "Bajo", "Reggae", "....R--r..q-r-.." }, { "Bajo", "Drum & bass", "R-----r---q-..s-" },
        { "Bajo", "Cumbia", "R---q-t-R---q-t-" }, { "Bajo", "Balada", "R-------q-------" },
        { "Acordes", "Largos", "A---------------" }, { "Acordes", "Negras", "A---a---a---a---" }, { "Acordes", "Piano house", "A--A--A-..A--A--" }, { "Acordes", "Reguetón", "A--a--a-A--a--a-" },
        { "Acordes", "A contratiempo", "..A-..A-..A-..A-" }, { "Acordes", "Balada en corcheas", "A-a-a-a-A-a-a-a-" }, { "Acordes", "Trance con cortes", "A.aaA.aaA.aaA.aa" }, { "Acordes", "Soul", "A-----a-..A-----" }, { "Acordes", "Funk cortado", "A..a..a.A...a..." },
        { "Melodía", "Arpegio suave", "R-t-q-o-q-t-r-t-" }, { "Melodía", "Caja de música", "O-q-t-q-o-q-t-q-" }, { "Melodía", "Tresillo cantado", "R--t--q-R--t--o-" }, { "Melodía", "Semicorcheas de sinte", "RoqoRoqoRoqoRoqo" }, { "Melodía", "Preguntas y respuestas", "R-r-t---q-t-R---" },
    };
    return l;
}
// Sigue la armonia que ya hay escrita. Si no hay nada, la raiz de la escala
inline std::vector<Nota> ponerRitmo (const RitmoNotas& r, std::vector<Nota> base, double largo, const Compas& compas, int raiz, const Escala& esc)
{
    std::vector<Nota> s; const int n = (int) std::strlen (r.pasos); const bool bajo = String (r.grupo) == "Bajo"; std::sort (base.begin(), base.end(), [] (auto& a, auto& b) { return a.inicio < b.inicio; });
    auto armonia = [&] (double t) { std::vector<int> v; double ultimo = -1; for (auto& x : base) { if (x.inicio > t + 0.01) break; if (x.inicio + x.largo > t + 0.01) v.push_back (x.tono); ultimo = x.inicio; } if (v.empty()) for (auto& x : base) if (std::abs (x.inicio - ultimo) < 0.06) v.push_back (x.tono); std::sort (v.begin(), v.end()); v.erase (std::unique (v.begin(), v.end()), v.end()); return v; };
    auto grado = [&] (int nota, int saltos) { for (int k = 0; k < saltos;) if (++nota > 126 || enEscala (nota, raiz, esc)) ++k; return nota; }; // sube por la escala
    for (double b = 0; b < largo - 1e-6; b += compas.negras()) for (int i = 0; i < juce::roundToInt (compas.negras() * 4); ++i)
    {
        const char c = r.pasos[i % n]; const double t = b + i * 0.25; if (c == '.' || c == '-' || t >= largo - 1e-6) continue; int k = 1; while (i + k < juce::roundToInt (compas.negras() * 4) && r.pasos[(i + k) % n] == '-' && (i + k) % n != 0) ++k;
        auto v = armonia (t); int r0 = v.empty() ? (bajo ? 36 : 60) + raiz : v[0]; const char q = (char) std::tolower (c); const float vel = std::isupper ((unsigned char) c) ? 0.9f : 0.68f; const double l = juce::jmin (k * 0.25 * 0.94, largo - t);
        if (q == 'a') { if (v.size() < 2) v = { r0, grado (r0, 2), grado (r0, 4) }; for (int x : v) s.push_back ({ t, l, juce::jlimit (0, 127, x), vel }); continue; }
        if (bajo) while (r0 > 47) r0 -= 12; const int nota = q == 'o' ? r0 + 12 : q == 'q' ? grado (r0, 4) : q == 't' ? grado (r0, 2) : q == 's' ? grado (r0, 6) : r0; s.push_back ({ t, l, juce::jlimit (0, 127, nota), vel });
    }
    return s;
}

//==== Ritmos de bateria para Hefesto: kick, caja, clap, hat, hat abierto y tom o conga. x fuerte, o suave
struct RitmoBateria { const char* grupo; const char* nombre; const char* pads[6]; };
inline const std::vector<RitmoBateria>& ritmosBateria()
{
    static const std::vector<RitmoBateria> l {
        { "Latino", "Reguetón", { "x...x...x...x...", "...x..x....x..x.", "", "o.o.o.o.o.o.o.o.", "", "" } }, { "Latino", "Reguetón con más caja", { "x...x...x...x...", "...x..x.o..x..x.", "", "o.o.o.o.o.o.o.o.", "..............o.", ".........o......" } },
        { "Latino", "Dembow rápido", { "x...x...x...x...", "...x..xo...x..xo", "", "x.oox.oox.oox.oo", "", "" } }, { "Latino", "Cumbia", { "x.......x.......", "....x.......x...", "", "x.oox.oox.oox.oo", "", "......oo......oo" } }, { "Latino", "Bachata", { "x...x...x...x...", "", "", "o.o.o.o.o.o.o.o.", "", "o.o.o.o.o.o.x.x." } },
        { "Electrónica", "Four on the floor", { "x...x...x...x...", "", "....x.......x...", "", "..x...x...x...x.", "" } }, { "Electrónica", "House", { "x...x...x...x...", "", "....x.......x...", "x.o.x.o.x.o.x.oo", "..x...x...x...x.", "" } }, { "Electrónica", "Techno", { "x...x...x...x...", "", "............x...", "oooooooooooooooo", "..x...x...x...x.", "...o....o.....o." } },
        { "Electrónica", "Trance", { "x...x...x...x...", "", "....x.......x...", "..oo..oo..oo..oo", "..x...x...x...x.", "" } }, { "Electrónica", "Drum & bass", { "x.........x.....", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "", "" } }, { "Electrónica", "Dubstep, medio tiempo", { "x.....x.........", "........x.......", "........x.......", "x..x..x.x..x..x.", "", "" } }, { "Electrónica", "Hardcore", { "x...x...x...x...", "....x.......x...", "", "", "..x...x...x...x.", "" } },
        { "Urbano", "Trap", { "x......x..x.....", "........x.......", "........x.......", "x.x.x.x.x.xxx.x.", "..............o.", "" } }, { "Urbano", "Trap con redobles", { "x.....x...x..x..", "........x.......", "........x.......", "x.x.xxx.x.x.xxxx", "", "" } }, { "Urbano", "Drill", { "x..x......x.....", "......x.......x.", "", "x..x..x.x..x..x.", "", "" } }, { "Urbano", "Boom bap", { "x.....o.x.x.....", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "..............o.", "" } }, { "Urbano", "Lo-fi", { "x......xx.......", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "", "..........o....." } }, { "Urbano", "Afrobeat", { "x.....x...x.....", "......o.....x...", "", "x.oox.oox.oox.oo", "", "...o..o...o..o.." } },
        { "Banda", "Rock", { "x.......x.x.....", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "", "" } }, { "Banda", "Rock, medio tiempo", { "x.....x.........", "........x.......", "", "x.o.x.o.x.o.x.o.", "", "" } }, { "Banda", "Punk", { "x.x...x.x.x...x.", "....x.......x...", "", "x.x.x.x.x.x.x.x.", "", "" } }, { "Banda", "Funk", { "x.x.....o.x..o..", "....x..o.o..x..o", "", "x.x.x.x.x.x.x.x.", "", "" } }, { "Banda", "Disco", { "x...x...x...x...", "....x.......x...", "", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", "" } }, { "Banda", "Balada de los 80", { "x.........x.....", "....x.......x...", "", "x...o...x...o...", "", "..............xx" } }, { "Banda", "Synthwave", { "x...x...x...x...", "....x.......x...", "", "x.o.x.o.x.o.x.o.", "", "..............xx" } }, { "Banda", "Reggae, one drop", { "........x.......", "........x.......", "", "x.o.x.o.x.o.x.o.", "", "" } },
    };
    return l;
}
inline std::vector<Nota> golpesDe (const RitmoBateria& r, double largo, const Compas& compas, int notaPad)
{
    std::vector<Nota> s; const int pasos = juce::roundToInt (compas.negras() * 4); for (double b = 0; b < largo - 1e-6; b += compas.negras()) for (int p = 0; p < 6; ++p) if (const int n = (int) std::strlen (r.pads[p]); n > 0) for (int i = 0; i < pasos; ++i) if (const char c = r.pads[p][i % n]; c != '.' && b + i * 0.25 < largo - 1e-6) s.push_back ({ b + i * 0.25, 0.25, notaPad + p, c == 'x' ? 0.87f : 0.47f });
    return s;
}

//==== Automatizacion: puntos entre 0 y 1. "curva" dobla el tramo que sale de cada punto (-1 a 1)
struct Punto { double t = 0; float v = 0.5f, curva = 0; };
inline float valorEn (const std::vector<Punto>& p, double t)
{
    if (p.empty()) return 0.f; if (t <= p.front().t) return p.front().v; if (t >= p.back().t) return p.back().v;
    size_t i = 1; while (p[i].t <= t) ++i; const auto& a = p[i - 1]; const auto& b = p[i]; const double x = (t - a.t) / juce::jmax (1e-9, b.t - a.t); return (float) (a.v + (b.v - a.v) * std::pow (x, std::pow (2.0, (double) a.curva * 4.0)));
}
enum Forma { foSube, foBaja, foTriangulo, foOlas, foBombeo, foEscalones, foCortes, kFormas };
inline const char* nombreForma (int f) { static const char* n[] { "Subir", "Bajar", "Subir y bajar", "Olas", "Bombeo (como un sidechain)", "Escalones", "Cortes rápidos" }; return n[juce::jlimit (0, (int) kFormas - 1, f)]; }
inline std::vector<Punto> puntosDe (int forma, double largo, double cada)
{
    std::vector<Punto> p; auto pon = [&] (double t, double v, double c = 0) { p.push_back ({ juce::jmin (t, largo), (float) v, (float) c }); };
    if (forma == foSube) { pon (0, 0); pon (largo, 1); } else if (forma == foBaja) { pon (0, 1); pon (largo, 0); } else if (forma == foTriangulo) { pon (0, 0); pon (largo / 2, 1); pon (largo, 0); }
    else for (double t = 0; t < largo - 1e-6; t += cada)
    {
        if (forma == foOlas) { pon (t, 0.2); pon (t + cada / 2, 0.9); } else if (forma == foBombeo) { pon (t, 0.05, -0.35); pon (t + cada * 0.75, 1); pon (t + cada - 0.005, 1); } else if (forma == foCortes) { pon (t, 1); pon (t + cada / 2 - 0.005, 1); pon (t + cada / 2, 0); pon (t + cada - 0.005, 0); }
        else { const double v = std::floor (t / juce::jmax (cada, largo / 4) + 1e-6) / juce::jmax (1.0, std::ceil (largo / juce::jmax (cada, largo / 4)) - 1); pon (t, v); pon (t + cada - 0.005, v); }
    }
    if (forma == foOlas) pon (largo, 0.2); return p;
}
}
