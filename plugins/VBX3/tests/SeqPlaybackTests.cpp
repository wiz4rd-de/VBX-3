// 7.3 Sequencer playback (R-SEQ)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <set>

using namespace vbx3;
using namespace vbx3::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr std::int64_t runAt = 1024;

/** Tick j of Step s of pass `pass` (0-based) of a 16-Step Sixteenth Pattern at tempo 120. */
double tickOf(const TestController& c, int s, int j, int pass = 0)
{
    return tickTime(c, runAt, s + pass * 16, j);
}

std::vector<std::int64_t> between(const std::vector<std::int64_t>& v, double from, double to)
{
    return SeqRecorder::in(v, sampleOf(from), sampleOf(to));
}

Pattern pattern(const char* notation, StepMode mode = StepMode::sixteenth, int stepCount = -1)
{
    return parsePattern(notation, mode, stepCount);
}
} // namespace

TEST_CASE("AC-R-SEQ-1.1 a 16-Step Sixteenth and a 12-Step Triplet Pattern each last 2.000 s at tempo 120",
          "[seq][playback]")
{
    for (const auto& p : { pattern("C / N"), pattern("C / N", StepMode::triplet, 12) })
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        playPattern(c, p);
        c.render(48000 * 5);
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() >= 2);
        CHECK(starts[0].t == runAt + 480);
        for (std::size_t i = 1; i < starts.size(); ++i)
            CHECK(starts[i].t - starts[i - 1].t == 96000);
        // 16 x 6 and 12 x 8 Ticks per pass.
        std::size_t perPass = 0;
        for (const auto& t : r.ticks)
            if (t.t >= starts[0].t && t.t < starts[1].t)
                ++perPass;
        CHECK(perPass == 96);
    }
}

TEST_CASE("AC-R-SEQ-1.2 with Sync Host Step 1 starts on the first sample of the run, never bar-aligned",
          "[seq][playback][host]")
{
    TestController c;
    c.setParameter(params::sync, 1.0f);
    const std::int64_t start = 6400;
    c.playHead().play(start, 120.0, 2.5);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.renderUntil(start + 24000);
    c.setInstrumentation(nullptr);
    const auto steps = r.stepStarts();
    REQUIRE(steps.size() >= 2);
    CHECK(steps[0].t == start);
    CHECK(steps[0].step == 1);
    CHECK(steps[1].step == 2);
    CHECK(steps[1].t - steps[0].t == 6000); // 6 Ticks
}

TEST_CASE("AC-R-SEQ-2.1 Notes take the next Pitch Entry; Rests use none", "[seq][playback]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, pattern("C D E F / N N R N"));
    c.render(48000 * 2);
    c.setInstrumentation(nullptr);

    const auto inStep = [&](int s) { return r.latchesIn(sampleOf(tickOf(c, s, 0)), sampleOf(tickOf(c, s + 1, 0))); };
    REQUIRE(inStep(1).size() == 1);
    CHECK_THAT(inStep(1)[0].volts(), WithinAbs(2.000, 0.001));
    REQUIRE(inStep(2).size() == 1);
    CHECK_THAT(inStep(2)[0].volts(), WithinAbs(2.167, 0.001));
    CHECK(inStep(3).empty());
    REQUIRE(inStep(4).size() == 1);
    CHECK_THAT(inStep(4)[0].volts(), WithinAbs(2.333, 0.001));
    for (const auto& l : r.latches)
        CHECK(l.code != 28);
}

TEST_CASE("AC-R-SEQ-3.1 DAC code = 23 + semitone + Shift", "[seq][playback]")
{
    const std::pair<const char*, double> cases[] = { { "C / N", 2.000 },  { "A / N", 2.750 },  { "C' / N", 3.000 },
                                                      { "C- / N", 1.000 }, { "C'+ / N", 4.000 } };
    for (const auto& [notation, volts] : cases)
    {
        CAPTURE(notation);
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        playPattern(c, pattern(notation));
        c.render(9600);
        c.setInstrumentation(nullptr);
        REQUIRE(!r.latches.empty());
        CHECK_THAT(r.latches[0].volts(), WithinAbs(volts, 0.001));
    }

    // Shift 12 set in Pattern Play on C'+: 5.000 V.
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.writePattern(0, Section::A, 2, pattern("C'+ / N"));
    c.press(patternKey(2), 64);
    c.hold(Control::pitchMode, 600);
    c.press(Control::noteCHigh, 700);
    c.release(Control::pitchMode, 1000);
    c.press(Control::runStop, 2048);
    c.render(12000);
    c.setInstrumentation(nullptr);
    REQUIRE(!r.latches.empty());
    CHECK_THAT(r.latches[0].volts(), WithinAbs(5.000, 0.001));
}

TEST_CASE("AC-R-SEQ-4.1 each Note has its own gate rise in the on-window, Latch on the same sample", "[seq][playback]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, pattern("C D / N N"));
    c.render(48000);
    c.setInstrumentation(nullptr);

    const auto rises = between(r.rises, tickOf(c, 1, 0), tickOf(c, 3, 0));
    REQUIRE(rises.size() == 2);
    CHECK(inOnWindow(c, tickOf(c, 1, 0), rises[0]));
    CHECK(inOnWindow(c, tickOf(c, 2, 0), rises[1]));
    REQUIRE(r.latches.size() >= 2);
    CHECK(r.latches[0].t == rises[0]);
    CHECK(r.latches[1].t == rises[1]);
    CHECK(r.slideOn.empty());
}

TEST_CASE("AC-R-SEQ-5.1 a Tie continues the Note: one gate pulse to Tick 3 of the last Tie Step", "[seq][playback]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, pattern("C / N T T"));
    c.render(48000 * 2);
    c.setInstrumentation(nullptr);

    const auto rises = between(r.rises, tickOf(c, 1, 0), tickOf(c, 1, 0, 1));
    const auto falls = between(r.falls, tickOf(c, 1, 0), tickOf(c, 1, 0, 1));
    REQUIRE(rises.size() == 1);
    REQUIRE(falls.size() == 1);
    CHECK(inOnWindow(c, tickOf(c, 1, 0), rises[0]));
    CHECK(inOffWindow(c, tickOf(c, 3, 3), falls[0]));
}

TEST_CASE("AC-R-SEQ-5.2 a Tie after a Rest plays as a Rest", "[seq][playback]")
{
    TestController c;
    SeqRecorder r(48000 * 3);
    c.setInstrumentation(&r);
    playPattern(c, pattern("C / N R T"));
    c.render(48000 * 3);
    c.setInstrumentation(nullptr);

    for (auto t = sampleOf(tickOf(c, 2, 0)); t < sampleOf(tickOf(c, 1, 0, 1)); ++t)
        REQUIRE_FALSE(r.at(t).gate);
}

TEST_CASE("AC-R-SEQ-6.1 gate off at Tick 3 (Sixteenth) and Tick 5 (Triplet)", "[seq][playback]")
{
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        playPattern(c, pattern("C / N"));
        c.render(48000);
        c.setInstrumentation(nullptr);
        REQUIRE(!r.falls.empty());
        CHECK(inOffWindow(c, tickOf(c, 1, 3), r.falls[0]));
        CHECK(tickOf(c, 1, 3) - tickOf(c, 1, 0) == 3000.0); // 62.5 ms
    }
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        playPattern(c, pattern("C / N", StepMode::triplet, 12));
        c.render(48000);
        c.setInstrumentation(nullptr);
        REQUIRE(!r.falls.empty());
        const double tick5 = tickTime(c, runAt, 1, 5, 120.0, 8); // 104.17 ms after Tick 0
        CHECK(inOffWindow(c, tick5, r.falls[0]));
    }
}

TEST_CASE("AC-R-SEQ-7.1 a slid Note holds the gate into the next Note; Slide Line on at its Latch", "[seq][playback]")
{
    TestController c;
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    playPattern(c, pattern("Cs G / N N"));
    c.render(48000);
    c.setInstrumentation(nullptr);

    REQUIRE(r.rises.size() >= 1);
    REQUIRE(r.falls.size() >= 1);
    CHECK(inOnWindow(c, tickOf(c, 1, 0), r.rises[0]));
    CHECK(inOffWindow(c, tickOf(c, 2, 3), r.falls[0]));
    CHECK(between(r.rises, tickOf(c, 1, 0), tickOf(c, 1, 0, 1)).size() == 1);
    REQUIRE(r.latches.size() >= 2);
    CHECK(r.latches[1].code == 30); // G
    CHECK(inOnWindow(c, tickOf(c, 2, 0), r.latches[1].t));
    REQUIRE(!r.slideOn.empty());
    CHECK(r.slideOn[0] == r.latches[1].t);
}

TEST_CASE("AC-R-SEQ-7.2 a slid Note before a Rest gets a normal gate off", "[seq][playback]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, pattern("Cs / N"));
    c.render(48000 * 3);
    c.setInstrumentation(nullptr);
    REQUIRE(!r.falls.empty());
    CHECK(inOffWindow(c, tickOf(c, 1, 3), r.falls[0]));
    CHECK(r.slideOn.empty());
}

TEST_CASE("AC-R-SEQ-7.3 a 1-Step slid Pattern holds the gate for ever", "[seq][playback]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, pattern("Cs / N", StepMode::sixteenth, 1));
    c.render(static_cast<int>(c.samples(3.0)));
    c.setInstrumentation(nullptr);
    CHECK(r.rises.size() == 1);
    CHECK(r.falls.empty());
}

TEST_CASE("AC-R-SEQ-7.4 a slide into a Pattern that turns out to start with a Rest ends at that Tick 0",
          "[seq][playback]")
{
    TestController c;
    c.writePattern(0, Section::A, 3, Pattern {});
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, pattern("C C C C C C C C C C C C C C C Cs / N x 16"));
    const double passEnd = tickOf(c, 1, 0, 1);
    c.press(patternKey(3), sampleOf(passEnd) - 240);
    c.render(48000 * 3);
    c.setInstrumentation(nullptr);

    const auto falls = between(r.falls, tickOf(c, 16, 3), passEnd + 48000);
    REQUIRE(!falls.empty());
    CHECK(inOffWindow(c, passEnd, falls[0]));
    CHECK(between(r.falls, tickOf(c, 16, 3), passEnd).empty());
}

TEST_CASE("AC-R-SEQ-8.1 the Slide Line stays on through slid Notes; equal slid pitches sound tied", "[seq][playback]")
{
    {
        TestController c;
        SeqRecorder r;
        c.setInstrumentation(&r);
        playPattern(c, pattern("Cs Gs E / N N N"));
        c.render(48000 * 3);
        c.setInstrumentation(nullptr);
        REQUIRE(r.latches.size() >= 4);
        REQUIRE(r.slideOn.size() >= 1);
        REQUIRE(r.slideOff.size() >= 1);
        CHECK(r.slideOn[0] == r.latches[1].t);
        CHECK(r.slideOff[0] == r.latches[3].t); // Step 1 of the next pass
        CHECK(inOnWindow(c, tickOf(c, 1, 0, 1), r.slideOff[0]));
    }

    const auto render = [](const char* notation)
    {
        TestController c;
        SeqRecorder r(48000 * 3);
        c.setInstrumentation(&r);
        playPattern(c, pattern(notation));
        c.render(48000 * 3);
        c.setInstrumentation(nullptr);
        return r.frames;
    };
    const auto slid = render("Cs C / N N");
    const auto tied = render("C / N T");
    REQUIRE(slid.size() == tied.size());
    for (std::size_t i = 0; i < slid.size(); ++i)
    {
        REQUIRE(slid[i].gate == tied[i].gate);
        REQUIRE(slid[i].cv == tied[i].cv);
    }
}

TEST_CASE("AC-R-SEQ-9.1 the Accent bit stays as Latched until the next Latch", "[seq][playback]")
{
    TestController c;
    SeqRecorder r(48000 * 2);
    c.setInstrumentation(&r);
    playPattern(c, pattern("Ca D / N R R N"));
    c.render(48000 * 2);
    c.setInstrumentation(nullptr);
    REQUIRE(r.latches.size() >= 2);
    const auto l1 = r.latches[0].t;
    const auto l4 = r.latches[1].t;
    CHECK(inOnWindow(c, tickOf(c, 4, 0), l4));
    CHECK_FALSE(r.at(l1 - 1).accent);
    for (auto t = l1; t < l4; ++t)
        REQUIRE(r.at(t).accent);
    CHECK_FALSE(r.at(l4).accent);
    CHECK_FALSE(r.at(sampleOf(tickOf(c, 2, 3))).gate); // gate off meanwhile
}

TEST_CASE("AC-R-SEQ-10.1 the next pass starts on the Tick after the last Step", "[seq][playback]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    playPattern(c, pattern("C / N", StepMode::sixteenth, 5));
    c.render(48000 * 2);
    c.setInstrumentation(nullptr);
    const auto starts = r.patternStarts();
    REQUIRE(starts.size() >= 3);
    std::size_t first = 0;
    std::size_t second = 0;
    for (std::size_t i = 0; i < r.ticks.size(); ++i)
    {
        if (r.ticks[i].t == starts[0].t)
            first = i;
        if (r.ticks[i].t == starts[1].t)
            second = i;
    }
    CHECK(second - first == 30);
    CHECK(starts[1].t - starts[0].t == 30000);
}

TEST_CASE("AC-R-SEQ-11.1 gate edges follow the free-running 1.8 ms Service Tick", "[seq][playback]")
{
    TestController c;
    SeqRecorder r(0, 400000);
    c.setInstrumentation(&r);
    c.press(Control::runStop, runAt);
    c.render(static_cast<int>(c.samples(60.0)));
    c.setInstrumentation(nullptr);

    REQUIRE(r.rises.size() > 280); // 10 Triggers per 2 s pass
    REQUIRE(r.falls.size() > 280);
    const double period = 0.0018 * 48000.0;
    const auto onGrid = [&](std::int64_t edge, double offsetMs)
    {
        const double base = static_cast<double>(edge) - offsetMs * 48.0;
        const double k = std::round(base / period);
        return std::abs(base - k * period) <= 1.0;
    };
    std::set<long> offsets;
    double minOffset = 1e9;
    double maxOffset = -1e9;
    std::size_t idx = 0;
    for (const auto rise : r.rises)
    {
        while (idx + 1 < r.ticks.size() && r.ticks[idx + 1].t <= rise)
            ++idx;
        const auto tick = r.ticks[idx].t;
        REQUIRE(inOnWindow(c, static_cast<double>(tick), rise));
        REQUIRE(onGrid(rise, 1.0));
        const double offsetMs = static_cast<double>(rise - tick) / 48.0;
        offsets.insert(std::lround(offsetMs * 10.0));
        minOffset = std::min(minOffset, offsetMs);
        maxOffset = std::max(maxOffset, offsetMs);
    }
    idx = 0;
    for (const auto fall : r.falls)
    {
        while (idx + 1 < r.ticks.size() && r.ticks[idx + 1].t <= fall)
            ++idx;
        REQUIRE(inOffWindow(c, static_cast<double>(r.ticks[idx].t), fall));
        REQUIRE(onGrid(fall, 2.35));
    }
    CHECK(offsets.size() >= 8);
    REQUIRE(!offsets.empty());
    CHECK(*offsets.rbegin() - *offsets.begin() >= 14); // rounded to 0.1 ms: at least 1.4 ms
    CHECK(maxOffset - minOffset >= 1.35);
}

TEST_CASE("AC-R-SEQ-12.1 Panel sounds use the Service Tick timing; a new sound retriggers", "[seq][playback]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(48000 * 2);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 64);
    const std::int64_t t = 1000;
    c.hold(Control::noteA, t);
    c.release(Control::noteA, t + 14400);
    const std::int64_t cDown = 30000, eDown = 40000, cUp = 50000, eUp = 60000;
    c.hold(Control::noteC, cDown);
    c.hold(Control::noteE, eDown);
    c.release(Control::noteC, cUp);
    c.release(Control::noteE, eUp);
    c.render(48000 * 2);
    c.setInstrumentation(nullptr);

    REQUIRE(r.rises.size() == 3);
    REQUIRE(r.falls.size() == 3);
    CHECK(r.rises[0] == serviceTickEdge(c, t, 1.0));
    CHECK(r.falls[0] == serviceTickEdge(c, t + 14400, 2.35));
    CHECK(r.slideOn.empty());
    CHECK(r.rises[1] == serviceTickEdge(c, cDown, 1.0));
    CHECK(r.falls[1] == eDown); // off on E's press sample
    CHECK(r.rises[2] == serviceTickEdge(c, eDown, 1.0));
    CHECK(r.falls[2] == serviceTickEdge(c, eUp, 2.35)); // releasing C changed nothing
}

TEST_CASE("AC-R-SEQ-13.1 the Shift in effect in Track Play and Track Write", "[seq][playback]")
{
    {
        TestController c;
        setMode(c, Mode::trackPlay);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        c.render(48000 * 5);
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() >= 2);
        CHECK(starts[1].measure == 2);
        const auto l = r.latchAtOrAfter(starts[1].t);
        REQUIRE(l);
        CHECK_THAT(l->volts(), WithinAbs(2.417, 0.001));
    }
    {
        TestController c;
        setMode(c, Mode::trackWrite);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        c.hold(Control::pitchMode, 20000);
        c.press(Control::noteDs, 20100); // candidate A-1 Shift 3
        c.release(Control::pitchMode, 20500);
        c.render(48000 * 5);
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() >= 2);
        const auto first = r.latchAtOrAfter(starts[0].t);
        const auto next = r.latchAtOrAfter(starts[1].t);
        REQUIRE(first);
        REQUIRE(next);
        CHECK_THAT(first->volts(), WithinAbs(2.000, 0.001));
        CHECK_THAT(next->volts(), WithinAbs(2.250, 0.001));
        CHECK(c.memory().measure(1, 1) == Measure {});
    }
}

TEST_CASE("AC-R-SEQ-14.1 a Stop just after Tick 0 discards the scheduled gate on", "[seq][playback]")
{
    TestController c;
    SeqRecorder r(48000 * 3);
    c.setInstrumentation(&r);
    c.press(Control::runStop, runAt);
    const auto stopAt = sampleOf(tickOf(c, 1, 0)) + 24; // 0.5 ms
    c.press(Control::runStop, stopAt);
    const auto again = stopAt + 48000;
    c.press(Control::runStop, again);
    c.render(48000 * 2);
    c.setInstrumentation(nullptr);

    for (auto t = stopAt; t < stopAt + 48000; ++t)
        REQUIRE_FALSE(r.at(t).gate);
    REQUIRE(!r.rises.empty());
    CHECK(inOnWindow(c, static_cast<double>(again + 480), r.rises[0]));
}

TEST_CASE("AC-R-SEQ-14.2 a new Panel sound while the previous gate off is pending retriggers", "[seq][playback]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 64);
    c.hold(Control::noteC, 1000);
    const std::int64_t cUp = 10000;
    const std::int64_t dDown = cUp + 48;
    const std::int64_t dUp = 30000;
    c.release(Control::noteC, cUp);
    c.hold(Control::noteD, dDown);
    c.release(Control::noteD, dUp);
    c.render(48000);
    c.setInstrumentation(nullptr);

    CHECK_FALSE(r.at(dDown).gate);
    const auto rise = serviceTickEdge(c, dDown, 1.0);
    for (auto t = dDown; t < rise; ++t)
        REQUIRE_FALSE(r.at(t).gate);
    for (auto t = rise; t < dUp; ++t)
        REQUIRE(r.at(t).gate);
    CHECK(r.at(rise).code == 25);
}
