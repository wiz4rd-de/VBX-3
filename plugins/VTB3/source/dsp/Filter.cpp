#include "Filter.h"

#include <cmath>

namespace vtb3::dsp
{

namespace
{
// A.6 component values
constexpr double C18 = 0.018e-6;
constexpr double C19 = 0.033e-6;
constexpr double C24 = 0.033e-6;
constexpr double C26 = 0.033e-6;
constexpr double capacitance[4] { C18, C19, C24, C26 };
constexpr double collectorSwing = 5.94; // 22 k x 0.27 mA
constexpr double collectorFloor = 3.1;
constexpr double followerDrop = 0.6;
constexpr double feedbackGain = 0.180;
constexpr double twoVt = 2.0 * VT;

inline double fastTanh(double x) noexcept
{
    // tanh via one exp; exact to a few ulp of 1 (absolute), which is all the ladder needs.
    const double ax = std::abs(x);
    if (ax > 19.0)
        return x > 0.0 ? 1.0 : -1.0;
    const double e = std::exp(2.0 * ax);
    const double t = 1.0 - 2.0 / (e + 1.0);
    return x < 0.0 ? -t : t;
}
} // namespace

void LadderFilter::prepare(double internalSampleRate) noexcept
{
    h = 1.0 / internalSampleRate;
    hp88.setup(88.0, internalSampleRate);
    hp3.setup(3.2, internalSampleRate);
    hp15.setup(1.5, internalSampleRate);
    hp13.setup(13.0, internalSampleRate);
    reset();
}

void LadderFilter::reset() noexcept
{
    for (auto& v : y)
        v = 0.0;
    for (auto& v : yPrev)
        v = 0.0;
    for (auto& v : tOld)
        v = 0.0;
    for (auto& v : alphaOld)
        v = 0.0;
    hp88.restAt(0.0);
    hp3.restAt(V12 - collectorSwing - followerDrop); // tanh(0) = 0
    hp15.restAt(0.0);
    hp13.restAt(0.0);
}

LadderFilter::Output LadderFilter::process(double vin, double iF, double rho, double gRes, bool replaceVcfout,
                                           double vcfoutHook) noexcept
{
    double c[4], b[4], alpha[4];
    for (int i = 0; i < 4; ++i)
    {
        alpha[i] = iF / (4.0 * VT * capacitance[i]);
        c[i] = 0.5 * h * alpha[i];
        b[i] = y[i] + 0.5 * h * alphaOld[i] * (tOld[i] - tOld[i + 1]);
    }

    const double loopScale = gRes * feedbackGain;
    // d v_fb / d vcol through the affine high-passes (zero with Hook H3: the loop is open).
    const double feedbackSlope = replaceVcfout ? 0.0 : loopScale * hp13.inv * hp15.inv * rho * hp3.inv;

    // Newton start: linear extrapolation of the last two samples.
    double y1 = 2.0 * y[0] - yPrev[0], y2 = 2.0 * y[1] - yPrev[1], y3 = 2.0 * y[2] - yPrev[2],
           y4 = 2.0 * y[3] - yPrev[3];

    // Values at the last evaluation point, and their slopes, for the first-order update at the end.
    double t[5] {}, sech2[5] {};
    double vcol = 0.0, dVcol = 0.0, dxdy4 = 0.0;
    double d1 = 0.0, d2 = 0.0, d3 = 0.0, d4 = 0.0;

    int it = 0;
    for (; it < 16; ++it)
    {
        // Output pair and feedback path as functions of y4.
        const double th = fastTanh(hp88.peek(-y4));
        vcol = V12 - collectorSwing * (1.0 + th);
        dVcol = collectorSwing * (1.0 - th * th) * hp88.inv;
        if (vcol < collectorFloor)
        {
            vcol = collectorFloor;
            dVcol = 0.0;
        }
        const double vcfout = replaceVcfout ? vcfoutHook : hp3.peek(vcol - followerDrop);
        const double vfb = loopScale * hp13.peek(hp15.peek(rho * vcfout));
        const double x = (vin - vfb) / twoVt;
        dxdy4 = -feedbackSlope * dVcol / twoVt;

        t[0] = fastTanh(x);
        t[1] = fastTanh(y1 - y2);
        t[2] = fastTanh(y2 - y3);
        t[3] = fastTanh(y3 - y4);
        t[4] = fastTanh(y4);
        for (int i = 0; i < 5; ++i)
            sech2[i] = 1.0 - t[i] * t[i];

        const double r1 = y1 - b[0] - c[0] * (t[0] - t[1]);
        const double r2 = y2 - b[1] - c[1] * (t[1] - t[2]);
        const double r3 = y3 - b[2] - c[2] * (t[2] - t[3]);
        const double r4 = y4 - b[3] - c[3] * (t[3] - t[4]);

        // Jacobian: tridiagonal plus J14 (the loop through x).
        const double j11 = 1.0 + c[0] * sech2[1], j12 = -c[0] * sech2[1], j14 = -c[0] * sech2[0] * dxdy4;
        const double j21 = -c[1] * sech2[1], j22 = 1.0 + c[1] * (sech2[1] + sech2[2]), j23 = -c[1] * sech2[2];
        const double j32 = -c[2] * sech2[2], j33 = 1.0 + c[2] * (sech2[2] + sech2[3]), j34 = -c[2] * sech2[3];
        const double j43 = -c[3] * sech2[3], j44 = 1.0 + c[3] * (sech2[3] + sech2[4]);

        // Forward elimination (no pivoting needed: diagonally dominant).
        const double m2 = j21 / j11;
        const double a22 = j22 - m2 * j12;
        const double a24 = -m2 * j14;
        const double q2 = -r2 + m2 * r1;
        const double m3 = j32 / a22;
        const double a33 = j33 - m3 * j23;
        const double a34 = j34 - m3 * a24;
        const double q3 = -r3 - m3 * q2;
        const double m4 = j43 / a33;
        const double a44 = j44 - m4 * a34;
        const double q4 = -r4 - m4 * q3;

        d4 = q4 / a44;
        d3 = (q3 - a34 * d4) / a33;
        d2 = (q2 - j23 * d3 - a24 * d4) / a22;
        d1 = (-r1 - j12 * d2 - j14 * d4) / j11;

        y1 += d1;
        y2 += d2;
        y3 += d3;
        y4 += d4;
        // The error left after a step of size d is about d^2 (tanh curvature): stop at d < 3e-5.
        if (std::abs(d1) + std::abs(d2) + std::abs(d3) + std::abs(d4) < 3e-5)
            break;
    }
    iterations = it + 1;

    // First-order update of the evaluated values to the final point (error of order d^2).
    vcol += dVcol * d4;
    t[0] += sech2[0] * dxdy4 * d4;
    t[1] += sech2[1] * (d1 - d2);
    t[2] += sech2[2] * (d2 - d3);
    t[3] += sech2[3] * (d3 - d4);
    t[4] += sech2[4] * d4;

    const double vcfout = replaceVcfout ? vcfoutHook : hp3.peek(vcol - followerDrop);
    const double resw = rho * vcfout;

    for (int i = 0; i < 4; ++i)
    {
        yPrev[i] = y[i];
        alphaOld[i] = alpha[i];
    }
    y[0] = y1;
    y[1] = y2;
    y[2] = y3;
    y[3] = y4;
    for (int i = 0; i < 5; ++i)
        tOld[i] = t[i];

    hp88.commit(-y4);
    hp3.commit(vcol - followerDrop);
    hp13.commit(hp15.process(resw));

    Output out;
    out.ladder = twoVt * y4;
    out.vcfout = vcfout;
    out.resw = resw;
    return out;
}

} // namespace vtb3::dsp
