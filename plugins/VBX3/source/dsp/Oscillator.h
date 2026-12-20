#pragma once

// VCO core (A.4) and square shaper Q8 (A.5), run at the internal (oversampled) rate.
//
// The saw is computed from an exact phase accumulator. Its reset is band-limited with a 2-point
// polyBLEP. The shaper is integrated with the trapezoidal rule (Newton on the base and emitter
// nodes); on a sample that contains a reset the step is split at the exact reset instant, and the
// step the shaper produces in SQR at that instant is band-limited with the same polyBLEP (A.12,
// G-28). Both outputs are therefore delayed by one internal sample.

namespace vbx3::dsp
{

class Oscillator
{
public:
    void prepare(double internalSampleRate) noexcept;

    /** A.13: shaper states after `seconds` of saw at `frequency` (silent pre-roll at prepare time).
        Starts the phase at 0. */
    void preRoll(double frequency, double seconds) noexcept;

    /** Advances one internal sample at the given frequency; then saw() and sqr() hold the
        band-limited values of the previous internal sample. */
    void process(double frequency) noexcept;

    double saw() const noexcept { return sawOut; }
    double sqr() const noexcept { return sqrOut; }

    static constexpr double sawTop = 10.85;
    static constexpr double sawSpan = 5.25;

private:
    struct ShaperState
    {
        double vE = 0.0;   ///< emitter node (C11)
        double vC10 = 0.0; ///< voltage across C10
        double vB = 0.0;   ///< base node (algebraic, kept as the Newton start)
        double iE = 0.0;   ///< emitter current at the last solved instant
        double saw = 0.0;  ///< SAW at the last solved instant
        double sqr = 0.0;  ///< SQR at the last solved instant
        double slopeB = 0.0, slopeE = 0.0; ///< dV/dt of the last step (Newton predictor)
    };

    /** Trapezoidal step of length h from state `s` (input s.saw) to input `sawNew`. */
    void shaperStep(ShaperState& s, double sawNew, double h) const noexcept;

    /** Base node voltage for a given SAW with fixed capacitor states. */
    double solveBaseNode(const ShaperState& s, double sawValue) const noexcept;

    /** SQR for a given SAW with fixed states (solves the base node only). */
    double shaperOutputFor(const ShaperState& s, double sawValue) const noexcept;

    double fs = 192000.0;
    double dt = 1.0 / 192000.0;
    double phase = 0.0;
    ShaperState shaper;

    // One-sample delay line for the polyBLEP.
    double pendingSaw = 0.0;
    double pendingSqr = 0.0;
    double sawOut = 0.0;
    double sqrOut = 0.0;
};

} // namespace vbx3::dsp
