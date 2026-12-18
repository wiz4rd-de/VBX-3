#pragma once

// The Voice: the analog circuit model of Appendix A with the calibration of Appendix B.
// It receives the CPU's logic outputs per host sample (ControlFrame) and owns everything analog:
// DAC and slide (A.3), VCO (A.4), square shaper (A.5), filter (A.6), cutoff control (A.7), accent
// (A.8), gate conditioning and envelopes (A.9), VCA (A.10), mixer and output (A.11), parameter
// smoothing (R-PAR-1) and the DC operating point (A.13). Plain C++ (no JUCE).
//
// STATUS: placeholder behind the final interface. It outputs silence, CV = V_DAC without slide and
// GATE = 0 V / 11.85 V without conditioning (see PLAN.md, slices 2 to 5).

#include "../core/VoiceInterface.h"

namespace vtb3
{

class Voice
{
public:
    /** Prepare or re-prepare: every state at the DC operating point (A.13, R-V-20), smoothers set
        to `current` without a ramp (R-PAR-1). May allocate; never called on the audio thread. */
    void prepare(double hostSampleRate, const VoiceParameters& current);

    /** New parameter values at a block boundary (sample 0); parameters 1 to 7 are smoothed with a
        5 ms one-pole, `waveform` crossfades over 5 ms (R-PAR-1). */
    void setParameters(const VoiceParameters& target) noexcept;

    /** Computes one host sample. `hooks` and `probes` are null unless an Instrumentation is set. */
    VoiceOutput process(const ControlFrame& control, const VoiceHooks* hooks, VoiceProbes* probes) noexcept;

private:
    double sampleRate = 48000.0;
    VoiceParameters parameters;
};

} // namespace vtb3
