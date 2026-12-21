#pragma once

// Component values, device models and small numerical helpers of the Voice circuit model
// (spec Appendix A). Plain C++, header-only. All values in SI units (V, A, ohm, F, s).

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vbx3::dsp
{

// ---- A.1 Constants and device models ---------------------------------------------------------------

inline constexpr double VT = 0.02585;                        ///< thermal voltage at 300 K
inline constexpr double VREF = 16.0 / 3.0;                   ///< 5.333 V reference rail
inline constexpr double V12 = VREF * (1.0 + 2.2e3 / 1.8e3);  ///< "12 V" rail, 11.85 V
inline constexpr double VQ9 = VREF / 2.0 + 0.60;             ///< cutoff converter bias, 3.27 V

inline constexpr double IS_BJT = 2.2e-14;  ///< small-signal BJT saturation current
inline constexpr double BETA_NPN = 300.0;
inline constexpr double BETA_PNP = 200.0;
inline constexpr double BETA_R = 1.0;      ///< reverse beta of the switching transistors (A.9)
inline constexpr double IS_DIODE = 2.5e-9; ///< signal diode saturation current
inline constexpr double N_DIODE = 1.9;     ///< signal diode emission coefficient
inline constexpr double NVT_DIODE = N_DIODE * VT;
inline constexpr double R_SWITCH = 300.0;  ///< 4066 on-resistance

// ---- A.2 Potentiometer laws -------------------------------------------------------------------------

/** B (linear) taper. */
constexpr double taperB(double theta) noexcept { return theta; }

/** A (audio) taper: 15 % at centre. */
constexpr double taperA(double theta) noexcept
{
    return theta <= 0.5 ? 0.30 * theta : 0.15 + 1.70 * (theta - 0.5);
}

// ---- Numerical helpers ------------------------------------------------------------------------------

/** exp(x) continued linearly above `limit` so Newton iterations never overflow. Exact below the
    limit, which is far above any junction voltage the circuit reaches (x = V / V_T). */
inline double safeExp(double x) noexcept
{
    constexpr double limit = 60.0;
    if (x <= limit)
        return std::exp(x);
    const double e = std::exp(limit);
    return e * (1.0 + (x - limit));
}

/** Derivative of safeExp. */
inline double safeExpDerivative(double x) noexcept
{
    constexpr double limit = 60.0;
    return x <= limit ? std::exp(x) : std::exp(limit);
}

/** tanh via one exp; exact to a few ulp of 1 (absolute), which is all the differential pairs need. */
inline double fastTanh(double x) noexcept
{
    const double ax = std::abs(x);
    if (ax > 19.0)
        return x > 0.0 ? 1.0 : -1.0;
    const double e = std::exp(2.0 * ax);
    const double t = 1.0 - 2.0 / (e + 1.0);
    return x < 0.0 ? -t : t;
}

/** Diode (or junction) current and conductance for voltage v: I = Is (exp(v / nVt) - 1). */
struct JunctionCurrent
{
    double i = 0.0;
    double g = 0.0; ///< dI/dv
};

inline JunctionCurrent junction(double v, double is, double nvt) noexcept
{
    const double x = v / nvt;
    if (x < -40.0)
        return { -is, 0.0 }; // exp(x) < 4e-18: -Is to double precision
    const double e = safeExp(x);
    return { is * (e - 1.0), is * safeExpDerivative(x) / nvt };
}

/** Diode forward voltage at current i: V_D(i) = n V_T ln(1 + i / I_S) (signal diode of A.1). */
inline double diodeVoltage(double i) noexcept { return NVT_DIODE * std::log1p(std::max(i, -0.999999 * IS_DIODE) / IS_DIODE); }

/** dV_D/di. */
inline double diodeResistance(double i) noexcept { return NVT_DIODE / (IS_DIODE + std::max(i, -0.999999 * IS_DIODE)); }

/** Base-emitter voltage of a small-signal BJT at emitter current i: V_T ln(1 + i / I_S). */
inline double bjtJunctionVoltage(double i) noexcept { return VT * std::log1p(std::max(i, -0.999999 * IS_BJT) / IS_BJT); }

inline double bjtJunctionResistance(double i) noexcept { return VT / (IS_BJT + std::max(i, -0.999999 * IS_BJT)); }

/** Result of D_ser: current and its derivative with respect to the applied voltage. */
struct SeriesDiode
{
    double i = 0.0;
    double g = 0.0; ///< di/dv
};

/** D_ser(v, R) of A.8: the current i >= 0 through a signal diode in series with R at total voltage v,
    i = I_S (exp((v - i R) / (n V_T)) - 1); 0 for v <= 0. Solved through the Lambert W function,
    which gives full double precision in a few iterations at any v. */
inline SeriesDiode seriesDiode(double v, double r) noexcept
{
    if (v <= 0.0)
        return {};
    const double a = NVT_DIODE;
    // u = i + Is solves (u R / a) exp(u R / a) = (Is R / a) exp((v + Is R) / a): u = (a / R) W(z).
    const double logZ = std::log(IS_DIODE * r / a) + (v + IS_DIODE * r) / a;
    double w;
    if (logZ > 1.0)
    {
        w = logZ - std::log(logZ); // asymptotic start
    }
    else
    {
        const double z = std::exp(logZ);
        w = z < 0.3 ? z * (1.0 - z) : 0.5;
    }
    // Newton on f(w) = w + ln w - logZ (monotone, concave): converges from either side.
    for (int k = 0; k < 12; ++k)
    {
        const double f = w + std::log(w) - logZ;
        const double step = f / (1.0 + 1.0 / w);
        double next = w - step;
        if (next <= 0.0)
            next = 0.1 * w;
        const bool done = std::abs(next - w) <= 1e-15 * w;
        w = next;
        if (done)
            break;
    }
    double i = (a / r) * w - IS_DIODE;
    if (i < 0.0)
        i = 0.0;
    const double g = 1.0 / (r + a / (IS_DIODE + i));
    return { i, g };
}

/** Ebers-Moll transport model of a switching transistor (A.9). Voltages are the forward and reverse
    junction voltages (V_BE, V_BC for NPN; V_EB, V_CB for PNP). Currents are magnitudes in the
    forward-active direction: collector current into the collector (NPN) / out of it (PNP). */
struct EbersMoll
{
    double ic = 0.0, ib = 0.0, ie = 0.0;
    double dicDvf = 0.0, dicDvr = 0.0;
    double dibDvf = 0.0, dibDvr = 0.0;
    double dieDvf = 0.0, dieDvr = 0.0;
};

inline EbersMoll ebersMoll(double vf, double vr, double betaF) noexcept
{
    const auto f = junction(vf, IS_BJT, VT);
    const auto r = junction(vr, IS_BJT, VT);
    EbersMoll m;
    m.ic = f.i - r.i * (1.0 + 1.0 / BETA_R);
    m.ib = f.i / betaF + r.i / BETA_R;
    m.ie = m.ic + m.ib;
    m.dicDvf = f.g;
    m.dicDvr = -r.g * (1.0 + 1.0 / BETA_R);
    m.dibDvf = f.g / betaF;
    m.dibDvr = r.g / BETA_R;
    m.dieDvf = m.dicDvf + m.dibDvf;
    m.dieDvr = m.dicDvr + m.dibDvr;
    return m;
}

/** One-pole high-pass HP_f(u) of spec A (dz/dt = 2 pi f (u - z), output u - z), discretised with the
    trapezoidal rule in topology-preserving form. Output is affine in the new input:
    out = (u - s) / (1 + g). */
struct HighPass
{
    double g = 0.0;   ///< tan(pi f / fs) (bilinear with prewarping at the corner)
    double s = 0.0;   ///< integrator state (the low-pass part)
    double inv = 1.0; ///< 1 / (1 + g)

    void setup(double cornerHz, double sampleRate) noexcept
    {
        g = std::tan(std::numbers::pi * cornerHz / sampleRate);
        inv = 1.0 / (1.0 + g);
    }

    /** State such that the output is 0 for a constant input u (A.13). */
    void restAt(double u) noexcept { s = u; }

    /** Output for input u without changing the state. */
    double peek(double u) const noexcept { return (u - s) * inv; }

    double process(double u) noexcept
    {
        const double hp = (u - s) * inv;
        const double lp = u - hp;
        s = lp + g * hp; // s_new = lp + v with v = g hp
        if (std::abs(s) < 1e-200)
            s = 0.0; // a state decaying to 0 never becomes denormal (N-10)
        return hp;
    }

    /** Advances the state after the output for input u has been used (out = peek(u)). */
    void commit(double u) noexcept { (void) process(u); }
};

/** One-pole smoother (R-PAR-1): exact discretisation of a 5 ms time constant. */
struct OnePole
{
    double coefficient = 0.0;
    double value = 0.0;
    double target = 0.0;

    void setup(double timeConstant, double sampleRate) noexcept
    {
        coefficient = 1.0 - std::exp(-1.0 / (timeConstant * sampleRate));
    }

    void snap(double v) noexcept { value = target = v; }

    double next() noexcept
    {
        const double d = target - value;
        value = std::abs(d) < 1e-12 ? target : value + d * coefficient; // settles exactly (no denormals)
        return value;
    }
};

} // namespace vbx3::dsp
