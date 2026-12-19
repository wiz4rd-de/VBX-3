// Voice: pitch, slide, saw, square (R-V-1..4, A.3..A.5)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.
// The Voice is driven directly (VoiceRig.h): "a Note at CV x" is a Latch with CPU Gate on.

#include "VoiceChecks.h"

#include <catch2/catch_test_macros.hpp>

using namespace vtb3::test::voice;

TEST_CASE("AC-R-V-1.1 Given tuning 0 and Notes at CV 1.000, 2.000, 2.750, 4.000, 5.000 V, then the fundamental "
          "is 32.70 .. 523.25 Hz within 2 cents; tuning +-1; cutoff sweep moves pitch < 1 cent",
          "[voice]")
{
    checkRV1(48000.0);
}

TEST_CASE("AC-R-V-2.1 Given a slide start from 2.000 V to 3.000 V, then CV is 2.631 V 22.0 ms after the Latch; "
          "slide time constant 22.07 ms; non-slide Latch settles within 0.2 ms",
          "[voice]")
{
    checkRV2(48000.0);
}

TEST_CASE("AC-R-V-3.1 Given Saw at CV 2.750 V, then the SAW Probe has maximum 10.85 V and minimum 5.60 V, falls "
          "monotonically and linearly, and each reset rises within 3 samples",
          "[voice]")
{
    checkRV3(48000.0);
}

TEST_CASE("AC-R-V-4.1 Given Square at CV 1, 2, 3, 4, 5 V, then the SQR high fraction is 60, 52, 48, 43, 37 % "
          "within 5 points, levels 5.33 V and 8.0..9.0 V, droop at least 0.3 V at 1 V",
          "[voice]")
{
    checkRV4(48000.0);
}
