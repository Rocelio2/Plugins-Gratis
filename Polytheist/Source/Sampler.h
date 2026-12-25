#pragma once
// Sampler: toca un audio con notas. C++17 puro, sin JUCE.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

struct SampleData
{
    std::vector<float> ch[2];
    float rate = 48000.f;
    int size() const { return (int) ch[0].size(); }
};

class Sampler
{
public:
    enum Mode { kHold, kOneShot, kLoop, kPingPong };
    static constexpr int kPolyphony = 16;
    static constexpr int kParts[] = { 0, 4, 8, 16, 32 };
    struct Settings
    {
        float attack = 2.f, decay = 300.f, sustain = 1.f, release = 150.f, velocity = 0.6f, glide = 0.f, gain = 1.f, pan = 0.f;
        float start = 0.f, end = 1.f, loopStart = 0.f, loopFade = 0.1f, semitones = 0.f, cut = 8000.f, res = 0.2f, filterEnv = 0.f, vibRate = 5.f, vibDepth = 0.f;
        int voices = 0, mode = 0, chop = 0, root = 60, filter = 0;
        bool reverse = false;
    };
    Settings settings;

    void prepare (float sampleRate) { fs = sampleRate; reset(); }
    void reset() { for (auto& v : voices) v.active = false; heldCount = 0; pedalDown = false; bend = 0.f; lfo = 0.f; }
    void setSample (const SampleData* d) { if (d != data) { reset(); data = d; } }
    void setBend (float semis) { bend = semis; }

    void noteOn (int note, float velocity)
    {
        const auto& s = settings;
        if (data == nullptr || data->size() < 2) return;
        const double total = data->size();
        double a = std::min (s.start, s.end) * total, b = std::max (s.start, s.end) * total;
        if (b - a < 64.0) { b = std::min (total, a + 64.0); a = std::max (0.0, b - 64.0); }
        float track = (float) (note - s.root);
        const int parts = kParts[s.chop];
        if (parts > 0)
        {
            // Cada tecla toca un trozo a su tono original, empezando en la nota original
            const int part = note - s.root;
            if (part < 0 || part >= parts) return;
            const double length = (b - a) / parts;
            a += part * length;
            b = a + length;
            track = 0.f;
        }
        hold (note);
        Voice* current = newest();
        const bool mono = s.voices > 0;
        if (s.voices == 2 && parts == 0 && current != nullptr && ! current->released)
        {
            current->note = note;
            current->target = track;
            return;
        }
        int sounding = 0;
        Voice* oldest = nullptr;
        for (auto& v : voices)
            if (v.active && ! v.dying)
            {
                if (mono || v.note == note) { v.dying = true; continue; }
                ++sounding;
                if (oldest == nullptr || v.age < oldest->age) oldest = &v;
            }
        if (sounding >= kPolyphony) oldest->dying = true;

        Voice* v = nullptr;
        for (auto& c : voices)
        {
            if (! c.active) { v = &c; break; }
            if (v == nullptr || c.env < v->env) v = &c;
        }
        const float from = mono && s.glide > 1.f && current != nullptr ? current->semi : track;
        *v = {};
        v->active = true;
        v->note = note;
        v->age = ++clock;
        v->a = a;
        v->length = b - a;
        v->sliced = parts > 0;
        v->reverse = s.reverse;
        v->semi = from;
        v->target = track;
        v->gain = 1.f - s.velocity + s.velocity * std::pow (std::min (1.f, std::max (0.f, velocity)), 1.5f);
    }
    void noteOff (int note)
    {
        drop (note);
        if (settings.mode == kOneShot) return;
        for (auto& v : voices)
        {
            if (! v.active || v.dying || v.released || v.note != note) continue;
            if (settings.voices > 0 && settings.chop == 0 && heldCount > 0)
            {
                // Con otra tecla aun pulsada, vuelve a ella
                v.note = held[(size_t) heldCount - 1];
                v.target = (float) (v.note - settings.root);
            }
            else if (pedalDown) v.pedalled = true;
            else v.released = true;
        }
    }
    void setPedal (bool down)
    {
        pedalDown = down;
        if (! down) for (auto& v : voices) if (v.pedalled) { v.pedalled = false; v.released = true; }
    }
    void allNotesOff() { heldCount = 0; pedalDown = false; for (auto& v : voices) v.released = true; }

    // Escribe la salida estereo de una muestra
    void render (float* out)
    {
        out[0] = out[1] = 0.f;
        const auto& s = settings;
        lfo += s.vibRate / fs;
        lfo -= std::floor (lfo);
        for (auto& v : voices)
        {
            if (! v.active) continue;
            if (v.tick == 0) control (v);
            v.tick = (v.tick + 1) & 15;

            if (v.dying) { v.kill -= 1.f / (0.005f * fs); if (v.kill <= 0.f) { v.active = false; continue; } }
            if (v.released) v.env *= releaseMul;
            else if (v.attacking) { v.env += 1000.f / (std::max (0.5f, s.attack) * fs); if (v.env >= 1.f) { v.env = 1.f; v.attacking = false; } }
            else v.env += decayCoef * (s.sustain - v.env);
            if (! v.attacking && v.env < 0.0003f) { v.active = false; continue; }

            float y[2];
            read (v, v.pos, y);
            float g = v.env * v.kill * v.gain;
            const double end = v.length;
            if (s.mode == kLoop)
            {
                // El final se funde con el principio del bucle, y se sigue justo despues de esa parte
                const double hop = end - v.loop - v.fade;
                if (v.fade > 1.0 && v.pos > end - v.fade)
                {
                    float z[2];
                    read (v, std::max (0.0, v.pos - hop), z);
                    const float k = (float) std::min (1.0, (v.pos - (end - v.fade)) / v.fade);
                    for (int c = 0; c < 2; ++c) y[c] += k * (z[c] - y[c]);
                }
                v.pos += v.step;
                if (v.pos >= end) v.pos = v.loop + v.fade + std::fmod (v.pos - end, hop);
            }
            else if (s.mode == kPingPong)
            {
                v.pos += v.forward ? v.step : -v.step;
                if (v.pos >= end - 1.0) { v.pos = std::max (v.loop, 2.0 * (end - 1.0) - v.pos); v.forward = false; }
                else if (! v.forward && v.pos <= v.loop) { v.pos = std::min (end - 1.0, 2.0 * v.loop - v.pos); v.forward = true; }
            }
            else
            {
                g *= (float) std::min (1.0, (end - v.pos) / (v.step * 0.003 * fs));
                v.pos += v.step;
                if (v.pos >= end) v.active = false;
            }
            for (int c = 0; c < 2; ++c)
            {
                float x = y[c];
                if (s.filter > 0)
                {
                    const float high = (x - (v.k + v.g) * v.s1[c] - v.s2[c]) * v.d, band = v.g * high + v.s1[c], low = v.g * band + v.s2[c];
                    v.s1[c] = v.g * high + band;
                    v.s2[c] = v.g * band + low;
                    x = s.filter == 1 ? low : s.filter == 2 ? high : v.k * band;
                }
                out[c] += g * x;
            }
        }
        out[0] *= s.gain * std::min (1.f, 1.f - s.pan);
        out[1] *= s.gain * std::min (1.f, 1.f + s.pan);
    }
    // Punto del audio que suena ahora (0 a 1), o -1 si no suena nada
    float position() const
    {
        const Voice* best = nullptr;
        for (auto& v : voices) if (v.active && (best == nullptr || v.age > best->age)) best = &v;
        if (best == nullptr || data == nullptr) return -1.f;
        return (float) ((best->a + (best->reverse ? best->length - best->pos : best->pos)) / data->size());
    }

private:
    struct Voice
    {
        bool active = false, released = false, pedalled = false, dying = false, attacking = true, forward = true, reverse = false, sliced = false;
        int note = 0, tick = 0;
        long long age = 0;
        double a = 0, length = 0, pos = 0, step = 1, loop = 0, fade = 0;
        float semi = 0, target = 0, env = 0, kill = 1, gain = 1, g = 0, k = 1, d = 1, s1[2] {}, s2[2] {};
    };

    void control (Voice& v)
    {
        const auto& s = settings;
        const float tick = 16.f / fs;
        v.semi += s.glide > 1.f ? (1.f - std::exp (-3000.f * tick / s.glide)) * (v.target - v.semi) : v.target - v.semi;
        const float semis = v.semi + s.semitones + bend + 0.01f * s.vibDepth * std::sin (6.2831853f * lfo);
        v.step = std::min (64.0, std::pow (2.0, semis / 12.0) * data->rate / fs);
        const double wanted = v.sliced ? s.loopStart * v.length : s.loopStart * (double) data->size() - v.a;
        v.loop = std::max (0.0, std::min (v.length - 32.0, wanted));
        v.fade = std::min (0.5, (double) s.loopFade) * (v.length - v.loop);
        decayCoef = 1.f - std::exp (-5000.f / (std::max (1.f, s.decay) * fs));
        releaseMul = std::exp (-6900.f / (std::max (1.f, s.release) * fs));
        if (s.filter > 0)
        {
            const float hz = std::min (0.45f * fs, std::max (20.f, s.cut * std::pow (2.f, 6.f * s.filterEnv * v.env)));
            v.g = std::tan (3.1415927f * hz / fs);
            v.k = 1.42f - 1.3f * s.res;
            v.d = 1.f / (1.f + v.g * (v.g + v.k));
        }
    }
    void read (const Voice& v, double pos, float* y) const
    {
        const double at = v.reverse ? v.a + v.length - 1.0 - pos : v.a + pos;
        const int last = data->size() - 1, i = (int) std::floor (at);
        const float f = (float) (at - i);
        auto clip = [last] (int n) { return (size_t) std::min (last, std::max (0, n)); };
        const size_t i0 = clip (i - 1), i1 = clip (i), i2 = clip (i + 1), i3 = clip (i + 2);
        for (int c = 0; c < 2; ++c)
        {
            const auto& x = data->ch[c];
            const float a = x[i0], b = x[i1], d = x[i2], e = x[i3];
            const float c1 = 0.5f * (d - a), c2 = a - 2.5f * b + 2.f * d - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - d);
            y[c] = ((c3 * f + c2) * f + c1) * f + b;
        }
    }
    Voice* newest()
    {
        Voice* best = nullptr;
        for (auto& v : voices) if (v.active && ! v.dying && (best == nullptr || v.age > best->age)) best = &v;
        return best;
    }
    void hold (int note) { drop (note); if (heldCount < (int) held.size()) held[(size_t) heldCount++] = note; }
    void drop (int note)
    {
        int n = 0;
        for (int i = 0; i < heldCount; ++i) if (held[(size_t) i] != note) held[(size_t) n++] = held[(size_t) i];
        heldCount = n;
    }

    const SampleData* data = nullptr;
    std::array<Voice, kPolyphony + 8> voices;
    std::array<int, 32> held {};
    int heldCount = 0;
    long long clock = 0;
    bool pedalDown = false;
    float fs = 48000.f, bend = 0.f, lfo = 0.f, decayCoef = 0.f, releaseMul = 1.f;
};
