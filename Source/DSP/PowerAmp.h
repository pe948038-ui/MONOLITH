#pragma once
#include "DspUtils.h"
#include "Preamp.h"

namespace mono
{
// Push-pull con sag de fuente, resonancia, presence y transformador de salida
class PowerAmp
{
public:
    void prepare (double newFs) noexcept
    {
        fs = newFs;
        drive.prepare (fs, 20.0f); drive.snap();
        sagAttack = timeCoef (8.0f, fs);
        sagRelease = timeCoef (120.0f, fs);
        transformerHp.setCutoff (45.0f, fs);
        transformerLp.lowPass (fs, 12000.0);
        lastPresence = -1.0f;
        update (presence, voicing);
        reset();
    }
    void reset() noexcept { resonance.reset(); shelf.reset(); transformerHp.reset(); transformerLp.reset(); envelope = 0.0f; }

    void setMaster (float m) noexcept { master = m; drive.set (0.04f + 3.0f * m * m); }

    void update (float p, Voicing v) noexcept
    {
        if (p == lastPresence && v == voicing) return;
        presence = lastPresence = p;
        voicing = v;
        const bool modern = v == Voicing::modern;
        // Modern: sin realimentacion negativa => mas resonancia grave y agudo
        resonance.peak (fs, 105.0, 0.9, modern ? 4.5 : v == Voicing::vintage ? 3.0 : 2.0);
        shelf.highShelf (fs, 3200.0, -4.0 + 12.0 * p + (modern ? 1.5 : 0.0));
    }

    float process (float x) noexcept
    {
        const float d = drive.next();
        const float sagDepth = (voicing == Voicing::modern ? 0.18f : 0.32f) * master;
        const float supply = 1.0f - sagDepth * std::min (envelope, 1.0f);

        const float v = shelf.process (resonance.process (x)) * d;
        constexpr float asym = 0.06f;
        const float y = supply * (std::tanh (v / supply + asym) - std::tanh (asym));

        const float level = std::abs (y);
        envelope = level + (level > envelope ? sagAttack : sagRelease) * (envelope - level);
        return transformerLp.process (transformerHp.hp (y));
    }

private:
    double fs = 192000.0;
    Biquad resonance, shelf, transformerLp;
    OnePole transformerHp;
    Smoother drive;
    Voicing voicing = Voicing::modern;
    float presence = 0.5f, lastPresence = -1.0f, master = 0.5f, envelope = 0.0f;
    float sagAttack = 0, sagRelease = 0;
};
} // namespace mono
