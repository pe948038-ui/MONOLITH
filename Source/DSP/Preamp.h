#pragma once
#include "DspUtils.h"
#include <array>

namespace mono
{
enum class Voicing { raw = 0, vintage, modern };

// Etapa 12AX7: acoplo (HP), Miller (LP), curva asimetrica y desplazamiento de bias
struct TriodeStage
{
    OnePole coupling, miller;
    float bias = 0.0f, shift = 0.0f, attack = 0.0f, release = 0.0f, shiftAmount = 0.0f, restOutput = 0.0f;

    static float curve (float v) noexcept
    {
        if (v >= 0.0f) return std::tanh (v);                                      // corriente de rejilla
        constexpr float lim = 1.35f, k = float (pi) / (2.0f * lim);
        return lim * (2.0f / float (pi)) * std::atan (v * k);                     // corte, mas suave
    }
    void prepare (double fs, float hpHz, float lpHz, float b, float amount) noexcept
    {
        coupling.setCutoff (hpHz, fs);
        miller.setCutoff (lpHz, fs);
        attack = timeCoef (2.0f, fs);
        release = timeCoef (45.0f, fs);
        bias = b; shiftAmount = amount; restOutput = curve (b);
    }
    void reset() noexcept { coupling.reset(); miller.reset(); shift = 0.0f; }

    float process (float x, float gain) noexcept
    {
        const float v = miller.lp (coupling.hp (x)) * gain;
        const float over = std::min (std::max (0.0f, v + bias - 0.6f), 4.0f);
        shift = over + (over > shift ? attack : release) * (shift - over);
        return -(curve (v + bias - shiftAmount * shift) - restOutput);
    }
};

class Preamp
{
public:
    void prepare (double newFs) noexcept
    {
        fs = newFs;
        drive.prepare (fs, 20.0f);
        scale.prepare (fs, 20.0f);
        setVoicing (voicing);
        scale.snap(); drive.snap(); reset();
    }
    void reset() noexcept { for (auto& s : stages) s.reset(); bright.reset(); }

    void setGain (float g01) noexcept { drive.set (0.015f + 0.985f * g01 * g01); }

    void setVoicing (Voicing v) noexcept
    {
        voicing = v;
        const bool modern = v == Voicing::modern, vintage = v == Voicing::vintage;
        const float top = vintage ? 7000.0f : modern ? 11000.0f : 9000.0f;
        const float low = modern ? 1.0f : 0.8f;
        //                  fs  HP (Hz)        LP (Hz)      bias    bias-shift
        stages[0].prepare (fs, 30.0f * low,    16000.0f,    0.10f,  0.10f);
        stages[1].prepare (fs, 110.0f * low,   top,         0.18f,  0.20f);
        stages[2].prepare (fs, 90.0f * low,    top,        -0.15f,  0.20f);
        stages[3].prepare (fs, 140.0f * low,   top * 0.9f, -0.55f,  0.15f);  // "cold clipper"
        stages[4].prepare (fs, 40.0f,          top,         0.05f,  0.05f);
        bright.highShelf (fs, 1800.0, modern ? 4.0 : vintage ? 1.5 : 2.5);
        scale.set (modern ? 1.0f : vintage ? 0.6f : 0.8f);
    }

    float process (float x) noexcept
    {
        const float g = drive.next(), s = scale.next();
        float y = stages[0].process (x, 3.0f);
        y = bright.process (y);
        y = stages[1].process (y, 22.0f * g * s);
        y = stages[2].process (y, 7.0f * s);
        y = stages[3].process (y, 4.0f * s);
        return stages[4].process (y, 2.0f);
    }

private:
    double fs = 192000.0;
    Voicing voicing = Voicing::modern;
    std::array<TriodeStage, 5> stages;
    Biquad bright;
    Smoother drive, scale;
};
} // namespace mono
