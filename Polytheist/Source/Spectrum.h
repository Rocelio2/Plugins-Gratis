#pragma once
// Sonido en vivo para las EQ visuales. El audio escribe sin esperar nunca; la ventana lee cuando dibuja.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

struct SoundTap
{
    static constexpr int N = 4096;
    std::array<std::atomic<float>, N> before {}, after {};
    std::atomic<unsigned> position { 0 }; // cuenta sin dar la vuelta, para saber si sigue entrando sonido
    void push (float in, float out)
    {
        const unsigned p = position.load (std::memory_order_relaxed);
        before[(size_t) (p & (N - 1))].store (in, std::memory_order_relaxed);
        after[(size_t) (p & (N - 1))].store (out, std::memory_order_relaxed);
        position.store (p + 1, std::memory_order_release);
    }
};

// Niveles por columna, de 20 Hz a 20 kHz repartidos como el oido
class SpectrumView
{
public:
    static constexpr float kFloor = -90.f;
    std::vector<float> before, after;

    explicit SpectrumView (int columns) : before ((size_t) columns, kFloor), after ((size_t) columns, kFloor), re (N), im (N), window (N), turn (N)
    {
        for (int i = 0; i < N; ++i)
        {
            window[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) N);
            turn[(size_t) i] = { std::cos (6.2831853f * (float) i / (float) N), -std::sin (6.2831853f * (float) i / (float) N) };
        }
    }
    static float hzAt (float t) { return 20.f * std::pow (1000.f, t); }

    // Devuelve true si hay algo que dibujar de nuevo
    bool update (const SoundTap& tap, float fs)
    {
        const unsigned now = tap.position.load (std::memory_order_acquire);
        still = now == seen ? still + 1 : 0;
        seen = now;
        const bool silent = still > 4; // el audio esta parado
        if (! silent)
        {
            // Dos sonidos en una sola transformada: uno en cada parte del numero complejo
            for (int i = 0; i < N; ++i)
            {
                const size_t j = (size_t) ((now + (unsigned) i) & (N - 1));
                re[(size_t) i] = window[(size_t) i] * tap.before[j].load (std::memory_order_relaxed);
                im[(size_t) i] = window[(size_t) i] * tap.after[j].load (std::memory_order_relaxed);
            }
            transform();
        }
        bool changed = false;
        const int n = (int) after.size();
        for (int c = 0; c < n; ++c)
        {
            float a = 0.f, b = 0.f;
            if (! silent)
            {
                const float scale = (float) N / fs, low = hzAt (((float) c - 0.5f) / (float) (n - 1)) * scale, high = hzAt (((float) c + 0.5f) / (float) (n - 1)) * scale;
                const int first = std::max (1, (int) std::ceil (low)), last = std::min (N / 2 - 1, (int) high);
                if (last - first < 1)
                {
                    // Graves: varias columnas caen entre dos puntos, se une uno con otro
                    const float at = std::min ((float) (N / 2 - 2), std::max (1.f, 0.5f * (low + high)));
                    const int k = (int) at;
                    float a0, b0, a1, b1;
                    level (k, a0, b0);
                    level (k + 1, a1, b1);
                    a = a0 + (at - (float) k) * (a1 - a0);
                    b = b0 + (at - (float) k) * (b1 - b0);
                }
                else
                    for (int k = first; k <= last; ++k) { float x, y; level (k, x, y); a = std::max (a, x); b = std::max (b, y); }
            }
            changed |= follow (before[(size_t) c], a);
            changed |= follow (after[(size_t) c], b);
        }
        return changed;
    }

private:
    static constexpr int N = SoundTap::N;
    // Sube rapido y baja despacio, para que se siga con la vista
    static bool follow (float& shown, float amplitude)
    {
        const float db = std::max (kFloor, 20.f * std::log10 (std::max (amplitude, 1.0e-6f))), old = shown;
        shown = db > shown ? shown + 0.7f * (db - shown) : std::max (db, shown - std::max (0.8f, 0.14f * (shown - db)));
        return std::abs (shown - old) > 0.02f;
    }
    // Amplitud del punto k en los dos sonidos (una onda a tope da 1)
    void level (int k, float& a, float& b) const
    {
        const size_t i = (size_t) k, j = (size_t) (N - k);
        const float ar = re[i] + re[j], ai = im[i] - im[j], br = im[i] + im[j], bi = re[j] - re[i];
        a = 2.f / (float) N * std::sqrt (ar * ar + ai * ai);
        b = 2.f / (float) N * std::sqrt (br * br + bi * bi);
    }
    void transform()
    {
        for (int i = 1, j = 0; i < N; ++i)
        {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
        }
        for (int len = 2; len <= N; len *= 2)
            for (int i = 0; i < N; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const auto& t = turn[(size_t) (k * (N / len))];
                    const size_t a = (size_t) (i + k), b = (size_t) (i + k + len / 2);
                    const float x = re[b] * t[0] - im[b] * t[1], y = re[b] * t[1] + im[b] * t[0];
                    re[b] = re[a] - x; im[b] = im[a] - y;
                    re[a] += x; im[a] += y;
                }
    }

    std::vector<float> re, im, window;
    std::vector<std::array<float, 2>> turn;
    unsigned seen = ~0u;
    int still = 0;
};
