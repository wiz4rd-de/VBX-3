#include "Oscillator.h"

#include "Circuit.h"

#include <algorithm>
#include <cmath>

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

// ---- The turn-on edge of Q8 (D-ALIAS-2) -------------------------------------------------------------
//
// Before saturation I_C = I_F and I_B = I_F / beta, and the base node gives
//
//     V_T (ln I_F - ln I_S) + (R_p / beta) I_F = D,   D = V_E - R_p (SAW / R35 + (SAW - V_C10) / R34)
//
// with R_p = R35 || R34. The base drive D is a combination of SAW and the capacitor states and is
// taken as linear in time inside one step, so a piece only stores ln I_F at its ends. Q8 saturates
// where I_F reaches I_Csat = (V_E - V_CEsat - VREF) / R36.

constexpr double baseParallel = R35 * R34 / (R35 + R34);
constexpr double baseLoading = baseParallel / BETA_PNP; // base voltage rise per ampere of I_F
const double lnIS = std::log(IS_BJT);

/** SQR - VREF below which SQR counts as flat (-130 dB of the SQR swing), as ln I_F. */
const double lnEdgeThreshold = std::log(1e-6 / R36);

/** Left-hand side of the base node equation: the base drive that gives I_F = exp(lnI). */
inline double edgeDrive(double lnI, double iF) noexcept
{
    return VT * (lnI - lnIS) + baseLoading * iF;
}

// 5-point Gauss-Legendre on [0, 1].
constexpr int numNodes = 5;
constexpr double node[numNodes] { 0.046910077030668, 0.230765344947158, 0.5, 0.769234655052842, 0.953089922969332 };
constexpr double weight[numNodes] { 0.118463442528095, 0.239314335249683, 0.284444444444444, 0.239314335249683,
                                    0.118463442528095 };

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
    shaper.saturated = q8(shaper.vE - solveBaseNode(shaper, sawTop), shaper.vE).saturated;
    pendingSaw = sawTop;
    pendingSqr = shaper.sqr;
    sawOut = pendingSaw;
    sqrOut = pendingSqr;
    naiveSawPending = naiveSawOut = sawTop;
    naiveSqrPending = naiveSqrOut = shaper.sqr;
    intervals[0] = {};
    intervals[1] = {};
    newest = 0;
    resetNear = edgeNear = false;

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
    s.saturated = q.saturated;
}

void Oscillator::recordedStep(double sawNew, double s0, double s1) noexcept
{
    auto lnForwardCurrent = [](const ShaperState& st) { return lnIS + (st.vE - st.vB) * (1.0 / VT); };
    auto saturationCurrent = [](const ShaperState& st) {
        return std::max((st.vE - vceSat - VREF) * (1.0 / R36), 1e-30);
    };

    const ShaperState before = shaper;
    const double h = (s1 - s0) * dt;
    shaperStep(shaper, sawNew, h);

    Interval& interval = intervals[newest];
    Piece& piece = interval.piece[interval.numPieces++];
    piece.s0 = s0;
    piece.s1 = s1;
    piece.saw0 = before.saw;
    piece.saw1 = sawNew;
    piece.lnI0 = lnForwardCurrent(before);
    piece.lnI1 = lnForwardCurrent(shaper);
    piece.limit0 = saturationCurrent(before);
    piece.limit1 = saturationCurrent(shaper);
    piece.saturated = before.saturated;

    if (shaper.saturated == before.saturated)
    {
        if (!piece.saturated && std::max(piece.lnI0, piece.lnI1) > lnEdgeThreshold)
            interval.edge = true;
        return;
    }

    // The saturation corner lies inside the step. Redo it as a step to the corner and a step from
    // it. The corner is where the base drive meets the drive that gives I_Csat; both move linearly
    // in time inside the step (I_Csat follows V_E). Twice, because the position of the corner
    // depends on the states at the end of the step. A redone step can also end on the side it
    // started on: then the corner was not reached yet, and that step stands.
    interval.edge = true;
    auto driveAboveCorner = [&](const ShaperState& st) { // above 0: saturated
        const double limit = saturationCurrent(st);
        const double drive = st.vE - baseParallel * (st.saw / R35 + (st.saw - st.vC10) / R34);
        return drive - edgeDrive(std::log(limit), limit);
    };
    const double gapBefore = driveAboveCorner(before);
    double u = 0.5; // position of the corner as a fraction of the step
    for (int pass = 0; pass < 2 && shaper.saturated != before.saturated; ++pass)
    {
        const double gapSpan = driveAboveCorner(shaper) - gapBefore;
        u = gapSpan != 0.0 ? std::clamp(-gapBefore / gapSpan, 0.0, 1.0) : 0.5;
        shaper = before;
        if (u > 0.0)
            shaperStep(shaper, before.saw + (sawNew - before.saw) * u, h * u);
        if (u < 1.0)
            shaperStep(shaper, sawNew, h * (1.0 - u));
    }
    piece.lnI1 = lnForwardCurrent(shaper);
    piece.limit1 = saturationCurrent(shaper);

    if (shaper.saturated == before.saturated)
        return; // one piece of the side it started on

    Piece first = piece, second = piece;
    const double limitCorner = piece.limit0 + (piece.limit1 - piece.limit0) * u;
    first.s1 = second.s0 = s0 + (s1 - s0) * u;
    first.saw1 = second.saw0 = before.saw + (sawNew - before.saw) * u;
    first.limit1 = second.limit0 = limitCorner;
    first.lnI1 = second.lnI0 = std::log(limitCorner);
    second.saturated = !before.saturated;
    --interval.numPieces;
    if (first.s1 > first.s0)
        interval.piece[interval.numPieces++] = first;
    if (second.s1 > second.s0)
        interval.piece[interval.numPieces++] = second;
}

double Oscillator::bandLimitedTanh(double cSaw, double cSqr, double c0) const noexcept
{
    double sum = 0.0;
    for (int side = 0; side < 2; ++side)
    {
        // side 0: the interval that ends at the output instant (kernel s); side 1: the one that
        // starts there (kernel 1 - s).
        const Interval& interval = intervals[side == 0 ? newest ^ 1 : newest];
        for (int i = 0; i < interval.numPieces; ++i)
        {
            const Piece& p = interval.piece[i];
            const double length = p.s1 - p.s0;

            // On the edge I_F is an exponential in time and Gauss-Legendre in time would need many
            // nodes. ln I_F is smooth there: integrate over ln I_F, with time from the base drive.
            double drive0 = 0.0, driveSpan = 0.0;
            if (!p.saturated && std::max(p.lnI0, p.lnI1) > lnEdgeThreshold)
            {
                drive0 = edgeDrive(p.lnI0, std::exp(p.lnI0));
                driveSpan = edgeDrive(p.lnI1, std::exp(p.lnI1)) - drive0;
            }

            for (int k = 0; k < numNodes; ++k)
            {
                double u = node[k], iC = 0.0, jacobian = 1.0;
                if (p.saturated)
                {
                    iC = p.limit0 + (p.limit1 - p.limit0) * u;
                }
                else if (driveSpan != 0.0)
                {
                    const double lnI = p.lnI0 + (p.lnI1 - p.lnI0) * u;
                    iC = std::exp(lnI);
                    u = (edgeDrive(lnI, iC) - drive0) / driveSpan;
                    jacobian = (VT + baseLoading * iC) * (p.lnI1 - p.lnI0) / driveSpan;
                }
                else
                {
                    iC = std::exp(std::min(p.lnI0 + (p.lnI1 - p.lnI0) * u, 0.0));
                }
                const double s = p.s0 + length * u;
                const double sawValue = p.saw0 + (p.saw1 - p.saw0) * u;
                const double sqrValue = VREF + R36 * iC;
                const double kernel = side == 0 ? s : 1.0 - s;
                sum += weight[k] * length * jacobian * kernel * fastTanh(cSaw * sawValue + cSqr * sqrValue + c0);
            }
        }
    }
    return sum;
}

void Oscillator::process(double frequency) noexcept
{
    newest ^= 1;
    Interval& interval = intervals[newest];
    interval.numPieces = 0;
    interval.reset = false;
    interval.edge = false;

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

        interval.reset = true;
        if (tReset > 0.0)
            recordedStep(sawBottom, 0.0, tReset);
        const double sqrMinus = shaper.sqr;

        // Instantaneous reset of the saw: the base node and the emitter current jump.
        shaper.vB = solveBaseNode(shaper, sawTop);
        shaper.slopeB = shaper.slopeE = 0.0;
        shaper.saw = sawTop;
        const auto afterReset = q8(shaper.vE - shaper.vB, shaper.vE);
        shaper.iE = afterReset.iE;
        shaper.sqr = VREF + R36 * afterReset.iC;
        shaper.saturated = afterReset.saturated;
        const double sqrPlus = shaper.sqr;
        sawStep = sawSpan;
        sqrStep = sqrPlus - sqrMinus;

        if (d > 0.0)
            recordedStep(sawTop - sawSpan * next, tReset, 1.0);
    }
    else
    {
        recordedStep(sawTop - sawSpan * next, 0.0, 1.0);
    }
    phase = next;
    resetNear = interval.reset || intervals[newest ^ 1].reset;
    edgeNear = interval.edge || intervals[newest ^ 1].edge;

    double sawNow = sawTop - sawSpan * phase;
    double sqrNow = shaper.sqr;
    naiveSawOut = naiveSawPending;
    naiveSqrOut = naiveSqrPending;
    naiveSawPending = sawNow;
    naiveSqrPending = sqrNow;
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
