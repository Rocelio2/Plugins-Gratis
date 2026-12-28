// Graba una frase corta con varios sonidos, para oirlos sin abrir el plugin. uso: demo; deja salida/apolo.wav
#include "../Source/Sound.h"
#include "../Source/Presets.h"
#include <cstdio>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <vector>
int main()
{
    const float fs = 44100; std::vector<float> all; const std::vector<std::vector<int>> chords { { 45, 48, 52 }, { 41, 45, 48 }, { 48, 52, 55 }, { 43, 47, 50 } }; const std::vector<int> tune { 57, 60, 64, 62, 60, 57, 55, 57, 60, 62, 64, 69 };
    for (const char* name : { "Fogata", "Pulgar alterno", "Trémolo de la noche", "Rumba", "Jangle de los 80", "Semicorcheas de funk", "Disco del 78", "Solo que canta", "Galope de metal", "Ola gigante", "Slide del delta" })
    {
        int i = 0; while (i < ap::kPresets && std::string (ap::presets[i].name) != name) ++i; if (i == ap::kPresets) return 1;
        auto s = std::make_unique<ap::Sound>(); ap::presetValues (i, s->target); s->prepare (fs);
        auto go = [&] (double sec) { const int n = (int) (sec * fs); std::vector<float> l ((size_t) n), r ((size_t) n); s->render (l.data(), r.data(), n, 0, 108, false); for (int k = 0; k < n; ++k) { all.push_back (l[(size_t) k]); all.push_back (r[(size_t) k]); } };
        if (ap::patterns[(int) s->target[ap::pPlay]].mode != ap::mNotes) for (auto& c : chords) { for (int n : c) s->noteOn (n, 0.8f); go (60. / 108 * 2 - 0.02); for (int n : c) s->noteOff (n); go (0.02); }
        else for (int n : tune) { s->noteOn (n, 0.8f); go (0.36); s->noteOff (n); go (0.01); }
        go (1.0);
    }
#ifdef _WIN32
    return 0;
#else
    mkdir ("salida", 0755); FILE* f = std::fopen ("salida/apolo.wav", "wb"); const unsigned bytes = (unsigned) all.size() * 2; auto u4 = [&] (unsigned v) { std::fwrite (&v, 4, 1, f); }; auto u2 = [&] (unsigned short v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u4 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); u4 (16); u2 (1); u2 (2); u4 (44100); u4 (176400); u2 (4); u2 (16); std::fwrite ("data", 1, 4, f); u4 (bytes);
    for (float v : all) { const short q = (short) std::lround (32767 * std::max (-1.f, std::min (1.f, v))); std::fwrite (&q, 2, 1, f); } std::fclose (f); std::printf ("%.1f s\n", all.size() / 2 / fs); return 0;
#endif
}
