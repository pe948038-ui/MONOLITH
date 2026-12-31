#pragma once
#include "DspUtils.h"

namespace mono
{
// Expansor descendente: histeresis, hold, rodilla suave y release adaptativo
class NoiseGate
{
public:
    void prepare (double fs) noexcept
    {
        sidechain.highPass (fs, 90.0);
        fastRel = timeCoef (8.0f, fs);
        slowAtt = timeCoef (25.0f, fs);
        slowRel = timeCoef (150.0f, fs);
        openCoef = timeCoef (0.25f, fs);     // attack < 1 ms
        closeTight = timeCoef (25.0f, fs);   // palm mutes
        closeSoft  = timeCoef (180.0f, fs);  // notas que decaen
        holdSamples = int (0.020 * fs);
        reset();
    }
    void reset() noexcept { sidechain.reset(); fast = slow = gainDb = 0.0f; hold = 0; open = false; }

    void setThreshold (float db) noexcept { threshold = db; }
    float getReductionDb() const noexcept { return -gainDb; }

    float process (float x) noexcept
    {
        if (threshold <= -79.9f) { gainDb = 0.0f; return x; }   // minimo = apagado

        const float level = std::abs (sidechain.process (x));
        fast = level > fast ? level : level + fastRel * (fast - level);
        slow = level + (level > slow ? slowAtt : slowRel) * (slow - level);

        const float env = gainToDb (fast);
        if (env > threshold)                  { open = true; hold = holdSamples; }
        else if (env < threshold - hysteresis)
        {
            if (hold > 0) --hold; else open = false;
        }

        float target = 0.0f;
        if (! open)
        {
            const float under = std::max (0.0f, threshold - env);
            const float soft  = under < knee ? under * under / (2.0f * knee) : under - knee * 0.5f;
            target = -std::min (soft * (ratio - 1.0f), 90.0f);
        }

        // Caida brusca (envolvente rapida muy por debajo de la lenta) => cierre rapido
        const float rel = fast < 0.35f * slow ? closeTight : closeSoft;
        const float c = target > gainDb ? openCoef : rel;
        gainDb = target + c * (gainDb - target);
        return x * dbToGain (gainDb);
    }

private:
    static constexpr float hysteresis = 6.0f, knee = 8.0f, ratio = 4.0f;
    Biquad sidechain;
    float threshold = -60.0f, fast = 0, slow = 0, gainDb = 0;
    float fastRel = 0, slowAtt = 0, slowRel = 0, openCoef = 0, closeTight = 0, closeSoft = 0;
    int hold = 0, holdSamples = 0;
    bool open = false;
};
} // namespace mono
