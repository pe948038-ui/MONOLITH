#pragma once
#include "TubeScreamer.h"
#include "Preamp.h"
#include "ToneStack.h"
#include "PowerAmp.h"

namespace mono
{
struct AmpSettings   // potenciometros normalizados 0..1
{
    float overdrive = 1.0f, gain = 0.65f, bass = 0.5f, mid = 0.5f, treble = 0.55f,
          presence = 0.5f, master = 0.5f;
    bool odActive = true;
    Voicing voicing = Voicing::modern;
};

// Toda la parte no lineal de UN canal; se ejecuta a la frecuencia sobremuestreada
class AmpCore
{
public:
    void prepare (double fs, const AmpSettings& s) noexcept
    {
        odMix.prepare (fs, 4.0f);   // ~12 ms hasta el 95 %
        apply (s);
        odMix.snap();
        screamer.prepare (fs); preamp.prepare (fs); toneStack.prepare (fs); power.prepare (fs);
    }
    void reset() noexcept { screamer.reset(); preamp.reset(); toneStack.reset(); power.reset(); }

    void apply (const AmpSettings& s) noexcept
    {
        odMix.set (s.odActive ? s.overdrive : 0.0f);
        preamp.setGain (s.gain);
        if (s.voicing != voicing) preamp.setVoicing (voicing = s.voicing);
        toneStack.set (s.bass, s.mid, s.treble);
        power.setMaster (s.master);
        power.update (s.presence, s.voicing);
    }

    void process (float* data, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float dry = data[i];
            const float wet = screamer.process (dry);      // siempre activo: sin clics al conmutar
            float y = dry + odMix.next() * (wet - dry);
            y = preamp.process (y);
            y = toneStack.process (y) * 4.0f;              // compensa la perdida pasiva
            data[i] = power.process (y);
        }
    }

private:
    TubeScreamer screamer;
    Preamp preamp;
    ToneStack toneStack;
    PowerAmp power;
    Smoother odMix;
    Voicing voicing = Voicing::modern;
};
} // namespace mono
