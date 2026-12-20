// 7.1 Mode, selection, run (R-MODE, R-SEL, R-RUN-1, R-RUN-2)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace vbx3;
using namespace vbx3::test;
using Catch::Matchers::WithinAbs;

namespace
{
/** Holds Pattern Key `first` and presses `last` (Chain), releasing both. */
void selectChain(TestController& c, int first, int last, std::int64_t at)
{
    c.hold(patternKey(first), at);
    c.press(patternKey(last), at + 100);
    c.release(patternKey(first), at + 400);
}

void setShift(TestController& c, int shift, std::int64_t at)
{
    c.hold(Control::pitchMode, at);
    c.press(noteKey(shift), at + 100);
    c.release(Control::pitchMode, at + 400);
}
} // namespace

TEST_CASE("AC-R-MODE-1.1 a mode change while Running waits for the Stop", "[seq][mode]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::runStop, 1024);
    c.renderUntil(64 * 200);
    setMode(c, Mode::trackPlay);
    c.renderUntil(64 * 400);
    setMode(c, Mode::patternWrite);
    c.render(48000 * 3);
    CHECK(c.state().effectiveMode == Mode::patternPlay);
    CHECK(c.state().running);
    for (const auto& t : r.patternStarts())
    {
        CHECK(t.group == 0);
        CHECK(t.section == Section::A);
        CHECK(t.number == 1);
    }
    CHECK(r.patternStarts().size() >= 2);
    c.press(Control::runStop, c.now() + 100);
    c.render(640);
    c.setInstrumentation(nullptr);
    CHECK_FALSE(c.state().running);
    CHECK(c.state().effectiveMode == Mode::patternWrite);
}

TEST_CASE("AC-R-MODE-2.1 a Mode change sets Normal, ends the Panel sound and cancels the gesture", "[seq][mode]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 64);
    c.press(Control::noteC, 1000);
    c.press(Control::noteD, 2000);
    c.press(Control::noteE, 3000);
    c.hold(Control::noteA, 4000);
    const std::int64_t change = 64 * 100;
    c.renderUntil(change);
    REQUIRE(c.state().submode == Submode::pitch);
    REQUIRE(c.state().pitchPointer == 4);
    REQUIRE(r.at(change - 1).gate);
    setMode(c, Mode::patternPlay);
    c.renderUntil(change + 640);
    setMode(c, Mode::patternWrite);
    c.renderUntil(change + 6400);
    const auto before = c.snapshot();
    c.release(Control::noteA, change + 7000);
    c.renderUntil(change + 19200);
    c.setInstrumentation(nullptr);

    CHECK(c.state().submode == Submode::normal);
    CHECK(c.state().effectiveMode == Mode::patternWrite);
    CHECK(isLit(ledOf(c.leds(), Led::normalMode)));
    const auto falls = SeqRecorder::in(r.falls, change, change + 19200);
    REQUIRE(falls.size() == 1);
    CHECK(falls[0] == serviceTickEdge(c, change, 2.35));
    CHECK(SeqRecorder::in(r.rises, change, change + 19200).empty());
    CHECK(r.latchesIn(change, change + 19200).empty());
    const auto after = c.snapshot();
    CHECK(after.memory == before.memory);
    CHECK(after.panel == before.panel);
    CHECK(after.state.submode == Submode::normal);
}

TEST_CASE("AC-R-MODE-3.1 a trackgroup change while Running waits for the Stop", "[seq][mode]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::runStop, 1024);
    c.renderUntil(64 * 200);
    c.setParameter(params::trackgroup, 7.0f);
    c.render(48000 * 3);
    for (const auto& t : r.patternStarts())
        CHECK(t.group == 0);
    CHECK(c.state().group == 0);
    c.press(Control::runStop, c.now() + 64);
    c.render(640);
    c.setInstrumentation(nullptr);
    CHECK(c.state().group == 3);
}

TEST_CASE("AC-R-SEL-1.1 the Group follows the Track/Group position", "[seq][mode]")
{
    TestController c;
    const int expected[] = { 0, 0, 1, 1, 2, 2, 3 };
    for (int position = 1; position <= 7; ++position)
    {
        c.setParameter(params::trackgroup, static_cast<float>(position));
        c.render(64);
        CHECK(c.state().group == expected[position - 1]);
        CHECK(c.state().trackgroupPosition == position);
    }
}

TEST_CASE("AC-R-SEL-2.1 Section keys select at once and reset the Shift", "[seq][mode]")
{
    {
        TestController c;
        c.press(Control::k200, 100);
        c.render(640);
        CHECK(c.state().selectedSection == Section::B);
        CHECK(ledOf(c.leds(), Led::k200) == LedState::steady);
        CHECK(ledOf(c.leds(), Led::k100) == LedState::off);
    }
    {
        TestController c;
        selectChain(c, 1, 2, 100);
        setShift(c, 5, 1000);
        c.render(1600);
        REQUIRE(c.state().chainEnd == 2);
        REQUIRE(c.state().patternPlayShift == 5);
        c.press(Control::k200, 2000);
        c.render(640);
        const auto s = c.state();
        CHECK(s.selectedSection == Section::B);
        CHECK(s.selectedPattern == 1);
        CHECK(s.chainEnd == 2);
        CHECK(s.patternPlayShift == 0);
    }
}

TEST_CASE("AC-R-SEL-3.1 a Pattern Key ends the Chain and resets the Shift", "[seq][mode]")
{
    TestController c;
    selectChain(c, 1, 2, 100);
    setShift(c, 5, 1000);
    c.press(patternKey(3), 2000);
    c.render(2560);
    const auto s = c.state();
    CHECK(s.selectedPattern == 3);
    CHECK(s.selectedSection == Section::A);
    CHECK(s.chainEnd == 0);
    CHECK(s.patternPlayShift == 0);
    CHECK(isFlashing(patternLedOf(c.leds(), 3)));
    CHECK(patternLedOf(c.leds(), 1) == LedState::off);
}

TEST_CASE("AC-R-RUN-1.1 RUN/STOP toggles; the RUN LED follows; the first gate rises in the on-window",
          "[seq][mode]")
{
    TestController c;
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    const std::int64_t runAt = 1000;
    c.press(Control::runStop, runAt);
    const std::int64_t stopAt = 30000;
    c.press(Control::runStop, stopAt);
    c.render(48000);
    c.setInstrumentation(nullptr);

    REQUIRE(!r.rises.empty());
    CHECK(inOnWindow(c, tickTime(c, runAt, 1, 0), r.rises[0]));
    for (const auto& f : r.frames)
        REQUIRE((ledOf(f.leds, Led::run) == LedState::steady) == (f.t >= runAt && f.t < stopAt)); // AC-R-LED-1.1
    CHECK(ledOf(c.leds(), Led::run) == LedState::off);
}

TEST_CASE("AC-R-RUN-1.2 RUN/STOP works in Pitch and Time Submode and returns to Normal", "[seq][mode]")
{
    for (const auto submodeKey : { Control::pitchMode, Control::timeMode })
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.press(submodeKey, 100);
        c.render(640);
        REQUIRE(c.state().submode != Submode::normal);
        c.press(Control::runStop, 1000);
        c.render(640);
        CHECK(c.state().running);
        CHECK(c.state().submode == Submode::normal);
    }
}

TEST_CASE("AC-R-RUN-2.1 Stop takes effect on the same sample and resets position, Chain and pending items",
          "[seq][mode]")
{
    {
        TestController c;
        SeqRecorder r(48000 * 2);
        c.setInstrumentation(&r);
        const std::int64_t runAt = 1000;
        c.press(Control::runStop, runAt);
        const auto k = sampleOf(tickTime(c, runAt, 1, 0)) + 1440; // 30 ms into Step 1
        c.press(Control::runStop, k);
        const std::int64_t again = 30000;
        c.press(Control::runStop, again);
        c.render(48000 * 2);
        c.setInstrumentation(nullptr);
        CHECK(r.at(k - 1).gate);
        CHECK_FALSE(r.at(k).gate);
        CHECK_FALSE(r.at(k).slide);
        CHECK_FALSE(r.at(k).running);
        const auto starts = r.stepStarts();
        std::optional<TickRecord> firstAfter;
        for (const auto& t : starts)
            if (t.t >= again && !firstAfter)
                firstAfter = t;
        REQUIRE(firstAfter);
        CHECK(firstAfter->step == 1);
        CHECK(firstAfter->t == again + 480);
    }
    {
        TestController c;
        writeTestMemory(c);
        SeqRecorder r;
        c.setInstrumentation(&r);
        selectChain(c, 1, 2, 100);
        c.press(Control::runStop, 1024);
        // Pattern 2 starts 2 s later; stop during it.
        c.press(Control::runStop, 1024 + 480 + 96000 + 20000);
        c.press(Control::runStop, 200000);
        c.render(250000);
        c.setInstrumentation(nullptr);
        std::optional<TickRecord> firstAfter;
        for (const auto& t : r.patternStarts())
            if (t.t >= 200000 && !firstAfter)
                firstAfter = t;
        REQUIRE(firstAfter);
        CHECK(firstAfter->number == 1);
        const auto l = r.latchAtOrAfter(firstAfter->t);
        REQUIRE(l);
        CHECK_THAT(l->volts(), WithinAbs(2.000, 0.001));
    }
    {
        TestController c;
        writeTestMemory(c);
        c.press(Control::runStop, 1024);
        c.press(patternKey(2), 20000);
        c.render(30000);
        REQUIRE(c.state().pendingSelection.first == 2);
        REQUIRE(c.state().selectedPattern == 1);
        c.press(Control::runStop, 40000);
        c.renderUntil(40064);
        CHECK(c.state().selectedPattern == 2);
        CHECK_FALSE(c.state().pendingSelection.valid());
    }
}
