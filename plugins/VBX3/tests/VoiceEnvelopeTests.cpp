// Voice: envelopes, accent, gate (R-V-10..15, A.8, A.9)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.
// Patterns are played by the synthesised playback of VoiceRig.h (PatternScript), which emits the
// ControlFrames of 7.3 with exact Tick and Service Tick timing, since the Voice is tested alone.

#include "VoiceChecks.h"

#include <catch2/catch_test_macros.hpp>

using namespace vbx3::test::voice;

TEST_CASE("AC-R-V-10.1 Given a held Note without Accent, then ENV exceeds 9.5 V within 1.2 ms, peaks at 9.6..10.2 "
          "V, falls to 1.0 V in 0.18 s (decay 0) and 2.5 s (decay 1); Accent 0.18 s; ENV 0 V after 6 s",
          "[voice]")
{
    checkRV10(48000.0);
}

TEST_CASE("AC-R-V-11.1 Given a Note held for 6 s without Accent, then I_ctl peaks at 48 uA within 15 % and first "
          "falls below 1 % of its peak between 4.2 and 5.0 s after the trigger",
          "[voice]")
{
    checkRV11(48000.0);
}

TEST_CASE("AC-R-V-12.1 Given a Note without Accent, then the output first exceeds 1 % of its peak 3..7 ms after "
          "CPU Gate on; after gate off I_ctl stays above 90 % for 3.0 ms and falls below 10 % in 7..14 ms",
          "[voice]")
{
    checkRV12(48000.0);
}

TEST_CASE("AC-R-V-13.1 Given Cs G / N N played at tempo 120, then from 20 ms after Step 1's trigger until Step 2's "
          "CPU Gate falling edge ENV never rises by more than 1 mV and I_ctl never rises by more than 1 %",
          "[voice]")
{
    checkRV13(48000.0);
}

TEST_CASE("AC-R-V-14.1 Given resonance 0, envmod 0, cutoff 1, decay 0.5, volume 0.3 and two C Notes, the second "
          "Accented, then the boost is < 0.5 dB at accent 0, 4.1 dB +- 1.5 at 0.5, 9.0..14.0 dB at 1",
          "[voice]")
{
    checkRV14(48000.0);
}

TEST_CASE("AC-R-V-15.1 Given an Accented Note at accent 1, envmod 0, decay 1, then the I_f peak follows ENV at "
          "resonance 0 and comes 25..80 ms after the trigger at resonance 1; three Notes at 130 BPM accumulate",
          "[voice]")
{
    checkRV15(48000.0);
}
