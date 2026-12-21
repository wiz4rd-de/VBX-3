#pragma once

// Diode ladder filter with its output amplifier and resonance feedback loop (A.6), run at the
// internal (oversampled) rate. The four ladder states and the four in-loop high-pass states are
// integrated with the trapezoidal rule; the whole loop, including the high-passes, is solved
// without a unit delay by Newton's method on the four ladder states (the loop's high-passes and the
// output pair are affine/monotone functions of y4 inside one step).

#include "Circuit.h"

namespace vbx3::dsp
{

class LadderFilter
{
public:
    struct Output
    {
        double ladder = 0.0; ///< LADDER Probe, 2 V_T y4
        double vcfout = 0.0; ///< VCFOUT (after C14), or the H3 test signal
        double resw = 0.0;   ///< resonance wiper
    };

    void prepare(double internalSampleRate) noexcept;

    /** A.13: ladder states 0, every high-pass state at its input. */
    void reset() noexcept;

    /** One internal sample. `rho` is the loaded resonance wiper fraction rho' of A.6, `gRes` the
        G_RES trimmer. With `replaceVcfout`, VCFOUT is `vcfoutHook` at every point that reads it
        (Hook H3) and the loop is open. `inputPairCorrection` is added to the input pair's
        tanh((vin - v_fb) / 2 V_T): the band-limiting term of D-ALIAS-2, 0 on all samples but those
        around an edge of VCFIN. */
    Output process(double vin, double iF, double rho, double gRes, bool replaceVcfout, double vcfoutHook,
                   double inputPairCorrection = 0.0) noexcept;

    /** Feedback voltage v_fb at the last solved sample (the input pair sees vin - v_fb). */
    double feedbackVolts() const noexcept { return lastFeedback; }

    int lastIterations() const noexcept { return iterations; }

private:
    double h = 1.0 / 192000.0;
    double y[4] {};
    double yPrev[4] {};
    double tOld[5] {};   ///< tanh terms T0..T4 of the previous sample
    double alphaOld[4] {};
    HighPass hp88, hp3, hp15, hp13;
    int iterations = 0;
    double lastFeedback = 0.0;
};

} // namespace vbx3::dsp
