// 7.5 Tap writing (R-TAPW)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "SeqTestSupport.h"

using namespace vtb3;
using namespace vtb3::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr std::int64_t runStart = 1024;
constexpr std::int64_t tickLen = 1000; // tempo 120 at 48 kHz

/** Tick 0 of Step s (1-based) of pass p (1-based), Sync Internal, tempo 120. */
std::int64_t stepTick(int p, int s, int stepsPerPass = 16, int ticksPerStep = 6)
{
    return runStart + 480 + ((p - 1) * stepsPerPass + (s - 1)) * ticksPerStep * tickLen;
}

/** Pattern Write, `pattern` written into I-A-1 (unless null), RUN/STOP at runStart. */
void startPatternWrite(TestController& c, const Pattern* pattern)
{
    if (pattern != nullptr)
        c.writePattern(0, Section::A, 1, *pattern);
    setMode(c, Mode::patternWrite);
    c.press(Control::runStop, runStart);
}

bool isClickCode(int code) { return code == 35 || code == 47; }

/** Checks the clicks of one pass: on Steps `clickSteps` (Latch 35 on Step 1, 47 else, gate on in the
    on-window of Tick 0, off in the off-window of Tick 1) and no other Latch or gate edge in the pass. */
void checkClickPass(const TestController& c, const SeqRecorder& r, int pass, std::vector<int> clickSteps,
                    int stepsPerPass, int ticksPerStep)
{
    const auto from = stepTick(pass, 1, stepsPerPass, ticksPerStep);
    const auto to = stepTick(pass + 1, 1, stepsPerPass, ticksPerStep);
    const auto latches = r.latchesIn(from, to);
    const auto rises = SeqRecorder::in(r.rises, from, to);
    const auto falls = SeqRecorder::in(r.falls, from, to);
    REQUIRE(latches.size() == clickSteps.size());
    REQUIRE(rises.size() == clickSteps.size());
    REQUIRE(falls.size() == clickSteps.size());
    for (std::size_t i = 0; i < clickSteps.size(); ++i)
    {
        CAPTURE(pass, clickSteps[i]);
        const auto t0 = static_cast<double>(stepTick(pass, clickSteps[i], stepsPerPass, ticksPerStep));
        CHECK(latches[i].code == (clickSteps[i] == 1 ? 35 : 47));
        CHECK_FALSE(latches[i].accent);
        CHECK_FALSE(latches[i].slide);
        CHECK(inOnWindow(c, t0, latches[i].t));
        CHECK(rises[i] == latches[i].t);
        CHECK(inOffWindow(c, t0 + tickLen, falls[i]));
    }
}
} // namespace

TEST_CASE("AC-R-TAPW-1.1 CLEAR while Running arms tap writing", "[seq][tapw]")
{
    TestController c;
    SeqRecorder r(48000 * 5);
    c.setInstrumentation(&r);
    startPatternWrite(c, nullptr);
    const auto clearAt = stepTick(1, 1) + c.samples(0.030);
    c.press(Control::clear, clearAt);
    c.render(48000 * 5);
    c.setInstrumentation(nullptr);
    REQUIRE(r.at(clearAt - 1).gate);
    CHECK_FALSE(r.at(clearAt).gate);
    const auto p = c.pattern(0, Section::A, 1);
    for (const auto t : p.time)
        CHECK(t == TimeEntry::rest);
    CHECK(p.pitch == makeDemoMemory().pattern(0, Section::A, 1).pitch);
    CHECK(p.stepCount == 16);
    CHECK(c.state().tapArmed);
    const auto latches = r.latchesIn(clearAt, 48000 * 5);
    CHECK(latches.size() >= 16);
    for (const auto& l : latches)
        CHECK(isClickCode(l.code));
}

TEST_CASE("AC-R-TAPW-2.1 the metronome while armed", "[seq][tapw]")
{
    SECTION("16-Step Sixteenth")
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        startPatternWrite(c, nullptr);
        c.press(Control::clear, stepTick(1, 9) + 3000);
        c.renderUntil(stepTick(4, 1));
        c.setInstrumentation(nullptr);
        checkClickPass(c, r, 2, { 1, 3, 5, 7, 9, 11, 13, 15 }, 16, 6);
        checkClickPass(c, r, 3, { 1, 3, 5, 7, 9, 11, 13, 15 }, 16, 6);
        for (const auto& l : r.latchesIn(stepTick(2, 1), stepTick(4, 1)))
            CHECK_THAT(l.volts(), WithinAbs(l.code == 35 ? 3.000 : 4.000, 1e-3));
    }
    SECTION("12-Step Triplet")
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        const auto p = parsePattern("C / N T N T N T N T N T N T", StepMode::triplet, 12);
        startPatternWrite(c, &p);
        c.press(Control::clear, stepTick(1, 6, 12, 8) + 3000);
        c.renderUntil(stepTick(4, 1, 12, 8));
        c.setInstrumentation(nullptr);
        checkClickPass(c, r, 2, { 1, 4, 7, 10 }, 12, 8);
        checkClickPass(c, r, 3, { 1, 4, 7, 10 }, 12, 8);
    }
    SECTION("12-Step Sixteenth")
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        const auto p = parsePattern("C / N T N T N T N T N T N T", StepMode::sixteenth, 12);
        startPatternWrite(c, &p);
        c.press(Control::clear, stepTick(1, 6, 12, 6) + 3000);
        c.renderUntil(stepTick(4, 1, 12, 6));
        c.setInstrumentation(nullptr);
        checkClickPass(c, r, 2, { 1, 3, 5, 7, 9, 11 }, 12, 6);
        checkClickPass(c, r, 3, { 1, 3, 5, 7, 9, 11 }, 12, 6);
    }
}

TEST_CASE("AC-R-TAPW-2.2 a tap on a click Step ends the click", "[seq][tapw]")
{
    TestController c;
    SeqRecorder r(48000 * 6);
    c.setInstrumentation(&r);
    startPatternWrite(c, nullptr);
    c.press(Control::clear, stepTick(1, 9) + 3000);
    const auto tapAt = stepTick(2, 3) + c.samples(0.001);
    c.press(Control::tap, tapAt);
    c.renderUntil(stepTick(2, 5));
    c.setInstrumentation(nullptr);
    for (const auto& l : r.latchesIn(tapAt, stepTick(2, 5)))
        CHECK(l.code != 47);
    const auto rises = SeqRecorder::in(r.rises, tapAt, stepTick(2, 5));
    REQUIRE(!rises.empty());
    CHECK(rises[0] == serviceTickEdge(c, tapAt, 1.0));
    const auto l = r.latchAtOrAfter(tapAt);
    REQUIRE(l.has_value());
    CHECK(l->t == rises[0]);
    CHECK(l->code == 23); // pitch[0] of the demo Pattern: C, 2.000 V
    CHECK(c.pattern(0, Section::A, 1).time[2] == TimeEntry::note);
}

TEST_CASE("AC-R-TAPW-3.1 taps target the nearest Step of the recording pass", "[seq][tapw]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    const auto p = parsePattern("C E G / N N N N N N N N N N N N N N N N");
    startPatternWrite(c, &p);
    c.press(Control::clear, stepTick(1, 9) + 3000);
    c.press(Control::tap, stepTick(2, 1) + c.samples(0.020));
    c.press(Control::tap, stepTick(2, 5) - c.samples(0.050));
    c.press(Control::tap, (stepTick(2, 9) + stepTick(2, 10)) / 2);
    c.press(Control::tap, stepTick(2, 10) + c.samples(0.010));
    c.renderUntil(stepTick(3, 1) - 10);
    c.setInstrumentation(nullptr);
    const auto stored = c.pattern(0, Section::A, 1);
    for (int s = 1; s <= 16; ++s)
    {
        CAPTURE(s);
        CHECK(stored.time[static_cast<std::size_t>(s - 1)]
              == (s == 1 || s == 5 || s == 10 ? TimeEntry::note : TimeEntry::rest));
    }
    std::vector<int> notes;
    for (const auto& l : r.latchesIn(stepTick(2, 1), stepTick(3, 1)))
        if (!isClickCode(l.code))
            notes.push_back(l.code);
    CHECK(notes == std::vector<int> { 23, 27, 30 });
    CHECK(c.state().tapCounter == 3);
}

TEST_CASE("AC-R-TAPW-4.1 holding TAP or a Pattern Key writes Ties", "[seq][tapw]")
{
    SECTION("TAP held")
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        startPatternWrite(c, nullptr);
        c.press(Control::clear, stepTick(1, 9) + 3000);
        c.hold(Control::tap, stepTick(2, 1) + c.samples(0.015));
        const auto up = stepTick(2, 3) + c.samples(0.0625);
        c.release(Control::tap, up);
        c.renderUntil(stepTick(3, 1) - 10);
        c.setInstrumentation(nullptr);
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.time[0] == TimeEntry::note);
        CHECK(p.time[1] == TimeEntry::tie);
        CHECK(p.time[2] == TimeEntry::tie);
        for (std::size_t i = 3; i < 16; ++i)
            CHECK(p.time[i] == TimeEntry::rest);
        const auto falls = SeqRecorder::in(r.falls, up, stepTick(3, 1));
        REQUIRE(!falls.empty());
        CHECK(falls[0] == serviceTickEdge(c, up, 2.35));
        // The tap Note is the only sound from its press to its gate off (Step 1's click ended at the press).
        const auto press = stepTick(2, 1) + c.samples(0.015);
        const auto rises = SeqRecorder::in(r.rises, press, falls[0]);
        REQUIRE(rises.size() == 1);
        CHECK(rises[0] == serviceTickEdge(c, press, 1.0));
    }
    SECTION("Pattern Key 1 held through the recording pass")
    {
        TestController c;
        SeqRecorder r(48000 * 8);
        c.setInstrumentation(&r);
        startPatternWrite(c, nullptr);
        c.hold(patternKey(1), stepTick(1, 5));
        c.press(Control::clear, stepTick(1, 9) + 3000);
        c.press(Control::tap, stepTick(2, 1) + c.samples(0.015));
        c.press(Control::tap, stepTick(2, 5) + c.samples(0.015));
        c.release(patternKey(1), stepTick(3, 5));
        c.renderUntil(stepTick(3, 9));
        c.setInstrumentation(nullptr);
        const auto p = c.pattern(0, Section::A, 1);
        const TimeEntry N = TimeEntry::note, T = TimeEntry::tie;
        const std::array<TimeEntry, 16> expected { N, T, T, T, N, T, T, T, T, T, T, T, T, T, T, T };
        CHECK(p.time == expected);
        const auto end = stepTick(3, 1);
        CHECK(r.at(end - 1).gate);
        CHECK_FALSE(r.at(end).gate);
        const auto rises = SeqRecorder::in(r.rises, end, end + 6000);
        REQUIRE(rises.size() == 1);
        CHECK(inOnWindow(c, static_cast<double>(end), rises[0]));
        CHECK_FALSE(c.state().tapArmed);
    }
}

TEST_CASE("VTB3 tap write: a cancel-release of TAP keeps the tap Note that a held Pattern Key sustains "
          "(R-TAPW-4, R-KEY-2)",
          "[seq][tapw]")
{
    TestController c;
    SeqRecorder r(48000 * 8);
    c.setInstrumentation(&r);
    startPatternWrite(c, nullptr);
    c.hold(patternKey(1), stepTick(1, 5)); // pointer hold: not cancelled by the focus loss
    c.press(Control::clear, stepTick(1, 9) + 3000);
    const auto press = stepTick(2, 1) + c.samples(0.015);
    c.keyDown(Control::tap, press);
    const auto cancelAt = stepTick(2, 2) + 2000;
    c.loseFocus(cancelAt); // TAP ends as a cancel-release
    c.keyUp(Control::tap, stepTick(2, 3) + 1000);
    const auto up = stepTick(2, 4) + 2000;
    c.release(patternKey(1), up);
    c.renderUntil(stepTick(3, 1) - 10);
    c.setInstrumentation(nullptr);

    const auto p = c.pattern(0, Section::A, 1);
    const TimeEntry N = TimeEntry::note, T = TimeEntry::tie, R = TimeEntry::rest;
    const std::array<TimeEntry, 16> expected { N, T, T, T, R, R, R, R, R, R, R, R, R, R, R, R };
    CHECK(p.time == expected);
    // The Note sounds on through the cancel-release and ends after the Pattern Key's release.
    CHECK(SeqRecorder::in(r.falls, press + 1, up).empty()); // the click ends on the press sample (R-TAPW-2)
    const auto falls = SeqRecorder::in(r.falls, up, stepTick(3, 1));
    REQUIRE(!falls.empty());
    CHECK(falls[0] == serviceTickEdge(c, up, 2.35));
}

TEST_CASE("AC-R-TAPW-5.1 a first tap near the pass end records the next pass", "[seq][tapw]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    startPatternWrite(c, nullptr);
    c.press(Control::clear, stepTick(1, 9) + 3000);
    const auto tapAt = stepTick(2, 1) - c.samples(0.010);
    c.press(Control::tap, tapAt);
    c.renderUntil(tapAt + 640);
    CHECK(c.state().tapArmed);
    CHECK(c.state().recordingPass == 1); // passes counted from 0 at the run start
    CHECK(c.pattern(0, Section::A, 1).time[0] == TimeEntry::note);
    c.press(Control::tap, stepTick(2, 9) + 100);
    c.renderUntil(stepTick(3, 1) - 10);
    CHECK(c.state().tapArmed);
    CHECK(c.pattern(0, Section::A, 1).time[8] == TimeEntry::note);
    c.renderUntil(stepTick(3, 1) + 640);
    c.setInstrumentation(nullptr);
    CHECK_FALSE(c.state().tapArmed);
    // The first tap sounds pitch[0] at once; the recording pass (pass 2) has its clicks except on Step 9,
    // whose click Latch had not taken effect at the tap (the short first tap ended before Step 1).
    const auto first = r.latchAtOrAfter(tapAt);
    REQUIRE(first.has_value());
    CHECK(first->t == serviceTickEdge(c, tapAt, 1.0));
    CHECK(first->code == 23);
    int clicks = 0;
    for (const auto& l : r.latchesIn(stepTick(2, 1), stepTick(3, 1)))
        clicks += isClickCode(l.code) ? 1 : 0;
    CHECK(clicks == 7);
}

TEST_CASE("AC-R-TAPW-6.1 after the recording pass the Pattern loops from Memory", "[seq][tapw]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    const auto p = parsePattern("C E G / N N N N N N N N N N N N N N N N");
    startPatternWrite(c, &p);
    c.press(Control::clear, stepTick(1, 9) + 3000);
    c.press(Control::tap, stepTick(2, 1) + c.samples(0.020));
    c.press(Control::tap, stepTick(2, 5) + c.samples(0.020));
    c.press(Control::tap, stepTick(2, 10) + c.samples(0.020));
    c.press(Control::tap, stepTick(3, 3) + c.samples(0.020));
    c.press(Control::tap, stepTick(4, 7) - c.samples(0.020));
    c.renderUntil(stepTick(5, 1));
    c.setInstrumentation(nullptr);
    CHECK_FALSE(c.state().tapArmed);
    const auto stored = c.pattern(0, Section::A, 1);
    for (int s = 1; s <= 16; ++s)
        CHECK(stored.time[static_cast<std::size_t>(s - 1)]
              == (s == 1 || s == 5 || s == 10 ? TimeEntry::note : TimeEntry::rest));
    for (int pass = 3; pass <= 4; ++pass)
    {
        CAPTURE(pass);
        const auto latches = r.latchesIn(stepTick(pass, 1), stepTick(pass + 1, 1));
        REQUIRE(latches.size() == 3);
        const int steps[] = { 1, 5, 10 };
        const int codes[] = { 23, 27, 30 };
        for (std::size_t i = 0; i < 3; ++i)
        {
            CHECK(latches[i].code == codes[i]);
            CHECK(inOnWindow(c, static_cast<double>(stepTick(pass, steps[i])), latches[i].t));
        }
        CHECK(SeqRecorder::in(r.rises, stepTick(pass, 1), stepTick(pass + 1, 1)).size() == 3);
    }
}

TEST_CASE("AC-R-TAPW-7.1 armed without taps only the metronome sounds", "[seq][tapw]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    startPatternWrite(c, nullptr);
    const auto clearAt = stepTick(1, 4) + 2000;
    c.press(Control::clear, clearAt);
    c.renderUntil(stepTick(4, 1));
    c.setInstrumentation(nullptr);
    for (const auto& l : r.latchesIn(clearAt, stepTick(4, 1)))
        CHECK(isClickCode(l.code));
    // Pass 1 after the CLEAR: clicks on Steps 5, 7, ..., 15.
    {
        const auto rises = SeqRecorder::in(r.rises, clearAt, stepTick(2, 1));
        const auto falls = SeqRecorder::in(r.falls, clearAt + 1, stepTick(2, 1));
        REQUIRE(rises.size() == 6);
        REQUIRE(falls.size() == 6);
        for (std::size_t i = 0; i < 6; ++i)
        {
            const auto t0 = static_cast<double>(stepTick(1, 5 + 2 * static_cast<int>(i)));
            CHECK(inOnWindow(c, t0, rises[i]));
            CHECK(inOffWindow(c, t0 + tickLen, falls[i]));
        }
    }
    checkClickPass(c, r, 2, { 1, 3, 5, 7, 9, 11, 13, 15 }, 16, 6);
    checkClickPass(c, r, 3, { 1, 3, 5, 7, 9, 11, 13, 15 }, 16, 6);
}
