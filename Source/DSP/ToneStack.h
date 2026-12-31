#pragma once
#include "DspUtils.h"

namespace mono
{
// Red pasiva FMV interactiva (analisis de Yeh y Smith, DAFx-06) con valores tipo Rectifier
class ToneStack
{
public:
    void prepare (double newFs) noexcept
    {
        fs = newFs;
        for (auto* s : { &bass, &mid, &treble }) { s->prepare (fs, 20.0f); s->snap(); }
        counter = 0; update(); reset();
    }
    void reset() noexcept { z1 = z2 = z3 = 0.0; }
    void set (float b, float m, float t) noexcept { bass.set (b); mid.set (m); treble.set (t); }

    float process (float x) noexcept
    {
        bass.next(); mid.next(); treble.next();
        if (--counter <= 0) { counter = 32; update(); }

        const double in = x;
        const double y = B0 * in + z1;
        z1 = B1 * in - A1 * y + z2;
        z2 = B2 * in - A2 * y + z3;
        z3 = B3 * in - A3 * y;
        return float (y);
    }

private:
    void update() noexcept
    {
        constexpr double R1 = 250e3, R2 = 1e6, R3 = 25e3, R4 = 47e3;
        constexpr double C1 = 500e-12, C2 = 22e-9, C3 = 22e-9;
        const double l = std::exp ((double (bass.z) - 1.0) * 3.4);   // potenciometro logaritmico
        const double m = mid.z, t = treble.z;

        const double b1 = t*C1*R1 + m*C3*R3 + l*(C1*R2 + C2*R2) + (C1*R3 + C2*R3);
        const double b2 = t*(C1*C2*R1*R4 + C1*C3*R1*R4) - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3)
                        + m*(C1*C3*R1*R3 + C1*C3*R3*R3 + C2*C3*R3*R3)
                        + l*(C1*C2*R1*R2 + C1*C2*R2*R4 + C1*C3*R2*R4)
                        + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3)
                        + (C1*C2*R1*R3 + C1*C2*R3*R4 + C1*C3*R3*R4);
        const double b3 = l*m*(C1*C2*C3*R1*R2*R3 + C1*C2*C3*R2*R3*R4)
                        - m*m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
                        + m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
                        + t*C1*C2*C3*R1*R3*R4 - t*m*C1*C2*C3*R1*R3*R4 + t*l*C1*C2*C3*R1*R2*R4;
        const double a1 = (C1*R1 + C1*R3 + C2*R3 + C2*R4 + C3*R4) + m*C3*R3 + l*(C1*R2 + C2*R2);
        const double a2 = m*(C1*C3*R1*R3 - C2*C3*R3*R4 + C1*C3*R3*R3 + C2*C3*R3*R3)
                        + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3) - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3)
                        + l*(C1*C2*R2*R4 + C1*C2*R1*R2 + C1*C3*R2*R4 + C2*C3*R2*R4)
                        + (C1*C2*R1*R4 + C1*C3*R1*R4 + C1*C2*R3*R4 + C1*C2*R1*R3 + C1*C3*R3*R4 + C2*C3*R3*R4);
        const double a3 = l*m*(C1*C2*C3*R1*R2*R3 + C1*C2*C3*R2*R3*R4)
                        - m*m*(C1*C2*C3*R1*R3*R3 + C1*C2*C3*R3*R3*R4)
                        + m*(C1*C2*C3*R3*R3*R4 + C1*C2*C3*R1*R3*R3 - C1*C2*C3*R1*R3*R4)
                        + l*C1*C2*C3*R1*R2*R4 + C1*C2*C3*R1*R3*R4;

        const double c = 2.0 * fs, c2 = c * c, c3 = c2 * c;
        const double a0 = -1.0 - a1*c - a2*c2 - a3*c3;
        B0 = (-b1*c - b2*c2 - b3*c3) / a0;
        B1 = (-b1*c + b2*c2 + 3.0*b3*c3) / a0;
        B2 = ( b1*c + b2*c2 - 3.0*b3*c3) / a0;
        B3 = ( b1*c - b2*c2 + b3*c3) / a0;
        A1 = (-3.0 - a1*c + a2*c2 + 3.0*a3*c3) / a0;
        A2 = (-3.0 + a1*c + a2*c2 - 3.0*a3*c3) / a0;
        A3 = (-1.0 + a1*c - a2*c2 + a3*c3) / a0;
    }

    double fs = 192000.0, B0 = 0, B1 = 0, B2 = 0, B3 = 0, A1 = 0, A2 = 0, A3 = 0, z1 = 0, z2 = 0, z3 = 0;
    Smoother bass, mid, treble;
    int counter = 0;
};
} // namespace mono
