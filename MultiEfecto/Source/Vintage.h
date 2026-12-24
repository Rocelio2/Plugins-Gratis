#pragma once
// Reverb digital de los 70 y 80. Aproximacion propia hecha a partir de descripciones publicas de esas maquinas:
// difusores a la entrada y un anillo de cuatro tramos (dos pasa-todo y un retardo) que da vueltas y se modula.
#include "Master.h"

enum VintageMotion { vmChorus, vmRandom, vmTape };
struct VintageMode
{
    float base, span;    // escala de los retardos: base + span * tamaño
    float inDiff, diff;  // difusion de entrada y del anillo
    float early, share;  // rebotes cercanos; share: cuanto ceden a la cola segun Suavidad
    float bloom;         // cuanto tarda en florecer con Suavidad
    float bright, mod;   // brillo de la cola y cantidad de movimiento
    float drive;         // saturacion dentro del anillo
    int bits;            // 0 limpio; negativo: coma flotante; positivo: coma fija
    int motion;
    float trim;          // iguala el volumen entre modos
};
inline constexpr int kVintageModes = 22, kNonlinear = 14;
inline constexpr VintageMode kVintage[kVintageModes] = {
    { 0.55f, 0.95f, 0.75f, 0.80f, 0.35f, 0.3f, 0.5f, 0.80f, 1.0f, 0.0f,   0, vmChorus, 0.944f }, // Sala de conciertos
    { 0.55f, 0.95f, 0.75f, 0.85f, 0.45f, 0.3f, 0.4f, 1.25f, 1.5f, 0.0f,   0, vmChorus, 0.871f }, // Sala brillante
    { 0.50f, 0.60f, 1.00f, 1.00f, 0.25f, 0.2f, 0.1f, 1.30f, 1.0f, 0.0f,   0, vmChorus, 0.759f }, // Plate
    { 0.42f, 0.60f, 0.70f, 0.85f, 0.80f, 0.4f, 0.1f, 0.70f, 0.8f, 0.0f,   0, vmChorus, 0.813f }, // Habitacion
    { 0.45f, 0.65f, 1.00f, 1.00f, 0.50f, 0.3f, 0.2f, 0.95f, 0.8f, 0.0f,   0, vmChorus, 0.822f }, // Camara
    { 0.70f, 0.90f, 1.00f, 1.00f, 0.10f, 0.1f, 1.0f, 0.90f, 0.9f, 0.0f,   0, vmRandom, 0.871f }, // Espacio aleatorio
    { 0.70f, 0.90f, 1.00f, 1.00f, 0.10f, 0.1f, 1.0f, 0.95f, 1.4f, 0.0f,   0, vmChorus, 0.871f }, // Espacio con chorus
    { 0.40f, 0.60f, 0.90f, 1.00f, 1.30f, 0.9f, 0.2f, 1.00f, 0.9f, 0.0f,   0, vmRandom, 0.785f }, // Ambiente
    { 0.60f, 0.80f, 0.60f, 1.00f, 0.90f, 0.4f, 0.3f, 0.75f, 1.4f, 0.0f, -12, vmChorus, 0.794f }, // Santuario
    { 0.55f, 0.95f, 0.90f, 0.95f, 0.35f, 0.3f, 0.5f, 0.75f, 1.5f, 1.4f,  13, vmChorus, 0.912f }, // Sala sucia
    { 0.45f, 0.50f, 1.00f, 0.95f, 0.25f, 0.2f, 0.1f, 1.15f, 0.6f, 1.4f,  13, vmChorus, 0.767f }, // Plate sucio
    { 0.60f, 0.90f, 1.00f, 1.00f, 0.15f, 0.2f, 0.3f, 1.10f, 1.6f, 0.0f,   0, vmChorus, 0.794f }, // Plate liso
    { 0.50f, 0.70f, 0.95f, 1.00f, 0.60f, 0.4f, 0.2f, 1.00f, 1.3f, 0.0f,   0, vmChorus, 0.861f }, // Habitacion lisa
    { 0.45f, 1.05f, 1.00f, 1.00f, 0.40f, 0.3f, 0.2f, 1.00f, 1.1f, 0.0f,   0, vmRandom, 0.841f }, // Aleatoria lisa
    { 1.00f, 0.00f, 1.00f, 1.00f, 0.00f, 0.0f, 0.0f, 1.00f, 1.0f, 0.0f,   0, vmChorus, 1.059f }, // No lineal
    { 0.55f, 0.95f, 0.85f, 0.90f, 0.30f, 0.3f, 0.5f, 0.75f, 1.3f, 0.9f,   0, vmTape,   0.944f }, // Sala caotica
    { 0.50f, 0.75f, 1.00f, 1.00f, 0.35f, 0.3f, 0.3f, 0.90f, 1.0f, 0.6f,   0, vmTape,   0.871f }, // Camara caotica
    { 0.50f, 0.85f, 1.00f, 1.00f, 0.25f, 0.3f, 0.3f, 1.15f, 0.8f, 0.0f,   0, vmTape,   0.871f }, // Neutra caotica
    { 0.75f, 0.85f, 0.90f, 1.00f, 0.10f, 0.2f, 0.7f, 1.10f, 1.4f, 0.0f,   0, vmChorus, 0.891f }, // Catedral
    { 0.45f, 1.10f, 0.80f, 0.95f, 0.75f, 0.4f, 0.4f, 1.00f, 1.1f, 0.0f,   0, vmChorus, 0.851f }, // Palacio
    { 0.42f, 0.90f, 0.90f, 0.90f, 0.55f, 0.4f, 0.2f, 0.70f, 0.9f, 0.7f, -13, vmChorus, 0.902f }, // Camara 1979
    { 0.55f, 0.95f, 0.95f, 1.00f, 0.30f, 0.3f, 0.4f, 0.65f, 1.5f, 0.4f, -14, vmChorus, 0.912f }, // Sala 1984
};
enum VintageEra { era70, era80, eraNow };

class VintageReverb
{
public:
    struct Settings { ReverbParams common; int mode = 0, era = era80; float bass = 1.f, bassHz = 400.f, earlyDiff = 1.f, lateDiff = 1.f; };

    void prepare (float sampleRate)
    {
        fs = sampleRate;
        for (auto& d : pre) d.allocate ((int) (0.2f * fs) + 8);
        for (auto& d : earlyLine) d.allocate ((int) (0.11f * fs) + 8);
        for (auto& d : gateLine) d.allocate ((int) (1.05f * fs) + 8);
        for (size_t c = 0; c < 2; ++c)
        {
            for (size_t k = 0; k < 4; ++k) inAp[c][k].allocate ((int) (0.001f * kInMs[c][k] * 1.4f * fs) + 8);
            for (size_t k = 0; k < 2; ++k) bloomAp[c][k].allocate ((int) (0.001f * kBloomMs[c][k] * 1.7f * fs) + 8);
        }
        for (size_t s = 0; s < 4; ++s)
        {
            apA[s].allocate ((int) ((0.001f * kApA[s] * 1.7f + kMaxMod) * fs) + 8);
            apB[s].allocate ((int) (0.001f * kApB[s] * 1.7f * fs) + 8);
            line[s].allocate ((int) ((0.001f * kLine[s] * 1.7f + kMaxMod) * fs) + 8);
        }
        slew = 1.f - std::exp (-1.f / (0.25f * fs));
        quick = 1.f - std::exp (-1.f / (0.006f * fs));
        controlSlew = 1.f - std::exp (-16.f / (0.05f * fs));
        reset();
    }
    void reset()
    {
        now = target;
        mode = target.mode;
        era = target.era;
        frozen = target.common.freeze ? 1.f : 0.f;
        swap = 1.f;
        counter = 0;
        preSamples = 0.001f * target.common.preDelayMs * fs;
        for (auto& d : pre) d.clear();
        clearTank();
        control();
    }
    void set (const Settings& s) { target = s; }

    // Entra señal seca, sale SOLO la reverb
    void process (float inL, float inR, float& outL, float& outR)
    {
        if (counter == 0) control();
        counter = (counter + 1) % 16;
        // Cambiar de modo o de epoca es cambiar de maquina: baja, se vacia y vuelve, sin clic
        const bool same = target.mode == mode && target.era == era;
        swap += quick * ((same ? 1.f : 0.f) - swap);
        if (! same && swap < 0.003f) { mode = target.mode; era = target.era; clearTank(); control(); }

        preSamples += slew * (0.001f * target.common.preDelayMs * fs - preSamples);
        pre[0].push (inL);
        pre[1].push (inR);
        float x[2];
        for (int c = 0; c < 2; ++c)
        {
            x[c] = (1.f - frozen) * pre[c].read (1.f + preSamples);
            if (decimation > 1) for (auto& f : inFilter) x[c] = f.run (x[c], c);
        }
        if (++tick >= decimation) { tick = 0; step (x); }
        float y[2] = { held[0], held[1] };
        for (int c = 0; c < 2; ++c)
        {
            if (decimation > 1) for (auto& f : outFilter) y[c] = f.run (y[c], c);
            hp[c] += hpCoef * (y[c] - hp[c]);
            lp[c] += lpCoef * (y[c] - hp[c] - lp[c]);
            y[c] = swap * lp[c];
        }
        const float mid = 0.5f * (y[0] + y[1]), side = 0.5f * (y[0] - y[1]) * now.common.width;
        outL = mid + side;
        outR = mid - side;
    }

private:
    using Delay = ReverbEngine::Delay;
    static constexpr float kMaxMod = 0.0045f;
    static constexpr float kInMs[2][4] = { { 4.77f, 3.59f, 12.73f, 9.31f }, { 5.21f, 3.17f, 11.61f, 10.13f } };
    static constexpr float kBloomMs[2][2] = { { 83.f, 127.f }, { 89.f, 117.f } };
    static constexpr float kApA[4] = { 22.58f, 30.51f, 19.23f, 26.71f }, kApB[4] = { 60.48f, 89.24f, 47.31f, 71.87f };
    static constexpr float kLine[4] = { 149.63f, 141.70f, 124.99f, 106.28f };
    static constexpr int kTaps = 40;

    void clearTank()
    {
        for (auto& d : earlyLine) d.clear();
        for (auto& d : gateLine) d.clear();
        for (auto& ch : inAp) for (auto& d : ch) d.clear();
        for (auto& ch : bloomAp) for (auto& d : ch) d.clear();
        for (size_t s = 0; s < 4; ++s) { apA[s].clear(); apB[s].clear(); line[s].clear(); ring[s] = damp[s] = low[s] = 0.f; }
        for (auto& f : inFilter) f.clear();
        for (auto& f : outFilter) f.clear();
        for (int c = 0; c < 2; ++c) held[c] = hp[c] = lp[c] = gateLp[c] = 0.f;
        // Los 70 calculaban a unos 24 kHz: nada por encima de 10 kHz. El resto, a la frecuencia normal.
        decimation = std::max (1, (int) (fs / (era == era70 ? 24000.f : 48000.f) + 0.5f));
        rate = fs / (float) decimation;
        const float top = era == era70 ? std::min (10000.f, 0.42f * rate) : 0.44f * rate;
        for (auto& f : inFilter) f.lowPass (top, fs);
        for (auto& f : outFilter) f.lowPass (top, fs);
        scale = scaleGoal();
        tick = modTick = 0;
        gateShape = -1.f;
        for (int i = 0; i < 8; ++i) { phase[i] = 0.137f * (float) i; mod[i] = modStep[i] = wander[i] = goal[i] = 0.f; }
        flutter = 0.f;
    }
    float scaleGoal() const { return kVintage[mode].base + kVintage[mode].span * target.common.size; }

    void control()
    {
        auto go = [this] (float& c, float t) { c += controlSlew * (t - c); };
        auto& n = now.common;
        const auto& t = target.common;
        go (n.decay, t.decay); go (n.warmth, t.warmth); go (n.motion, t.motion); go (n.motionRate, t.motionRate); go (n.lowCutHz, t.lowCutHz);
        go (n.highCutHz, t.highCutHz); go (n.width, t.width); go (n.attack, t.attack); go (n.size, t.size);
        go (now.bass, target.bass); go (now.bassHz, target.bassHz); go (now.earlyDiff, target.earlyDiff); go (now.lateDiff, target.lateDiff);
        go (frozen, t.freeze ? 1.f : 0.f);

        const auto& m = kVintage[mode];
        const float ratio = std::min (1.f, (1.f - 0.85f * n.warmth) * m.bright), cosRef = std::cos (6.2831853f * 6000.f / rate);
        float power = 0.f;
        for (size_t s = 0; s < 4; ++s)
        {
            const float sec = 0.001f * (kApA[s] + kApB[s] + kLine[s]) * scale;
            const float g = std::pow (10.f, -3.f * sec / n.decay), rr = std::pow (g, 2.f * (1.f / ratio - 1.f));
            const float q = 1.f - rr, p = 1.f - rr * cosRef;
            dampCoef[s] = (1.f - frozen) * (q < 1.0e-5f ? 0.f : (p - std::sqrt (std::max (0.f, p * p - q * q))) / q);
            gain[s] = g + frozen * (0.99995f - g);
            const float lowGain = std::min (0.9995f, std::pow (10.f, -3.f * sec / (n.decay * std::max (0.25f, now.bass))));
            bassGain[s] = lowGain + frozen * (0.99995f - lowGain);
            power += 0.25f * g;
        }
        bassCoef = coef (now.bassHz, rate);
        const float att = n.attack;
        earlyGain = 0.55f * m.early * (1.f - 0.85f * att);
        lateGain = 0.9f * std::pow (1.f - power * power, 0.35f) * (1.f - m.share * (1.f - att));
        bloom = m.bloom * att;
        inG = 0.72f * m.inDiff * now.earlyDiff;
        ringG = 0.62f * m.diff * now.lateDiff;
        depth = n.motion * m.mod * 0.0009f * rate;
        hpCoef = coef (n.lowCutHz, fs);
        lpCoef = coef (n.highCutHz, fs);
        if (mode == kNonlinear) shapeGate (att, n.size);
    }
    float coef (float hz, float at) const { return 1.f - std::exp (-6.2831853f * std::min (hz, 0.45f * at) / at); }

    // No lineal: la duracion la marca Tamaño; Suavidad va de cortada a plana y a reves
    void shapeGate (float att, float size)
    {
        const float key = att + 10.f * size;
        if (std::abs (key - gateShape) < 0.0005f) return;
        gateShape = key;
        const float seconds = 0.08f + 0.85f * size, slope = 5.f * (1.f - 2.f * att);
        float energy = 0.f;
        std::uint32_t seed = 4242;
        for (int k = 0; k < kTaps; ++k)
            for (int c = 0; c < 2; ++c)
            {
                seed = seed * 1664525u + 1013904223u;
                const float t = ((float) k + (float) (seed >> 8) / 16777216.f) / (float) kTaps;
                gateTime[c][k] = 1 + (int) (t * seconds * rate);
                gateGain[c][k] = (slope >= 0.f ? std::exp (-slope * t) : std::exp (-slope * (t - 1.f))) * ((seed & 64u) != 0 ? 1.f : -1.f);
                energy += 0.5f * gateGain[c][k] * gateGain[c][k];
            }
        const float norm = 0.9f / std::sqrt (energy);
        for (auto& ch : gateGain) for (auto& g : ch) g *= norm;
    }

    float at (const Delay& d, float samples) const
    {
        if (era == eraNow || frozen > 0.5f) return d.read (std::max (1.f, samples));
        // Las maquinas antiguas leian con pasos gruesos y entre dos muestras: oscurece y ensucia un poco
        const float r = std::max (1.f, std::floor (samples * 16.f) * 0.0625f);
        const int i = (int) r;
        const float f = r - (float) i, a = d.buf[(size_t) ((d.w - i) & d.mask)];
        return a + f * (d.buf[(size_t) ((d.w - i - 1) & d.mask)] - a);
    }
    static float tap (const Delay& d, float samples) { return d.buf[(size_t) ((d.w - (int) samples) & d.mask)]; }
    float allpass (Delay& d, float x, float samples, float g) const
    {
        const float z = at (d, samples), w = x - g * z;
        d.push (w);
        return z + g * w;
    }
    float quantise (float v, int bits)
    {
        if (bits == 0 || v == 0.f) return v;
        float unit = std::ldexp (1.f, -bits);
        if (bits < 0) { int e = 0; std::frexp (v, &e); unit = std::ldexp (1.f, e + bits); }
        // Redondeo al azar: ensucia sin acortar la cola, y el silencio sigue siendo silencio
        ditherState = ditherState * 1664525u + 1013904223u;
        return std::floor (v / unit + (float) (ditherState >> 8) / 16777216.f) * unit;
    }

    void moveModulation()
    {
        const float dt = 8.f / rate, speed = now.common.motionRate;
        const int kind = kVintage[mode].motion;
        flutter += 6.7f * dt * speed;
        flutter -= std::floor (flutter);
        for (int i = 0; i < 8; ++i)
        {
            phase[i] += dt * speed * (0.42f + 0.11f * (float) i);
            phase[i] -= std::floor (phase[i]);
            seedState = seedState * 1664525u + 1013904223u;
            const float r = (float) (seedState >> 8) / 16777216.f;
            if (r < 5.f * dt * speed) { seedState = seedState * 1664525u + 1013904223u; goal[i] = (float) (seedState >> 8) / 8388608.f - 1.f; }
            wander[i] += (1.f - std::exp (-6.f * dt * speed)) * (goal[i] - wander[i]);
            const float s = std::sin (6.2831853f * phase[i]);
            const float v = kind == vmChorus ? s : kind == vmRandom ? 1.2f * wander[i] : 0.9f * wander[i] + 0.35f * s + 0.07f * std::sin (6.2831853f * (flutter + 0.13f * (float) i));
            const float next = depth * (1.f + std::min (1.5f, std::max (-1.f, v)));
            if (era == eraNow) modStep[i] = 0.125f * (next - mod[i]);
            else { mod[i] = next; modStep[i] = 0.f; }
        }
    }

    void step (const float* in)
    {
        const auto& m = kVintage[mode];
        scale += std::min (1.f, slew * (float) decimation) * (scaleGoal() - scale);
        if (modTick == 0) moveModulation();
        modTick = (modTick + 1) & 7;
        for (int i = 0; i < 8; ++i) mod[i] += modStep[i];

        static constexpr float early[2][8] = { { 7.1f, 13.9f, 19.7f, 27.3f, 34.1f, 43.7f, 56.9f, 71.3f }, { 9.3f, 15.1f, 22.9f, 29.5f, 38.3f, 47.9f, 59.3f, 75.1f } };
        const float room = 0.001f * rate * (0.35f + 0.9f * now.common.size);
        float x[2], first[2] = { 0.f, 0.f };
        for (int c = 0; c < 2; ++c)
        {
            x[c] = in[c];
            for (size_t k = 0; k < 4; ++k) x[c] = allpass (inAp[(size_t) c][k], x[c], 0.001f * kInMs[c][k] * rate, k < 2 ? inG : 0.85f * inG);
            earlyLine[c].push (0.6f * in[c] + 0.4f * x[c]);
            if (earlyGain > 0.0005f)
                for (int k = 0; k < 8; ++k)
                    first[c] += ((k * 5 + c) % 3 == 0 ? -1.f : 1.f) * (1.f - 0.09f * (float) k) * at (earlyLine[c], early[c][k] * room + (m.motion == vmRandom ? mod[k] : 0.f));
        }
        if (mode == kNonlinear)
        {
            for (int c = 0; c < 2; ++c)
            {
                gateLine[c].push (x[c]);
                float sum = 0.f;
                for (int k = 0; k < kTaps; ++k) sum += gateGain[c][k] * tap (gateLine[c], (float) gateTime[c][k] + mod[(k + c) & 7]);
                gateLp[c] += coefFast (1.f - 0.6f * now.common.warmth) * (sum - gateLp[c]);
                held[c] = m.trim * gateLp[c];
            }
            return;
        }
        if (bloom > 0.0005f)
            for (int c = 0; c < 2; ++c)
            {
                float y = x[c];
                for (size_t k = 0; k < 2; ++k) y = allpass (bloomAp[(size_t) c][k], y, 0.001f * kBloomMs[c][k] * scale * rate, 0.6f);
                x[c] += std::min (1.f, bloom) * (y - x[c]);
            }

        float next[4];
        for (size_t s = 0; s < 4; ++s)
        {
            float v = ring[(s + 3) & 3] + 0.5f * x[s & 1];
            v = allpass (apA[s], v, 0.001f * kApA[s] * scale * rate + mod[s], ringG);
            v = allpass (apB[s], v, 0.001f * kApB[s] * scale * rate, 0.8f * ringG);
            line[s].push (v);
            v = at (line[s], 0.001f * kLine[s] * scale * rate + mod[4 + s]);
            damp[s] = v + dampCoef[s] * (damp[s] - v);
            low[s] += bassCoef * (damp[s] - low[s]);
            v = gain[s] * (damp[s] - low[s]) + bassGain[s] * low[s];
            if (frozen < 0.5f)
            {
                if (m.drive > 0.f) v = std::tanh (m.drive * v) / m.drive;
                v = quantise (v, m.bits != 0 ? m.bits : era == era70 ? -14 : 0);
            }
            next[s] = v;
        }
        for (size_t s = 0; s < 4; ++s) ring[s] = next[s];

        const float u = 0.001f * scale * rate;
        auto d = [&] (size_t s, float part) { return tap (line[s], kLine[s] * u * part); };
        auto b = [&] (size_t s, float part) { return tap (apB[s], kApB[s] * u * part); };
        const float wl = d (0, 0.09f) + d (0, 0.71f) - b (1, 0.43f) + d (2, 0.27f) - d (3, 0.61f) + b (2, 0.77f) - d (1, 0.94f);
        const float wr = d (1, 0.12f) + d (1, 0.67f) - b (0, 0.51f) + d (3, 0.31f) - d (2, 0.57f) + b (3, 0.72f) - d (0, 0.97f);
        const float trim = m.trim * (era == era70 ? 1.15f : era == eraNow ? 0.88f : 1.f);
        held[0] = trim * (lateGain * wl + earlyGain * first[0]);
        held[1] = trim * (lateGain * wr + earlyGain * first[1]);
    }
    float coefFast (float openness) const { return std::min (1.f, openness * openness); }

    float fs = 48000.f, rate = 48000.f;
    Settings target, now;
    int mode = 0, era = era80, decimation = 1, tick = 0, modTick = 0, counter = 0;
    Delay pre[2], earlyLine[2], gateLine[2];
    std::array<std::array<Delay, 4>, 2> inAp;
    std::array<std::array<Delay, 2>, 2> bloomAp;
    std::array<Delay, 4> apA, apB, line;
    std::array<Biquad, 4> inFilter, outFilter;
    float ring[4] {}, damp[4] {}, low[4] {}, gain[4] {}, bassGain[4] {}, dampCoef[4] {};
    float phase[8] {}, mod[8] {}, modStep[8] {}, wander[8] {}, goal[8] {}, flutter = 0.f;
    std::uint32_t seedState = 777, ditherState = 99;
    int gateTime[2][kTaps] {};
    float gateGain[2][kTaps] {}, gateShape = -1.f, gateLp[2] {};
    float held[2] {}, hp[2] {}, lp[2] {}, hpCoef = 0.f, lpCoef = 1.f, bassCoef = 0.f;
    float scale = 1.f, swap = 1.f, slew = 0.f, quick = 0.f, controlSlew = 0.f, preSamples = 0.f, frozen = 0.f;
    float earlyGain = 0.f, lateGain = 1.f, bloom = 0.f, inG = 0.f, ringG = 0.f, depth = 0.f;
};
