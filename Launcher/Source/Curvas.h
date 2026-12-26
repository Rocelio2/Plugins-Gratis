#pragma once
#include "Tienda.h"

namespace olimpo
{
// Lo que esta elegido en pantalla
struct Seleccion { PistaPtr pista; int clip = -1; std::function<void()> cambio, abrirNotas, abrirCurva, abrirPista; std::function<void (PistaPtr, UnidadPtr, bool)> puesto; // puesto: acaba de llegar un instrumento (true) o un efecto a la pista
    void llega (PistaPtr p, bool inst) { const auto& v = inst ? p->instrumentos : p->efectos; if (puesto && ! v.empty()) puesto (p, v.back(), inst); else if (cambio) { pista = p; cambio(); } }  std::function<void (PistaPtr)> exportar, grabar; std::function<void (UnidadPtr)> abrir; };

// Los instrumentos o los efectos, en grupos: los de Olimpo, los de la carpeta y los del PC
inline void llenarPlugins (juce::PopupMenu& m, Estudio& e, bool efecto, std::function<void (String)> f)
{
    const auto todos = e.todos(); for (int g = 0; g < 3; ++g) { bool hay = false; for (auto& p : todos) if (p.efecto == efecto && e.cargador.disponible (p) && (! p.propio ? 0 : p.delPc() ? 1 : 2) == g) { if (! hay) m.addSectionHeader (g == 0 ? "De Olimpo" : g == 1 ? "Instalados en tu PC" : "De tu carpeta"); hay = true; m.addItem (p.nombre, [f, id = p.id] { f (id); }); } }
}

// Los menus para elegir que mando mueve una automatizacion
namespace automatizar
{
inline void llenar (juce::PopupMenu& m, Estudio& e, std::function<void (Destino)> f)
{
    Destino u; if (e.ultimoMando (u)) m.addItem (tx ("El último que moviste:  ") + e.nombreDestino (u), [f, u] { f (u); }); else m.addItem (tx ("Mueve un mando de un plugin y saldrá aquí"), false, false, [] {}); m.addSeparator();
    auto fijo = [f] (juce::PopupMenu& s, const char* n, int que, juce::Uuid de, int canal) { Destino d; d.que = que; d.de = de; d.canal = canal; s.addItem (n, [f, d] { f (d); }); };
    // Los plugins grandes tienen cientos de mandos: van en grupos de 30
    auto unidad = [f] (juce::PopupMenu& s, Unidad& x)
    {
        if (x.p == nullptr) return; juce::PopupMenu q; const auto& l = x.p->getParameters(); juce::PopupMenu parte; int van = 0; String desde; const bool muchos = l.size() > 36;
        for (int i = 0; i < juce::jmin (l.size(), 1200); ++i) { auto* p = l[i]; if (! p->isAutomatable()) continue; const auto n = p->getName (60); if (n.isEmpty()) continue; Destino d; d.de = x.id; d.indice = i; d.clave = claveDe (p); d.nombre = n; if (! muchos) { q.addItem (n, [f, d] { f (d); }); continue; } if (van == 0) desde = n; parte.addItem (n, [f, d] { f (d); }); if (++van == 30) { q.addSubMenu (desde + "  a  " + n, parte); parte = {}; van = 0; } }
        if (van > 0) q.addSubMenu (desde + "  y siguientes", parte); if (q.getNumItems() > 0) s.addSubMenu (x.nombre, q);
    };
    for (auto& p : e.c.pistas) if (! p->automatica) { juce::PopupMenu s; fijo (s, "Volumen", Destino::volPista, p->id, 0); fijo (s, "Paneo", Destino::panPista, p->id, 0); if (p->congelada == nullptr) { for (auto& u_ : p->instrumentos) unidad (s, *u_); for (auto& u_ : p->efectos) unidad (s, *u_); } m.addSubMenu (p->nombre, s); }
    juce::PopupMenu canales; for (int i = 1; i <= kCanales; ++i) { bool si = ! e.c.canal (i)->efectos.empty(); for (auto& p : e.c.pistas) si = si || (! p->automatica && p->canal == i); if (! si) continue; juce::PopupMenu s; fijo (s, "Volumen", Destino::volCanal, juce::Uuid::null(), i); fijo (s, "Paneo", Destino::panCanal, juce::Uuid::null(), i); for (auto& u_ : e.c.canal (i)->efectos) unidad (s, *u_); canales.addSubMenu (String (i) + "  " + e.nombreCanal (i), s); } if (canales.getNumItems() > 0) m.addSubMenu ("Canales de la mixer", canales);
    juce::PopupMenu g; fijo (g, "Volumen general", Destino::volMaster, juce::Uuid::null(), 0); for (auto& u_ : e.c.master) unidad (g, *u_); m.addSubMenu ("Master", g);
}
inline void menu (Estudio& e, juce::Component& b, std::function<void (Destino)> f) { juce::PopupMenu m; llenar (m, e, std::move (f)); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (b)); }
}

// Dibuja y edita la curva de una automatizacion. La usan la cancion y el panel grande
struct Curva
{
    Estudio& e; bool grande = false;
    static float px (juce::Rectangle<float> r, double zoom, double t) { return r.getX() + (float) (t * zoom); } static float py (juce::Rectangle<float> r, float v) { return r.getBottom() - v * r.getHeight(); }
    static void pintar (juce::Graphics& g, const std::vector<Punto>& p, juce::Rectangle<float> r, double zoom, juce::Colour c, bool grande, int elegido = -1)
    {
        if (p.empty()) return; const auto vista = g.getClipBounds().toFloat(); const float a = juce::jmax (r.getX(), vista.getX()), z = juce::jmin (r.getRight(), vista.getRight()); if (z <= a) return; juce::Path l; bool uno = true;
        for (float x = a; x <= z + 1.f; x += 2.f) { const float y = py (r, valorEn (p, (x - r.getX()) / zoom)); if (uno) l.startNewSubPath (x, y); else l.lineTo (x, y); uno = false; } auto f = l; f.lineTo (z, r.getBottom()); f.lineTo (a, r.getBottom()); f.closeSubPath(); g.setColour (c.withAlpha (0.28f)); g.fillPath (f); g.setColour (c); g.strokePath (l, juce::PathStrokeType (grande ? 2.2f : 1.6f));
        const float d = grande ? 5.f : 3.4f; for (int i = 0; i < (int) p.size(); ++i) { const float x = px (r, zoom, p[(size_t) i].t); if (x < a - d || x > z + d) continue; g.setColour (i == elegido ? col::luz : col::crema); g.fillEllipse (x - d, py (r, p[(size_t) i].v) - d, 2 * d, 2 * d); }
        if (grande) for (int i = 0; i + 1 < (int) p.size(); ++i) { const double t = (p[(size_t) i].t + p[(size_t) i + 1].t) * 0.5; const float x = px (r, zoom, t); if ((p[(size_t) i + 1].t - p[(size_t) i].t) * zoom < 26) continue; g.setColour (c.brighter (0.3f)); g.drawEllipse (x - 3.5f, py (r, valorEn (p, t)) - 3.5f, 7.f, 7.f, 1.4f); }
    }
    static int punto (const std::vector<Punto>& p, juce::Rectangle<float> r, double zoom, juce::Point<float> m) { int c = -1; float cerca = 8.f; for (int i = 0; i < (int) p.size(); ++i) if (const float q = m.getDistanceFrom ({ px (r, zoom, p[(size_t) i].t), py (r, p[(size_t) i].v) }); q <= cerca) { cerca = q; c = i; } return c; }
    static bool sobreLinea (const std::vector<Punto>& p, juce::Rectangle<float> r, double zoom, juce::Point<float> m) { return ! p.empty() && std::abs (py (r, valorEn (p, (m.x - r.getX()) / zoom)) - m.y) < 7.f; }

    int agarrado = -1, tension = -1; bool primera = true; float curvaAntes = 0; juce::Point<float> ancla;
    // Verdadero si el raton cogio la curva. En el panel grande, un clic en cualquier sitio pone un punto
    bool bajar (Clip& k, juce::Rectangle<float> r, double zoom, juce::Point<float> m, const juce::ModifierKeys& mods, double rejilla)
    {
        agarrado = tension = -1; primera = true; ancla = m; const int i = punto (k.puntos, r, zoom, m);
        if (mods.isPopupMenu()) { if (i < 0) return false; if (k.puntos.size() > 1) e.cambiar ([&] { k.puntos.erase (k.puntos.begin() + i); }); return true; }
        if (i >= 0) { agarrado = i; return true; }
        int t = -1; const double en = (m.x - r.getX()) / zoom; for (int q = 0; q + 1 < (int) k.puntos.size(); ++q) if (en >= k.puntos[(size_t) q].t && en < k.puntos[(size_t) q + 1].t) t = q;
        if (t >= 0) { const double medio = (k.puntos[(size_t) t].t + k.puntos[(size_t) t + 1].t) * 0.5; const bool asa = grande && m.getDistanceFrom ({ px (r, zoom, medio), py (r, valorEn (k.puntos, medio)) }) < 8.f; if (asa || (mods.isAltDown() && (grande || sobreLinea (k.puntos, r, zoom, m)))) { tension = t; curvaAntes = k.puntos[(size_t) t].curva; return true; } }
        if (! grande && ! sobreLinea (k.puntos, r, zoom, m)) return false;
        const Punto n { juce::jlimit (0.0, k.largo, ajusta (en, rejilla)), juce::jlimit (0.f, 1.f, (r.getBottom() - m.y) / r.getHeight()), 0 }; e.cambiar ([&] { auto it = std::upper_bound (k.puntos.begin(), k.puntos.end(), n.t, [] (double a, const Punto& b) { return a < b.t; }); agarrado = (int) (it - k.puntos.begin()); k.puntos.insert (it, n); }); primera = false; return true;
    }
    static double ajusta (double t, double q) { return q > 0 ? std::round (t / q) * q : t; }
    void mover (Clip& k, juce::Rectangle<float> r, double zoom, juce::Point<float> m, bool libre, double rejilla)
    {
        if (primera && m.getDistanceFrom (ancla) < 3) return;
        if (tension >= 0 && tension + 1 < (int) k.puntos.size()) { const bool baja = k.puntos[(size_t) tension + 1].v < k.puntos[(size_t) tension].v; const float d = (m.y - ancla.y) / 90.f; e.cambiar ([&] { k.puntos[(size_t) tension].curva = juce::jlimit (-1.f, 1.f, curvaAntes + (baja ? -d : d)); }, primera); }
        else if (agarrado >= 0 && agarrado < (int) k.puntos.size()) { const double lo = agarrado > 0 ? k.puntos[(size_t) agarrado - 1].t : 0, hi = agarrado + 1 < (int) k.puntos.size() ? k.puntos[(size_t) agarrado + 1].t : k.largo; const double t = juce::jlimit (lo, juce::jmax (lo, hi), ajusta ((m.x - r.getX()) / zoom, libre ? 0 : rejilla)); const float v = juce::jlimit (0.f, 1.f, (r.getBottom() - m.y) / r.getHeight()); e.cambiar ([&] { k.puntos[(size_t) agarrado].t = t; k.puntos[(size_t) agarrado].v = v; }, primera); }
        primera = false;
    }
    void soltar() { agarrado = tension = -1; }
    static void formas (juce::PopupMenu& m, Estudio& e, PistaPtr p, int clip) { for (int f = 0; f < kFormas; ++f) m.addItem (tx (nombreForma (f)), [&e, p, clip, f] { ponerForma (e, p, clip, f); }); }
    static void ponerForma (Estudio& e, PistaPtr p, int clip, int f) { if (clip >= 0 && clip < (int) p->clips.size()) e.cambiar ([&] { auto& k = p->clips[(size_t) clip]; k.puntos = puntosDe (f, k.largo, f == foBombeo || f == foEscalones ? e.c.compas.pulso() : f == foCortes ? 0.25 : e.c.compas.negras()); }); }
    static String texto (Estudio& e, const PistaPtr& p, float v) // lo que marcaria el mando, no un numero sin sentido
    {
        if (p->destinos.empty()) return String (juce::roundToInt (v * 100)) + " %"; const auto& d = p->destinos[0]; const float x = d.min + (d.max - d.min) * v; if (d.que == Destino::volPista || d.que == Destino::volCanal || d.que == Destino::volMaster) { const float b = dbDeFader (x); return b <= -59.f ? String ("Mudo") : String (b, 1) + " dB"; } if (d.que != Destino::mando) { const int n = juce::roundToInt (std::abs (x * 2 - 1) * 100); return n == 0 ? String ("Centro") : (x < 0.5f ? "Izq " : "Der ") + String (n); }
        String s; e.cadaUnidad ([&] (Unidad& u) { if (u.id == d.de && u.p != nullptr) if (auto* m = mandoDe (*u.p, d)) { s = m->getText (x, 24); if (const auto l = m->getLabel(); l.isNotEmpty() && ! s.endsWith (l)) s << " " << l; } }); return s.isNotEmpty() ? s : String (juce::roundToInt (x * 100)) + " %";
    }
};
}
