// Tests of the test support code: pattern notation, fixtures, TestController scheduling.

#include "support/Fixtures.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

using namespace vbx3;
using namespace vbx3::test;

TEST_CASE("VBX3 support: pattern notation", "[support]")
{
    const auto p = parsePattern("C D#a A-s C'+ / N T R ... N");
    CHECK(p.stepMode == StepMode::sixteenth);
    CHECK(p.stepCount == 16);
    CHECK(p.pitch[0] == PitchEntry { 0, false, false, false, false });
    CHECK(p.pitch[1] == PitchEntry { 3, false, false, true, false });
    CHECK(p.pitch[2] == PitchEntry { 9, true, false, false, true });
    CHECK(p.pitch[3] == PitchEntry { 12, false, true, false, false });
    CHECK(p.pitch[4] == PitchEntry {});
    CHECK(p.time[0] == TimeEntry::note);
    CHECK(p.time[1] == TimeEntry::tie);
    CHECK(p.time[2] == TimeEntry::rest);
    CHECK(p.time[3] == TimeEntry::note);
    for (int i = 4; i < 16; ++i)
        CHECK(p.time[static_cast<std::size_t>(i)] == TimeEntry::rest);

    CHECK(p.pitch[2].semitone() == -3);
    CHECK(p.pitch[3].semitone() == 24);
    CHECK(PitchEntry { 0, true, true, false, false }.semitone() == -12); // A-1

    const auto d5 = fixtures::d5();
    for (int i = 0; i < 16; ++i)
        CHECK(d5.time[static_cast<std::size_t>(i)] == (i % 2 == 0 ? TimeEntry::note : TimeEntry::tie));

    const auto d8 = fixtures::d8();
    CHECK(d8.stepMode == StepMode::triplet);
    CHECK(d8.stepCount == 12);
    CHECK(isValid(d8));

    CHECK_THROWS(parsePattern("C H / N"));
    CHECK_THROWS(parsePattern("C / N Q"));
}

TEST_CASE("VBX3 support: demo content matches spec 15", "[support]")
{
    const auto memory = makeDemoMemory();
    const auto& p = memory.pattern(0, Section::A, 1);
    CHECK(p == parsePattern("C C- C D# Ca C's A# C-a G C C'as D#+ / N N N R N N T N N R N N N T N N"));
    CHECK(memory.measure(1, 1) == Measure { Section::A, 1, 0 });
    CHECK(memory.measure(1, 2) == Measure { Section::A, 1, 5 });
    CHECK(memory.track(1) == TrackMarkers { 2, 1 });
    CHECK(isValid(memory));
    CHECK(memory.pattern(0, Section::A, 2) == Pattern {});
}

TEST_CASE("VBX3 support: TestController schedules input inside blocks", "[support]")
{
    ControllerOptions options;
    options.blockSizes = { 17, 333 };
    TestController c(options);
    CHECK(c.now() == 0);
    CHECK(c.samples(0.005) == 240);
    CHECK(c.samples(10.0 / 48000.0) == 10);

    c.press(Control::tap, 20);
    c.render(19);
    CHECK(c.now() == 19);
    CHECK((c.state().heldControls & (1u << index(Control::tap))) == 0);
    c.render(100);
    CHECK((c.state().heldControls & (1u << index(Control::tap))) != 0);
    c.render(200);
    CHECK((c.state().heldControls & (1u << index(Control::tap))) == 0);
    CHECK_THROWS(c.press(Control::tap, 10));
}
