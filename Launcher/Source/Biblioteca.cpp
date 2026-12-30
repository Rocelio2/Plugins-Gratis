// En su propio archivo: junta las listas de sonidos de cada instrumento
#include "../../Zeus/Source/Presets.h"
#include "../../SynthAtenea/Source/Presets.h"
#include "../../BajoHades/Source/Presets.h"
#include "../../Apolo/Source/Presets.h"
#include "../../RetroLoki/Source/Presets.h"
#include "../../Hefesto/Source/Motor.h"
#include "../../Hefesto/Source/Presets.h"
#include "Biblioteca.h"
#include "Polytheist.h"

namespace olimpo
{
namespace
{
constexpr unsigned bit (int e) { return 1u << e; }
bool tiene (const String& s, std::initializer_list<const char*> l) { for (auto* x : l) if (s.containsIgnoreCase (tx (x))) return true; return false; }

int claseDe (const String& f, const String& n)
{
    if (tiene (n, { "Batería" })) return cBateria; if (tiene (n, { "Bajo", "Subgrave", "Sub limpio", "Sub con", "Ladrillo", "Pedal gigante" }) || tiene (f, { "Bajos" })) return cBajo;
    if (n.startsWith ("Pad ")) return cPad; if (n.startsWith ("Teclas ")) return cTeclas; if (tiene (n, { "Violín", "Violonchelo" })) return cCuerdas; if (n.startsWith ("Pluck ")) return cSolo;
    if (tiene (f, { "Percusión" }) || tiene (n, { "Bombo de", "Tom esp", "Timbal", "Palmas" })) return cEfecto; if (tiene (f, { "Efectos" })) return cEfecto; if (tiene (n, { "Arpegio", "Acorde burbujeante", "Acorde en un canal" }) || tiene (f, { "Arpegios" })) return cArpegio;
    if (tiene (n, { "Flauta", "Flautín", "Ocarina", "Armónica", "Acordeón", "Silbido" })) return cVientos; if (tiene (n, { "Trompeta", "Metal ", "Metales", "Fanfarria", "Metal" }) && ! tiene (n, { "Dual" })) return cMetales; if (tiene (f, { "Metales" })) return cMetales;
    if (tiene (n, { "Guitarra", "Arpa", "Koto", "Pizzicato", "Pulsado", "Punteo" })) return cPulsado; if (tiene (n, { "Campan", "Marimba", "Xilófono", "Vibráfono", "Gong", "Tambor de acero", "Cristal de hielo", "Vidrio", "Caja de música", "Castillo", "Fantasía de cristal" })) return cCampana;
    if (tiene (n, { "Cuerdas" })) return cCuerdas; if (tiene (n, { "Piano", "Órgano", "Clav" }) || tiene (f, { "Órganos", "Teclas" })) return cTeclas; if (tiene (f, { "Campanas" })) return cCampana; if (tiene (f, { "Cuerdas" })) return cCuerdas;
    if (tiene (f, { "Colchones" }) || tiene (n, { "Coro", "Bruma", "Nieve", "Lago", "Dual" })) return cPad; return cSolo;
}
unsigned estilosDe (const String& inst, const String& f, const String& n, int c)
{
    // Las familias que son un genero mandan
    if (f == "Pop") return bit (ePop); if (f == "Trap") return bit (eTrap) | bit (eUrbano); if (f == "House") return bit (eHouse) | bit (eElectronica); if (f == "Progressive house") return bit (eProgresivo) | bit (eElectronica); if (f == "Synthwave") return bit (eSynthwave) | bit (eOchentas);
    unsigned e = 0; if (tiene (n + f, { "funk", "disco", "slap", "clavi", "mute" })) e |= bit (eFunk); if (tiene (n, { "house", "ácido", "electro", "neón", "sync", "ladrillo", "unison", "latido", "resonante" })) e |= bit (eElectronica); if (tiene (n, { "balada", "suave", "redond", "eléctrico", "cálid" }) && c != cBajo) e |= bit (eBalada);
    if (tiene (n, { "película", "cine", "niebla", "nube", "terror", "oeste", "orquesta", "coro", "lluvia", "tormenta", "mansión", "cuerdas" })) e |= bit (eCine); if (tiene (n, { "jazz", "contrabajo", "boogaloo", "vibráfono", "órgano de barras", "órgano de combo", "humo" })) e |= bit (eJazz); if (tiene (n, { "rock", "distorsión", "guitarra", "órgano de combo", "inglés", "púa", "corcheas" })) e |= bit (eRock);
    if (tiene (n, { "sub", "marimba", "koto", "flauta", "tambor de acero", "reggae", "campana", "caja de música", "808", "calle" })) e |= bit (eUrbano); if (tiene (n, { "mugre", "casete", "clásico", "eléctrico", "bruma", "rota", "vibráfono", "piano" })) e |= bit (eLofi);
    if (inst == "retro-loki") return e | bit (eJuego);
    if (inst == "apolo") { if (tiene (f, { "Funk" }) || tiene (n, { "Neo soul" })) e |= bit (eFunk); if (tiene (f, { "rock", "Metal", "surf" })) e |= bit (eRock); if (tiene (f, { "Acústicas", "Nailon" })) e |= bit (eBalada); if (tiene (f, { "Limpias" })) e |= bit (eOchentas) | bit (eBalada); if (tiene (f, { "Slide" }) || tiene (n, { "oeste", "Ola", "Post rock" })) e |= bit (eCine); if (tiene (n, { "Bossa", "Bolero", "swing" })) e |= bit (eJazz); if (tiene (n, { "Reguetón", "Reggae", "Rumba" })) e |= bit (eUrbano); if (tiene (n, { "Lo-fi", "Indie" })) e |= bit (eLofi); return e != 0 ? e : bit (eRock); }
    if (inst == "bajo-hades") { if (tiene (f, { "Funk", "Slap", "Mute", "Uau" })) e |= bit (eFunk); if (tiene (f, { "Soul" })) e |= bit (eBalada) | bit (eJazz); if (tiene (f, { "Rock" })) e |= bit (eRock); if (tiene (f, { "trastes" })) e |= bit (eJazz); return e != 0 ? e : bit (eFunk); }
    if (c == cMetales || c == cSolo || c == cArpegio) e |= bit (eOchentas) | bit (eElectronica); if (c == cPad) e |= bit (eCine) | bit (eElectronica) | bit (eOchentas); if (c == cCuerdas) e |= bit (eOchentas) | bit (eBalada); if (c == cBajo) e |= bit (eElectronica) | bit (eOchentas); if (c == cCampana) e |= bit (eBalada) | bit (eUrbano); if (c == cTeclas) e |= bit (eBalada); if (c == cEfecto) e |= bit (eCine) | bit (eElectronica); if (c == cPulsado) e |= bit (eOchentas); return e != 0 ? e : bit (eElectronica);
}
unsigned estilosKit (const String& n)
{
    if (n == "Funk") return bit (eFunk); if (n == tx ("Reguetón clásico") || n == "Perreo") return bit (eUrbano); if (n == "Disco house") return bit (eElectronica) | bit (eHouse) | bit (eFunk); if (n == "Progressive") return bit (eElectronica) | bit (eProgresivo); if (n == "Pop") return bit (ePop); if (n == tx ("Reguetón")) return bit (eUrbano); if (n == "Trap") return bit (eUrbano) | bit (eTrap); if (n == "Synthwave") return bit (eOchentas) | bit (eElectronica) | bit (eSynthwave); if (n == "Rock") return bit (eRock); if (n == "Lo-fi") return bit (eLofi) | bit (eJazz); if (n == "Boom bap" || n == "Hip hop") return bit (eLofi) | bit (eUrbano); if (n == "House") return bit (eElectronica) | bit (eFunk) | bit (eHouse); return bit (eElectronica);
}
std::vector<Timbre> hacer()
{
    std::vector<Timbre> v; auto pon = [&] (const char* inst, const char* f, const char* n, int i) { Timbre t; t.inst = inst; t.familia = tx (f); t.nombre = tx (n); t.indice = i; t.clase = claseDe (t.familia, t.nombre); t.estilos = estilosDe (t.inst, t.familia, t.nombre, t.clase); v.push_back (t); };
    for (int i = 0; i < zeus::kPresets; ++i) pon ("zeus", zeus::presets[i].family, zeus::presets[i].name, i);
    { int i = 0; for (int m = 0; m < ss::kModels; ++m) for (int k = 0; k < ss::kPresetCount[m]; ++k) pon ("synth-atenea", ss::presetFamily (m, k), ss::presetName (m, k), i++); }
    for (int i = 0; i < sb::kPresets; ++i) { pon ("bajo-hades", sb::presets[i].family, sb::presets[i].name, i); v.back().clase = cBajo; v.back().estilos = estilosDe ("bajo-hades", v.back().familia, v.back().nombre, cBajo); }
    for (int i = 0; i < ap::kPresets; ++i) { pon ("apolo", ap::presets[i].family, ap::presets[i].name, i); v.back().clase = cPulsado; v.back().estilos = estilosDe ("apolo", v.back().familia, v.back().nombre, cPulsado); }
    for (int i = 0; i < sr::kPresets; ++i) pon ("retro-loki", sr::presets[i].family, sr::presets[i].name, i);
    for (int i = 0; i < (int) hefesto::kits().size(); ++i) { Timbre t; t.inst = "hefesto"; t.familia = "Kits"; const auto& k = hefesto::kits()[(size_t) i]; const auto g = hefesto::grupoKit (k); t.nombre = "Kit " + hefesto::nombreKit (k); t.indice = i; t.clase = cBateria; t.estilos = estilosKit (g.isEmpty() ? tx (k.nombre) : tx (g.toRawUTF8())); v.push_back (t); }
    { int i = 0; for (auto& s : presetsHermes()) { Timbre t; t.inst = "hermes"; t.familia = s.upToFirstOccurrenceOf ("|", false, false); t.nombre = s.fromFirstOccurrenceOf ("|", false, false); t.indice = i++; t.clase = cVoz; t.estilos = bit (eElectronica) | bit (eCine) | bit (eUrbano); v.push_back (t); } }
    { Timbre t; t.inst = "dioniso"; t.familia = "Sampler"; t.nombre = tx ("Sampler para tu audio"); t.clase = cMio; for (int i = 0; i < kEstilos; ++i) t.estilos |= bit (i); v.push_back (t); } return v;
}
}
const std::vector<Timbre>& timbres() { static const auto v = hacer(); return v; }
const Timbre* buscarTimbre (const String& inst, const String& nombre) { for (auto& t : timbres()) if (t.inst == inst && t.nombre == nombre) return &t; return nullptr; }

const std::vector<Combo>& combos()
{
    static const char *z = "zeus", *a = "synth-atenea", *h = "bajo-hades", *l = "retro-loki", *k = "hefesto";
    static const std::vector<Combo> v {
        { "Estadio del 84", "Metal enorme con cuerdas detrás", cMetales, bit (eOchentas), { { z, "Metal grande ochentero", 0, 127, 0, 0, -0.2f }, { a, "Cuerdas ochenteras", 0, 127, 0, -5, 0.2f } }, { 0.55f, 0.5f, 0.1f, 0.15f, 0, 0.3f } },
        { "Piano sobre nubes", "Piano eléctrico con un pad que respira", cTeclas, bit (eBalada) | bit (eCine), { { a, "Piano eléctrico de balada", 0, 127, 0, 0, 0 }, { z, "Nube lenta", 0, 127, 0, -9, 0 } }, { 0.5f, 0.5f, 0, 0.1f, 0.12f, 0.45f } },
        { "Bajo a la izquierda, clavi a la derecha", "Teclado partido para tocar funk con las dos manos", cBajo, bit (eFunk), { { h, "Semicorcheas de Oakland", 0, 52, 0, 0, 0 }, { a, "Clavi funk", 53, 127, 0, -3, 0 } }, { 0.5f, 0.5f, 0.1f, 0, 0, 0.12f } },
        { "Slap y metales", "Bajo slap abajo, sección de metales arriba", cBajo, bit (eFunk) | bit (eOchentas), { { h, "Slap clásico", 0, 52, 0, 0, 0 }, { a, "Metal de estadio", 53, 127, 0, -3, 0 } }, { 0.5f, 0.5f, 0.1f, 0, 0, 0.15f } },
        { "Hielo en la niebla", "Campanas claras sobre un fondo lento", cCampana, bit (eCine) | bit (eBalada), { { a, "Cristal de hielo", 0, 127, 0, 0, 0 }, { a, "Niebla", 0, 127, 0, -6, 0 } }, { 0.5f, 0.5f, 0, 0.1f, 0.25f, 0.55f } },
        { "Orquesta de cartucho", "Cuerdas, flauta y trompeta de 16 bits", cCuerdas, bit (eJuego) | bit (eCine), { { l, "Cuerdas de reino", 0, 127, 0, 0, 0 }, { l, "Flauta del bosque", 60, 127, 12, -7, 0.3f }, { l, "Trompeta heroica", 0, 127, 0, -8, -0.3f } }, { 0.5f, 0.5f, 0, 0, 0, 0.3f } },
        { "Muralla de sierras", "Dos unison enormes juntos", cSolo, bit (eElectronica), { { z, "Unison enorme", 0, 127, 0, -2, -0.3f }, { a, "Unison de neón", 0, 127, 0, -4, 0.3f } }, { 0.6f, 0.55f, 0.25f, 0.2f, 0.15f, 0.25f } },
        { "Sub y neón", "Subgrave abajo y solo brillante arriba", cSolo, bit (eElectronica) | bit (eUrbano), { { a, "Sub limpio", 0, 47, 0, 0, 0 }, { a, "Solo de neón FM", 48, 127, 0, -3, 0 } }, { 0.5f, 0.55f, 0.1f, 0, 0.25f, 0.2f } },
        { "Marimba con calle", "Marimba arriba y un sub con golpe abajo", cCampana, bit (eUrbano), { { a, "Sub con clic", 0, 47, 0, 0, 0 }, { a, "Marimba", 48, 127, 0, 0, 0 } }, { 0.5f, 0.55f, 0.1f, 0, 0.2f, 0.18f } },
        { "Juguete olvidado", "Caja de música vieja con un cristal lejano", cCampana, bit (eLofi) | bit (eCine), { { l, "Caja de música rota", 0, 127, 0, 0, 0 }, { z, "Cristal", 0, 127, 0, -10, 0 } }, { 0.4f, 0.45f, 0.15f, 0.35f, 0.2f, 0.4f } },
        { "Club de madrugada", "Contrabajo a la izquierda y órgano a la derecha", cTeclas, bit (eJazz), { { h, "Contrabajo de jazz", 0, 52, 0, 0, 0 }, { z, "Órgano de barras", 53, 127, 0, -5, 0 } }, { 0.45f, 0.5f, 0.12f, 0.15f, 0, 0.2f } },
        { "Banda de dos manos", "Batería de funk en las ocho teclas graves y bajo encima", cBateria, bit (eFunk), { { k, "Kit Funk", 36, 43, 0, 0, 0 }, { a, "Bajo funk con uau", 48, 127, -12, -2, 0 } }, { 0.5f, 0.5f, 0.15f, 0, 0, 0.08f } },
    };
    return v;
}
}
