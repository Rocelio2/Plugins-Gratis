// Se compila dentro de juce_graphics: ver idioma.cmake
#include <unordered_map>
namespace juce
{
static const unsigned char textosIdioma[] = {
#include "juce_IdiomaTextos.inc"
0 };

struct DatosIdioma
{
    DatosIdioma()
    {
        for (const auto& l : StringArray::fromLines (String::fromUTF8 ((const char*) textosIdioma, (int) sizeof (textosIdioma) - 1)))
        {
            if (! l.containsChar ('\t')) continue; auto limpio = [] (const String& s) { return s.replace ("\\n", "\n").replace ("\\\\", "\\"); }; const auto a = limpio (l.upToFirstOccurrenceOf ("\t", false, false)), b = limpio (l.fromFirstOccurrenceOf ("\t", false, false));
            if (a[0] == '~') trozos.push_back ({ a.substring (1), b }); else { frases[a] = b; mayusculas[a.toUpperCase()] = b.toUpperCase(); }
        }
        std::stable_sort (trozos.begin(), trozos.end(), [] (auto& x, auto& y) { return x.first.length() > y.first.length(); });
        faltan = SystemStats::getEnvironmentVariable ("OLIMPO_FALTAN", {});
    }
    static DatosIdioma& el() { static DatosIdioma d; return d; }
    static bool letra (juce_wchar c) { return CharacterFunctions::isLetter (c); }

    bool exacta (const String& s, String& r) const
    {
        if (const auto i = frases.find (s); i != frases.end()) { r = i->second; return true; }
        if (s.length() > 2 && s == s.toUpperCase()) if (const auto i = mayusculas.find (s); i != mayusculas.end()) { r = i->second; return true; }
        return nota (s, r);
    }
    // Do4, La#, Rem7, Solmaj7: las notas y los acordes tambien cambian de nombre
    static bool nota (const String& s, String& r)
    {
        static const char* es[] { "Do", "Re", "Mi", "Fa", "Sol", "La", "Si" }; static const char* en[] { "C", "D", "E", "F", "G", "A", "B" };
        for (int i = 0; i < 7; ++i) if (s.startsWith (es[i]))
        {
            auto q = s.substring ((int) strlen (es[i])); const String sos = q[0] == '#' ? "#" : ""; if (sos.isNotEmpty()) q = q.substring (1); if (q.length() > 12 || q.containsChar (' ')) return false;
            auto p = q; if (p[0] == 'm' && ! p.startsWith ("maj")) p = p.substring (1); for (auto* k : { "maj", "sus", "dim", "aug", "add", "alt" }) p = p.replace (k, ""); if (! p.containsOnly ("0123456789#b+-/()")) return false; r = en[i] + sos + q; return true;
        }
        return false;
    }
    String busca (const String& s, int nivel, bool& alguna) const
    {
        String r; if (exacta (s, r)) { alguna = true; return r; } const auto t = s.trim(); if (t.isEmpty()) return s;
        if (t != s) { const int en = s.indexOf (t); return s.substring (0, en) + busca (t, nivel, alguna) + s.substring (en + t.length()); }
        if (nivel > 6) return s;
        if (const auto c = t.getLastCharacter(); (c == ':' || c == '.') && exacta (t.dropLastCharacters (1).trimEnd(), r)) { alguna = true; return r + String::charToString (c); }
        { int n = t.length(); while (n > 0 && ! letra (t[n - 1])) --n; int m = 0; while (m < n && ! letra (t[m])) ++m; if (n - m > 1 && (m > 0 || n < t.length()) && exacta (t.substring (m, n), r)) { alguna = true; return t.substring (0, m) + r + t.substring (n); } } // "Pista 3", "12 partes"
        // Frases hechas de trozos: "Puesto en el compás " y un numero
        for (auto& x : trozos)
        {
            const auto& f = x.first; const bool antes = f[0] == ' ', despues = f.getLastCharacter() == ' ';
            for (int en = t.indexOf (f); en >= 0; en = t.indexOf (en + 1, f))
            {
                const int fin = en + f.length(); if (! antes && en > 0 && CharacterFunctions::isLetterOrDigit (t[en - 1])) continue; if (! despues && fin < t.length() && CharacterFunctions::isLetterOrDigit (t[fin])) continue; if (antes && ! despues && f.length() < 7 && fin < t.length()) continue; if (despues && ! antes && f.length() < 8 && en > 0) continue;
                alguna = true; return busca (t.substring (0, en), nivel + 1, alguna) + x.second + busca (t.substring (fin), nivel + 1, alguna);
            }
        }
        for (auto* sep : { "\n", "   ", "  ", ": ", " / ", ". ", ", ", " - ", " + ", " (" }) if (t.contains (sep))
        {
            bool una = false; StringArray p; for (auto q = t; ;) { const int en = q.indexOf (sep); p.add (busca (en < 0 ? q : q.substring (0, en), nivel + 1, una)); if (en < 0) break; q = q.substring (en + (int) strlen (sep)); }
            if (una) { alguna = true; return p.joinIntoString (sep); }
        }
        if (nivel == 0) { const auto punto = String::fromUTF8 (" \xc2\xb7 "); if (t.contains (punto)) { bool una = false; StringArray p; for (auto q = t; ;) { const int en = q.indexOf (punto); p.add (busca (en < 0 ? q : q.substring (0, en), 1, una)); if (en < 0) break; q = q.substring (en + 3); } if (una) { alguna = true; return p.joinIntoString (punto); } } }
        return s;
    }
    String pasar (const String& s)
    {
        if (s.length() < 2 || s.length() > 6000) return s; { bool hay = false; for (auto p = s.getCharPointer(); ! p.isEmpty() && ! hay;) hay = letra (p.getAndAdvance()); if (! hay) return s; }
        const ScopedLock l (cerrojo); if (const auto i = hechas.find (s); i != hechas.end()) return i->second;
        bool alguna = false; const auto r = busca (s, 0, alguna); if (hechas.size() > 6000) hechas.clear(); hechas[s] = r;
        if (! alguna && faltan.isNotEmpty() && s.length() > 2) File (faltan).appendText (s.replace ("\n", "\\n") + "\n", false, false, "\n");
        return r;
    }
    std::unordered_map<String, String> frases, mayusculas, hechas; std::vector<std::pair<String, String>> trozos; CriticalSection cerrojo; String faltan;
};

static std::atomic<int> idiomaPuesto { -1 }; static std::atomic<uint32> idiomaMirado { 0 };
static void variable (const wchar_t* n, const wchar_t* v) { ignoreUnused (n, v);
   #if JUCE_WINDOWS
    SetEnvironmentVariableW (n, v);
   #endif
}
File Idioma::ajuste() { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Olimpo").getChildFile ("idioma.txt"); }
bool Idioma::ingles()
{
    // Se vuelve a mirar cada poco: puede cambiarse desde otro plugin abierto
    if (const auto ya = Time::getMillisecondCounter(); idiomaPuesto < 0 || ya - idiomaMirado > 300) { idiomaMirado = ya; const auto f = ajuste(); const auto q = f.existsAsFile() ? f.loadFileAsString().trim().toLowerCase() : String(); idiomaPuesto = (q == "es" || q == "en" ? q : SystemStats::getEnvironmentVariable ("OLIMPO_IDIOMA", "en")) == "es" ? 0 : 1; }
    return idiomaPuesto != 0;
}
void Idioma::poner (bool espanol) { const auto f = ajuste(); f.getParentDirectory().createDirectory(); f.replaceWithText (espanol ? "es" : "en"); idiomaPuesto = espanol ? 0 : 1; idiomaMirado = Time::getMillisecondCounter(); }
void Idioma::deFabrica (bool espanol) { variable (L"OLIMPO_IDIOMA", espanol ? L"es" : L"en"); idiomaPuesto = -1; }
String Idioma::traducir (const String& s) { return ingles() ? DatosIdioma::el().pasar (s) : s; }
String Idioma::enIngles (const String& s) { return DatosIdioma::el().pasar (s); }
void Idioma::nombresFijos (bool si) { variable (L"OLIMPO_NOMBRES", si ? L"es" : nullptr); }
String Idioma::nombre (const String& s) { return SystemStats::getEnvironmentVariable ("OLIMPO_NOMBRES", {}) == "es" ? s : traducir (s); }
File Idioma::archivo (const File& f) { return f == File() || f.exists() || f.getFileName().isEmpty() ? f : f.getSiblingFile (traducir (f.getFileName())); }
}
