// Voice: filter (R-V-5..9, R-V-16, A.6, A.7)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.
// Ring measurements follow B.2 (VoiceChecks.h ringMeasurement).

#include "VoiceChecks.h"

#include <catch2/catch_test_macros.hpp>

using namespace vbx3::test::voice;

TEST_CASE("AC-R-V-5.1 Given Calibration settings and a C Note, then the ring period measured per B.2 is 2.00 ms "
          "within 3 %",
          "[voice]")
{
    checkRV5(48000.0);
}

TEST_CASE("AC-R-V-6.1 Given the same with cutoff 0 and 1, then the ring frequency is 220 Hz and 2090 Hz within "
          "10 %",
          "[voice]")
{
    checkRV6(48000.0);
}

TEST_CASE("AC-R-V-6.2 Given Calibration settings but envmod 1, Hook H4 at the ENV peak and the B.2 ring "
          "excitation, then ring frequency / I_f is 63 Hz per uA within 5 %, at 44.1, 48 and 96 kHz",
          "[voice]")
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        checkRV6Envmod(fs);
}

TEST_CASE("AC-R-V-7.1 Given Calibration settings, then the ring decay rate is 2.45 dB/ms within 0.5; cutoff 1: "
          "3.0..5.0; cutoff 0: 1.6..2.6; 27 stability combinations; no overshoot at resonance 0",
          "[voice]")
{
    checkRV7(48000.0);
}

TEST_CASE("AC-R-V-8.1 Given resonance 0, envmod 0, cutoff 0.5 and Hook H1 driving 1 mV sines, then f3 / I_f is "
          "6.81 Hz per uA within 3 %, 64->128 f3 23.3 dB and 16->32 f3 17.5 dB within 1 dB",
          "[voice]")
{
    checkRV8(48000.0);
}

TEST_CASE("AC-R-V-9.1 Given cutoff 0.5 and a held Note without Accent at decay 1, then I_f moves 0.89 octave at "
          "envmod 0 and 5.3 at envmod 1 within 10 %, and the resting I_f drops 1.48 octaves within 15 %",
          "[voice]")
{
    checkRV9(48000.0);
}

TEST_CASE("AC-R-V-16.1 Given resonance 0 and Hook H3 driving a 10 mV sine at VCFOUT, then v3 is 3.01 dB down at "
          "71.6 Hz within 3 %; resonance branch corner 156 Hz within 3 % and 2.17 x at 2 kHz within 10 %",
          "[voice]")
{
    checkRV16(48000.0);
}
