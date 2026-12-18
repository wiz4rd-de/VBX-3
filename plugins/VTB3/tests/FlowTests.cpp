// Section 6 flows (AC-F-*)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

using namespace vtb3;
using namespace vtb3::test;

namespace
{
void editSomeMemory(Memory& m, PanelState& p)
{
    m.pattern(0, Section::A, 1) = fixtures::d4();
    m.pattern(3, Section::B, 8) = fixtures::d6();
    m.measure(2, 5) = Measure { Section::B, 7, 9 };
    m.track(2) = TrackMarkers { 5, 3 };
    p.selectedSection = Section::B;
    p.selectedPattern = 3;
    p.patternPlayShift = 6;
    p.currentMeasure = 4;
}
} // namespace

TEST_CASE("AC-F-9.1 Reset Memory restores the demo content and stops", "[flow][seq]")
{
    SECTION("confirmed")
    {
        TestController c;
        c.editMemory(editSomeMemory);
        c.setEditorScale(150.0);
        c.press(Control::runStop, 1024);
        c.renderUntil(48000);
        REQUIRE(c.state().running);
        c.openOverlay(c.now());
        c.render(64);
        c.confirmMemoryReset();
        c.render(640);
        CHECK(c.memory() == makeDemoMemory());
        CHECK(c.panel() == PanelState {});
        CHECK_FALSE(c.state().running);
        CHECK(c.state().submode == Submode::normal);
        CHECK(c.processor().getEditorScale() == 150.0);
    }
    SECTION("cancelled")
    {
        TestController c;
        c.editMemory(editSomeMemory);
        c.setEditorScale(150.0);
        c.render(640);
        const auto before = c.snapshot();
        c.openOverlay(c.now());
        c.render(4800); // Cancel: the overlay closes without a reset
        const auto after = c.snapshot();
        CHECK(after.memory == before.memory);
        CHECK(after.panel == before.panel);
        CHECK(c.processor().getEditorScale() == 150.0);
    }
}

TEST_CASE("AC-F-9.2 Reset Memory leaves Pitch Submode with the pointer at 0", "[flow][seq]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.press(Control::pitchMode, 500);
    for (int i = 0; i < 5; ++i)
        c.press(Control::noteD, 1000 + i * 1000);
    c.renderUntil(6400);
    REQUIRE(c.state().submode == Submode::pitch);
    REQUIRE(c.state().pitchPointer == 5);
    c.confirmMemoryReset();
    c.render(640);
    CHECK(c.state().submode == Submode::normal);
    CHECK(c.state().pitchPointer == 0);
    CHECK(c.state().effectiveMode == Mode::patternWrite);
    CHECK(c.memory() == makeDemoMemory());
}
