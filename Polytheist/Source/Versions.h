#pragma once
// Versiones clasicas de los efectos: chorus, phaser, flanger, tremolo, vaiven, altavoz giratorio y filtros.
// Con las perillas en su valor inicial cada una se mueve como el aparato en que se inspira.
#include "Color.h"
#include "Master.h"

// Paso bajo de dos polos para los retardos de cubetas
struct SoftTop
{
    float a[2] {};
    float run (float x, float k) { a[0] += k * (x - a[0]); a[1] += k * (a[0] - a[1]); return a[1]; }
};
inline float onePoleHz (float hz, float fs) { return 1.f - std::exp (-6.2831853f * std::min (hz, 0.45f * fs) / fs); }
inline float triangleAt (float p) { p -= std::floor (p); return 4.f * std::abs (p - 0.5f) - 1.f; }

class ClassicChorus
{
public:
    enum Type { kI, kII, kBoth, kPedal, kStrings, kWarmI, kWarmII, kWarmBoth, kTypes };
    void reset() { phase = fast = 0.f; for (auto& t : top) t = {}; warmLow[0] = warmLow[1] = warmDc[0] = warmDc[1] = 0.f; }
    // speed y depth valen 1 con las perillas en su sitio
    void process (float* x, std::array<ReverbEngine::Delay, 2>& line, float fs, int type, float speed, float depth, float mix, float width)
    {
        if (type >= kWarmI) { warm (x, line, fs, type, speed, depth, mix, width); return; }
        // Velocidades y tiempos medidos en un sintetizador japones de 1982 (los tres primeros)
        struct Voicing { float hz, centre, travel, top; };
        static constexpr Voicing v[kWarmI] = { { 0.513f, 3.505f, 1.845f, 12000.f }, { 0.863f, 3.505f, 1.845f, 12000.f }, { 9.75f, 3.5f, 0.2f, 12000.f }, { 0.9f, 5.f, 1.7f, 9000.f }, { 0.6f, 6.f, 1.5f, 11000.f } };
        const auto& s = v[type];
        phase += s.hz * speed / fs;     phase -= std::floor (phase);
        fast += 6.1f * speed / fs;      fast -= std::floor (fast);
        const float k = onePoleHz (s.top, fs), ms = 0.001f * fs;
        auto at = [&] (int c, float move) { return line[(size_t) c].read (std::max (1.5f, ms * std::max (0.3f, s.centre + s.travel * depth * move))); };
        float wet[2], dryPart[2] = { 1.f, 1.f }, wetPart[2] = { 1.f, 1.f };
        for (int c = 0; c < 2; ++c) line[(size_t) c].push (x[c]);
        if (type == kStrings)
        {
            // Tres copias a un tercio de vuelta, cada una con un vaiven lento y otro rapido
            for (int c = 0; c < 2; ++c)
            {
                float copy[3];
                for (int i = 0; i < 3; ++i) { const float o = (float) i / 3.f; copy[i] = at (c, std::sin (6.2831853f * (phase + o)) + 0.12f * std::sin (6.2831853f * (fast + o))); }
                wet[c] = 0.75f * (copy[c == 0 ? 0 : 2] + 0.7f * copy[1] + (1.f - 0.85f * width) * copy[c == 0 ? 2 : 0]);
            }
        }
        else
        {
            const float move = triangleAt (phase);
            const float other = type == kI || type == kII ? move * (1.f - 2.f * width) : move; // en la derecha, el vaiven al reves
            wet[0] = at (0, move);
            wet[1] = at (1, other);
            if (type == kPedal) { wetPart[0] = dryPart[1] = 1.f - 0.8f * width; for (float& w : wet) w = std::tanh (1.4f * w) / 1.4f; } // seco a un lado, copia al otro
        }
        const float dryGain = std::min (1.f, 2.f - 2.f * mix), wetGain = std::min (1.f, 2.f * mix);
        for (int c = 0; c < 2; ++c)
        {
            const float d = dryGain * dryPart[c], w = wetGain * wetPart[c];
            x[c] = (d * x[c] + w * top[c].run (wet[c], k)) / std::sqrt (std::max (0.05f, d * d + w * w));
        }
    }

private:
    // Chorus calido de sinte. Los numeros salen de medir la respuesta de un chorus de este tipo:
    // un triangulo puro mueve la copia, la derecha va media vuelta despues, y la copia pierde agudos desde 4 kHz y graves bajo 37 Hz.
    // Con los dos botones suenan las dos copias a la vez, cada una a su velocidad
    void warm (float* x, std::array<ReverbEngine::Delay, 2>& line, float fs, int type, float speed, float depth, float mix, float width)
    {
        phase += 0.4f * speed / fs;   phase -= std::floor (phase);
        fast += 0.829f * speed / fs;  fast -= std::floor (fast);
        const float ms = 0.001f * fs, low = onePoleHz (4017.f, fs), dc = onePoleHz (37.f, fs);
        const float dryGain = std::min (1.f, 2.f - 2.f * mix), wetGain = std::min (1.f, 2.f * mix), even = std::sqrt (std::max (0.05f, dryGain * dryGain + wetGain * wetGain));
        for (int c = 0; c < 2; ++c)
        {
            auto& l = line[(size_t) c]; l.push (x[c]);
            const float turn = c == 0 ? 0.f : 0.5f * width;
            float copy = 0.f;
            if (type != kWarmII) copy += l.read (std::max (1.5f, ms * (3.245f + 1.95f * depth * triangleAt (phase + turn))));
            if (type != kWarmI) copy += l.read (std::max (1.5f, ms * (3.5f + 2.095f * depth * triangleAt (fast + turn))));
            warmLow[c] += low * (copy - warmLow[c]);
            warmDc[c] += dc * (warmLow[c] - warmDc[c]);
            x[c] = (dryGain * x[c] + wetGain * 1.335f * (warmLow[c] - warmDc[c])) / even;
        }
    }
    float phase = 0.f, fast = 0.f, warmLow[2] {}, warmDc[2] {};
    SoftTop top[2];
};

class ClassicPhaser
{
public:
    enum Type { kOrange, kColour, kVibe, kFlanger, kTape, kTypes };
    void prepare (float sampleRate) { fs = sampleRate; for (auto& c : ch) c.line.allocate ((int) (0.02f * fs) + 8); reset(); }
    void reset() { for (auto& c : ch) { c.line.clear(); c.last = 0.f; c.top = {}; for (float& z : c.z) z = 0.f; } phase = 0.f; lamp = 0.5f; }
    void process (float* x, float hz, float depth, float feedback, float mix, int type, float synced)
    {
        phase = synced >= 0.f ? synced : phase + hz / fs;
        phase -= std::floor (phase);
        if (type == kFlanger || type == kTape) { flange (x, depth, feedback, mix, type); return; }
        float fc[4];
        const float tri = triangleAt (phase);
        if (type == kVibe)
        {
            // Una bombilla alumbra cuatro fotocelulas: sube deprisa y se apaga despacio. Cada etapa tiene otro condensador.
            const float want = std::pow (0.5f + 0.5f * std::sin (6.2831853f * phase), 1.6f);
            lamp += (1.f - std::exp (-1.f / ((want > lamp ? 0.012f : 0.045f) * fs))) * (want - lamp);
            const float base = 260.f * std::pow (2.f, 4.2f * depth * (lamp - 0.4f));
            static constexpr float caps[] = { 1.f, 0.068f, 31.9f, 3.19f };
            for (int i = 0; i < 4; ++i) fc[i] = base * caps[i];
        }
        else
        {
            const float centre = type == kOrange ? 620.f * std::pow (2.f, 1.9f * depth * (tri + 0.25f * (1.f - tri * tri))) : 560.f * std::pow (2.f, 2.6f * depth * tri);
            for (float& f : fc) f = centre;
        }
        float a[4];
        for (int i = 0; i < 4; ++i) { const float t = std::tan (3.1415927f * std::min (0.45f * fs, fc[i]) / fs); a[i] = (t - 1.f) / (t + 1.f); }
        const float fb = feedback * (type == kOrange ? 0.35f : type == kVibe ? 0.3f : 0.95f);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            float y = x[c] + fb * s.last;
            for (int i = 0; i < 4; ++i) { const float out = a[i] * y + s.z[i]; s.z[i] = y - a[i] * out; y = out; }
            s.last = std::tanh (y);
            if (type == kVibe) y = std::tanh (1.2f * y) / 1.2f;
            x[c] += 0.5f * mix * (y - x[c]);
        }
    }

private:
    void flange (float* x, float depth, float feedback, float mix, int type)
    {
        const float k = onePoleHz (type == kTape ? 15000.f : 11000.f, fs);
        for (int c = 0; c < 2; ++c)
        {
            auto& s = ch[c];
            s.line.push (x[c] + (type == kFlanger ? std::tanh (0.95f * feedback * s.last) : 0.f));
            if (type == kFlanger)
            {
                const float move = 0.5f + 0.5f * triangleAt (phase + 0.12f * (float) c);
                const float y = s.top.run (s.line.read (std::max (1.5f, 0.0008f * fs * std::pow (2.f, 3.4f * depth * move))), k);
                s.last = y;
                x[c] = (x[c] + mix * y) / std::sqrt (1.f + 0.6f * mix * mix);
            }
            else
            {
                // Dos cintas iguales: una se adelanta a la otra y por un instante coinciden
                const float fixed = 0.003f * fs, moving = fixed * (1.f + 0.9f * depth * triangleAt (phase));
                const float still = s.line.read (fixed), y = s.top.run (s.line.read (std::max (1.5f, moving)), k);
                x[c] += mix * (0.6f * (still + std::tanh (1.3f * y) / 1.3f) - x[c]);
            }
        }
    }
    struct Channel { ReverbEngine::Delay line; float last = 0.f, z[4] {}; SoftTop top; } ch[2];
    float fs = 48000.f, phase = 0.f, lamp = 0.5f;
};

// Los amplificadores hacian el tremolo de tres maneras distintas
class ClassicTremolo
{
public:
    enum Type { kValve, kHarmonic, kOptical, kTypes };
    void reset() { phase = 0.f; for (float& v : smooth) v = 1.f; for (float& v : low) v = 0.f; }
    void process (float* x, float* tail, float fs, float hz, float beatPhase, float depth, int shape, float pan, int type)
    {
        phase += hz / fs;
        phase -= std::floor (phase);
        for (int c = 0; c < 2; ++c)
        {
            float p = (beatPhase >= 0.f ? beatPhase : phase) + (c == 0 ? 0.f : 0.5f * pan);
            p -= std::floor (p);
            float wave = shape == 0 ? 0.5f + 0.5f * std::cos (6.2831853f * p) : shape == 1 ? std::abs (1.f - 2.f * p) : (p < 0.5f ? 1.f : 0.f);
            if (type == kValve) wave = std::pow (wave, 0.65f);          // la valvula aguanta arriba y cae de pronto
            // La fotocelula responde al instante a la luz y tarda en olvidarla
            const float ms = type == kOptical ? (wave < smooth[c] ? 4.f : 38.f) : 1.5f;
            smooth[c] += (1.f - std::exp (-1000.f / (ms * fs))) * (wave - smooth[c]);
            const float w = smooth[c], g = 1.f - depth * (1.f - w);
            for (int bus = 0; bus < 2; ++bus)
            {
                float& s = bus == 0 ? x[c] : tail[c];
                if (type == kHarmonic)
                {
                    // Graves y agudos se turnan: el volumen casi no cambia, cambia el color
                    float& l = low[2 * bus + c];
                    l += onePoleHz (700.f, fs) * (s - l);
                    s = 1.25f * (g * l + (1.f - depth * w) * (s - l));
                }
                else if (type == kValve) { const float d = 1.f + 2.f * (1.f - g); s = g * std::tanh (d * s) / d; }
                else s *= g;
            }
        }
    }

private:
    float phase = 0.f, smooth[2] { 1.f, 1.f }, low[4] {};
};

// Otros origenes de la velocidad inestable
class ClassicWobble
{
public:
    enum Type { kRecord, kVideo, kRotor, kTypes };
    void prepare (float sampleRate) { fs = sampleRate; for (auto& l : line) l.allocate ((int) (0.04f * fs) + 8); reset(); }
    void reset() { for (auto& l : line) l.clear(); turn = quick = 0.f; drift = target = 0.f; count = 0; slow[0] = slow[1] = 0.f; }
    void process (float* x, float hz, float depth, float flutter, float width, int type)
    {
        const float turns = type == kRecord ? 0.5556f * hz / 0.8f : type == kRotor ? 1.4f * hz : hz;   // 33 vueltas y un tercio por minuto
        turn += turns / fs;     turn -= std::floor (turn);
        quick += (type == kVideo ? 11.f : 7.3f) / fs;   quick -= std::floor (quick);
        if (--count <= 0) { count = (int) ((type == kVideo ? 0.09f : 0.5f) * fs); target = random.bi(); }
        drift += ((type == kVideo ? 22.f : 3.f) / fs) * (target - drift);
        const float shake = flutter * 0.0002f * std::sin (6.2831853f * quick);
        for (int c = 0; c < 2; ++c)
        {
            auto& l = line[(size_t) c];
            const float p = 6.2831853f * (turn + (c == 0 ? 0.f : 0.25f * width));
            l.push (x[c]);
            if (type == kRotor)
            {
                // La trompeta de agudos gira de verdad; el tambor de graves va mas despacio y se nota menos
                const float side = c == 0 ? 0.f : 1.5707963f * std::max (0.4f, width), q = 6.2831853f * turn + side;
                const float moved = l.read ((0.004f + 0.00055f * depth * std::sin (q)) * fs + shake * fs);
                slow[c] += onePoleHz (800.f, fs) * (moved - slow[c]);
                const float horn = (moved - slow[c]) * (1.f - 0.45f * depth * (0.5f + 0.5f * std::cos (q)));
                x[c] = 1.05f * (slow[c] * (1.f - 0.2f * depth * (0.5f + 0.5f * std::cos (0.83f * q))) + 1.2f * horn);
                continue;
            }
            const float bend = type == kRecord ? 0.0052f * (std::sin (p) + 0.22f * std::sin (2.f * p + 1.f)) + 0.0006f * drift    // agujero descentrado y disco combado
                                               : 0.0011f * drift + 0.0007f * std::sin (p);                                         // el motor del video persigue la velocidad
            x[c] = l.read (std::max (2.f, (0.013f + depth * bend + shake) * fs));
        }
    }

private:
    std::array<ReverbEngine::Delay, 2> line;
    Random random { 99 };
    float fs = 48000.f, turn = 0.f, quick = 0.f, drift = 0.f, target = 0.f, slow[2] {};
    int count = 0;
};

// Escaleras y filtros con caracter propio para el modulo Filtro
class ClassicFilter
{
public:
    enum Type { kLadder, kScream, kAcid, kTypes };
    void reset() { for (auto& c : ch) c = {}; }
    float process (float x, int c, float fs, float hz, float resonance, int type)
    {
        auto& s = ch[c];
        const float g = std::tan (3.1415927f * std::min (std::max (hz, 20.f), 0.42f * fs) / fs);
        if (type == kScream)
        {
            // Doce decibelios y una resonancia que se rompe con el sonido fuerte
            const float k = 2.f - 1.97f * std::sqrt (resonance), a1 = 1.f / (1.f + g * (g + k));
            const float v3 = 1.3f * x - s.z[1], v1 = a1 * (s.z[0] + g * v3), v2 = s.z[1] + g * v1;
            s.z[0] = 1.2f * std::tanh ((2.f * v1 - s.z[0]) / 1.2f);
            s.z[1] = 2.f * v2 - s.z[1];
            return std::tanh (v2 / 1.2f);
        }
        const float G = g / (1.f + g), G2 = G * G, k = (type == kLadder ? 4.05f : 3.9f) * resonance;
        const float state = (G2 * G * s.z[0] + G2 * s.z[1] + G * s.z[2] + s.z[3]) / (1.f + g);
        // El acido no realimenta los graves: por eso chilla sin perder el cuerpo
        const float back = (G2 * G2 * (1.f + 0.4f * k) * x + state) / (1.f + k * G2 * G2);
        float loop = back;
        if (type == kAcid) { s.low += onePoleHz (150.f, fs) * (back - s.low); loop = back - s.low; }
        float y = (type == kLadder ? std::tanh (0.8f * ((1.f + 0.4f * k) * x - k * loop)) / 0.8f : std::tanh (1.6f * x - k * loop));
        for (float& z : s.z) { const float v = (y - z) * G; y = v + z; z = y + v; }
        return type == kAcid ? 0.8f * y : y;
    }

private:
    struct Channel { float z[4] {}, low = 0.f; } ch[2];
};
