#pragma once

// The boundary between the sequencer (emulated CPU) and the Voice (analog circuit, Appendix A).
//
// Per sample the sequencer emits a ControlFrame: the logic-level outputs of the CPU. The Voice owns
// everything analog from the DAC onward: DAC voltage, slide circuit and CV (A.3), VCO and shaper,
// filter, gate conditioning, envelopes, accent, VCA, mixer, output, and the CV/Gate bus values.

#include "Types.h"

#include <array>
#include <cstdint>

namespace vtb3
{

/** DAC code after Memory Reset and at the DC operating point (A.13): CV 2.000 V. */
inline constexpr int initialDacCode = 23;

/** V_DAC of a DAC code, (code + 1) / 12 V (R-SEQ-3, A.3). */
constexpr double dacVolts(int code) noexcept { return (code + 1) / 12.0; }

/** Logic-level CPU outputs for one sample (R-SEQ-4..14). */
struct ControlFrame
{
    std::uint8_t dacCode = initialDacCode; ///< Latched DAC code, 0..63
    bool accent = false;                   ///< Latched Accent bit
    bool cpuGate = false;                  ///< CPU Gate
    bool slideLine = false;                ///< Slide Line (C35 connected)
    bool latchEvent = false;               ///< true on the sample a Latch takes effect
};

/** Knob rotations 0..1 (tuning -1..+1) and the waveform switch, read at block boundaries. The Voice
    smooths parameters 1 to 7 itself (R-PAR-1). */
struct VoiceParameters
{
    float tuning = 0.0f;
    float cutoff = 0.5f;
    float resonance = 0.5f;
    float envmod = 0.5f;
    float decay = 0.5f;
    float accent = 0.5f;
    float volume = 0.8f;
    Waveform waveform = Waveform::saw;
};

/** One host-rate sample of the Voice. */
struct VoiceOutput
{
    float main = 0.0f;      ///< plugin sample value: OUTPUT jack voltage / 6.5 V (R-OUT-1, A.11)
    float cvVolts = 2.0f;   ///< CV at the buffer output (A.3)
    float gateVolts = 0.0f; ///< GATE node (A.9)
};

/** Test-only Hooks H1..H4 (N-13). All values in volts. */
struct VoiceHooks
{
    bool replaceVin = false; ///< H1: replace v_in (filter input after C17, A.6) by `vin`
    double vin = 0.0;
    bool holdVcfin = false; ///< H2: hold VCFIN at `vcfin`
    double vcfin = 0.0;
    bool replaceVcfout = false; ///< H3: replace VCFOUT at every point that reads it by `vcfout`
    double vcfout = 0.0;
    bool freezeEnvelopes = false; ///< H4: freeze CE and CV42 at their current values
};

/** Per-sample Voice Probes (N-8). Volts and amperes (SI units). Nodes computed at an oversampled
    rate report the value at the oversampled instant that coincides with the host sample. */
struct VoiceProbes
{
    float cv = 0.0f;
    float gate = 0.0f;
    float saw = 0.0f;
    float sqr = 0.0f;
    float vcfin = 0.0f;
    float ladder = 0.0f;
    float vcfout = 0.0f;
    float resw = 0.0f;
    float env = 0.0f;
    float ce = 0.0f;
    float iF = 0.0f;
    float vC13 = 0.0f;
    float iVeg = 0.0f;
    float iAcc = 0.0f;
    float iCtl = 0.0f;
    float v3 = 0.0f;
    float mixout = 0.0f;
    /** Waveform crossfade position g of R-PAR-1 (0 = Saw, 1 = Square). */
    float waveformMix = 0.0f;
    /** Smoothed values of parameters 1 to 7 (tuning, cutoff, resonance, envmod, decay, accent,
        volume), before the taper (R-PAR-1). */
    std::array<float, 7> smoothed {};
};

} // namespace vtb3
