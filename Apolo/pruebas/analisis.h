// Analisis de una nota: fuerza y duracion de cada armonico, desafinacion de los armonicos y reparto por octavas
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using Track = std::vector<float>;
inline double dbOf (double x) { return 20 * std::log10 (std::max (1e-9, x)); }
inline double level (const Track& x, float fs, double hz, double a, double b)
{
    const size_t i0 = (size_t) (a * fs), n = (size_t) ((b - a) * fs); if (i0 + n > x.size() || hz > 0.45 * fs) return 0;
    double c = 0, s = 0, pr = 1, pi = 0, wr = 1, wi = 0; const double w = 6.283185307179586 * hz / fs, t = 6.283185307179586 / (double) n, pc = std::cos (w), ps = std::sin (w), wc = std::cos (t), ws = std::sin (t);
    for (size_t i = 0; i < n; ++i) { const double v = (0.5 - 0.5 * wr) * x[i0 + i]; c += v * pr; s += v * pi; double q = pr * pc - pi * ps; pi = pr * ps + pi * pc; pr = q; q = wr * wc - wi * ws; wi = wr * ws + wi * wc; wr = q; }
    return 4 * std::sqrt (c * c + s * s) / (double) n;
}
inline double seek (const Track& x, float fs, double guess, double range, double a, double b)
{
    double best = guess, lo = guess * (1 - range), hi = guess * (1 + range);
    for (int pass = 0; pass < 3; ++pass) { double top = -1; const double st = (hi - lo) / 14; for (int i = 0; i <= 14; ++i) { const double f = lo + st * i, m = level (x, fs, f, a, b); if (m > top) { top = m; best = f; } } lo = best - st; hi = best + st; }
    return best;
}
inline int noteIn (const std::string& path)
{
    // Busca un nombre de nota (E2, F#3, Bb4, Cs3) o un numero MIDI en el nombre del archivo
    const auto cut = path.find_last_of ('/'); const std::string s = path.substr (cut == std::string::npos ? 0 : cut + 1);
    for (size_t i = 0; i + 1 < s.size(); ++i)
    {
        const char c = (char) std::toupper (s[i]); if (c < 'A' || c > 'G' || (i > 0 && std::isalpha ((unsigned char) s[i - 1]))) continue;
        static const int base[] = { 9, 11, 0, 2, 4, 5, 7 }; int n = base[c - 'A']; size_t k = i + 1;
        if (s[k] == '#' || s[k] == 's') { ++n; ++k; } else if (s[k] == 'b') { --n; ++k; }
        if (k < s.size() && std::isdigit ((unsigned char) s[k]) && (k + 1 >= s.size() || ! std::isdigit ((unsigned char) s[k + 1]))) return n + 12 * (s[k] - '0' + 1);
    }
    for (size_t i = 0; i + 2 < s.size(); ++i) if (std::isdigit ((unsigned char) s[i]) && std::isdigit ((unsigned char) s[i + 1]) && (i == 0 || ! std::isdigit ((unsigned char) s[i - 1]))) { const int n = std::atoi (s.c_str() + i); if (n >= 36 && n < 100) return n; }
    return -1;
}
inline bool readWav (const std::string& path, Track& out, float& fs)
{
    std::FILE* f = std::fopen (path.c_str(), "rb"); if (f == nullptr) return false;
    std::vector<uint8_t> d; uint8_t buf[65536]; for (size_t n; (n = std::fread (buf, 1, sizeof (buf), f)) > 0;) d.insert (d.end(), buf, buf + n); std::fclose (f);
    auto u32 = [&] (size_t p) { return (uint32_t) d[p] | (uint32_t) d[p + 1] << 8 | (uint32_t) d[p + 2] << 16 | (uint32_t) d[p + 3] << 24; };
    if (d.size() < 44) return false; int ch = 1, bits = 16, type = 1; fs = 44100;
    for (size_t p = 12; p + 8 <= d.size();)
    {
        const size_t size = u32 (p + 4);
        if (std::memcmp (&d[p], "fmt ", 4) == 0) { type = d[p + 8] | d[p + 9] << 8; ch = d[p + 10]; fs = (float) u32 (p + 12); bits = d[p + 22]; }
        if (std::memcmp (&d[p], "data", 4) == 0)
        {
            const size_t step = (size_t) (bits / 8 * ch), end = std::min (d.size(), p + 8 + size);
            for (size_t q = p + 8; q + step <= end; q += step) { float v = 0; if (type == 3) std::memcpy (&v, &d[q], 4); else { int32_t i = 0; for (int b = 0; b < bits / 8; ++b) i |= (int32_t) ((uint32_t) d[q + (size_t) b] << (32 - bits + 8 * b)); v = (float) i / 2147483648.f; } out.push_back (v); }
            return ! out.empty();
        }
        p += 8 + size + (size & 1);
    }
    return false;
}
struct Tone { double hz = 0, bend = 0, part[24] {}, life[24] {}, band[9] {}; };
inline Tone study (const Track& in, float fs, int note)
{
    Tone t; double top = 0; for (float v : in) top = std::max (top, (double) std::abs (v)); size_t start = 0; while (start < in.size() && std::abs (in[start]) < 0.05 * top) ++start;
    const Track x (in.begin() + (long) start, in.end()); const double base = 440 * std::pow (2., (note - 69) / 12.), have = (double) x.size() / fs - 0.02;
    const double late = std::min (have, 0.65); t.hz = seek (x, fs, base, 0.03, 0.05, late);
    double num = 0, den = 0;
    for (int n = 1; n <= 24; ++n)
    {
        const double guess = t.hz * n * std::sqrt (1 + (den > 0 ? num / den : 6e-5) * n * n), f = guess < 0.42 * fs ? seek (x, fs, guess, std::min (0.02, 0.3 / n), 0.02, std::min (have, 0.4)) : 0;
        if (f <= 0) continue; t.part[n - 1] = level (x, fs, f, 0.0, 0.12); const double r = f / (n * t.hz); if (n > 3 && n < 16 && r > 0.99 && r < 1.05) { num += (r * r - 1) * n * n * t.part[n - 1]; den += (double) n * n * n * n * t.part[n - 1]; }
        const double a = level (x, fs, f, 0.06, 0.24), at = std::min (have - 0.2, n < 6 ? 1.0 : n < 12 ? 0.6 : 0.35), b = level (x, fs, f, at, at + 0.18); if (a > 0 && b > 1e-7 && at > 0.2) t.life[n - 1] = -60. * (at - 0.06) / std::min (-0.01, dbOf (b / a));
    }
    t.bend = den > 0 ? num / den : 0;
    double sum = 0; for (int k = 0; k < 9; ++k) { const double lo = 62.5 * std::pow (2., k) / std::sqrt (2.); double e = 0; int c = 0; for (double f = lo; f < 2 * lo && f < 0.45 * fs; f *= 1.012) { const double m = level (x, fs, f, 0, 0.25); e += m * m; ++c; } t.band[k] = c ? std::sqrt (e / c * lo) : 0; sum = std::max (sum, t.band[k]); }
    for (double& b : t.band) b = dbOf (b / sum);
    double big = 0; for (double p : t.part) big = std::max (big, p); for (double& p : t.part) p = dbOf (p / big);
    return t;
}
inline void report (const Track& x, float fs, int note)
{
    const auto t = study (x, fs, note);
    std::printf ("  nota %d: %.1f Hz, rigidez %.1e\n  armonicos", note, t.hz, t.bend); for (int n = 0; n < 20; ++n) std::printf (" %.0f", t.part[n]);
    std::printf ("\n  segundos "); for (int n = 0; n < 20; ++n) std::printf (" %.1f", t.life[n]);
    std::printf ("\n  octavas  "); for (double b : t.band) std::printf (" %.0f", b); std::printf ("\n");
}
