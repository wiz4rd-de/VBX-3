#pragma once

// VCO core (A.4) and square shaper Q8 (A.5), run at the internal (oversampled) rate.
//
// The saw is computed from an exact phase accumulator. Its reset is band-limited with a 2-point
// polyBLEP. The shaper is integrated with the trapezoidal rule (Newton on the base and emitter
// nodes); on a sample that contains a reset the step is split at the exact reset instant, and the
// step the shaper produces in SQR at that instant is band-limited with the same polyBLEP (A.12,
// G-28). A step that contains the corner where Q8 enters or leaves saturation is split there as
// well, because the trapezoidal rule is only right on either side of it. Both outputs are delayed
// by one internal sample.
//
// Band-limiting behind a nonlinearity (D-ALIAS-2): saw() and sqr() are band-limited, but a
// memoryless nonlinearity of them is not. A tanh of the polyBLEP'd step is not the band-limited
// tanh of the step, and the edge on which Q8 turns on (an exponential in time that ends in the
// saturation corner) carries no polyBLEP at all. For the stage that follows (the filter's input
// pair), the oscillator therefore keeps a continuous-time description of SAW and SQR over the two
// internal sample intervals around the output instant, and bandLimitedTanh() integrates the tanh
// of them over the kernel of the 2-point polyBLEP (a triangle of +-1 sample).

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

    /** SAW and SQR without the polyBLEP, at the instant saw() and sqr() belong to. */
    double naiveSaw() const noexcept { return naiveSawOut; }
    double naiveSqr() const noexcept { return naiveSqrOut; }

    /** True when a nonlinearity of saw() and sqr() needs bandLimitedTanh() at this sample: one of
        the two intervals around the output instant holds a saw reset or, with `squareAudible`, a
        part of the edge on which Q8 turns on. Everywhere else SAW and SQR are smooth over the
        kernel and the nonlinearity of saw() and sqr() is band-limited as it is. */
    bool needsBandLimit(bool squareAudible) const noexcept { return resetNear || (squareAudible && edgeNear); }

    /** Triangle-kernel average of tanh(cSaw SAW(t) + cSqr SQR(t) + c0) around the output instant.
        For a function that is linear in SAW this is the polyBLEP'd value itself. */
    double bandLimitedTanh(double cSaw, double cSqr, double c0) const noexcept;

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
        bool saturated = false;            ///< Q8 saturated at the last solved instant
    };

    /** A smooth piece of SAW and SQR inside one internal sample interval. SAW is linear in time.
        SQR is VREF + R36 I_C: saturated, I_C is the saturation current (linear in time); otherwise
        I_C is the forward current I_F, which follows the base drive (see Oscillator.cpp). */
    struct Piece
    {
        double s0 = 0.0, s1 = 1.0;           ///< start and end, as fractions of the interval
        double saw0 = 0.0, saw1 = 0.0;       ///< SAW at the ends
        double lnI0 = -100.0, lnI1 = -100.0; ///< ln I_F at the ends
        double limit0 = 0.0, limit1 = 0.0;   ///< saturation current at the ends
        bool saturated = false;
    };

    /** One internal sample interval: at most two steps (before and after a saw reset), each of
        at most two pieces (before and after the saturation corner). */
    struct Interval
    {
        Piece piece[4];
        int numPieces = 0;
        bool reset = false; ///< contains a saw reset
        bool edge = false;  ///< SQR moves on the turn-on edge or through the saturation corner
    };

    /** Trapezoidal step of length h from state `s` (input s.saw) to input `sawNew`. */
    void shaperStep(ShaperState& s, double sawNew, double h) const noexcept;

    /** shaperStep over the part [s0, s1] of the newest interval, split at the saturation corner
        if it lies inside, and recorded as pieces. */
    void recordedStep(double sawNew, double s0, double s1) noexcept;

    /** Base node voltage for a given SAW with fixed capacitor states. */
    double solveBaseNode(const ShaperState& s, double sawValue) const noexcept;

    /** SQR for a given SAW with fixed states (solves the base node only). */
    double shaperOutputFor(const ShaperState& s, double sawValue) const noexcept;

    double fs = 192000.0;
    double dt = 1.0 / 192000.0;
    double phase = 0.0;
    ShaperState shaper;

    // One-sample delay line for the polyBLEP, and the same instants without it.
    double pendingSaw = 0.0;
    double pendingSqr = 0.0;
    double sawOut = 0.0;
    double sqrOut = 0.0;
    double naiveSawPending = 0.0, naiveSqrPending = 0.0;
    double naiveSawOut = 0.0, naiveSqrOut = 0.0;

    // The two internal sample intervals around the output instant: intervals[newest] ends at the
    // newest solved instant and starts at the output instant, the other one ends there.
    Interval intervals[2];
    int newest = 0;
    bool resetNear = false;
    bool edgeNear = false;
};

} // namespace vbx3::dsp
