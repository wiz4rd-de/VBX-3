#pragma once

// Gate conditioning (Q36, Q37), trigger (Q38), MEG (C62, node CE) and VEG (Q32, C42, node CV42)
// of A.9, run at the host rate. The network is stiff (time constants from 0.1 ms to 1.5 s), so it is
// integrated with the trapezoidal rule and solved by Newton's method. It is split into three
// blocks that are each solved exactly and iterated (block Gauss-Seidel) until their couplings
// agree: the gate/trigger front end, the MEG node, and the Q32/C41/C42 VEG reset.

namespace vbx3::dsp
{

class GateEnvelope
{
public:
    struct Output
    {
        double gate = 0.0; ///< GATE node (V)
        double ce = 0.0;   ///< CE node (V)
        double env = 0.0;  ///< ENV = max(CE - 1.17 V, 0)
        double iVeg = 0.0; ///< VEG control current (A)
        double trig = 0.0; ///< TRIG node (V)
    };

    void prepare(double hostSampleRate) noexcept;

    /** A.13 DC operating point with CPU Gate off. */
    void reset() noexcept;

    /** One host sample. `decayResistance` is the DECAY rheostat (1 M x A(decay), or 300 ohm while the
        Accent bit is on). `freeze` is Hook H4 (CE and CV42 held). */
    Output process(bool cpuGate, double decayResistance, bool freeze) noexcept;

    double ce() const noexcept { return st.ce; }
    double cv42() const noexcept { return st.vCV42; }
    double vB32() const noexcept { return st.vB32; }
    int lastSweeps() const noexcept { return sweeps; }

private:
    struct State
    {
        // capacitor states
        double vC72 = 0.0, vC54 = 0.0, ce = 0.0, vB32 = 0.0, vCV42 = 0.0;
        // algebraic nodes (also the Newton starts)
        double vE36 = 0.0, gate = 0.0, vGN = 0.0, vB38 = 0.0, vE38 = 0.0, trig = 0.0;
        double iDis = 0.0, vMdl = 0.0, vE32 = 0.0, vC32 = 0.0, iVeg = 0.0;
        // right-hand sides of the state equations at the last solved instant (trapezoidal rule)
        double f72 = 0.0, f54 = 0.0, fCE = 0.0, fB32 = 0.0, fCV42 = 0.0;
    };

    void solveFrontEnd(const State& old, bool cpuGate, double cePredicted, double vB32Predicted,
                       double cv42Predicted) noexcept;
    void solveMeg(const State& old, double decayResistance, bool freeze) noexcept;
    void solveVegReset(const State& old, bool freeze) noexcept;

    double dt = 1.0 / 48000.0;
    State st;
    double cePrev = 0.0, vB32Prev = 0.0, cv42Prev = 0.0; // for linear predictors
    State prevSolution;                                  // solution one sample before `st`
    bool previousGate = false;
    int sweeps = 0;
};

/** I_VEG of A.9 for v = GATE - V_CV42: the current i >= 0 that solves
    i (R133 + R131) + V_D(i) + V_T ln(1 + i / I_S) = v. `hint` is a warm start (may be 0).
    Returns the current and di/dv. */
struct VegCurrent
{
    double i = 0.0;
    double g = 0.0;
};
VegCurrent vegCurrent(double v, double hint) noexcept;

} // namespace vbx3::dsp
