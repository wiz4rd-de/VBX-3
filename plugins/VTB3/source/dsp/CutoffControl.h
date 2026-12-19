#pragma once

// Cutoff control (A.7) with the accent switch, accent pot, accent sweep network and the VCA accent
// branch (A.8, I_ACC of A.10), run at the host rate. V_ACW, V_W, V_B10, i_D, I_ACC and the two
// capacitor states (C13, C36) are solved together by Newton's method with the trapezoidal rule.

namespace vtb3::dsp
{

class CutoffControl
{
public:
    struct Knobs
    {
        double cutoff = 0.5; ///< rotation 0..1 (A taper applied inside)
        double envmod = 0.5; ///< rotation 0..1 (A taper)
        double resonance = 0.5; ///< rotation 0..1 (B taper, gang B)
        double accent = 0.5; ///< rotation 0..1 (B taper)
    };

    struct Output
    {
        double iF = 0.0;   ///< filter control current (A)
        double iAcc = 0.0; ///< VCA accent current (A)
        double vC13 = 0.0;
        double vB10 = 0.0;
        double vW = 0.0;
        double vAcw = 0.0;
        double vA1 = 0.0;
    };

    void prepare(double hostSampleRate, double tm3Ohms) noexcept;

    /** A.13: V_C13 = V_B10 at rest, V_A1 = 0, with ENV 0 V and the given Knobs. */
    void reset(const Knobs& knobs) noexcept;

    Output process(double env, bool accentBit, const Knobs& knobs) noexcept;

private:
    struct Solution
    {
        double vA1 = 0.0, vC13 = 0.0, vAcw = 0.0, vW = 0.0;
        double f13 = 0.0, f36 = 0.0; // right-hand sides for the trapezoidal rule
    };

    double dt = 1.0 / 48000.0;
    double tm3 = 105e3;
    Solution s;
    Solution previous; ///< solution one sample before `s` (Newton predictor)
};

} // namespace vtb3::dsp
