#pragma once
// La pedalera: ocho pedales de guitarra en el orden que se quiera, repetidos si hace falta. C++17 puro, sin JUCE.
// Cada pedal tiene cuatro perillas de 0 a 100. Las curvas y filtros son propios; los nombres dicen lo que hacen.
#include "Pitch.h"
#include "Rare.h"
#include "Studio.h"
#include "Versions.h"
#include <cstdlib>

enum PedalType
{
    pdNone, pdComp, pdBoost, pdTreble, pdDriveSoft, pdDriveClear, pdDist, pdDistEdge, pdFuzzWall, pdFuzzBroken, pdFuzzOct, pdMetal, pdGate,
    pdWah, pdAutoWah, pdTalk, pdEq,
    pdVibe, pdPhaser, pdFlanger, pdChorus, pdVibrato, pdTrem, pdSlicer, pdRing,
    pdOctave, pdHarmony, pdWhammy, pdSynth,
    pdTape, pdAnalog, pdDigital, pdReverse, pdSpring, pdRoom,
    pdSwell, pdFeedback, pdAcoustic, pdSitar, pdTwelve,
    pdAmpClean, pdAmpCrunch, pdAmpHeavy, pdCab,
    kPedalTypes
};
inline constexpr int kPedalSlots = 8, kPedalKnobs = 4;

struct PedalInfo { const char* name; const char* group; std::uint32_t colour; const char* knob[kPedalKnobs]; float def[kPedalKnobs]; const char* help; float trim; };
// trim: dB para que, con las perillas como vienen, el pedal suene tan fuerte como lo que entra
inline constexpr PedalInfo kPedals[kPedalTypes] = {
    { "Vac\xc3\xado", "", 0xff3a332e, { "", "", "", "" }, { 0, 0, 0, 0 }, "Elige un pedal para este hueco.", 0 },
    { "Compresor", "Volumen", 0xff3f7fa8, { "Sost\xc3\xa9n", "Ataque", "Tono", "Nivel" }, { 50, 40, 50, 50 }, "Empareja las notas y las hace durar. B\xc3\xa1sico para limpios, funk y solos.", -1 },
    { "Impulso", "Volumen", 0xffd8d2c0, { "Empuje", "Graves", "Agudos", "Nivel" }, { 35, 50, 50, 50 }, "Sube el volumen sin ensuciar. Delante de un ampli, lo empuja a romper.", -4 },
    { "Impulso agudo", "Volumen", 0xff9a8f86, { "Empuje", "Cuerpo", "Suciedad", "Nivel" }, { 50, 30, 35, 50 }, "Empuja solo medios y agudos, como en el rock de los 60 y 70: el ampli canta sin embarrarse.", -3 },
    { "Overdrive suave", "Distorsi\xc3\xb3n", 0xff3f9c4a, { "Ganancia", "Tono", "Cuerpo", "Nivel" }, { 45, 50, 50, 50 }, "Rompe redondo y con los medios al frente. Responde a la fuerza con que tocas.", -8.5f },
    { "Overdrive claro", "Distorsi\xc3\xb3n", 0xffcaa23a, { "Ganancia", "Agudos", "Limpio", "Nivel" }, { 40, 50, 45, 50 }, "Ensucia sin tapar tu sonido: debajo sigue la guitarra limpia.", -3.5f },
    { "Distorsi\xc3\xb3n", "Distorsi\xc3\xb3n", 0xff2b2b2e, { "Ganancia", "Filtro", "Cuerpo", "Nivel" }, { 55, 40, 50, 50 }, "\xc3\x81spera y directa. Filtro quita agudos seg\xc3\xban lo giras.", -10 },
    { "Distorsi\xc3\xb3n con filo", "Distorsi\xc3\xb3n", 0xffd9772a, { "Ganancia", "Tono", "Cuerpo", "Nivel" }, { 55, 50, 50, 50 }, "Dura y brillante, con los medios un poco hundidos.", -8 },
    { "Muro de fuzz", "Distorsi\xc3\xb3n", 0xff7a3340, { "Sost\xc3\xa9n", "Tono", "Medios", "Nivel" }, { 65, 50, 30, 50 }, "Un muro enorme que no se acaba. Notas largas, grunge y shoegaze.", -9.5f },
    { "Fuzz roto", "Distorsi\xc3\xb3n", 0xffb23a3a, { "Fuzz", "Tono", "Ahogo", "Nivel" }, { 70, 50, 40, 50 }, "Peludo y con la pila gastada: las notas se cortan al apagarse. Ahogo decide cu\xc3\xa1nto.", -9 },
    { "Fuzz con octava", "Distorsi\xc3\xb3n", 0xff5a2f7a, { "Fuzz", "Tono", "Octava", "Nivel" }, { 60, 55, 70, 50 }, "Aparece una octava arriba, como un grito. Mejor con notas sueltas y la pastilla del m\xc3\xa1stil.", -1 },
    { "Metal", "Distorsi\xc3\xb3n", 0xff3a3f46, { "Ganancia", "Medios", "Barrido", "Nivel" }, { 65, 30, 40, 50 }, "Ganancia alta y graves apretados. Medios y Barrido mueven el agujero del centro.", 2.5f },
    { "Puerta de ruido", "Volumen", 0xff5e7189, { "Umbral", "Soltar", "Cierre", "Nivel" }, { 35, 35, 100, 50 }, "Calla el zumbido cuando no tocas. Con Soltar corto deja los riffs como cuchillos.", 0 },

    { "Wah", "Filtro", 0xff2f2f33, { "Pedal", "Cuello", "Alcance", "Nivel" }, { 50, 55, 60, 50 }, "Mueve la perilla Pedal, o autom\xc3\xa1tala, como si fuera tu pie.", 0 },
    { "Auto-wah", "Filtro", 0xffc98a1b, { "Sensible", "Alcance", "Cuello", "Soltar" }, { 60, 65, 55, 35 }, "El wah se abre solo con cada golpe. Funk inmediato.", 4 },
    { "Pedal que habla", "Filtro", 0xffb0607a, { "Vocal", "Velocidad", "Boca", "Nivel" }, { 20, 0, 60, 50 }, "Tu guitarra dice a, e, i, o, u. Sube Velocidad y habla sola.", 0 },
    { "Ecualizador", "Filtro", 0xff6f8f3c, { "Graves", "Medios", "Agudos", "Nivel" }, { 50, 50, 50, 50 }, "Tres zonas. Sube los medios para un solo, b\xc3\xa1jalos para ritmo.", 0 },

    { "Vibe giratorio", "Movimiento", 0xff4a4f7a, { "Velocidad", "Fondo", "Vibrato", "Nivel" }, { 35, 65, 0, 50 }, "Remolino espeso de los 60, con una bombilla que late. Psicodelia l\xc3\xadquida.", 0 },
    { "Phaser", "Movimiento", 0xffd98a2a, { "Velocidad", "Fondo", "Regreso", "Mezcla" }, { 30, 65, 40, 100 }, "Barrido suave que da vueltas. R\xc3\xadtmicas funk y solos que flotan.", 2 },
    { "Flanger", "Movimiento", 0xff6a5fb0, { "Velocidad", "Fondo", "Regreso", "Mezcla" }, { 20, 60, 60, 80 }, "Avi\xc3\xb3n que pasa. Con mucho Regreso, met\xc3\xa1lico.", -1.5f },
    { "Chorus", "Movimiento", 0xff3f9cb0, { "Velocidad", "Fondo", "Ancho", "Mezcla" }, { 35, 50, 60, 50 }, "Limpios brillantes y anchos de los 80.", 0 },
    { "Vibrato", "Movimiento", 0xff5a63a8, { "Velocidad", "Fondo", "Entrada", "Tono" }, { 50, 40, 20, 70 }, "La afinaci\xc3\xb3n tiembla. Entrada hace que empiece poco a poco en cada nota.", 0 },
    { "Tr\xc3\xa9molo", "Movimiento", 0xff7d5ba6, { "Velocidad", "Fondo", "Forma", "Nivel" }, { 45, 60, 20, 50 }, "El volumen late como en los amplis viejos. Forma va de redonda a cortada.", 0 },
    { "Cortador", "Movimiento", 0xffa8476f, { "Paso", "Dibujo", "Filo", "Fondo" }, { 60, 20, 80, 100 }, "Corta tus acordes en un ritmo, al tempo de la canci\xc3\xb3n. Dibujo cambia el patr\xc3\xb3n.", 0 },
    { "Anillo", "Raros", 0xff4f7f5a, { "Frecuencia", "Vaiv\xc3\xa9n", "Tono", "Mezcla" }, { 40, 10, 60, 60 }, "Multiplica la guitarra por un tono: campanas, robots y radios.", 2 },

    { "Octavador", "Tono", 0xff8a5a2a, { "Una abajo", "Dos abajo", "Limpio", "Tono" }, { 70, 20, 70, 50 }, "A\xc3\xb1" "ade un bajo gordo por debajo. Toca notas sueltas.", 0 },
    { "Armonizador", "Tono", 0xff3d7d6a, { "Intervalo", "Desafinar", "Segunda", "Limpio" }, { 82, 15, 70, 80 }, "Una segunda guitarra que te sigue a la distancia que elijas.", 0 },
    { "L\xc3\xa1tigo de tono", "Tono", 0xffc23a2a, { "Pedal", "Hasta", "Deslizar", "Limpio" }, { 0, 85, 20, 0 }, "Dobla las notas hasta dos octavas. Mueve o automatiza Pedal: buceos y sirenas.", 0 },
    { "Sinte de guitarra", "Raros", 0xff2f6f9c, { "Onda", "Filtro", "Envolvente", "Limpio" }, { 30, 45, 60, 20 }, "Un sintetizador que toca lo que tocas. Una nota cada vez.", 1.5f },

    { "Eco de cinta", "Eco y espacio", 0xff8b6b4a, { "Tiempo", "Repeticiones", "Desgaste", "Mezcla" }, { 55, 40, 45, 35 }, "Repeticiones c\xc3\xa1lidas que tiemblan y se van apagando.", -1 },
    { "Eco anal\xc3\xb3gico", "Eco y espacio", 0xff8f2f6a, { "Tiempo", "Repeticiones", "Oscuro", "Mezcla" }, { 50, 45, 55, 35 }, "Oscuro y suave: se queda detr\xc3\xa1s de lo que tocas.", -1 },
    { "Eco digital", "Eco y espacio", 0xffbfc4c8, { "Al tempo", "Repeticiones", "Tono", "Mezcla" }, { 50, 40, 75, 35 }, "Claro y clavado al tempo. En corchea con punto hace galopar un riff.", -1.5f },
    { "Eco al rev\xc3\xa9s", "Eco y espacio", 0xff4a5a9a, { "Tiempo", "Repeticiones", "Tono", "Mezcla" }, { 55, 30, 65, 50 }, "Cada nota vuelve de atr\xc3\xa1s hacia delante, como en un sue\xc3\xb1o.", -3 },
    { "Muelle", "Eco y espacio", 0xffb8a05a, { "Duraci\xc3\xb3n", "Goteo", "Tono", "Mezcla" }, { 50, 55, 55, 35 }, "La reverb de los amplis: salpica y gotea. Surf y rockabilly.", -3 },
    { "Sala", "Eco y espacio", 0xff3f9c86, { "Duraci\xc3\xb3n", "Tama\xc3\xb1o", "Tono", "Mezcla" }, { 45, 50, 55, 30 }, "Un espacio natural alrededor de la guitarra.", 0 },

    { "Subida lenta", "Raros", 0xff7a8f9c, { "Sensible", "Subida", "Curva", "Nivel" }, { 55, 45, 50, 50 }, "Borra la p\xc3\xba" "a: cada nota entra desde el silencio, como un viol\xc3\xadn.", 0 },
    { "Realimentaci\xc3\xb3n", "Raros", 0xffa33a22, { "Cu\xc3\xa1nto", "Arm\xc3\xb3nico", "Subida", "Limpio" }, { 60, 40, 45, 80 }, "Como pegar la guitarra al ampli: mant\xc3\xa9n una nota y empieza a cantar sola.", 1 },
    { "Ac\xc3\xbastica", "Guitarras", 0xffb07a3a, { "Caja", "Aire", "Tama\xc3\xb1o", "Limpio" }, { 65, 55, 50, 0 }, "Hace que la el\xc3\xa9" "ctrica parezca una de caja. Mejor en limpio.", 2 },
    { "Sitar", "Guitarras", 0xffc9632a, { "Zumbido", "Cuerdas", "Nota", "Limpio" }, { 65, 55, 33, 35 }, "Puente que zumba y cuerdas que vibran solas en la nota que elijas.", -3 },
    { "Doce cuerdas", "Guitarras", 0xff9a8a3a, { "Octavas", "Desafinar", "Brillo", "Limpio" }, { 60, 45, 60, 85 }, "Dobla cada cuerda: folk brillante con cualquier guitarra.", 0 },

    { "Ampli limpio", "Amplis", 0xffcfc3a5, { "Volumen", "Graves", "Medios", "Agudos" }, { 40, 50, 45, 55 }, "Cristalino y con aire. Ya trae su altavoz.", 0 },
    { "Ampli crujiente", "Amplis", 0xffa8842a, { "Ganancia", "Graves", "Medios", "Agudos" }, { 50, 45, 60, 55 }, "Rock cl\xc3\xa1sico: cruje al tocar fuerte y se limpia al tocar suave. Ya trae su altavoz.", -3.5f },
    { "Ampli pesado", "Amplis", 0xff4a1f1f, { "Ganancia", "Graves", "Medios", "Agudos" }, { 60, 55, 40, 55 }, "Saturado y apretado para metal y rock moderno. Ya trae su altavoz.", -10 },
    { "Altavoz", "Amplis", 0xff5a4a3a, { "Tama\xc3\xb1o", "Micr\xc3\xb3" "fono", "Distancia", "Nivel" }, { 60, 50, 20, 50 }, "Solo la caja y el micr\xc3\xb3" "fono. Ponlo al final si usas distorsiones sin ampli.", 0 },
};

// Algunas perillas eligen de una lista en vez de ir de 0 a 100
inline constexpr float kPedalBeats[] = { 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f, 1.5f, 2.f };
inline constexpr const char* kPedalBeatNames[] = { "1/16", "1/8 tres.", "1/8", "1/8 punto", "1/4", "1/4 punto", "1/2" };
inline constexpr int kPedalSteps[] = { -12, -9, -7, -5, -4, -3, 3, 4, 5, 7, 9, 12, 19, 24 };
inline constexpr int kPedalBends[] = { -24, -12, -7, -5, -2, 2, 5, 7, 12, 24 };
inline int pedalPick (float k, int count) { return std::min (count - 1, std::max (0, (int) (k * (float) count))); }

// Espacio pequeño para pedales: muelle que gotea o sala
class PedalSpace
{
public:
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        static constexpr float ms[] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 61.7f };
        static constexpr float in[] = { 4.7f, 3.6f, 12.7f, 9.3f };
        for (int i = 0; i < 6; ++i) { base[i] = 0.001f * ms[i] * fs; line[i].allocate ((int) (2.2f * base[i]) + 64); }
        for (int i = 0; i < 4; ++i) { passBase[i] = 0.001f * in[i] * fs; pass[i].allocate ((int) passBase[i] + 8); }
        hold = std::max (1, (int) (fs / 11000.f + 0.5f));
        reset();
    }
    void reset() { for (auto& l : line) l.clear(); for (auto& p : pass) p.clear(); for (float& v : low) v = 0.f; for (auto& t : chirp) for (auto& z : t) z.fill (0.f); at = 0; phase = 0.f; for (float& v : back) v = 0.f; for (float& v : dc) v = 0.f; }
    void room (float in, float* out, float seconds, float size, float tone)
    {
        for (int i = 0; i < 4; ++i) { const float z = pass[i].read (passBase[i]), v = in - 0.62f * z; pass[i].push (v); in = z + 0.62f * v; }
        phase += 0.7f / fs; phase -= std::floor (phase);
        const float grow = 0.55f + 1.4f * size, damp = onePoleHz (1200.f * std::pow (9.f, tone), fs);
        float y[6], sum = 0.f;
        for (int i = 0; i < 6; ++i)
        {
            const float d = base[i] * grow;
            low[i] += damp * (line[i].read (d + 0.0002f * fs * std::sin (6.2831853f * (phase + (float) i / 6.f))) - low[i]);
            y[i] = low[i] * std::pow (10.f, -3.f * d / (seconds * fs));
            sum += y[i];
        }
        for (int i = 0; i < 6; ++i) line[i].push (y[i] - sum / 3.f + 0.35f * ((i & 1) ? -in : in));
        out[0] = 0.9f * (y[0] - y[2] + y[4]); out[1] = 0.9f * (y[1] - y[3] + y[5]);
    }
    // En un muelle los graves llegan antes que los agudos y rebotan de punta a punta: por eso gotea
    void spring (float in, float* out, float seconds, float drip, float tone)
    {
        static constexpr float ms[] = { 33.f, 41.f };
        const float damp = onePoleHz (1400.f * std::pow (3.2f, tone), fs), cut = onePoleHz (110.f, fs), a = 0.35f + 0.4f * drip;
        const int used = 24 + (int) (56.f * drip);
        phase += 1.3f / fs; phase -= std::floor (phase);
        for (int s = 0; s < 2; ++s)
        {
            const float d = 0.001f * ms[s] * fs, keep = -std::pow (10.f, -3.f * 2.f * d / (seconds * fs));
            float v = in + keep * back[s];
            for (int i = 0; i < used; ++i)
            {
                float& z = chirp[s][(size_t) i][(size_t) at];
                const float y = z - a * v;
                z = v + a * y; v = y;
            }
            low[s] += damp * (v - low[s]);
            low[2 + s] += damp * (low[s] - low[2 + s]);
            dc[s] += cut * (low[2 + s] - dc[s]);
            line[s].push (low[2 + s] - dc[s]);
            back[s] = line[s].read (d + 0.00012f * fs * std::sin (6.2831853f * (phase + 0.5f * (float) s)));
        }
        at = (at + 1) % hold;
        out[0] = 1.5f * (back[0] + 0.35f * back[1]); out[1] = 1.5f * (back[1] + 0.35f * back[0]);
    }

private:
    ReverbEngine::Delay line[6], pass[4];
    std::array<std::array<std::array<float, 20>, 80>, 2> chirp {};
    float fs = 48000.f, base[6] {}, passBase[4] {}, low[6] {}, back[2] {}, dc[2] {}, phase = 0.f;
    int hold = 4, at = 0;
};

class Pedal
{
public:
    static constexpr float kEchoSec = 1.6f;
    void prepare (float sampleRate)
    {
        fs = sampleRate;
        dirt.prepare (fs); pitch.prepare (fs); swirl.prepare (fs); space.prepare (fs); strings.prepare (fs); ear.prepare (fs);
        for (auto& l : line) l.allocate ((int) (kEchoSec * fs) + 16);
        reset();
    }
    void reset()
    {
        dirt.reset(); pitch.reset(); swirl.reset(); chorus.reset(); trem.reset(); space.reset(); strings.reset(); ear.reset();
        for (auto& l : line) l.clear();
        for (auto& b : eq) b.clear();
        for (auto& c : ch) c = {};
        env = slow = lfo = osc = sub = gain = rise = 0.f; flip = flop = 1.f; armed = false; tick = 0; time = 0.05f * fs; hum = 0.f; hz = 110.f; quiet = 0;
    }
    // k: perillas 0..1 ya suavizadas; beat: posicion en pulsos; beatLength: muestras por pulso
    void process (float* x, int type, const float* k, double beat, float beatLength)
    {
        const float in[2] = { x[0], x[1] }, mono = 0.5f * (x[0] + x[1]), loud = std::max (std::abs (x[0]), std::abs (x[1]));
        env += (1.f - std::exp (-1.f / ((loud > env ? 0.002f : 0.09f) * fs))) * (loud - env);
        slow += (1.f - std::exp (-1.f / ((loud > slow ? 0.03f : 0.25f) * fs))) * (loud - slow);
        const bool update = tick == 0;
        tick = (tick + 1) & 15;
        const auto level = [] (float v) { return std::pow (10.f, 1.2f * (v - 0.5f)) * std::min (1.f, 12.f * v); }; // 50 = igual
        const auto tilt = [] (float v) { return 24.f * (v - 0.5f); };
        const float db = 20.f * std::log10 (std::max (env, 1.0e-6f));
        float out = 1.f;
        switch (type)
        {
            case pdComp:
            {
                if (update) { eq[0].shelf (2500.f, 0.6f * tilt (k[2]), 1.f, fs); }
                const float over = std::max (0.f, db + 14.f + 26.f * k[0]), want = over * (0.5f + 0.35f * k[0]);
                gain += (1.f - std::exp (-1.f / ((want > gain ? 0.0008f + 0.05f * k[1] * k[1] : 0.16f) * fs))) * (want - gain);
                const float g = std::pow (10.f, 0.05f * (14.f * k[0] - gain));
                for (int c = 0; c < 2; ++c) x[c] = eq[0].run (g * x[c], c);
                out = level (k[3]);
                break;
            }
            case pdBoost:
                if (update) { eq[0].shelf (200.f, 0.7f * tilt (k[1]), -1.f, fs); eq[1].shelf (2800.f, 0.7f * tilt (k[2]), 1.f, fs); }
                for (int c = 0; c < 2; ++c) { const float v = eq[1].run (eq[0].run (x[c], c), c) * std::pow (10.f, k[0]); x[c] = 2.5f * std::tanh (0.4f * v); }
                out = level (k[3]);
                break;
            case pdTreble:
                if (update) { eq[0].shelf (1700.f, -14.f + 14.f * k[1], -1.f, fs); eq[1].lowPass (7000.f, fs); }
                for (int c = 0; c < 2; ++c) x[c] = eq[0].run (x[c], c);
                dirt.process (x, 3, 0.1f + 0.5f * k[2], 0.8f, 40.f, 3.f + 12.f * k[0], 1.f);
                for (int c = 0; c < 2; ++c) x[c] = eq[1].run (x[c], c);
                out = level (k[3]);
                break;
            case pdDriveSoft: drive (x, 6, k[0], 0.25f + 0.6f * k[1], update, 180.f, 0.6f * tilt (k[2])); out = level (k[3]); break;
            case pdDriveClear:
            {
                if (update) eq[0].shelf (2500.f, 0.7f * tilt (k[1]), 1.f, fs);
                dirt.process (x, 0, 0.15f + 0.7f * k[0], 0.75f, 60.f, 2.f, 1.f - 0.75f * k[2]);
                for (int c = 0; c < 2; ++c) x[c] = eq[0].run (x[c], c);
                out = level (k[3]);
                break;
            }
            case pdDist:       drive (x, 7, k[0], 0.95f - 0.75f * k[1], update, 200.f, 0.6f * tilt (k[2])); out = level (k[3]); break;
            case pdDistEdge:   drive (x, 9, k[0], 0.3f + 0.65f * k[1], update, 200.f, 0.6f * tilt (k[2])); out = level (k[3]); break;
            case pdFuzzWall:   drive (x, 8, k[0], 0.25f + 0.6f * k[1], update, 0.f, 0.f, 800.f, 20.f * k[2]); out = level (k[3]); break;
            case pdFuzzBroken:
            {
                drive (x, 10, k[0], 0.25f + 0.65f * k[1], update, 0.f, 0.f);
                const float want = std::min (1.f, std::max (0.f, (db + 62.f - 38.f * k[2]) / 8.f));
                gain += (1.f - std::exp (-1.f / ((want > gain ? 0.001f : 0.02f) * fs))) * (want - gain);
                out = gain * level (k[3]);
                break;
            }
            case pdFuzzOct:
            {
                // Rectificar la onda dobla sus vueltas: eso es la octava
                for (int c = 0; c < 2; ++c)
                {
                    auto& s = ch[c];
                    s.a += onePoleHz (1100.f, fs) * (x[c] - s.a);
                    const float up = std::abs (s.a);
                    s.b += onePoleHz (90.f, fs) * (up - s.b);
                    x[c] = (1.f - k[2]) * x[c] + 1.9f * k[2] * (up - s.b);
                }
                dirt.process (x, 1, 0.35f + 0.6f * k[0], 0.25f + 0.65f * k[1], 70.f, 0.f, 1.f);
                out = level (k[3]);
                break;
            }
            case pdMetal:
            {
                if (update) { eq[0].highPass (120.f, fs); eq[1].peak (850.f, 7.f, 0.7f, fs); eq[2].peak (300.f * std::pow (8.f, k[2]), 28.f * (k[1] - 0.6f), 0.8f, fs); eq[3].shelf (110.f, 5.f, -1.f, fs); eq[4].lowPass (7500.f, fs); }
                for (int c = 0; c < 2; ++c) x[c] = std::tanh (4.f * eq[1].run (eq[0].run (x[c], c), c));
                dirt.process (x, 2, 0.35f + 0.6f * k[0], 0.85f, 90.f, 0.f, 1.f);
                for (int c = 0; c < 2; ++c) x[c] = eq[4].run (eq[3].run (eq[2].run (x[c], c), c), c);
                out = level (k[3]);
                break;
            }
            case pdGate:
            {
                const float line0 = -75.f + 50.f * k[0];
                if (db > line0 + 3.f) armed = true; else if (db < line0) armed = false;
                const float want = armed ? 1.f : 1.f - k[2];
                gain += (1.f - std::exp (-1.f / ((want > gain ? 0.0007f : 0.006f + 0.5f * k[1] * k[1]) * fs))) * (want - gain);
                out = gain * level (k[3]);
                break;
            }
            case pdWah: wah (x, k[0], k[1], k[2]); out = level (k[3]); break;
            case pdAutoWah:
            {
                const float want = std::min (1.f, env * std::pow (10.f, 1.6f * k[0]));
                gain += (1.f - std::exp (-1.f / ((want > gain ? 0.004f : 0.04f + 0.5f * k[3]) * fs))) * (want - gain);
                wah (x, gain, k[2], k[1]);
                break;
            }
            case pdTalk:
            {
                lfo += 6.f * k[1] * k[1] / fs; lfo -= std::floor (lfo);
                if (update)
                {
                    static constexpr float f[5][3] = { { 730, 1220, 2600 }, { 480, 1900, 2600 }, { 280, 2350, 3050 }, { 480, 860, 2500 }, { 320, 740, 2350 } };
                    float at = 4.f * k[0] + (k[1] > 0.005f ? 4.f * (0.5f - 0.5f * std::cos (6.2831853f * lfo)) : 0.f);
                    if (at > 4.f) at = 8.f - at;
                    const int i = std::min (3, (int) at);
                    const float t = at - (float) i;
                    for (int b = 0; b < 3; ++b) eq[b].bandPass (f[i][b] + t * (f[i + 1][b] - f[i][b]), 3.f + 9.f * k[2], fs);
                }
                dirt.process (x, 3, 0.35f, 0.9f, 80.f, 0.f, 0.7f);
                for (int c = 0; c < 2; ++c) { const float v = x[c]; x[c] = (1.8f + 2.2f * k[2]) * (eq[0].run (v, c) + 0.75f * eq[1].run (v, c) + 0.35f * eq[2].run (v, c)) + 0.06f * v; }
                out = level (k[3]);
                break;
            }
            case pdEq:
                if (update) { eq[0].shelf (160.f, 1.2f * tilt (k[0]), -1.f, fs); eq[1].peak (750.f, 1.2f * tilt (k[1]), 0.7f, fs); eq[2].shelf (3000.f, 1.2f * tilt (k[2]), 1.f, fs); }
                for (int c = 0; c < 2; ++c) x[c] = eq[2].run (eq[1].run (eq[0].run (x[c], c), c), c);
                out = level (k[3]);
                break;

            case pdVibe:    swirl.process (x, speed (k[0]), 1.2f * k[1], 0.4f, 1.f + k[2], ClassicPhaser::kVibe, -1.f); out = 1.25f * level (k[3]); break;
            case pdPhaser:  swirl.process (x, speed (k[0]), 1.1f * k[1], 1.6f * k[2], k[3], ClassicPhaser::kOrange, -1.f); break;
            case pdFlanger: swirl.process (x, 0.4f * speed (k[0]), k[1], 0.97f * k[2], k[3], ClassicPhaser::kFlanger, -1.f); break;
            case pdChorus:  chorus.process (x, line, fs, ClassicChorus::kPedal, 0.25f + 2.f * k[0], 2.f * k[1], k[3], k[2]); break;
            case pdVibrato:
            {
                onset (0.35f);
                rise += (1.f - std::exp (-1.f / ((0.01f + 1.2f * k[2]) * fs))) * (1.f - rise);
                if (began) rise *= 0.15f;
                lfo += (2.f + 7.f * k[0]) / fs; lfo -= std::floor (lfo);
                const float d = (0.0022f + 0.0016f * k[1] * k[1] * rise * std::sin (6.2831853f * lfo)) * fs, top = onePoleHz (1500.f * std::pow (10.f, k[3]), fs);
                for (int c = 0; c < 2; ++c) { line[(size_t) c].push (x[c]); ch[c].a += top * (line[(size_t) c].read (d) - ch[c].a); x[c] = ch[c].a; }
                break;
            }
            case pdTrem:
            {
                float none[2] {};
                const int kind = k[2] < 0.34f ? ClassicTremolo::kOptical : k[2] < 0.67f ? ClassicTremolo::kHarmonic : ClassicTremolo::kValve;
                trem.process (x, none, fs, 0.8f + 11.f * k[0] * k[0], -1.f, k[1], k[2] > 0.84f ? 2 : 0, 0.f, kind);
                out = (1.f + 0.6f * k[1]) * level (k[3]);
                break;
            }
            case pdSlicer:
            {
                static constexpr unsigned patterns[] = { 0x5555, 0x7777, 0xD6D6, 0x9B9B, 0xEDB6, 0x3737, 0xB5AD, 0xFAD5 };
                const double steps = beat * 4.0 * 0.5 / (double) kPedalBeats[pedalPick (k[0], 7)];
                const double place = steps - std::floor (steps / 16.0) * 16.0;
                const int step = (int) place;
                const float inside = (float) (place - step), open = ((patterns[pedalPick (k[1], 8)] >> step) & 1u) != 0 && inside < 0.5f + 0.49f * (1.f - k[2]) + 0.35f * k[2] ? 1.f : 0.f;
                gain += (1.f - std::exp (-1.f / ((0.0015f + 0.03f * (1.f - k[2]) * (1.f - k[2])) * fs))) * (open - gain);
                out = 1.f - k[3] * (1.f - gain);
                break;
            }
            case pdRing:
            {
                lfo += 4.f * k[1] / fs; lfo -= std::floor (lfo);
                osc += 25.f * std::pow (120.f, k[0]) * (1.f + 0.25f * k[1] * std::sin (6.2831853f * lfo)) / fs; osc -= std::floor (osc);
                const float s = 1.41421356f * std::sin (6.2831853f * osc), top = onePoleHz (900.f * std::pow (16.f, k[2]), fs);
                for (int c = 0; c < 2; ++c) { ch[c].a += top * (x[c] * s - ch[c].a); x[c] += k[3] * (ch[c].a - x[c]); }
                break;
            }

            case pdOctave:
            {
                // Cuenta las vueltas de la onda ya filtrada: cambia de signo cada una (octava) y cada dos (dos octavas)
                ch[0].a += onePoleHz (260.f, fs) * (mono - ch[0].a); ch[0].b += onePoleHz (260.f, fs) * (ch[0].a - ch[0].b); ch[0].c += onePoleHz (45.f, fs) * (ch[0].b - ch[0].c);
                const float w = ch[0].b - ch[0].c;
                slowPeak = std::max (std::abs (w), slowPeak * std::exp (-1.f / (0.03f * fs)));
                if (! armed && w > 0.35f * slowPeak && slowPeak > 0.0008f) { armed = true; flip = -flip; if (flip > 0.f) flop = -flop; }
                else if (armed && w < -0.35f * slowPeak) armed = false;
                const float soft = onePoleHz (180.f + 900.f * k[3], fs);
                ch[1].a += soft * (2.6f * w * flip - ch[1].a); ch[1].b += soft * (ch[1].a - ch[1].b);
                ch[1].c += soft * (2.6f * std::abs (w) * flip * flop - ch[1].c); ch[0].d += soft * (ch[1].c - ch[0].d);
                for (float* v = x; v < x + 2; ++v) *v = k[2] * *v + 1.3f * k[0] * ch[1].b + 1.3f * k[1] * ch[0].d;
                break;
            }
            case pdHarmony:
            {
                pitch.process (x, (float) kPedalSteps[pedalPick (k[0], 14)] + 0.35f * k[1], 1.f, 1.f);
                for (int c = 0; c < 2; ++c) x[c] = 0.85f * (k[2] * x[c] + k[3] * in[c]);
                break;
            }
            case pdWhammy:
                pitch.process (x, k[0] * (float) kPedalBends[pedalPick (k[1], 10)], 4.f + 250.f * k[2] * k[2], 1.f);
                for (int c = 0; c < 2; ++c) x[c] += k[3] * (in[c] - 0.3f * x[c]);
                break;
            case pdSynth:
            {
                track (mono);
                osc += hz / fs; osc -= std::floor (osc);
                sub += 0.5f * hz / fs; sub -= std::floor (sub);
                const float t = hz / fs;
                auto edge = [t] (float p) { return p < t ? (p / t) * (2.f - p / t) - 1.f : p > 1.f - t ? ((p - 1.f) / t) * ((p - 1.f) / t + 2.f) + 1.f : 0.f; };
                const float saw = 2.f * osc - 1.f - edge (osc);
                float half = osc + 0.5f; half -= std::floor (half);
                const float square = 0.7f * (saw - (2.f * half - 1.f - edge (half))), low1 = std::sin (6.2831853f * sub);
                const float wave = k[0] < 0.5f ? saw + 2.f * k[0] * (square - saw) : square + (2.f * k[0] - 1.f) * (0.45f * square + 0.9f * low1 - square);
                const float cut = 110.f * std::pow (60.f, std::min (1.f, k[1] + 1.4f * k[2] * std::min (0.7f, 1.6f * env)));
                const float v = filter (wave * std::min (0.8f, 1.5f * env) * hum, 0, cut, 3.f, false);
                for (int c = 0; c < 2; ++c) x[c] = 1.1f * v + k[3] * in[c];
                break;
            }

            case pdTape: case pdAnalog: case pdDigital: echo (x, type, k, beatLength); break;
            case pdReverse:
            {
                const float window = std::min (0.75f, 0.12f + 0.6f * k[0]) * fs, top = onePoleHz (900.f * std::pow (14.f, k[2]), fs);
                lfo += 1.f / window; lfo -= std::floor (lfo);
                float half = lfo + 0.5f; half -= std::floor (half);
                const float w = 0.5f - 0.5f * std::cos (6.2831853f * lfo);
                for (int c = 0; c < 2; ++c)
                {
                    auto& l = line[(size_t) c];
                    const float y = w * l.read (2.f + 2.f * lfo * window) + (1.f - w) * l.read (2.f + 2.f * half * window);
                    ch[c].a += top * (y - ch[c].a);
                    l.push (x[c] + 0.8f * k[1] * std::tanh (ch[c].a));
                    x[c] = std::min (1.f, 2.f - 2.f * k[3]) * x[c] + std::min (1.f, 2.f * k[3]) * 1.3f * ch[c].a;
                }
                break;
            }
            case pdSpring: case pdRoom:
            {
                float wet[2];
                if (type == pdSpring) space.spring (mono, wet, 0.8f + 4.f * k[0], k[1], k[2]); else space.room (mono, wet, 0.3f * std::pow (16.f, k[0]), k[1], k[2]);
                for (int c = 0; c < 2; ++c) x[c] = std::min (1.f, 2.f - 2.f * k[3]) * x[c] + std::min (1.f, 2.f * k[3]) * wet[c];
                break;
            }

            case pdSwell:
            {
                onset (0.2f + 0.5f * (1.f - k[0]));
                if (began) quiet = (int) (0.004f * fs);
                if (quiet > 0) { --quiet; rise += (1.f - std::exp (-1.f / (0.001f * fs))) * (0.f - rise); }
                else rise = std::min (1.f, rise + 1.f / ((0.03f + 1.6f * k[1] * k[1]) * fs));
                if (db < -58.f) rise = std::max (0.f, rise - 1.f / (0.1f * fs));
                out = std::pow (rise, 0.6f + 2.4f * k[2]) * 1.5f * level (k[3]);
                break;
            }
            case pdFeedback:
            {
                static constexpr float times[] = { 1.f, 2.f, 3.f, 4.f, 6.f };
                track (mono);
                const float want = hum > 0.5f ? 1.f : 0.f;
                rise += (1.f - std::exp (-1.f / ((want > rise ? 0.15f + 2.f * k[2] : 0.12f) * fs))) * (want - rise);
                lfo += 5.1f / fs; lfo -= std::floor (lfo);
                osc += hz * times[pedalPick (k[1], 5)] * (1.f + 0.004f * rise * std::sin (6.2831853f * lfo)) / fs; osc -= std::floor (osc);
                const float held = std::max (env, 0.6f * slow), sing = std::tanh (2.f * std::sin (6.2831853f * osc) + 0.3f * mono) * rise * rise * k[0] * std::min (0.5f, 2.2f * std::sqrt (std::max (0.f, held)) * 0.4f);
                for (int c = 0; c < 2; ++c) x[c] = k[3] * in[c] + sing;
                break;
            }
            case pdAcoustic:
            {
                if (update)
                {
                    const float size = std::pow (2.f, 0.7f * (0.5f - k[2]));
                    eq[0].peak (105.f * size, 11.f * k[0], 2.6f, fs); eq[1].peak (210.f * size, 8.f * k[0], 2.f, fs); eq[2].peak (820.f, -13.f * k[0], 0.7f, fs);
                    eq[3].peak (2700.f, -7.f * k[0], 1.f, fs); eq[4].shelf (5200.f, 15.f * k[1], 1.f, fs); eq[5].highPass (75.f, fs);
                }
                for (int c = 0; c < 2; ++c)
                {
                    float v = x[c];
                    for (int b = 0; b < 6; ++b) v = eq[b].run (v, c);
                    auto& l = line[(size_t) c];
                    l.push (v);
                    // Rebotes muy cortos dentro de la caja
                    const float r = 0.001f * fs * (0.8f + 0.5f * k[2]) * (c == 0 ? 1.f : 1.07f);
                    v += 0.34f * k[0] * (l.read (2.9f * r) - 0.8f * l.read (4.7f * r) + 0.6f * l.read (7.9f * r) - 0.45f * l.read (12.3f * r));
                    x[c] = v + k[3] * (in[c] - v);
                }
                break;
            }
            case pdSitar:
            {
                // El puente ancho recorta la cuerda segun su fuerza: eso son los zumbidos
                float y[2];
                for (int c = 0; c < 2; ++c)
                {
                    auto& l = line[(size_t) c];
                    l.push (x[c]);
                    const float squeeze = std::min (1.f, env * 5.f), v = l.read (2.f + 0.0011f * fs * (1.f - squeeze));
                    const float bright = x[c] - ch[c].a; ch[c].a += onePoleHz (900.f, fs) * (x[c] - ch[c].a);
                    y[c] = x[c] + k[0] * (1.6f * std::max (0.f, std::tanh (6.f * bright)) * squeeze * 0.35f - 0.75f * v);
                    ch[c].b += onePoleHz (60.f, fs) * (y[c] - ch[c].b); y[c] -= ch[c].b;
                }
                float s[2] = { y[0], y[1] };
                strings.process (s, Resonator::kSitar, 36.f + std::floor (12.f * std::min (0.999f, k[2]) + 0.0001f), 2, 3.5f, 0.75f, 0.6f, 1.f);
                for (int c = 0; c < 2; ++c) x[c] = 0.9f * y[c] + 0.55f * k[1] * s[c] + k[3] * 0.6f * in[c];
                break;
            }
            case pdTwelve:
            {
                for (int c = 0; c < 2; ++c) line[(size_t) c].push (x[c]);
                if (update) eq[0].shelf (2600.f, 12.f * k[2], 1.f, fs);
                pitch.process (x, 12.f + 0.12f * k[1], 1.f, 1.f);
                lfo += 0.31f / fs; lfo -= std::floor (lfo);
                for (int c = 0; c < 2; ++c)
                {
                    const float twin = line[(size_t) c].read ((0.013f + 0.0016f * k[1] * std::sin (6.2831853f * (lfo + 0.3f * (float) c))) * fs);
                    x[c] = 0.8f * (k[3] * in[c] + eq[0].run (0.75f * k[0] * x[c] + 0.55f * twin, c));
                }
                break;
            }

            case pdAmpClean: amp (x, k, update, 3, 0.04f + 0.3f * k[0], 90.f, 4.f, 5600.f); break;
            case pdAmpCrunch: amp (x, k, update, 3, 0.2f + 0.6f * k[0], 110.f, 6.f, 5000.f); break;
            case pdAmpHeavy:
                if (update) { eq[7].highPass (130.f, fs); eq[8].peak (1100.f, 8.f, 0.6f, fs); }
                for (int c = 0; c < 2; ++c) x[c] = std::tanh ((2.f + 7.f * k[0]) * eq[8].run (eq[7].run (x[c], c), c));
                amp (x, k, update, 0, 0.35f + 0.5f * k[0], 80.f, 7.f, 4700.f);
                break;
            case pdCab:
                cab (x, update, 130.f - 65.f * k[0], 2400.f + 1100.f * k[1], 2.f + 8.f * k[1], 3300.f + 3600.f * k[1]);
                if (k[2] > 0.01f)
                    for (int c = 0; c < 2; ++c) { line[(size_t) c].push (x[c]); x[c] += 0.7f * k[2] * line[(size_t) c].read ((0.004f + 0.011f * k[2]) * (c == 0 ? 1.f : 1.13f) * fs); }
                out = level (k[3]);
                break;
            default: return;
        }
        out *= trims()[(size_t) type];
        for (int c = 0; c < 2; ++c) x[c] *= out;
    }

private:
    static const std::array<float, kPedalTypes>& trims()
    {
        static const std::array<float, kPedalTypes> t = [] { std::array<float, kPedalTypes> g {}; for (int i = 0; i < kPedalTypes; ++i) g[(size_t) i] = std::pow (10.f, 0.05f * kPedals[i].trim); return g; }();
        return t;
    }
    static float speed (float k) { return 0.08f * std::pow (110.f, k); }
    void drive (float* x, int type, float amount, float tone, bool update, float shelfHz, float shelfDb, float peakHz = 0.f, float peakDb = 0.f)
    {
        dirt.process (x, type, amount, tone, 40.f, 0.f, 1.f);
        if (update) { if (shelfHz > 0.f) eq[0].shelf (shelfHz, shelfDb, -1.f, fs); if (peakHz > 0.f) eq[0].peak (peakHz, peakDb, 0.7f, fs); }
        if (shelfHz > 0.f || peakHz > 0.f) for (int c = 0; c < 2; ++c) x[c] = eq[0].run (x[c], c);
    }
    // Filtro que se puede mover en cada muestra
    float filter (float in, int c, float cut, float q, bool band)
    {
        auto& s = ch[c];
        const float g = std::tan (3.1415927f * std::min (cut, 0.4f * fs) / fs), r = 1.f / q, a = 1.f / (1.f + g * (g + r));
        const float v3 = in - s.z2, v1 = a * (s.z1 + g * v3), v2 = s.z2 + g * v1;
        s.z1 = 2.f * v1 - s.z1; s.z2 = 2.f * v2 - s.z2;
        return band ? v1 * r : v2;
    }
    void wah (float* x, float place, float neck, float range)
    {
        hum += onePoleHz (18.f, fs) * (place - hum);
        const float cut = 320.f * std::pow (2.f, (1.6f + 2.6f * range) * hum), q = 1.6f + 7.f * neck;
        for (int c = 0; c < 2; ++c) { const float v = x[c]; x[c] = (1.1f + 0.22f * q) * filter (v, c, cut, q, true) + 0.08f * v; }
    }
    void echo (float* x, int type, const float* k, float beatLength)
    {
        float want;
        if (type == pdDigital) { want = kPedalBeats[pedalPick (k[0], 7)] * beatLength; while (want > (kEchoSec - 0.02f) * fs) want *= 0.5f; }
        else want = 0.045f * std::pow (22.f, k[0]) * fs;
        time += (1.f - std::exp (-1.f / ((type == pdDigital ? 0.05f : 0.18f) * fs))) * (want - time);
        lfo += 0.8f / fs; lfo -= std::floor (lfo);
        osc += 6.7f / fs; osc -= std::floor (osc);
        const bool tape = type == pdTape, digital = type == pdDigital;
        const float sway = digital ? 0.f : (tape ? k[2] : 0.12f) * 0.0011f * fs * (std::sin (6.2831853f * lfo) + 0.15f * std::sin (6.2831853f * osc));
        const float top = onePoleHz (digital ? 1200.f * std::pow (15.f, k[2]) : tape ? 6500.f - 3500.f * k[2] : 4200.f * std::pow (0.3f, k[2]), fs), bottom = onePoleHz (digital ? 40.f : 130.f, fs);
        const float dry = std::min (1.f, 2.f - 2.f * k[3]), wet = std::min (1.f, 2.f * k[3]);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            float y = line[(size_t) c].read (std::max (4.f, std::min (kEchoSec * fs, time + sway)));
            s.a += top * (y - s.a);
            if (! digital) s.b += top * (s.a - s.b); else s.b = s.a;
            s.c += bottom * (s.b - s.c);
            y = s.b - s.c;
            if (! digital) { const float d = tape ? 1.2f + 2.f * k[2] : 1.6f; y = std::tanh (d * y) / d; }
            line[(size_t) c].push (x[c] + (digital ? 0.93f : 1.02f) * k[1] * y);
            x[c] = dry * x[c] + wet * y;
        }
    }
    void cab (float* x, bool update, float low, float peakHz, float peakDb, float top)
    {
        if (update) { eq[3].highPass (low, fs, 0.9f); eq[4].peak (420.f, -4.f, 0.8f, fs); eq[5].peak (peakHz, peakDb, 1.1f, fs); eq[6].lowPass (top, fs, 0.9f); }
        for (int c = 0; c < 2; ++c)
        {
            float v = eq[5].run (eq[4].run (eq[3].run (x[c], c), c), c);
            v = eq[6].run (v, c);
            // Otros dos polos: un altavoz de guitarra casi no da nada por encima de 5 kHz
            ch[c].c += onePoleHz (1.3f * top, fs) * (v - ch[c].c); ch[c].d += onePoleHz (1.3f * top, fs) * (ch[c].c - ch[c].d);
            x[c] = ch[c].d;
        }
    }
    void amp (float* x, const float* k, bool update, int curve, float amount, float lowCut, float peak, float top)
    {
        if (update) { eq[0].shelf (130.f, 22.f * (k[1] - 0.5f), -1.f, fs); eq[1].peak (620.f, 22.f * (k[2] - 0.55f), 0.7f, fs); eq[2].shelf (2600.f, 20.f * (k[3] - 0.5f), 1.f, fs); }
        // La fuente cede un poco con los golpes fuertes, y eso se siente al tocar
        const float sag = 1.f / (1.f + 0.6f * slow);
        for (int c = 0; c < 2; ++c) x[c] *= sag;
        dirt.process (x, curve, amount, 0.9f, 0.6f * lowCut, 0.f, 1.f);
        for (int c = 0; c < 2; ++c) x[c] = eq[2].run (eq[1].run (eq[0].run (x[c], c), c), c);
        cab (x, update, lowCut, 2500.f, peak, top);
    }
    void onset (float need)
    {
        began = false;
        if (! armed && env > slow * (1.f + need) && env > 0.004f) { armed = true; began = true; }
        else if (armed && env < slow * (1.f + 0.4f * need)) armed = false;
    }
    void track (float mono)
    {
        float probe[2] = { mono, mono };
        ear.process (probe, plain);
        const bool on = ear.isVoiced() && env > 0.003f;
        if (on) { const float now = fs / std::max (8.f, ear.periodSamples()); hz += (hum < 0.05f ? 1.f : 0.004f) * (now - hz); }
        hum += (1.f - std::exp (-1.f / ((on ? 0.004f : 0.05f) * fs))) * ((on ? 1.f : 0.f) - hum);
    }

    struct Channel { float a = 0.f, b = 0.f, c = 0.f, d = 0.f, z1 = 0.f, z2 = 0.f; } ch[2];
    const TunerSettings plain { 0, 0, 0.f, 50.f, 0.f, 0.f };
    Distortion dirt;
    PitchEffect pitch;
    ClassicPhaser swirl;
    ClassicChorus chorus;
    ClassicTremolo trem;
    PedalSpace space;
    Resonator strings;
    Tuner ear;
    Biquad eq[9];
    std::array<ReverbEngine::Delay, 2> line;
    float fs = 48000.f, env = 0.f, slow = 0.f, lfo = 0.f, osc = 0.f, sub = 0.f, gain = 0.f, rise = 0.f, flip = 1.f, flop = 1.f, time = 2400.f, hum = 0.f, hz = 110.f, slowPeak = 0.f;
    int tick = 0, quiet = 0;
    bool armed = false, began = false;
};

// Los ocho huecos en fila
class PedalBoard
{
public:
    struct Slot { int type = 0; bool on = true; std::array<float, kPedalKnobs> knob {}; };
    using Slots = std::array<Slot, kPedalSlots>;
    void prepare (float sampleRate) { fs = sampleRate; for (auto& p : pedal) p.prepare (fs); reset(); }
    void reset() { for (int i = 0; i < kPedalSlots; ++i) { pedal[(size_t) i].reset(); shown[i] = -1; fade[i] = 0.f; now[(size_t) i] = target[(size_t) i].knob; } }
    void set (const Slots& s) { target = s; }
    bool busy (bool on) const { if (on) for (const auto& s : target) if (s.type > 0 && s.on) return true; for (float f : fade) if (f > 0.f) return true; return false; }
    void process (float* x, bool on, double beat, float beatLength)
    {
        const float slew = 1.f - std::exp (-1.f / (0.008f * fs)), follow = 1.f - std::exp (-1.f / (0.02f * fs));
        for (int i = 0; i < kPedalSlots; ++i)
        {
            const auto& t = target[(size_t) i];
            float& f = fade[i];
            // Al cambiar de pedal, el que suena se va, y el nuevo empieza limpio
            if (f <= 0.f && t.type > 0 && t.on && on) { pedal[(size_t) i].reset(); shown[i] = t.type; now[(size_t) i] = t.knob; f = 1.0e-4f; }
            if (f <= 0.f) continue;
            const bool stay = on && t.on && t.type == shown[i];
            f += slew * ((stay ? 1.f : 0.f) - f);
            if (! stay && f < 0.001f) { f = 0.f; continue; }
            if (stay && f > 0.9995f) f = 1.f;
            float k[kPedalKnobs];
            for (int j = 0; j < kPedalKnobs; ++j) { if (t.type == shown[i]) now[(size_t) i][(size_t) j] += follow * (t.knob[(size_t) j] - now[(size_t) i][(size_t) j]); k[j] = now[(size_t) i][(size_t) j]; }
            const float before[2] = { x[0], x[1] };
            pedal[(size_t) i].process (x, shown[i], k, beat, beatLength);
            if (f < 1.f) for (int c = 0; c < 2; ++c) x[c] = before[c] + f * (x[c] - before[c]);
        }
    }

private:
    std::array<Pedal, kPedalSlots> pedal;
    Slots target {};
    std::array<std::array<float, kPedalKnobs>, kPedalSlots> now {};
    float fs = 48000.f, fade[kPedalSlots] {};
    int shown[kPedalSlots] {};
};

// Pedaleras ya montadas: pedal=perilla,perilla,perilla,perilla separados por espacios
struct BoardPreset { const char* name; const char* group; const char* pedals; };
inline const std::vector<BoardPreset>& getBoardPresets()
{
    static const std::vector<BoardPreset> list {
        { "Limpio de estudio", "Limpios", "1=45,45,55,50 20=30,35,60,40 40=35,48,48,58 34=40,45,60,22" },
        { "Balada de los 80", "Limpios", "1=60,40,55,50 20=30,60,80,55 40=30,45,45,62 31=57,35,60,30 34=60,65,60,35" },
        { "Surf", "Limpios", "2=35,45,62,50 22=62,45,10,50 40=42,48,45,62 33=62,75,60,48" },
        { "Doce cuerdas folk", "Limpios", "1=45,50,55,50 39=65,45,65,85 37=45,55,50,0 34=40,45,60,25" },
        { "Ac\xc3\xbastica de sala", "Limpios", "37=70,60,50,0 1=30,60,50,50 34=45,55,60,28" },
        { "Funk con wah", "Limpios", "1=60,35,60,50 14=62,65,55,30 40=35,45,50,60 18=28,45,30,70" },
        { "Blues de bar", "Blues y rock", "4=40,45,55,52 41=42,48,62,52 33=40,45,50,25" },
        { "Rock cl\xc3\xa1sico", "Blues y rock", "3=45,35,30,48 41=62,45,62,55 34=35,50,50,20" },
        { "Rockabilly", "Blues y rock", "2=30,45,58,50 41=30,45,55,58 29=22,18,35,42 33=35,60,55,25" },
        { "Solo que canta", "Blues y rock", "1=45,40,50,50 4=62,50,55,58 41=60,45,65,52 29=62,38,35,35 34=50,60,55,28" },
        { "Indie sucio", "Blues y rock", "5=50,55,40,52 22=48,35,20,50 41=48,45,55,58 30=45,35,45,30" },
        { "Garage peludo", "Blues y rock", "9=72,55,35,48 41=38,50,55,55 33=40,50,50,28" },
        { "Grunge", "Pesados", "7=68,52,50,50 20=25,45,50,35 41=55,55,50,50" },
        { "Metal moderno", "Pesados", "12=45,18,100,50 4=12,55,40,70 42=70,52,42,58" },
        { "Metal hundido", "Pesados", "12=42,22,100,50 11=78,18,42,50 43=65,55,10,50" },
        { "Stoner", "Pesados", "8=72,40,45,50 41=55,65,50,40" },
        { "Punk directo", "Pesados", "6=62,38,50,52 41=55,50,60,58" },
        { "Industrial", "Pesados", "12=45,12,100,50 11=70,35,60,50 23=62,40,95,90 43=60,65,10,50" },
        { "Psicodelia l\xc3\xadquida", "Espaciales", "9=52,48,20,48 17=32,75,0,55 41=40,48,55,50 29=62,48,60,38" },
        { "Shoegaze", "Espaciales", "8=62,52,45,46 19=12,55,40,60 32=60,35,60,55 34=85,85,55,60" },
        { "Ambiente infinito", "Espaciales", "1=60,50,50,50 35=60,55,50,50 31=57,62,60,50 34=92,90,60,60" },
        { "Galope con punto", "Espaciales", "1=50,40,55,50 5=30,55,55,50 31=50,45,75,48 40=40,45,48,60" },
        { "Sue\xc3\xb1o al rev\xc3\xa9s", "Espaciales", "20=25,55,70,50 32=62,40,60,60 34=75,80,60,45" },
        { "Sitar del desierto", "Raros", "1=60,45,50,50 38=70,65,33,30 34=55,60,55,30" },
        { "La guitarra habla", "Raros", "1=60,35,50,50 7=50,55,50,50 15=10,35,70,52 34=35,45,55,18" },
        { "Sirena", "Raros", "8=60,55,40,48 27=50,95,35,0 30=55,55,45,45" },
        { "Bajo de sinte", "Raros", "1=60,40,45,50 28=55,35,70,0 25=60,30,60,40" },
        { "Dos guitarras heroicas", "Raros", "1=50,40,50,50 26=55,12,75,85 41=62,45,62,55 29=60,30,30,28" },
        { "Radio rota", "Raros", "10=70,40,60,45 24=55,25,45,45 43=5,20,40,50 30=35,55,70,35" },
        { "Viol\xc3\xadn el\xc3\xa9" "ctrico", "Raros", "35=62,50,45,55 21=50,40,45,70 41=45,45,60,45 34=65,60,50,35" },
    };
    return list;
}
inline bool readBoard (const char* text, PedalBoard::Slots& s)
{
    s = {};
    for (int i = 0; *text != 0; ++i)
    {
        if (i >= kPedalSlots) return false;
        char* end = nullptr;
        const long type = std::strtol (text, &end, 10);
        if (type <= 0 || type >= kPedalTypes || *end != '=') return false;
        s[(size_t) i].type = (int) type;
        for (int j = 0; j < kPedalKnobs; ++j) { const float v = std::strtof (end + 1, &end); if (v < 0.f || v > 100.f || *end != (j < 3 ? ',' : end[0])) return false; s[(size_t) i].knob[(size_t) j] = v; }
        if (*end == ' ') ++end; else if (*end != 0) return false;
        text = end;
    }
    return true;
}
