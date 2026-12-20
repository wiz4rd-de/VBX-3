// 7.0 Events, Holds and gestures (R-GEN, R-KEY)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "SeqTestSupport.h"

using namespace vbx3;
using namespace vbx3::test;

namespace
{
const Pattern& demoPattern()
{
    static const Pattern p = makeDemoMemory().pattern(0, Section::A, 1);
    return p;
}

void checkAllRest(const Pattern& p)
{
    for (const auto t : p.time)
        CHECK(t == TimeEntry::rest);
}
} // namespace

TEST_CASE("AC-R-GEN-2.1 presses are processed before releases on the same sample", "[seq][gesture]")
{
    SECTION("FUNCTION and K9 pressed on the same sample: K9 counts")
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.press(Control::k9, 1000);
        c.press(Control::function, 1000, 1000);
        c.render(4800);
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.stepCount == 1);
        checkAllRest(p);
    }
    SECTION("FUNCTION released and K9 pressed on the same sample: Step Count 4")
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.hold(Control::function, 1000);
        c.press(Control::k9, 2000);
        c.press(Control::k9, 3000);
        c.press(Control::k9, 4000);
        c.release(Control::function, 5000);
        c.press(Control::k9, 5000);
        c.render(9600);
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.stepCount == 4);
        checkAllRest(p);
    }
}

TEST_CASE("AC-R-KEY-1.1 Modifiers restrict what Note Keys do", "[seq][gesture]")
{
    SECTION("PITCH MODE held in Pattern Play: Note Key sets a pending Shift only")
    {
        TestController c;
        writeTestMemory(c);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, 1024);
        c.renderUntil(64 * 100);
        c.hold(Control::pitchMode, 64 * 100);
        c.press(Control::noteF, 64 * 110);
        c.release(Control::pitchMode, 64 * 120);
        c.renderUntil(64 * 130);
        const auto s = c.state();
        CHECK_FALSE(s.pendingSelection.valid());
        CHECK(s.pendingShift == 5);
        c.render(48000 * 5);
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() >= 3);
        for (const auto& t : starts)
            CHECK(t.number == 1);
        CHECK(c.state().selectedPattern == 1);
        CHECK(c.state().patternPlayShift == 5);
    }
    SECTION("FUNCTION held in Track Write: a Pattern Key makes no candidate")
    {
        TestController c;
        writeTestMemory(c);
        setMode(c, Mode::trackWrite);
        c.press(Control::runStop, 1024);
        c.renderUntil(64 * 100);
        c.hold(Control::function, 64 * 100);
        c.press(patternKey(2), 64 * 110);
        c.renderUntil(64 * 130);
        CHECK_FALSE(c.state().candidate.valid());
        c.release(Control::function, 64 * 140);
        c.renderUntil(64 * 200);
        CHECK_FALSE(c.state().candidate.valid());
    }
}

TEST_CASE("AC-R-KEY-2.1 a gesture is cancelled by a Running change or a cancel-release", "[seq][gesture]")
{
    SECTION("RUN/STOP during the FUNCTION hold")
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.hold(Control::function, 1000);
        for (int i = 0; i < 5; ++i)
            c.press(Control::k9, 2000 + i * 1000);
        c.press(Control::runStop, 8000);
        c.release(Control::function, 10000);
        c.render(19200);
        CHECK(c.state().running);
        CHECK(c.pattern(0, Section::A, 1) == demoPattern());
    }
    SECTION("FUNCTION latched, editor closed")
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.latch(Control::function, 1000);
        for (int i = 0; i < 5; ++i)
            c.press(Control::k9, 2000 + i * 1000);
        c.closeEditor(8000);
        c.render(19200);
        CHECK(c.pattern(0, Section::A, 1) == demoPattern());
        CHECK((c.state().heldControls & heldBit(Control::function)) == 0);
    }
}

TEST_CASE("AC-R-KEY-2.2 changes applied during a cancelled gesture stay", "[seq][gesture]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.hold(Control::function, 1000);
    c.press(Control::k0, 2000);
    c.press(Control::pitchMode, 3000);
    c.release(Control::function, 5000);
    c.render(9600);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.stepMode == StepMode::triplet);
    CHECK(p.stepCount == 12);
    checkAllRest(p);
    CHECK(p.pitch == demoPattern().pitch);
    CHECK(c.state().submode == Submode::pitch);
}

TEST_CASE("AC-R-KEY-3.1 Pattern Key sets select a Chain or a single Pattern", "[seq][gesture]")
{
    TestController c;
    c.hold(patternKey(2), 1000);
    c.hold(patternKey(4), 2000);
    c.press(patternKey(3), 3000);
    c.renderUntil(3000 + 640);
    CHECK(c.state().selectedPattern == 2);
    CHECK(c.state().chainEnd == 4);
    c.release(patternKey(2), 5000);
    c.release(patternKey(4), 5100);
    c.renderUntil(6400);
    CHECK(c.state().selectedPattern == 2);
    CHECK(c.state().chainEnd == 4);

    c.hold(patternKey(7), 7000);
    c.hold(patternKey(1), 8000);
    c.press(patternKey(2), 9000);
    c.renderUntil(9000 + 640);
    CHECK(c.state().selectedPattern == 1);
    CHECK(c.state().chainEnd == 0);
    c.release(patternKey(7), 11000);
    c.release(patternKey(1), 11100);
    c.render(4800);
    CHECK(c.state().selectedPattern == 1);
    CHECK(c.state().chainEnd == 0);
    CHECK(c.panel().selectedPattern == 1);
    CHECK(c.panel().chainEnd == 0);
}
