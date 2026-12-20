#include "Oscillator.h"

#include "Circuit.h"

namespace vbx3::dsp
{

namespace
{
// A.5 component values
constexpr double R35 = 100e3;
constexpr double R34 = 10e3;
constexpr double C10 = 0.01e-6;
constexpr double R45 = 22e3;
constexpr double C11 = 1e-6;
constexpr double R36 = 10e3;
constexpr double vceSat = 0.1;

constexpr double sawBottom = Oscillator::sawTop - Oscillator::sawSpan;

/** Transistor currents of Q8 for V_EB and V_E. */
struct Q8Currents
{
    double iF, gF;   // forward current and dI_F/dV_EB
    double iC, iB;   // collector and base current
    double iE;       // emitter current
    bool saturated;
};

inline Q8Currents q8(double vEB, double vE) noexcept
{
    const auto f = junction(vEB, IS_BJT, VT);
    const double iCsat = (vE - vceSat - VREF) / R36;
    Q8Currents q {};
    q.iF = f.i;
    q.gF = f.g;
    q.saturated = f.i > iCsat;
    q.iC = q.saturated ? iCsat : f.i;
    q.iB = f.i / BETA_PNP + (f.i - q.iC);
    q.iE = f.i * (1.0 + 1.0 / BETA_PNP);
    return q;
}

/** SPICE-style junction limiting of a Newton update of a junction voltage. */
inline double limitJunction(double vNew, double vOld) noexcept
{
    constexpr double vCrit = 0.70;
    if (vNew > vCrit && std::abs(vNew - vOld) > 2.0 * VT)
    {
        if (vOld > 0.0)
        {
            const double arg = 1.0 + (vNew - vOld) / VT;
            return arg > 0.0 ? vOld + VT * std::log(arg) : vCrit;
        }
        return VT * std::log(vNew / VT);
    }
    return vNew;
}
} // namespace

void Oscillator::prepare(double internalSampleRate) noexcept
{
    fs = internalSampleRate;
    dt = 1.0 / fs;
}

void Oscillator::preRoll(double frequency, double seconds) noexcept
{
    phase = 0.0;
    shaper = {};
    shaper.saw = sawTop;
    shaper.vB = sawTop;
    shaper.vC10 = 0.0;
    shaper.vE = V12;
    shaper.iE = 0.0;
    shaper.sqr = shaperOutputFor(shaper, sawTop);
    pendingSaw = sawTop;
    pendingSqr = shaper.sqr;
    sawOut = pendingSaw;
    sqrOut = pendingSqr;

    const auto n = static_cast<long>(seconds * fs);
    for (long i = 0; i < n; ++i)
        process(frequency);
}

double Oscillator::solveBaseNode(const ShaperState& s, double sawValue) const noexcept
{
    // Base node at fixed capacitor states: (saw - vB)/R35 + (saw - vC10 - vB)/R34 + I_B = 0.
    double vB = s.vB + (sawValue - s.saw);
    for (int k = 0; k < 60; ++k)
    {
        const auto q = q8(s.vE - vB, s.vE);
        const double f = (sawValue - vB) / R35 + (sawValue - s.vC10 - vB) / R34 + q.iB;
        const double dIbDvB = -q.gF * (1.0 / BETA_PNP + (q.saturated ? 1.0 : 0.0));
        const double df = -1.0 / R35 - 1.0 / R34 + dIbDvB;
        double vBNew = vB - f / df;
        const double vEB = limitJunction(s.vE - vBNew, s.vE - vB);
        vBNew = s.vE - vEB;
        const bool done = std::abs(vBNew - vB) < 1e-10;
        vB = vBNew;
        if (done)
            break;
    }
    return vB;
}

double Oscillator::shaperOutputFor(const ShaperState& s, double sawValue) const noexcept
{
    const double vB = solveBaseNode(s, sawValue);
    return VREF + R36 * q8(s.vE - vB, s.vE).iC;
}

void Oscillator::shaperStep(ShaperState& s, double sawNew, double h) const noexcept
{
    const double k = h / (2.0 * R34 * C10);
    const double c = h / (2.0 * C11);
    const double uOld = s.saw - s.vC10 - s.vB;
    const double p = s.vC10 + k * uOld; // V_C10n = (p + k (saw - vB)) / (1 + k)
    const double emitterOld = s.vE + c * ((V12 - s.vE) / R45 - s.iE);

    // Newton start: the last step's slopes.
    double vB = s.vB + s.slopeB * h;
    double vE = s.vE + s.slopeE * h;
    Q8Currents q {};
    for (int it = 0; it < 60; ++it)
    {
        q = q8(vE - vB, vE);
        const double w = sawNew - vB;
        const double i34 = (w - p) / (R34 * (1.0 + k));
        // F1 (scaled by R35): base node KCL; F2: emitter node trapezoidal update.
        const double f1 = R35 * ((sawNew - vB) / R35 + i34 + q.iB);
        const double f2 = vE - emitterOld - c * ((V12 - vE) / R45 - q.iE);

        const double sat = q.saturated ? 1.0 : 0.0;
        const double dIbDvEB = q.gF * (1.0 / BETA_PNP + sat);
        const double dIbDvE = -sat / R36; // through I_Csat
        const double a11 = R35 * (-1.0 / R35 - 1.0 / (R34 * (1.0 + k)) - dIbDvEB);
        const double a12 = R35 * (dIbDvEB + dIbDvE);
        const double dIeDvEB = q.gF * (1.0 + 1.0 / BETA_PNP);
        const double a21 = -c * dIeDvEB;
        const double a22 = 1.0 + c / R45 + c * dIeDvEB;

        const double det = a11 * a22 - a12 * a21;
        double dB = -(f1 * a22 - a12 * f2) / det;
        double dE = -(a11 * f2 - a21 * f1) / det;

        // Junction limiting on V_EB: scale the whole step.
        const double vEBOld = vE - vB;
        const double vEBNew = vEBOld + dE - dB;
        const double limited = limitJunction(vEBNew, vEBOld);
        if (limited != vEBNew && vEBNew != vEBOld)
        {
            const double scale = (limited - vEBOld) / (vEBNew - vEBOld);
            dB *= scale;
            dE *= scale;
        }
        vB += dB;
        vE += dE;
        // The error left after a step d is about d^2 / (2 V_T): stop at d < 2e-6 V.
        if (std::abs(dB) < 2e-6 && std::abs(dE) < 2e-6)
            break;
    }
    q = q8(vE - vB, vE);
    if (h > 0.0)
    {
        s.slopeB = (vB - s.vB) / h;
        s.slopeE = (vE - s.vE) / h;
    }
    s.vC10 = (p + k * (sawNew - vB)) / (1.0 + k);
    s.vB = vB;
    s.vE = vE;
    s.iE = q.iE;
    s.saw = sawNew;
    s.sqr = VREF + R36 * q.iC;
}

void Oscillator::process(double frequency) noexcept
{
    const double increment = frequency * dt;
    double next = phase + increment;

    double sawStep = 0.0, sqrStep = 0.0, d = 0.0;
    bool reset = false;
    if (next >= 1.0)
    {
        reset = true;
        const double tReset = (1.0 - phase) / increment; // fraction of the step before the reset
        next -= 1.0;
        d = 1.0 - tReset; // time from the reset to the new sample, in samples

        if (tReset > 0.0)
            shaperStep(shaper, sawBottom, tReset * dt);
        const double sqrMinus = shaper.sqr;

        // Instantaneous reset of the saw: the base node and the emitter current jump.
        shaper.vB = solveBaseNode(shaper, sawTop);
        shaper.slopeB = shaper.slopeE = 0.0;
        shaper.saw = sawTop;
        shaper.iE = q8(shaper.vE - shaper.vB, shaper.vE).iE;
        shaper.sqr = VREF + R36 * q8(shaper.vE - shaper.vB, shaper.vE).iC;
        const double sqrPlus = shaper.sqr;
        sawStep = sawSpan;
        sqrStep = sqrPlus - sqrMinus;

        if (d > 0.0)
            shaperStep(shaper, sawTop - sawSpan * next, d * dt);
    }
    else
    {
        shaperStep(shaper, sawTop - sawSpan * next, dt);
    }
    phase = next;

    double sawNow = sawTop - sawSpan * phase;
    double sqrNow = shaper.sqr;
    if (reset)
    {
        // 2-point polyBLEP: residual h d^2 / 2 before and -h (1 - d)^2 / 2 after the step.
        pendingSaw += sawStep * 0.5 * d * d;
        pendingSqr += sqrStep * 0.5 * d * d;
        sawNow -= sawStep * 0.5 * (1.0 - d) * (1.0 - d);
        sqrNow -= sqrStep * 0.5 * (1.0 - d) * (1.0 - d);
    }
    sawOut = pendingSaw;
    sqrOut = pendingSqr;
    pendingSaw = sawNow;
    pendingSqr = sqrNow;
}

} // namespace vbx3::dsp
