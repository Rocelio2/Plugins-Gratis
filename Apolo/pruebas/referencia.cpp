// Mide guitarras de verdad para comparar el motor con ellas. Baja grabaciones libres en la maquina de pruebas, no se guardan ni se publican.
#include "analisis.h"
#include <dirent.h>
int run (const std::string& c) { return std::system (c.c_str()); }
int main (int argc, char** argv)
{
    const std::string kind = argc > 1 ? argv[1] : "clasica", dir = "ref_" + kind;
    const std::string url = kind == "clasica" ? "https://freepats.zenvoid.org/Guitar/SpanishClassicalGuitar/SpanishClassicalGuitar-SFZ-20190618.7z"
        : kind == "acero" ? "https://freepats.zenvoid.org/Guitar/FSS-SteelStringGuitar/FSS-SteelStringGuitar-small-SFZ-20200521.tar.xz"
        : "https://github.com/freepats/electric-guitar-FSBS-direct/releases/download/2022-09-11/EGuitarFSBS-direct-SFZ+WAV-20220911.7z";
    run ("mkdir -p " + dir + " && cd " + dir + " && curl -sL -o a '" + url + "' && (tar xJf a 2>/dev/null || 7z x -y a > /dev/null); ls -la a; find . -iname '*.wav' | sort > lista.txt; wc -l lista.txt; find . -iname '*.txt' -o -iname '*.sfz' | head; head -400 lista.txt | awk 'NR%7==1' | head -40");
    std::FILE* f = std::fopen ((dir + "/lista.txt").c_str(), "r"); char line[1000]; std::vector<std::string> files;
    while (f && std::fgets (line, 1000, f)) { std::string s (line); while (! s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); files.push_back (s); }
    for (int want : { 40, 45, 50, 55, 59, 64, 69, 76 })
    {
        int shown = 0;
        for (auto& s : files) if (noteIn (s) == want && shown < 3) { Track x; float fs = 0; if (readWav (dir + "/" + s, x, fs)) { ++shown; std::printf ("%s\n", s.c_str()); report (x, fs, want); } }
    }
    return 0;
}
