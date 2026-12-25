// Toca una frase de funk corta con cada forma de tocar y la guarda en WAV, para escuchar el motor sin abrir un DAW.
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
using namespace sb;
int main (int, char** argv)
{
    for (int preset : { 0, 1, 7, 8, 15, 19, 22, 31 })
    {
        std::unique_ptr<Engine> e (new Engine); presetValues (preset, e->target); e->prepare (48000);
        const bool isSlap = e->target[pTech] > 1.5f;
        struct Hit { float at; int note; float len, vel; };
        // Riff propio en mi: raiz, fantasmas, octava y adorno
        const std::vector<Hit> riff { { 0, 28, .9f, .95f }, { 1, 28, .2f, .15f }, { 1.5f, 28, .4f, .7f }, { 2, 40, .5f, .95f }, { 3, 28, .2f, .15f }, { 3.5f, 38, .5f, .9f }, { 5, 40, .5f, .95f }, { 6, 31, .8f, .8f }, { 7, 32, .3f, .75f }, { 7.5f, 33, .5f, .8f },
                                      { 8, 28, 1.4f, .95f }, { 10, 40, .5f, .95f }, { 11, 28, .2f, .15f }, { 11.5f, 38, .5f, .8f }, { 12, 35, .8f, .8f }, { 13, 33, .8f, .8f }, { 14, 31, .8f, .85f }, { 15, 30, .8f, .7f }, { 16, 28, 5, .9f } };
        std::vector<float> l (48000 * 5), r (l.size());
        const float step = 60.f / 100.f / 4.f * (isSlap ? 1.f : 1.08f);
        struct Ev { int at, note; float v; }; std::vector<Ev> ev;
        for (auto& h : riff) { ev.push_back ({ (int) (h.at * step * 48000), h.note, h.vel }); ev.push_back ({ (int) ((h.at + h.len) * step * 48000), h.note, 0 }); }
        std::stable_sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.at < b.at; });
        int at = 0; for (auto& v : ev) { const int to = std::min (v.at, (int) l.size()); if (to > at) { e->render (&l[(size_t) at], &r[(size_t) at], to - at); at = to; } if (v.v > 0) e->noteOn (v.note, v.v); else e->noteOff (v.note); }
        if (at < (int) l.size()) e->render (&l[(size_t) at], &r[(size_t) at], (int) l.size() - at);
        std::vector<int16_t> pcm; for (float x : l) pcm.push_back ((int16_t) (32767.f * std::max (-1.f, std::min (1.f, x))));
        const std::string name = std::string (argv[1]) + "/bajo_" + std::to_string (preset) + ".wav";
        if (FILE* f = std::fopen (name.c_str(), "wb"))
        {
            auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
            const uint32_t bytes = (uint32_t) pcm.size() * 2;
            std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); w32 (16); w16 (1); w16 (1); w32 (48000); w32 (96000); w16 (2); w16 (16); std::fwrite ("data", 1, 4, f); w32 (bytes); std::fwrite (pcm.data(), 2, pcm.size(), f); std::fclose (f);
        }
        std::printf ("MUESTRA %s\n", presets[preset].name);
    }
}
