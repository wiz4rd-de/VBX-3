#pragma once

// The Voice: the analog circuit model of Appendix A with the calibration of Appendix B.
// It receives the CPU's logic outputs per host sample (ControlFrame) and owns everything analog:
// DAC and slide (A.3), VCO (A.4), square shaper (A.5), filter (A.6), cutoff control (A.7), accent
// (A.8), gate conditioning and envelopes (A.9), VCA (A.10), mixer and output (A.11), parameter
// smoothing (R-PAR-1) and the DC operating point (A.13). Plain C++ (no JUCE).
//
// Rates: the gate/envelope network (A.9) and the cutoff/accent network (A.7, A.8) run at the host
// rate; the VCO, shaper, filter, VCA and mixer run at an internal rate of about 192 kHz (4x at 44.1
// and 48 kHz, 2x at 88.2 and 96 kHz, 1x at 176.4 and 192 kHz) and the output is decimated with a
// linear-phase FIR. I_f and I_ctl are interpolated per internal sample (I_f in the log domain).
// Around the edges of VCFIN the filter's input pair gets a band-limiting term (D-ALIAS-2, Oscillator.h).

#include "../core/VoiceInterface.h"
#include "CutoffControl.h"
#include "Decimator.h"
#include "Filter.h"
#include "GateEnvelope.h"
#include "Oscillator.h"
#include "Trimmers.h"

#include <array>

namespace vbx3
{

class Voice
{
public:
    /** Prepare or re-prepare: every state at the DC operating point (A.13, R-V-20), smoothers set
        to `current` without a ramp (R-PAR-1). May allocate; never called on the audio thread. */
    void prepare(double hostSampleRate, const VoiceParameters& current);

    /** As prepare, with explicit trimmer values (used only to solve the trimmers, B.1). */
    void prepareWithTrimmers(double hostSampleRate, const VoiceParameters& current, double tm3, double gRes);

    /** New parameter values at a block boundary (sample 0); parameters 1 to 7 are smoothed with a
        5 ms one-pole, `waveform` crossfades over 5 ms (R-PAR-1). */
    void setParameters(const VoiceParameters& target) noexcept;

    /** Computes one host sample. `hooks` and `probes` are null unless an Instrumentation is set. */
    VoiceOutput process(const ControlFrame& control, const VoiceHooks* hooks, VoiceProbes* probes) noexcept;

    /** Internal (oversampled) rate and factor after prepare. */
    double internalSampleRate() const noexcept { return hostRate * oversampling; }
    int oversamplingFactor() const noexcept { return oversampling; }
    const dsp::TrimmerSet& trimmers() const noexcept { return trim; }

private:
    void prepareInternal(double hostSampleRate, const VoiceParameters& current, const dsp::TrimmerSet& t);
    /** N-10: every state back to the DC operating point of A.13 at the current parameter targets,
        without allocating (only after a non-finite state was found). */
    void recoverFromNonFinite() noexcept;

    double hostRate = 48000.0;
    int oversampling = 4;
    dsp::TrimmerSet trim { 192000.0, 105000.0, 0.77 };

    // R-PAR-1
    std::array<dsp::OnePole, 7> smoothers {};
    double mix = 0.0;       ///< waveform crossfade position g
    double mixTarget = 0.0;
    double mixStep = 0.0;   ///< per host sample
    Waveform waveformTarget = Waveform::saw;

    // A.3
    double cv = 2.0;
    double slideCoefficient = 0.0;

    dsp::Oscillator oscillator;
    dsp::LadderFilter filter;
    dsp::GateEnvelope envelope;
    dsp::CutoffControl control;
    dsp::Decimator decimator;

    dsp::HighPass hpInput;     // C17 0.72 Hz (A.6)
    dsp::HighPass hpVca1;      // C21 71.6 Hz (A.10)
    dsp::HighPass hpVca2;      // C20 156 Hz (A.10)
    dsp::HighPass hpMix1;      // C38 3.2 Hz (A.11)
    dsp::HighPass hpMix2;      // C59 3.4 Hz (A.11)
    dsp::HighPass hpOut;       // C56 1.6 Hz (A.11), host rate

    double logIfPrevious = 0.0;
    double iCtlPrevious = 0.0;
};

} // namespace vbx3
