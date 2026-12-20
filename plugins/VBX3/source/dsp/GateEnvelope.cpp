#include "GateEnvelope.h"

#include "Circuit.h"
#include "Linear.h"

#include <algorithm>
#include <cmath>

namespace vbx3::dsp
{

namespace
{
// A.9 component values
constexpr double R142 = 10e3, R143 = 10e3, C72 = 10e-6, R147 = 22.0, R145 = 10e3;
constexpr double C54 = 0.047e-6, R148 = 10e3, R149 = 10e3, R150 = 22.0, R151 = 22e3;
constexpr double R152 = 100.0, C62 = 1e-6, R138 = 68e3, R117 = 22e3;
constexpr double R134 = 22e3, C41 = 0.1e-6, R130 = 100.0, R132 = 100.0, C42 = 1e-6, R123 = 1.5e6;
constexpr double R133 = 2.2e3, R131 = 220e3;
constexpr double vGnOn = 0.1;   // Q37 ideal switch (A.1)
constexpr double envOffset = 1.17;
constexpr double theta = 0.5;   // trapezoidal rule

// Newton stops once an update is below this (volts): the error left after a step of size d is
// about d^2 / (2 V_T), far below 1e-9 V here.
constexpr double newtonTolerance = 2e-6;
constexpr int maxNewton = 80;

inline double rate(double now, double oldPart, double k, double fallback) noexcept
{
    return k > 0.0 ? (now - oldPart) / k : fallback; // right-hand side from the trapezoidal update
}
} // namespace

VegCurrent vegCurrent(double v, double hint) noexcept
{
    if (v <= 0.0)
        return {};
    constexpr double r = R133 + R131;
    const double sMax = std::log(v / r); // f(sMax) > 0: the root lies below
    double s = hint > 0.0 ? std::min(std::log(hint), sMax) : sMax;
    double i = std::exp(s);
    for (int k = 0; k < 100; ++k)
    {
        i = std::exp(s);
        const double f = i * r + NVT_DIODE * std::log1p(i / IS_DIODE) + VT * std::log1p(i / IS_BJT) - v;
        const double df = i * r + NVT_DIODE * i / (IS_DIODE + i) + VT * i / (IS_BJT + i);
        double next = s - f / df;
        if (next > sMax)
            next = sMax;
        const double step = next - s;
        s = next;
        if (std::abs(step) < 1e-13)
            break;
    }
    i = std::exp(s);
    return { i, 1.0 / (r + NVT_DIODE / (IS_DIODE + i) + VT / (IS_BJT + i)) };
}

void GateEnvelope::prepare(double hostSampleRate) noexcept
{
    dt = 1.0 / hostSampleRate;
    reset();
}

void GateEnvelope::reset() noexcept
{
    st = {};
    st.vC72 = 0.0;
    st.vC54 = 0.0;
    st.ce = 0.75;
    st.vB32 = 0.0;
    st.vCV42 = V12;
    st.vE36 = V12;
    st.gate = 0.0;
    st.vGN = V12;
    st.vB38 = V12;
    st.vE38 = V12;
    st.trig = 0.0;
    st.iDis = 1e-8;
    st.vMdl = 0.56;
    st.vE32 = 0.0;
    st.vC32 = V12;
    st.iVeg = 0.0;

    // Make the algebraic nodes consistent with the states (no time step).
    const State old = st;
    const double savedDt = dt;
    dt = 0.0;
    solveFrontEnd(old, false, st.ce, st.vB32, st.vCV42);
    solveMeg(old, 1e6 * taperA(0.5), false);
    solveVegReset(old, false);
    dt = savedDt;
    st.f72 = st.f54 = st.fCE = st.fB32 = st.fCV42 = 0.0;
    cePrev = st.ce;
    vB32Prev = st.vB32;
    cv42Prev = st.vCV42;
    prevSolution = st;
    previousGate = false;
}

void GateEnvelope::solveFrontEnd(const State& o, bool cpuGate, double ceP, double vB32P, double cv42P) noexcept
{
    const double k72 = theta * dt / C72;
    const double k54 = theta * dt / C54;
    const double old72 = o.vC72 + (1.0 - theta) * dt / C72 * o.f72;
    const double old54 = o.vC54 + (1.0 - theta) * dt / C54 * o.f54;

    double u[8] = { st.vC72, st.vE36, st.gate, st.vC54, st.vGN, st.vB38, st.vE38, st.trig };
    double vegHint = st.iVeg;
    VegCurrent veg {};
    EbersMoll q36 {}, q38 {};

    double lastGate = u[2];
    for (int it = 0; it < maxNewton; ++it)
    {
        lastGate = u[2];
        const double vB36 = V12 - u[0];
        q36 = ebersMoll(u[1] - vB36, u[2] - vB36, BETA_PNP);
        veg = vegCurrent(u[2] - cv42P, vegHint);
        vegHint = veg.i;
        const double vM = u[4] + u[3];
        q38 = ebersMoll(u[6] - u[5], u[7] - u[5], BETA_PNP);
        const auto d37 = seriesDiode(u[7] - ceP, R152);
        const auto d36 = seriesDiode(u[7] - vB32P, R134);

        double f[8];
        double a[8][8] = {};

        // E0: C72 (trapezoidal)
        f[0] = u[0] - old72 - k72 * (-u[0] / R142 - q36.ib + (vB36 - u[4]) / R143);
        a[0][0] = 1.0 - k72 * (-1.0 / R142 - (q36.dibDvf + q36.dibDvr) - 1.0 / R143);
        a[0][1] = k72 * q36.dibDvf;
        a[0][2] = k72 * q36.dibDvr;
        a[0][4] = k72 / R143;

        // E1: Q36 emitter
        f[1] = u[1] - V12 + R147 * q36.ie;
        a[1][0] = R147 * (q36.dieDvf + q36.dieDvr);
        a[1][1] = 1.0 + R147 * q36.dieDvf;
        a[1][2] = R147 * q36.dieDvr;

        // E2: GATE = R145 (I_C36 - I_VEG)
        f[2] = u[2] - R145 * (q36.ic - veg.i);
        a[2][0] = -R145 * (q36.dicDvf + q36.dicDvr);
        a[2][1] = -R145 * q36.dicDvf;
        a[2][2] = 1.0 - R145 * q36.dicDvr + R145 * veg.g;

        // E3: C54 (trapezoidal)
        f[3] = u[3] - old54 - k54 * (u[5] - vM) / R148;
        a[3][3] = 1.0 + k54 / R148;
        a[3][4] = k54 / R148;
        a[3][5] = -k54 / R148;

        // E4: node GN
        if (cpuGate)
        {
            f[4] = u[4] - vGnOn;
            a[4][4] = 1.0;
        }
        else
        {
            f[4] = (vB36 - u[4]) - R143 / R148 * (vM - u[5]);
            a[4][0] = -1.0;
            a[4][4] = -1.0 - R143 / R148;
            a[4][3] = -R143 / R148;
            a[4][5] = R143 / R148;
        }

        // E5: Q38 base node B38 (scaled by R149)
        f[5] = (V12 - u[5]) + R149 * q38.ib - R149 / R148 * (u[5] - vM);
        a[5][5] = -1.0 - R149 * (q38.dibDvf + q38.dibDvr) - R149 / R148;
        a[5][6] = R149 * q38.dibDvf;
        a[5][7] = R149 * q38.dibDvr;
        a[5][4] = R149 / R148;
        a[5][3] = R149 / R148;

        // E6: Q38 emitter
        f[6] = u[6] - V12 + R150 * q38.ie;
        a[6][5] = -R150 * (q38.dieDvf + q38.dieDvr);
        a[6][6] = 1.0 + R150 * q38.dieDvf;
        a[6][7] = R150 * q38.dieDvr;

        // E7: TRIG node (scaled by R151)
        f[7] = R151 * q38.ic - u[7] - R151 * (d37.i + d36.i);
        a[7][5] = -R151 * (q38.dicDvf + q38.dicDvr);
        a[7][6] = R151 * q38.dicDvf;
        a[7][7] = R151 * q38.dicDvr - 1.0 - R151 * (d37.g + d36.g);

        // Bordered block solve: {u0, u1, u2} (Q36) and {u3, u5, u6, u7} (C54, Q38) couple only
        // through u4 (node GN).
        double du[8];
        {
            constexpr int ia[3] = { 0, 1, 2 };
            constexpr int ib[4] = { 3, 5, 6, 7 };
            double aa[3][3], ra[3][2];
            for (int r = 0; r < 3; ++r)
            {
                for (int c = 0; c < 3; ++c)
                    aa[r][c] = a[ia[r]][ia[c]];
                ra[r][0] = -f[ia[r]];
                ra[r][1] = a[ia[r]][4];
            }
            double ab[4][4], rb[4][2];
            for (int r = 0; r < 4; ++r)
            {
                for (int c = 0; c < 4; ++c)
                    ab[r][c] = a[ib[r]][ib[c]];
                rb[r][0] = -f[ib[r]];
                rb[r][1] = a[ib[r]][4];
            }
            if (!solveLinearMulti(aa, ra) || !solveLinearMulti(ab, rb))
                break;
            // x = p - q u4 for each block; row 4 gives u4.
            double coefficient = a[4][4];
            double rhs = -f[4];
            for (int r = 0; r < 3; ++r)
            {
                coefficient -= a[4][ia[r]] * ra[r][1];
                rhs -= a[4][ia[r]] * ra[r][0];
            }
            for (int r = 0; r < 4; ++r)
            {
                coefficient -= a[4][ib[r]] * rb[r][1];
                rhs -= a[4][ib[r]] * rb[r][0];
            }
            du[4] = rhs / coefficient;
            for (int r = 0; r < 3; ++r)
                du[ia[r]] = ra[r][0] - ra[r][1] * du[4];
            for (int r = 0; r < 4; ++r)
                du[ib[r]] = rb[r][0] - rb[r][1] * du[4];
        }

        // Junction limiting (scale the whole step).
        double scale = 1.0;
        scale = std::min(scale, junctionStepScale(u[1] - (V12 - u[0]), du[1] + du[0], VT));
        scale = std::min(scale, junctionStepScale(u[2] - (V12 - u[0]), du[2] + du[0], VT));
        scale = std::min(scale, junctionStepScale(u[6] - u[5], du[6] - du[5], VT));
        scale = std::min(scale, junctionStepScale(u[7] - u[5], du[7] - du[5], VT));

        double change = 0.0;
        for (int i = 0; i < 8; ++i)
        {
            u[i] += scale * du[i];
            change = std::max(change, std::abs(du[i]));
        }
        if (change < newtonTolerance)
            break;
    }

    st.vC72 = u[0];
    st.vE36 = u[1];
    st.gate = u[2];
    st.vC54 = u[3];
    st.vGN = u[4];
    st.vB38 = u[5];
    st.vE38 = u[6];
    st.trig = u[7];
    st.iVeg = std::max(0.0, veg.i + veg.g * (u[2] - lastGate)); // linearised at the last evaluation
    st.f72 = rate(u[0], old72, k72, 0.0);
    st.f54 = rate(u[3], old54, k54, 0.0);
}

void GateEnvelope::solveMeg(const State& o, double decayResistance, bool freeze) noexcept
{
    const double k = theta * dt / C62;
    const double oldCe = o.ce + (1.0 - theta) * dt / C62 * o.fCE;
    const double rSeries = R138 + decayResistance;

    double ce = freeze ? o.ce : st.ce;
    double iDis = st.iDis;
    double vMdl = st.vMdl;
    for (int it = 0; it < maxNewton; ++it)
    {
        const auto d37 = seriesDiode(st.trig - ce, R152);
        const double i26 = iDis + (VREF - vMdl) / R117;
        double f[3];
        double a[3][3] = {};
        if (freeze)
        {
            f[0] = ce - o.ce;
            a[0][0] = 1.0;
        }
        else
        {
            f[0] = ce - oldCe - k * (d37.i - iDis);
            a[0][0] = 1.0 + k * d37.g;
            a[0][1] = k;
        }
        f[1] = ce - iDis * rSeries - 2.0 * diodeVoltage(iDis) - vMdl;
        a[1][0] = 1.0;
        a[1][1] = -rSeries - 2.0 * diodeResistance(iDis);
        a[1][2] = -1.0;
        f[2] = diodeVoltage(i26) - vMdl;
        a[2][1] = diodeResistance(i26);
        a[2][2] = -diodeResistance(i26) / R117 - 1.0;

        double du[3] = { -f[0], -f[1], -f[2] };
        if (!solveLinear(a, du))
            break;
        ce += du[0];
        iDis += du[1];
        vMdl += du[2];
        // Keep the diode currents in their domain.
        iDis = std::max(iDis, -0.5 * IS_DIODE);
        if (std::abs(du[0]) < newtonTolerance && std::abs(du[2]) < newtonTolerance
            && std::abs(du[1]) * diodeResistance(iDis) < newtonTolerance)
            break;
    }
    st.ce = ce;
    st.iDis = iDis;
    st.vMdl = vMdl;
    st.fCE = freeze ? 0.0 : rate(ce, oldCe, k, -iDis);
}

void GateEnvelope::solveVegReset(const State& o, bool freeze) noexcept
{
    const double k41 = theta * dt / C41;
    const double k42 = theta * dt / C42;
    const double oldB32 = o.vB32 + (1.0 - theta) * dt / C41 * o.fB32;
    const double oldCv42 = o.vCV42 + (1.0 - theta) * dt / C42 * o.fCV42;

    double u[4] = { st.vB32, freeze ? o.vCV42 : st.vCV42, st.vE32, st.vC32 };
    double vegHint = st.iVeg;
    VegCurrent veg {};
    EbersMoll q32 {};
    double lastCv42 = u[1];
    for (int it = 0; it < maxNewton; ++it)
    {
        lastCv42 = u[1];
        q32 = ebersMoll(u[0] - u[2], u[0] - u[3], BETA_NPN);
        const auto d36 = seriesDiode(st.trig - u[0], R134);
        veg = vegCurrent(st.gate - u[1], vegHint);
        vegHint = veg.i;

        double f[4];
        double a[4][4] = {};
        f[0] = u[0] - oldB32 - k41 * (d36.i - q32.ib);
        a[0][0] = 1.0 + k41 * (d36.g + q32.dibDvf + q32.dibDvr);
        a[0][2] = -k41 * q32.dibDvf;
        a[0][3] = -k41 * q32.dibDvr;

        if (freeze)
        {
            f[1] = u[1] - o.vCV42;
            a[1][1] = 1.0;
        }
        else
        {
            f[1] = u[1] - oldCv42 - k42 * ((V12 - u[1]) / R123 - q32.ic + veg.i / BETA_PNP);
            a[1][1] = 1.0 + k42 / R123 + k42 * veg.g / BETA_PNP;
            a[1][0] = k42 * (q32.dicDvf + q32.dicDvr);
            a[1][2] = -k42 * q32.dicDvf;
            a[1][3] = -k42 * q32.dicDvr;
        }

        f[2] = u[2] - R130 * q32.ie;
        a[2][0] = -R130 * (q32.dieDvf + q32.dieDvr);
        a[2][2] = 1.0 + R130 * q32.dieDvf;
        a[2][3] = R130 * q32.dieDvr;

        f[3] = u[3] - u[1] + R132 * q32.ic;
        a[3][0] = R132 * (q32.dicDvf + q32.dicDvr);
        a[3][1] = -1.0;
        a[3][2] = -R132 * q32.dicDvf;
        a[3][3] = 1.0 - R132 * q32.dicDvr;

        double du[4] = { -f[0], -f[1], -f[2], -f[3] };
        if (!solveLinear(a, du))
            break;
        double scale = 1.0;
        scale = std::min(scale, junctionStepScale(u[0] - u[2], du[0] - du[2], VT));
        scale = std::min(scale, junctionStepScale(u[0] - u[3], du[0] - du[3], VT));
        double change = 0.0;
        for (int i = 0; i < 4; ++i)
        {
            u[i] += scale * du[i];
            change = std::max(change, std::abs(du[i]));
        }
        if (change < newtonTolerance)
            break;
    }
    st.vB32 = u[0];
    st.vCV42 = u[1];
    st.vE32 = u[2];
    st.vC32 = u[3];
    st.iVeg = std::max(0.0, veg.i - veg.g * (u[1] - lastCv42)); // linearised at the last evaluation
    st.fB32 = rate(u[0], oldB32, k41, 0.0);
    st.fCV42 = freeze ? 0.0 : rate(u[1], oldCv42, k42, 0.0);
}

GateEnvelope::Output GateEnvelope::process(bool cpuGate, double decayResistance, bool freeze) noexcept
{
    const State old = st;

    // Newton starts: linear extrapolation of the last two solutions (same gate state only).
    if (cpuGate == previousGate)
    {
        auto extrapolate = [](double now, double before) { return 2.0 * now - before; };
        st.vC72 = extrapolate(old.vC72, prevSolution.vC72);
        st.vE36 = extrapolate(old.vE36, prevSolution.vE36);
        st.gate = extrapolate(old.gate, prevSolution.gate);
        st.vC54 = extrapolate(old.vC54, prevSolution.vC54);
        st.vGN = extrapolate(old.vGN, prevSolution.vGN);
        st.vB38 = extrapolate(old.vB38, prevSolution.vB38);
        st.vE38 = extrapolate(old.vE38, prevSolution.vE38);
        st.trig = extrapolate(old.trig, prevSolution.trig);
        st.ce = extrapolate(old.ce, prevSolution.ce);
        st.vMdl = extrapolate(old.vMdl, prevSolution.vMdl);
        st.iDis = extrapolate(old.iDis, prevSolution.iDis);
        st.vB32 = extrapolate(old.vB32, prevSolution.vB32);
        st.vCV42 = extrapolate(old.vCV42, prevSolution.vCV42);
        st.vE32 = extrapolate(old.vE32, prevSolution.vE32);
        st.vC32 = extrapolate(old.vC32, prevSolution.vC32);
    }

    // Linear predictors for the couplings into the front end.
    double ceP = 2.0 * old.ce - cePrev;
    double vB32P = 2.0 * old.vB32 - vB32Prev;
    double cv42P = freeze ? old.vCV42 : 2.0 * old.vCV42 - cv42Prev;
    if (freeze)
        ceP = old.ce;

    sweeps = 0;
    for (int sweep = 0; sweep < 8; ++sweep)
    {
        ++sweeps;
        solveFrontEnd(old, cpuGate, ceP, vB32P, cv42P);
        const double i37Used = seriesDiode(st.trig - ceP, R152).i;
        const double i36Used = seriesDiode(st.trig - vB32P, R134).i;
        const double vegUsed = st.iVeg;
        solveMeg(old, decayResistance, freeze);
        solveVegReset(old, freeze);

        const double i37 = seriesDiode(st.trig - st.ce, R152).i;
        const double i36 = seriesDiode(st.trig - st.vB32, R134).i;
        const bool converged = std::abs(i37 - i37Used) < 1e-9 && std::abs(i36 - i36Used) < 1e-10
                               && std::abs(st.iVeg - vegUsed) < 1e-11;
        if (converged)
            break;
        ceP = st.ce;
        vB32P = st.vB32;
        cv42P = st.vCV42;
    }

    cePrev = old.ce;
    vB32Prev = old.vB32;
    cv42Prev = old.vCV42;
    prevSolution = old;
    previousGate = cpuGate;

    Output out;
    out.gate = st.gate;
    out.ce = st.ce;
    out.env = std::max(st.ce - envOffset, 0.0);
    out.iVeg = st.iVeg;
    out.trig = st.trig;
    return out;
}

} // namespace vbx3::dsp
