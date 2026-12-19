// Section 8 edge cases (AC-E-*)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

using namespace vtb3;
using namespace vtb3::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr std::int64_t runAt = 1024;
constexpr std::int64_t pass = 96000;
std::int64_t stepTick(int s, int p = 0) { return runAt + 480 + p * pass + (s - 1) * 6000; }

void enterMeasure(TestController& c, std::int64_t at, std::initializer_list<int> digits)
{
    c.hold(Control::function, at);
    std::int64_t t = at + 200;
    for (const int d : digits)
    {
        c.press(patternKey(d), t, 100);
        t += 200;
    }
    c.release(Control::function, t);
}
} // namespace

TEST_CASE("AC-E-2.1 a Pattern of Rests plays silence for its full length; the pending selection waits",
          "[seq][edge]")
{
    TestController c;
    writeTestMemory(c);
    c.writePattern(0, Section::A, 2, Pattern {});
    SeqRecorder r(static_cast<std::size_t>(pass + 20000));
    c.setInstrumentation(&r);
    c.press(patternKey(2), 100);
    c.press(Control::runStop, runAt);
    c.press(patternKey(1), stepTick(2) + 3000);
    c.render(static_cast<int>(stepTick(1, 1) + 6000));
    c.setInstrumentation(nullptr);

    const auto starts = r.patternStarts();
    REQUIRE(starts.size() == 2);
    CHECK(starts[0].number == 2);
    CHECK(starts[1].number == 1);
    CHECK(starts[1].t == stepTick(1) + 96000); // 2.000 s later
    for (auto t = runAt; t < starts[1].t; ++t)
        REQUIRE_FALSE(r.at(t).gate);
    REQUIRE(!r.latches.empty());
    CHECK_THAT(r.latches[0].volts(), WithinAbs(2.000, 0.001));
    CHECK(inOnWindow(c, static_cast<double>(starts[1].t), r.latches[0].t));
}

TEST_CASE("AC-E-3.1 more Notes than written pitches play the slots' content", "[seq][edge]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, parsePattern("C D / N N N N"), 64, runAt);
    c.render(48000);
    c.setInstrumentation(nullptr);
    REQUIRE(r.latches.size() >= 4);
    CHECK_THAT(r.latches[2].volts(), WithinAbs(2.000, 0.001));
    CHECK_THAT(r.latches[3].volts(), WithinAbs(2.000, 0.001));
    CHECK(inOnWindow(c, static_cast<double>(stepTick(3)), r.latches[2].t));
    CHECK(inOnWindow(c, static_cast<double>(stepTick(4)), r.latches[3].t));
}

TEST_CASE("AC-E-7.1 a slide on the last Note holds into the next Chain member", "[seq][edge]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, fixtures::d9First());
    c.writePattern(0, Section::A, 2, fixtures::d9Second());
    SeqRecorder r(static_cast<std::size_t>(pass * 2 + 20000));
    c.setInstrumentation(&r);
    c.hold(patternKey(1), 100);
    c.press(patternKey(2), 200);
    c.release(patternKey(1), 500);
    c.press(Control::runStop, runAt);
    c.render(static_cast<int>(stepTick(1, 2) + 12000));
    c.setInstrumentation(nullptr);

    const auto p2 = stepTick(1, 1);
    for (auto t = stepTick(15) + 200; t < p2 + 3000; ++t)
        REQUIRE(r.at(t).gate);
    const auto l = r.latchAtOrAfter(p2);
    REQUIRE(l);
    CHECK_THAT(l->volts(), WithinAbs(1.750, 0.001));
    CHECK(l->slide);
    CHECK(SeqRecorder::in(r.slideOn, p2, p2 + 6000) == std::vector<std::int64_t> { l->t });
    CHECK(r.at(l->t - 1).cv < 1.334f);
    CHECK_THAT(r.at(l->t - 1).cv, WithinAbs(1.333, 0.002));
    const float later = r.at(l->t + 480).cv; // 10 ms into the glide
    CHECK(later > 1.333f);
    CHECK(later <= 1.7505f);
    // Pattern 2 to Pattern 1: a new rising edge.
    const auto p3 = stepTick(1, 2);
    CHECK(SeqRecorder::in(r.rises, p3, p3 + 6000).size() == 1);
}

TEST_CASE("AC-E-8.1 Down and Up both set play one octave down; both can be entered", "[seq][edge]")
{
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        playPattern(c, parsePattern("C-+ / N"), 64, runAt);
        c.render(12000);
        c.setInstrumentation(nullptr);
        REQUIRE(!r.latches.empty());
        CHECK_THAT(r.latches[0].volts(), WithinAbs(1.000, 0.001));
    }
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.press(Control::pitchMode, 100);
        c.hold(Control::k9, 1000);
        c.hold(Control::k0, 1100);
        c.press(Control::noteC, 1200);
        c.release(Control::k9, 2000);
        c.release(Control::k0, 2000);
        c.render(3200);
        const auto entry = c.pattern(0, Section::A, 1).pitch[0];
        CHECK(entry.key == 0);
        CHECK(entry.down);
        CHECK(entry.up);
    }
}

TEST_CASE("AC-E-14.1 a Track running on writes into the next Track's Measures", "[seq][edge]")
{
    TestController c;
    setMode(c, Mode::trackWrite);
    enterMeasure(c, 100, { 6, 5 });
    c.press(Control::runStop, 2048);
    c.press(patternKey(3), 10000);
    c.press(Control::tap, 20000);
    c.render(30000);
    CHECK(c.memory().measures[64] == Measure { Section::A, 3, 0 });
    CHECK(c.state().currentMeasure == 66);
}

TEST_CASE("AC-E-15.1 the last D.C. set is the only one", "[seq][edge]")
{
    TestController c;
    setMode(c, Mode::trackWrite);
    enterMeasure(c, 100, { 3 });
    c.press(Control::runStop, 2048);
    c.press(Control::clear, 10000);
    c.press(Control::tap, 11000);
    c.press(Control::tap, 12000);
    c.press(Control::clear, 13000);
    c.press(Control::tap, 14000);
    c.render(16000);
    CHECK(c.memory().track(1).dcMeasure == 5);
    CHECK(c.state().currentMeasure == 6);
}

TEST_CASE("AC-E-18.1 latches stay over a Mode change", "[seq][edge]")
{
    TestController c;
    c.latch(Control::pitchMode, 100);
    c.render(640);
    setMode(c, Mode::trackPlay);
    c.render(640);
    CHECK(c.processor().getPanelInput().isLatched(Control::pitchMode));
    CHECK(c.state().effectiveMode == Mode::trackPlay);
    const auto leds = c.leds();
    CHECK(activeKeyLeds(leds) == std::vector<Led> { Led::noteC });
    CHECK(isLit(ledOf(leds, Led::pitchMode)));
}

TEST_CASE("AC-E-19.1 closing the editor ends the tuning tone and removes the TAP latch", "[seq][edge]")
{
    TestController c;
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.latch(Control::tap, 1000);
    const std::int64_t closeAt = 20000;
    c.closeEditor(closeAt);
    c.render(30000);
    c.setInstrumentation(nullptr);
    REQUIRE(r.rises.size() == 1);
    REQUIRE(r.falls.size() == 1);
    CHECK(r.falls[0] == serviceTickEdge(c, closeAt, 2.35));
    CHECK_FALSE(c.processor().getPanelInput().isLatched(Control::tap));
    CHECK((c.state().heldControls & heldBit(Control::tap)) == 0);
}

TEST_CASE("AC-E-20.1 Sync Host follows host tempi from 1 to 999 BPM", "[seq][edge][host]")
{
    for (const auto& [bpm, seconds] : { std::pair { 20.0, 12.0 }, std::pair { 999.0, 0.24024 } })
    {
        CAPTURE(bpm);
        TestController c;
        c.setParameter(params::sync, 1.0f);
        c.playHead().play(640, bpm, 0.0);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.render(static_cast<int>(c.samples(2.2 * seconds) + 640));
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() >= 2);
        CHECK(std::abs(static_cast<double>(starts[1].t - starts[0].t) - 4.0 * 60.0 / bpm * 48000.0) <= 1.0);
        CHECK(std::abs(static_cast<double>(starts[1].t - starts[0].t) / 48000.0 - seconds) <= 0.0001);
    }
}

TEST_CASE("AC-E-21.1 a host tempo change mid-Note: the gate falls at the Tick 3 R-CLK-2 produces", "[seq][edge][host]")
{
    TestController c;
    c.setParameter(params::sync, 1.0f);
    c.writePattern(0, Section::A, 2, parsePattern("C / N T T"));
    c.press(patternKey(2), 64);
    const std::int64_t start = 640;
    c.playHead().play(start, 100.0, 0.0);
    // Step 3 starts 12 Ticks (300 ms at 100 BPM) after the start; change the tempo 50 ms into it.
    const std::int64_t change = ((start + 14400 + 2400) / 64) * 64;
    c.playHead().setTempo(change, 200.0);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.render(48000);
    c.setInstrumentation(nullptr);

    std::optional<TickRecord> tick3;
    for (const auto& t : r.ticks)
        if (t.step == 3 && t.tickInStep == 3 && !tick3)
            tick3 = t;
    REQUIRE(tick3);
    CHECK(tick3->t > change);
    REQUIRE(!r.falls.empty());
    CHECK(inOffWindow(c, static_cast<double>(tick3->t), r.falls[0]));
    CHECK(r.rises.size() == 1);
}

TEST_CASE("AC-E-22.1 a re-prepare stops the sequencer and keeps Memory", "[seq][edge]")
{
    TestController c;
    c.writePattern(1, Section::B, 4, fixtures::d4());
    c.press(Control::runStop, 1000);
    c.render(9600);
    REQUIRE(c.state().running);
    const auto before = c.memory();
    c.reprepare(96000.0, { 64 });
    CHECK_FALSE(c.state().running);
    c.render(9600);
    CHECK_FALSE(c.state().running);
    CHECK(c.memory() == before);
}

TEST_CASE("AC-E-24.1 instances are independent", "[seq][edge]")
{
    TestController a;
    TestController b;
    setMode(a, Mode::patternWrite);
    a.hold(patternKey(1), 100);
    a.press(Control::clear, 300);
    a.release(patternKey(1), 800);
    a.render(1600);
    b.render(1600);
    CHECK(a.pattern(0, Section::A, 1).time == std::array<TimeEntry, 16> {});
    CHECK(b.memory() == makeDemoMemory());
}

TEST_CASE("AC-E-29.1 reselecting the playing Pattern restarts it with Shift 0", "[seq][edge]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.hold(Control::pitchMode, 100);
    c.press(Control::noteF, 200);
    c.release(Control::pitchMode, 600);
    c.press(Control::runStop, runAt);
    c.press(patternKey(1), stepTick(4));
    c.render(static_cast<int>(stepTick(1, 1) + 6000));
    c.setInstrumentation(nullptr);
    const auto starts = r.patternStarts();
    REQUIRE(starts.size() == 2);
    CHECK(starts[1].number == 1);
    CHECK_THAT(r.latchAtOrAfter(starts[0].t)->volts(), WithinAbs(2.417, 0.001));
    CHECK_THAT(r.latchAtOrAfter(starts[1].t)->volts(), WithinAbs(2.000, 0.001));
    CHECK(c.state().patternPlayShift == 0);
}
