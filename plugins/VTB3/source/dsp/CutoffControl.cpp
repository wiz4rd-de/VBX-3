#include "CutoffControl.h"

#include "Circuit.h"
#include "Linear.h"

#include <algorithm>
#include <cmath>

namespace vtb3::dsp
{

namespace
{
// A.7, A.8, A.10 component values
constexpr double R71 = 2.2e3, R63 = 220e3, R72 = 100e3, R73 = 100e3;
constexpr double R47 = 10e3, R61 = 10e3, potCutoff = 50e3, potEnvmod = 50e3;
constexpr double R119 = 47e3, C36 = 0.033e-6, R120 = 22e3, R46 = 47e3, C13 = 1e-6;
constexpr double potAccent = 50e3, potResonance = 50e3;
constexpr double controlPin = 1.2;
constexpr double iFMax = 0.65e-3;
constexpr double vBeConverter = 0.60;
constexpr double theta = 0.5;

constexpr double sumG = 1.0 / R71 + 1.0 / R63 + 1.0 / R72;

double wiperEnvmod(double env, double envmod) noexcept
{
    return VQ9 + (env - VQ9) * (R61 + potEnvmod * taperA(envmod)) / (R61 + potEnvmod);
}

double restB10(double env, double envmod) noexcept
{
    const double vW5 = wiperEnvmod(env, envmod);
    return (VQ9 / R71 + vW5 / R63) / (1.0 / R71 + 1.0 / R63);
}
} // namespace

void CutoffControl::prepare(double hostSampleRate, double tm3Ohms) noexcept
{
    dt = 1.0 / hostSampleRate;
    tm3 = tm3Ohms;
}

void CutoffControl::reset(const Knobs& knobs) noexcept
{
    s = {};
    const double b10 = restB10(0.0, knobs.envmod);
    s.vC13 = b10;
    s.vW = b10;
    s.vA1 = 0.0;
    s.vAcw = 0.0;
    previous = s;
}

CutoffControl::Output CutoffControl::process(double env, bool accentBit, const Knobs& knobs) noexcept
{
    const double w7 = taperB(knobs.accent);
    const double w4 = taperB(knobs.resonance);
    double vOc, rS;
    constexpr double topLoad = potAccent + R_SWITCH; // 50.3 k
    if (accentBit)
    {
        vOc = w7 * env * potAccent / topLoad;
        rS = (potAccent * w7) * (potAccent * (1.0 - w7) + R_SWITCH) / topLoad;
    }
    else
    {
        vOc = 0.0;
        rS = potAccent * w7;
    }
    const double rA = potResonance * w4;
    const double rB = potResonance * (1.0 - w4);
    const bool wiperOnC13 = w4 >= 0.999;

    const double vW5 = wiperEnvmod(env, knobs.envmod);
    const double beta0 = (VQ9 / R71 + vW5 / R63) / sumG;
    const double beta1 = (1.0 / R72) / sumG;

    const double k36 = theta * dt / C36;
    const double k13 = theta * dt / C13;
    const double oldA1 = s.vA1 + (1.0 - theta) * dt / C36 * s.f36;
    const double old13 = s.vC13 + (1.0 - theta) * dt / C13 * s.f13;

    // Newton start: linear extrapolation of the last two solutions.
    double u[4] = { 2.0 * s.vA1 - previous.vA1, 2.0 * s.vC13 - previous.vC13, 2.0 * s.vAcw - previous.vAcw,
                    2.0 * s.vW - previous.vW };
    previous = s;
    for (int it = 0; it < 80; ++it)
    {
        const auto iD = seriesDiode(u[2] - u[3], R46 + rA);
        const auto iAcc = seriesDiode(u[0] - controlPin, R120);
        const double vB10 = beta0 + beta1 * u[3];

        double f[4];
        double a[4][4] = {};
        f[0] = u[0] - oldA1 - k36 * ((u[2] - u[0]) / R119 - iAcc.i);
        a[0][0] = 1.0 + k36 * (1.0 / R119 + iAcc.g);
        a[0][2] = -k36 / R119;

        f[1] = u[2] - vOc + rS * (iD.i + (u[2] - u[0]) / R119);
        a[1][2] = 1.0 + rS * (iD.g + 1.0 / R119);
        a[1][3] = -rS * iD.g;
        a[1][0] = -rS / R119;

        if (!wiperOnC13)
        {
            f[2] = R72 * iD.i + R72 * (u[1] - u[3]) / rB - (u[3] - vB10);
            a[2][2] = R72 * iD.g;
            a[2][3] = -R72 * iD.g - R72 / rB - (1.0 - beta1);
            a[2][1] = R72 / rB;

            f[3] = u[1] - old13 - k13 * (u[3] - u[1]) / rB;
            a[3][1] = 1.0 + k13 / rB;
            a[3][3] = -k13 / rB;
        }
        else
        {
            f[2] = u[3] - u[1];
            a[2][3] = 1.0;
            a[2][1] = -1.0;

            f[3] = u[1] - old13 - k13 * (iD.i - (u[1] - vB10) / R72);
            a[3][1] = 1.0 + k13 / R72;
            a[3][3] = k13 * iD.g - k13 * beta1 / R72;
            a[3][2] = -k13 * iD.g;
        }

        double du[4] = { -f[0], -f[1], -f[2], -f[3] };
        if (!solveLinear(a, du))
            break;
        double scale = 1.0;
        scale = std::min(scale, junctionStepScale(u[2] - u[3], du[2] - du[3], NVT_DIODE));
        scale = std::min(scale, junctionStepScale(u[0] - controlPin, du[0], NVT_DIODE));
        double change = 0.0;
        for (int i = 0; i < 4; ++i)
        {
            u[i] += scale * du[i];
            change = std::max(change, std::abs(du[i]));
        }
        if (change < 2e-6) // the error left is about change^2 / (2 n V_T)
            break;
    }

    const auto iAcc = seriesDiode(u[0] - controlPin, R120);
    const double vB10 = beta0 + beta1 * u[3];
    s.vA1 = u[0];
    s.vC13 = u[1];
    s.vAcw = u[2];
    s.vW = u[3];
    s.f36 = (u[0] - oldA1) / k36; // right-hand sides from the trapezoidal updates
    s.f13 = (u[1] - old13) / k13;

    const double vW3 = VQ9 + (V12 - VQ9) * (R47 + potCutoff * taperA(knobs.cutoff)) / (R47 + potCutoff);
    const double i1 = std::max(vW3 - vB10 - vBeConverter, 0.0) / (R73 + tm3);
    const double iF = std::min(i1 * std::exp((vB10 - VQ9) / VT), iFMax);

    Output out;
    out.iF = iF;
    out.iAcc = iAcc.i;
    out.vC13 = s.vC13;
    out.vB10 = vB10;
    out.vW = s.vW;
    out.vAcw = s.vAcw;
    out.vA1 = s.vA1;
    return out;
}

} // namespace vtb3::dsp
