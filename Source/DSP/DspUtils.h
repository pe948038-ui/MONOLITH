#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

namespace mono
{
inline constexpr double pi = std::numbers::pi;

inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  noexcept { return 20.0f * std::log10 (std::max (g, 1.0e-6f)); }

// Coeficiente de un suavizador exponencial con constante de tiempo en ms
inline float timeCoef (float ms, double fs) noexcept { return (float) std::exp (-1.0 / (ms * 0.001 * fs)); }

struct Smoother
{
    float z = 0.0f, target = 0.0f, a = 0.0f;
    void prepare (double fs, float ms) noexcept { a = timeCoef (ms, fs); }
    void set (float v) noexcept   { target = v; }
    void snap() noexcept          { z = target; }
    float next() noexcept         { return z = target + a * (z - target); }
};

struct OnePole
{
    float a = 0.0f, z = 0.0f;
    void setCutoff (float hz, double fs) noexcept { a = (float) std::exp (-2.0 * pi * hz / fs); }
    float lp (float x) noexcept { return z = x + a * (z - x); }
    float hp (float x) noexcept { return x - lp (x); }
    void reset() noexcept { z = 0.0f; }
};

// Biquad TDF-II (formulas RBJ)
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() noexcept { z1 = z2 = 0.0f; }

    void set (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = float (B0 / A0); b1 = float (B1 / A0); b2 = float (B2 / A0);
        a1 = float (A1 / A0); a2 = float (A2 / A0);
    }
    void highPass (double fs, double f, double q = 0.707) noexcept
    {
        const double w = 2 * pi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void lowPass (double fs, double f, double q = 0.707) noexcept
    {
        const double w = 2 * pi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (double fs, double f, double q, double db) noexcept
    {
        const double w = 2 * pi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        const double A = std::pow (10.0, db / 40.0);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void highShelf (double fs, double f, double db) noexcept
    {
        const double w = 2 * pi * f / fs, c = std::cos (w), al = std::sin (w) / std::sqrt (2.0);
        const double A = std::pow (10.0, db / 40.0), k = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + k), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - k),
             (A + 1) - (A - 1) * c + k,        2 * ((A - 1) - (A + 1) * c),      (A + 1) - (A - 1) * c - k);
    }
};
} // namespace mono
