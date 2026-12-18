#pragma once

// Virtual trimmers of Appendix B.1 that the model solves: TM3 (VCF) and G_RES (resonance loop
// losses). They are solved offline per internal (oversampled) rate with the B.2 procedures (see
// tests/VoiceCalibrationTests.cpp, tag [.calibrate]) and stored here; no solve runs in prepare. Other
// internal rates use the constants of the nearest stored rate (N-1).

#include <array>
#include <cmath>

namespace vtb3::dsp
{

struct TrimmerSet
{
    double internalRate; ///< Hz
    double tm3;          ///< ohm
    double gRes;
};

inline constexpr std::array<TrimmerSet, 2> storedTrimmers { {
    // Solved with the B.2 ring procedure at Calibration settings, C Note, host rates 44.1 and 48 kHz:
    // ring 500.00 Hz and decay 2.450 dB/ms (TM3 and G_RES alternated until both moved < 0.1 %).
    { 176400.0, 103888.4, 0.77164 },
    { 192000.0, 103892.5, 0.77171 },
} };

inline TrimmerSet trimmersFor(double internalRate) noexcept
{
    TrimmerSet best = storedTrimmers[0];
    for (const auto& t : storedTrimmers)
        if (std::abs(t.internalRate - internalRate) < std::abs(best.internalRate - internalRate))
            best = t;
    return best;
}

} // namespace vtb3::dsp
