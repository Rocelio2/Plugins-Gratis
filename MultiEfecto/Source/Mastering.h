#pragma once
// Masterizacion por genero y caracter, y cual recomendar segun el analisis de la cancion. C++17 puro, sin JUCE.
#include "MorePresets.h"

// Lo que se espera de cada genero. El centro sale de la caida media medida en discos comerciales (unos 5 dB por octava
// de 100 Hz a 4 kHz; Pestana y otros, AES 135, 2013), que tambien da los generos mas brillantes y los mas oscuros.
// Las diferencias finas entre generos son aproximadas.
// low: graves frente a medios. sub: menos de 60 Hz frente a 60-150. high: mas de 6 kHz frente a 500-2000 Hz. (dB)
struct Genre { const char* name; const char* values; float loudness, low, sub, high, onsets, bpmFrom, bpmTo; };
inline const std::vector<Genre>& getGenres()
{
    static const std::vector<Genre> genres {
        { "Pop",                    "qcut=28 qm1f=300 qm1=-1 qm2f=3000 qm2=0.5 qhighf=12000 qhigh=1.5 kthr=-16 kratio=1.8 katk=25 krel=140 kmake=1 lgain=4.5", -9.5f, 1, -6, -12.5f, 4.5f, 95, 130 },
        { "Rock",                   "qcut=32 qlowf=90 qlow=0.5 qm1f=400 qm1=-1 qm2f=2500 qm2=0.5 qhigh=0.5 qana=30 kthr=-17 kratio=2 katk=25 krel=140 kmake=1 kana=35 lgain=4", -9.5f, -0.5f, -9, -12.5f, 5.5f, 105, 150 },
        { "Metal",                  "qcut=38 qlowf=80 qlow=0.5 qm1f=350 qm1=-1.5 qm2f=3500 qm2=-0.5 qdyn2=60 qhigh=0.5 kthr=-15 kratio=2 katk=20 krel=90 kmake=1 lgain=5 lstyle=1", -8, 0, -9, -11.5f, 8, 110, 190 },
        { "Hip hop y rap",          "qcut=25 qlowf=65 qlow=1 qm1f=300 qm1=-1.5 qm2f=3000 qm2=0.5 qhighf=11000 qhigh=1 kthr=-16 kratio=2 katk=35 krel=120 kside=90 kmake=1 lgain=5", -9, 4, -4, -11, 4, 80, 100 },
        { "Trap",                   "qcut=22 qlowf=50 qlow=1.5 qm1f=280 qm1=-2 qhighf=12000 qhigh=1 kthr=-14 kratio=2 katk=35 krel=100 kside=120 kmake=0.5 lgain=6 lstyle=1", -8, 5.5f, -1, -11, 5, 130, 160 },
        { "Reguetón y urbano",      "qcut=28 qlowf=80 qlow=1 qm1f=350 qm1=-1.5 qm2f=3500 qm2=0.5 qhigh=1 kthr=-16 kratio=2 katk=30 krel=100 kside=90 kmake=1 lgain=5", -8.5f, 3.5f, -4, -11.5f, 5, 85, 102 },
        { "House y techno",         "qcut=28 qlowf=60 qlow=1 qm1f=250 qm1=-1.5 qhigh=1 kthr=-16 kratio=2 katk=30 krel=90 kside=80 kmake=1 lgain=5.5 lstyle=1", -8, 3, -4, -11, 6, 118, 135 },
        { "Dubstep y drum and bass","qcut=25 qlowf=55 qlow=1 qm1f=260 qm1=-1.5 qm2f=3500 qm2=-0.5 qdyn2=50 qhigh=0.5 kthr=-14 kratio=2 katk=25 krel=80 kside=120 kmake=1 lgain=6 lstyle=1", -7.5f, 3, -2, -10.5f, 7, 140, 176 },
        { "R&B y soul",             "qcut=25 qlowf=70 qlow=1 qm1f=320 qm1=-1 qhighf=12000 qhigh=1 qana=20 kthr=-17 kratio=1.7 katk=30 krel=200 kmake=1 kana=30 lgain=3.5", -10.5f, 1.5f, -4.5f, -14, 3.5f, 65, 100 },
        { "Funk y disco",           "qcut=30 qlowf=90 qlow=0.5 qm1f=300 qm1=-1 qm2f=2500 qm2=0.5 qhigh=1 qana=25 kthr=-17 kratio=2 katk=35 krel=110 kmake=1 kana=35 lgain=3.5", -10.5f, 0.5f, -8, -11.5f, 6.5f, 100, 125 },
        { "Jazz",                   "qcut=28 qm1f=300 qm1=-0.5 qhighf=12000 qhigh=0.5 qana=15 kthr=-14 kratio=1.4 katk=40 krel=300 kmake=0.5 kana=20 lgain=1.5", -15, -2, -8, -16.5f, 3.5f, 90, 180 },
        { "Acústica y folk",        "qcut=32 qm1f=250 qm1=-1 qhighf=12000 qhigh=1 kthr=-15 kratio=1.5 katk=35 krel=250 kmake=0.5 lgain=2", -13, -3, -10, -17, 3, 75, 125 },
        { "Salsa y cumbia",         "qcut=32 qlowf=95 qlow=0.5 qm1f=350 qm1=-1 qm2f=3000 qm2=0.5 qhigh=0.5 kthr=-16 kratio=1.8 katk=25 krel=120 kmake=1 lgain=4", -10, -0.5f, -8, -12.5f, 7, 88, 112 },
        { "Regional y corridos",    "qcut=35 qlowf=100 qlow=0.5 qm1f=350 qm1=-1 qm2f=3000 qm2=0.5 qhigh=1 kthr=-17 kratio=1.8 katk=25 krel=150 kmake=1 lgain=4", -10, -1.5f, -9, -14, 5, 90, 140 },
        { "Baladas",                "qcut=28 qm1f=300 qm1=-1 qm2f=2800 qm2=0.5 qhighf=12000 qhigh=1 kthr=-17 kratio=1.6 katk=35 krel=250 kmake=1 kana=20 lgain=2.5", -12, -1, -8, -15, 2, 58, 85 },
        { "Lo-fi",                  "qcut=40 qlowf=100 qlow=1 qhighf=8000 qhigh=-2.5 qana=55 kthr=-19 kratio=2.5 katk=20 krel=250 kmake=1.5 kana=50 lgain=2", -13, 2, -6, -21, 3, 68, 92 },
        { "Clásica y orquestal",    "qcut=22 qm1f=300 qm1=-0.5 qhighf=12000 qhigh=0.5 kthr=-10 kratio=1.2 katk=50 krel=500 lgain=0.5 lstyle=3", -18, -6, -9, -24, 1.5f, 50, 130 },
        { "Ambiental y cine",       "qcut=22 qhighf=13000 qhigh=1 qana=15 kthr=-14 kratio=1.3 katk=50 krel=500 kmake=0.5 lgain=1.5 lstyle=3", -16, -1, -6, -19, 0.7f, 50, 130 },
    };
    return genres;
}

enum Character { chBalanced, chEnergetic, chCalm, chBright, chDull, chBass, chVoice, kCharacters };
struct CharacterInfo { const char* name; const char* help; };
inline const CharacterInfo kCharacterInfo[kCharacters] {
    { "Equilibrada",          "Nada sobresale: conserva el balance de la mezcla" },
    { "Movida",               "Más fuerte y con pegada: los golpes pasan antes de comprimir" },
    { "Tranquila",            "Menos compresión y volumen: conserva la dinámica" },
    { "Con muchos agudos",    "Suaviza los agudos y la aspereza sin apagar la canción" },
    { "Con pocos agudos",     "Añade brillo y claridad, y limpia un poco los medios graves" },
    { "Destaca el bajo",      "Mantiene el bajo grande sin que haga bombear al resto" },
    { "Destaca la voz",       "Deja la voz o melodía al frente, con medios limpios" },
};

// Devuelve las letras encendidas. "lufs" es el volumen medido de la cancion: ajusta umbral y empuje. 0 = sin medir.
inline const char* buildMaster (int genre, int character, EffectChain::Values& v, float lufs = 0.f)
{
    const auto& g = getGenres()[(size_t) genre];
    v = EffectChain::defaults();
    readValues (g.values, v);
    const auto add = [&v] (int p, float x) { v[(size_t) p] = std::clamp (v[(size_t) p] + x, kParams[p].min, kParams[p].max); };
    const auto set = [&v] (int p, float x) { v[(size_t) p] = x; };
    const char* active = "qkl";
    float lift = 0.f;
    switch (character)
    {
        case chEnergetic: lift = 1.f; add (pKAtk, 8.f); set (pKRel, 0.75f * v[pKRel]); add (pKRatio, 0.3f); add (pQHigh, 0.3f); set (pLStyle, 1.f); break;
        case chCalm:      lift = -2.f; add (pKThr, 2.f); set (pKRatio, 1.f + 0.6f * (v[pKRatio] - 1.f)); add (pKRel, 100.f); break;
        case chBright:    active = "sqkl"; set (pRDepth, 35.f); set (pRLow, 2500.f); add (pQHigh, -2.f); set (pQM2F, 3500.f); add (pQM2, -1.f); set (pQDyn2, 70.f); break;
        case chDull:      add (pQHigh, 1.8f); add (pQM2, 0.7f); add (pQM1, -0.5f); break;
        case chBass:      lift = -0.5f; add (pQLow, 0.5f); add (pQM1, -0.7f); set (pKSide, std::max (v[pKSide], 140.f)); break;
        case chVoice:     lift = -0.5f; add (pQM1, -0.5f); set (pQM2F, 2800.f); set (pQM2Q, 0.7f); add (pQM2, 0.8f); set (pKRatio, 1.f + 0.85f * (v[pKRatio] - 1.f)); break;
        default: break;
    }
    if (lufs < -1.f)
    {
        // Los valores de fabrica suponen una mezcla de unos -16 LUFS
        add (pKThr, std::clamp (lufs + 16.f, -16.f, 8.f));
        v[pLGain] = std::clamp (g.loudness + lift - lufs, 0.f, 12.f);
    }
    else add (pLGain, lift);
    return active;
}

// Cuanto se aparta la cancion de lo normal en un genero. Mas de 1 ya se nota.
inline std::array<float, kCharacters> characterOf (const SongTraits& t, const Genre& g)
{
    std::array<float, kCharacters> c {};
    c[chBalanced] = 1.f;
    const float usual = 0.5f * (g.onsets + 4.f), vocal = 10.f * std::log10 (1.15f / (3.f * std::pow (10.f, 0.1f * g.low) + 2.f));
    c[chEnergetic] = (t.onsets - usual) / 1.8f;
    c[chCalm] = (usual - t.onsets) / 1.8f;
    c[chBright] = (t.high - g.high) / 4.f;
    c[chDull] = (g.high - t.high) / 5.f;
    c[chBass] = (t.low - g.low) / 3.5f;
    c[chVoice] = (t.vocal - vocal) / 3.5f + (t.mono ? 0.f : t.centred > 8.f ? 0.2f : -0.3f);
    return c;
}
inline float genreDistance (const SongTraits& t, const Genre& g)
{
    const auto sq = [] (float x) { return std::min (6.f, x * x); };
    float tempo = 0.7f;
    if (t.bpm > 0.f)
    {
        tempo = 9.f;
        for (float k : { 0.5f, 1.f, 2.f })
        {
            const float b = t.bpm * k, away = b < g.bpmFrom ? std::log2 (g.bpmFrom / b) : b > g.bpmTo ? std::log2 (b / g.bpmTo) : 0.f;
            tempo = std::min (tempo, away / 0.12f + (k == 1.f ? 0.f : 0.4f));
        }
    }
    return sq ((t.low - g.low) / 3.f) + sq ((t.high - g.high) / 4.f) + 0.5f * sq ((t.sub - g.sub) / 4.f) + sq ((t.onsets - g.onsets) / 2.f) + sq (tempo);
}

struct Advice { int genre, character; };
// Tres opciones, la mejor primero. genre = -1: se estima
inline std::array<Advice, 3> adviseMaster (const SongTraits& t, int genre)
{
    const auto& all = getGenres();
    int first = genre, second = genre;
    if (genre < 0)
    {
        first = 0; second = 1;
        std::vector<int> order;
        for (int i = 0; i < (int) all.size(); ++i) order.push_back (i);
        std::stable_sort (order.begin(), order.end(), [&] (int a, int b) { return genreDistance (t, all[(size_t) a]) < genreDistance (t, all[(size_t) b]); });
        first = order[0]; second = order[1];
    }
    const auto ranking = [&] (int g)
    {
        const auto c = characterOf (t, all[(size_t) g]);
        std::array<int, kCharacters> r {};
        for (int i = 0; i < kCharacters; ++i) r[(size_t) i] = i;
        std::stable_sort (r.begin(), r.end(), [&] (int a, int b) { return c[(size_t) a] > c[(size_t) b]; });
        return r;
    };
    const auto a = ranking (first), b = ranking (second);
    return { Advice { first, a[0] }, Advice { first, a[1] }, genre < 0 ? Advice { second, b[0] } : Advice { first, a[2] } };
}
