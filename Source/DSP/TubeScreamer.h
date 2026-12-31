#pragma once
#include "DspUtils.h"

namespace mono
{
// TS808 con ajustes fijos: DRIVE 0, TONE 6, LEVEL 10
class TubeScreamer
{
public:
    void prepare (double fs) noexcept
    {
        inputHp.highPass (fs, 120.0);
        legHp.setCutoff (720.0f, fs);      // rama 4k7 + 47nF del lazo
        feedbackLp.setCutoff (18000.0f, fs);
        toneLp.setCutoff (723.0f, fs);     // 1k + 220nF
        midFocus.peak (fs, 850.0, 0.8, 3.0);
        dcBlock.setCutoff (20.0f, fs);
        reset();
    }
    void reset() noexcept { inputHp.reset(); legHp.reset(); feedbackLp.reset(); toneLp.reset(); midFocus.reset(); dcBlock.reset(); }

    float process (float x) noexcept
    {
        const float in = inputHp.process (x);
        const float boosted = feedbackLp.lp (legHp.hp (in) * driveGain);
        const float y = in + diode (boosted);              // topologia no inversora
        const float low = toneLp.lp (y);
        const float toned = low + tone * 0.6f * (y - low);
        return dcBlock.hp (midFocus.process (toned)) * level;
    }

private:
    static float diode (float v) noexcept
    {
        // Asimetrico suave: umbrales distintos por semiciclo, pendiente 1 en el origen
        const float limit = v >= 0.0f ? 0.62f : 0.48f;
        return limit * std::tanh (v / limit);
    }
    static constexpr float driveGain = 1.0f + 51.0f / 4.7f;  // DRIVE = 0
    static constexpr float tone = 0.6f, level = 2.5f;
    Biquad inputHp, midFocus;
    OnePole legHp, feedbackLp, toneLp, dcBlock;
};
} // namespace mono
