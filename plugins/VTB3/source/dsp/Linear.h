#pragma once

// Small dense linear solves for the Newton iterations of the Voice's control-rate networks.

#include <cmath>
#include <cstddef>
#include <utility>

namespace vtb3::dsp
{

/** Solves a x = b in place (b becomes x) by Gaussian elimination with partial pivoting.
    Returns false for a singular matrix (b is then unchanged in meaning). */
template <std::size_t N>
bool solveLinear(double (&a)[N][N], double (&b)[N]) noexcept
{
    for (std::size_t col = 0; col < N; ++col)
    {
        std::size_t pivot = col;
        double best = std::abs(a[col][col]);
        for (std::size_t r = col + 1; r < N; ++r)
        {
            const double v = std::abs(a[r][col]);
            if (v > best)
            {
                best = v;
                pivot = r;
            }
        }
        if (best == 0.0)
            return false;
        if (pivot != col)
        {
            for (std::size_t c = col; c < N; ++c)
                std::swap(a[col][c], a[pivot][c]);
            std::swap(b[col], b[pivot]);
        }
        const double inv = 1.0 / a[col][col];
        for (std::size_t r = col + 1; r < N; ++r)
        {
            const double m = a[r][col] * inv;
            if (m == 0.0)
                continue;
            for (std::size_t c = col + 1; c < N; ++c)
                a[r][c] -= m * a[col][c];
            b[r] -= m * b[col];
        }
    }
    for (std::size_t r = N; r-- > 0;)
    {
        double s = b[r];
        for (std::size_t c = r + 1; c < N; ++c)
            s -= a[r][c] * b[c];
        b[r] = s / a[r][r];
    }
    return true;
}

/** Solves a x = b for K right-hand sides at once (columns of b), with partial pivoting. */
template <std::size_t N, std::size_t K>
bool solveLinearMulti(double (&a)[N][N], double (&b)[N][K]) noexcept
{
    for (std::size_t col = 0; col < N; ++col)
    {
        std::size_t pivot = col;
        double best = std::abs(a[col][col]);
        for (std::size_t r = col + 1; r < N; ++r)
        {
            const double v = std::abs(a[r][col]);
            if (v > best)
            {
                best = v;
                pivot = r;
            }
        }
        if (best == 0.0)
            return false;
        if (pivot != col)
        {
            for (std::size_t c = col; c < N; ++c)
                std::swap(a[col][c], a[pivot][c]);
            for (std::size_t k = 0; k < K; ++k)
                std::swap(b[col][k], b[pivot][k]);
        }
        const double inv = 1.0 / a[col][col];
        for (std::size_t r = col + 1; r < N; ++r)
        {
            const double m = a[r][col] * inv;
            if (m == 0.0)
                continue;
            for (std::size_t c = col + 1; c < N; ++c)
                a[r][c] -= m * a[col][c];
            for (std::size_t k = 0; k < K; ++k)
                b[r][k] -= m * b[col][k];
        }
    }
    for (std::size_t r = N; r-- > 0;)
    {
        for (std::size_t k = 0; k < K; ++k)
        {
            double s = b[r][k];
            for (std::size_t c = r + 1; c < N; ++c)
                s -= a[r][c] * b[c][k];
            b[r][k] = s / a[r][r];
        }
    }
    return true;
}

/** SPICE-style limiting of a Newton update of a forward junction voltage (pnjlim). */
inline double limitJunctionVoltage(double vNew, double vOld, double nvt) noexcept
{
    const double vCrit = nvt * 27.0; // about 0.70 V for a BJT
    if (vNew > vCrit && std::abs(vNew - vOld) > 2.0 * nvt)
    {
        if (vOld > 0.0)
        {
            const double arg = 1.0 + (vNew - vOld) / nvt;
            return arg > 0.0 ? vOld + nvt * std::log(arg) : vCrit;
        }
        return nvt * std::log(vNew / nvt);
    }
    return vNew;
}

/** Scale factor (0..1] for a Newton step so that a junction voltage going from vOld by dv obeys
    limitJunctionVoltage. */
inline double junctionStepScale(double vOld, double dv, double nvt) noexcept
{
    if (dv == 0.0)
        return 1.0;
    const double limited = limitJunctionVoltage(vOld + dv, vOld, nvt);
    const double s = (limited - vOld) / dv;
    return s > 0.0 && s < 1.0 ? s : 1.0;
}

} // namespace vtb3::dsp
