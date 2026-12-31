// Prueba del DSP sin JUCE:  g++ -std=c++20 -O2 -I Source Tests/dsp_test.cpp -o dsp_test
#include "DSP/AmpCore.h"
#include "DSP/NoiseGate.h"
#include <cstdio>
#include <vector>

static double rms (const std::vector<float>& v, size_t from)
{
    double s = 0; for (size_t i = from; i < v.size(); ++i) s += double (v[i]) * v[i];
    return std::sqrt (s / double (v.size() - from));
}

int main()
{
    constexpr double fs = 192000.0;
    bool ok = true;
    auto run = [&] (mono::AmpSettings s, float freq, float amp)
    {
        mono::AmpCore core; core.prepare (fs, s);
        std::vector<float> v (static_cast<size_t> (fs), 0.0f);
        for (size_t i = 0; i < v.size(); ++i) v[i] = amp * float (std::sin (2 * mono::pi * freq * double (i) / fs));
        core.process (v.data(), int (v.size()));
        float peak = 0; for (float x : v) { if (! std::isfinite (x)) ok = false; peak = std::max (peak, std::abs (x)); }
        if (peak > 4.0f) ok = false;
        return std::pair { rms (v, v.size() / 2), double (peak) };
    };

    for (int voicing = 0; voicing < 3; ++voicing)
        for (bool od : { false, true })
            for (float f : { 82.0f, 800.0f, 4000.0f })
            {
                mono::AmpSettings s; s.voicing = mono::Voicing (voicing); s.odActive = od;
                const auto [r, p] = run (s, f, 0.2f);
                std::printf ("voicing %d od %d %6.0f Hz  rms %.3f  pico %.3f\n", voicing, od, f, r, p);
            }

    for (float k : { 0.0f, 1.0f })   // extremos
    {
        mono::AmpSettings s; s.gain = s.bass = s.mid = s.treble = s.presence = s.master = k;
        const auto [r, p] = run (s, 200.0f, 1.0f);
        std::printf ("extremo %.0f  rms %.4f  pico %.3f\n", k, r, p);
    }

    mono::NoiseGate gate; gate.prepare (48000.0); gate.setThreshold (-50.0f);
    auto tone = [&] (float amp, int n) { float peak = 0; for (int i = 0; i < n; ++i) {
        const float y = gate.process (amp * float (std::sin (2 * mono::pi * 500.0 * i / 48000.0)));
        if (i > n / 2) peak = std::max (peak, std::abs (y)); } return peak; };
    const float loud = tone (0.3f, 48000), quiet = tone (0.0005f, 96000);
    float first = 0; for (int i = 0; i < 48; ++i) first = gate.process (0.3f);
    std::printf ("gate: fuerte %.3f  ruido %.7f  ganancia tras 1 ms %.3f\n", loud, quiet, first / 0.3f);
    ok = ok && loud > 0.29f && quiet < 0.00002f && first > 0.27f;

    std::puts (ok ? "OK" : "FALLO");
    return ok ? 0 : 1;
}
