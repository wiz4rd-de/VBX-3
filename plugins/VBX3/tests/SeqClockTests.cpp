// 7.2 Clock and host sync (R-CLK)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <set>

using namespace vbx3;
using namespace vbx3::test;

namespace
{
using Report = tmpl_test::ScriptedPlayHead::Report;

void setSyncHost(TestController& c) { c.setParameter(params::sync, 1.0f); }

/** Position the ScriptedPlayHead reports at `sample` after playing from `start` at `bpm` from ppq 0. */
double continuousPpq(std::int64_t sample, std::int64_t start, double bpm, double fs, double ppq0 = 0.0)
{
    return ppq0 + static_cast<double>(sample - start) * bpm / (60.0 * fs);
}

bool runningAt(const SeqRecorder& r, std::int64_t t) { return r.at(t).running; }
} // namespace

TEST_CASE("AC-R-CLK-1.1 the first Tick is 10 ms after the run start; passes last 6 s, 2 s, 0.8 s at tempo 40, 120, 300",
          "[seq][clock]")
{
    for (const auto& [tempo, passSeconds] : { std::pair { 40.0, 6.0 }, std::pair { 120.0, 2.0 }, std::pair { 300.0, 0.8 } })
    {
        CAPTURE(tempo);
        TestController c;
        c.setParameter(params::tempo, static_cast<float>(tempo));
        SeqRecorder r;
        c.setInstrumentation(&r);
        const std::int64_t runStart = 1000;
        c.press(Control::runStop, runStart);
        c.render(static_cast<int>(c.samples(2.5 * passSeconds + 0.1)));
        c.setInstrumentation(nullptr);

        REQUIRE(!r.ticks.empty());
        CHECK(r.ticks.front().t == runStart + 480);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() >= 3);
        for (std::size_t i = 1; i < starts.size(); ++i)
            CHECK(std::abs(static_cast<double>(starts[i].t - starts[i - 1].t) - passSeconds * 48000.0) <= 1.0);
    }
}

TEST_CASE("AC-R-CLK-1.2 a tempo change takes effect from the next Tick", "[seq][clock]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    // Run start 1068: Ticks at 1548 + n x 1000; the block boundary 2048 is 500 samples after Tick 0.
    c.press(Control::runStop, 1068);
    c.renderUntil(2048);
    c.setParameter(params::tempo, 240.0f);
    c.render(6400);
    c.setInstrumentation(nullptr);

    REQUIRE(r.ticks.size() >= 4);
    CHECK(r.ticks[0].t == 1548);
    CHECK(std::abs(static_cast<double>(r.ticks[1].t - r.ticks[0].t) - 1000.0) <= 1.0); // 20.833 ms
    CHECK(std::abs(static_cast<double>(r.ticks[2].t - r.ticks[1].t) - 500.0) <= 1.0);  // 10.417 ms
    CHECK(std::abs(static_cast<double>(r.ticks[3].t - r.ticks[2].t) - 500.0) <= 1.0);
}

TEST_CASE("AC-R-CLK-1.3 at 44.1 kHz Tick 960 is at run start + 10 ms + 20.000 s without accumulated rounding",
          "[seq][clock]")
{
    ControllerOptions options;
    options.sampleRate = 44100.0;
    TestController c(options);
    SeqRecorder r;
    c.setInstrumentation(&r);
    const std::int64_t runStart = 1000;
    c.press(Control::runStop, runStart);
    c.render(static_cast<int>(c.samples(20.2)));
    c.setInstrumentation(nullptr);

    REQUIRE(r.ticks.size() > 960);
    const double expected = static_cast<double>(runStart) + 0.010 * 44100.0 + 20.0 * 44100.0;
    CHECK(std::abs(static_cast<double>(r.ticks[960].t) - expected) <= 1.0);
}

TEST_CASE("AC-R-CLK-2.1 Sync Host follows the transport: Running from the start block, Tick on its first sample",
          "[seq][clock][host]")
{
    TestController c;
    setSyncHost(c);
    const std::int64_t start = 6400;
    c.playHead().play(start, 100.0, 0.0);
    SeqRecorder r(48000 * 3);
    c.setInstrumentation(&r);

    c.press(Control::runStop, start + 20000); // ignored
    c.renderUntil(start + 25600);
    c.setParameter(params::tempo, 300.0f); // ignored
    const std::int64_t stopAt = start + 64 * 1000;
    c.playHead().stop(stopAt);
    c.renderUntil(stopAt + 6400);
    c.setInstrumentation(nullptr);

    CHECK_FALSE(runningAt(r, start - 1));
    CHECK(runningAt(r, start));
    REQUIRE(r.ticks.size() > 20);
    CHECK(r.ticks[0].t == start);
    CHECK(r.ticks[0].step == 1);
    const auto steps = r.stepStarts();
    REQUIRE(steps.size() > 2);
    CHECK(steps[1].t == start + 7200); // 150 ms: 6 Ticks of 25 ms
    for (std::size_t i = 1; i < r.ticks.size(); ++i)
        CHECK(r.ticks[i].t - r.ticks[i - 1].t == 1200); // tempo and RUN/STOP changed nothing
    CHECK(runningAt(r, stopAt - 1));
    CHECK_FALSE(runningAt(r, stopAt));
    CHECK(r.ticks.back().t < stopAt);
}

TEST_CASE("AC-R-CLK-2.2 a transport start at 0.01 quarter note gives the first Tick at 1/24 quarter note",
          "[seq][clock][host]")
{
    TestController c;
    setSyncHost(c);
    const std::int64_t start = 6400;
    c.playHead().play(start, 100.0, 0.01);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.renderUntil(start + 9600);
    c.setInstrumentation(nullptr);

    REQUIRE(!r.ticks.empty());
    // (1/24 - 0.01) quarter notes at 100 BPM = 19 ms = 912 samples.
    CHECK(std::abs(static_cast<double>(r.ticks[0].t - start) - 912.0) <= 1.0);
    CHECK(r.ticks[0].step == 1);
    CHECK(r.ticks[0].tickInStep == 0);
}

TEST_CASE("AC-R-CLK-2.3 a position jump creates no Tick and keeps the Tick grid", "[seq][clock][host]")
{
    TestController c;
    setSyncHost(c);
    const std::int64_t start = 6400;
    const double fs = 48000.0;
    c.playHead().play(start, 100.0, 0.0);
    // Step 5 Tick 3 is Tick 27 at start + 27 x 1200; the first block boundary after it:
    const std::int64_t tick27 = start + 27 * 1200;
    const std::int64_t jumpAt = (tick27 / 64 + 1) * 64;
    c.playHead().jump(jumpAt, continuousPpq(jumpAt, start, 100.0, fs) - 4.0);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.renderUntil(start + 60000);
    c.setInstrumentation(nullptr);

    REQUIRE(r.ticks.size() > 40);
    CHECK(r.ticks[27].t == tick27);
    for (const auto& t : r.ticks)
        if (t.t == jumpAt)
            FAIL("a Tick occurred at the jump");
    int step5Ticks = 0;
    for (const auto& t : r.ticks)
        if (t.step == 5)
            ++step5Ticks;
    CHECK(step5Ticks == 6);
    for (std::size_t i = 1; i < r.ticks.size(); ++i)
        CHECK(std::abs(static_cast<double>(r.ticks[i].t - r.ticks[i - 1].t) - 1200.0) <= 1.0);
}

TEST_CASE("AC-R-CLK-2.4 after a state load the sequencer stays Stopped until the next transport start",
          "[seq][clock][host]")
{
    TestController c;
    setSyncHost(c);
    c.render(64);
    juce::MemoryBlock state;
    c.processor().getStateInformation(state);

    c.playHead().play(640, 120.0, 0.0);
    SeqRecorder r(48000 * 6);
    c.setInstrumentation(&r);
    c.renderUntil(48000);
    REQUIRE(c.state().running);
    c.processor().setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    const std::int64_t loadAt = c.now();
    c.renderUntil(loadAt + 96000);
    CHECK_FALSE(c.state().running);
    CHECK_FALSE(runningAt(r, loadAt));
    for (std::int64_t t = loadAt; t < loadAt + 96000; t += 64)
        REQUIRE_FALSE(runningAt(r, t));

    const std::int64_t stopAt = c.now() + 640;
    c.playHead().stop(stopAt);
    c.playHead().play(stopAt + 6400, 120.0, 0.0);
    c.renderUntil(stopAt + 12800);
    c.setInstrumentation(nullptr);
    CHECK(c.state().running);
    CHECK(runningAt(r, stopAt + 6400));
}

TEST_CASE("AC-R-CLK-2.5 a host loop from 4.0 back to 0.0 gives exactly one Tick on the first sample after it",
          "[seq][clock][host]")
{
    TestController c;
    setSyncHost(c);
    c.playHead().play(0, 120.0, 0.0);
    const std::int64_t loopAt = 96000; // 4 quarter notes at 120 BPM
    c.playHead().jump(loopAt, 0.0);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.renderUntil(loopAt + 4800);
    c.setInstrumentation(nullptr);

    const auto around = [&](std::int64_t from, std::int64_t to)
    {
        int n = 0;
        for (const auto& t : r.ticks)
            if (t.t >= from && t.t < to)
                ++n;
        return n;
    };
    CHECK(around(loopAt, loopAt + 1) == 1);
    CHECK(around(loopAt - 999, loopAt) == 0);
    CHECK(around(loopAt + 1, loopAt + 1000) == 0);
    CHECK(around(loopAt + 1000, loopAt + 1001) == 1);
}

TEST_CASE("AC-R-CLK-2.6 a host tempo ramp keeps exactly one Tick per 1/24 quarter note", "[seq][clock][host]")
{
    ControllerOptions options;
    options.blockSizes = { 512 };
    TestController c(options);
    setSyncHost(c);
    const double fs = 48000.0;
    // bpm(t) = 120 + 7.5 t, position(t) = 2 t + t^2 / 16 (quarter notes, t in seconds).
    c.playHead().setPositionFunction(
        [fs](juce::int64 blockStart, int)
        {
            const double t = static_cast<double>(blockStart) / fs;
            juce::AudioPlayHead::PositionInfo info;
            info.setIsPlaying(true);
            info.setBpm(120.0 + 7.5 * t);
            info.setPpqPosition(2.0 * t + t * t / 16.0);
            info.setTimeInSamples(blockStart);
            return juce::makeOptional(info);
        });
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.render(static_cast<int>(8 * fs));
    c.setInstrumentation(nullptr);

    // Final position 20 quarter notes: m = 0 .. 479.
    CHECK(r.ticks.size() == 480);
    REQUIRE(!r.ticks.empty());
    CHECK(r.ticks.front().t == 0);
    for (std::size_t i = 0; i < r.ticks.size(); ++i)
        REQUIRE(r.ticks[i].tickInStep == static_cast<int>(i % 6)); // every Step receives 6 Ticks
}

TEST_CASE("AC-R-CLK-3.1 Sync Host without a transport position runs like Sync Internal", "[seq][clock][host]")
{
    const auto ticksWith = [](int variant)
    {
        TestController c;
        if (variant > 0)
            setSyncHost(c);
        if (variant == 2)
        {
            c.playHead().setReport(0, Report::timeOnly);
            c.playHead().play(0, 100.0, 0.0); // reported as time only
        }
        c.setParameter(params::tempo, 137.0f);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, 1000);
        c.render(48000 * 2);
        c.setInstrumentation(nullptr);
        std::vector<std::int64_t> times;
        for (const auto& t : r.ticks)
            times.push_back(t.t);
        return times;
    };
    const auto internal = ticksWith(0);
    REQUIRE(internal.size() > 50);
    CHECK(internal.front() == 1480);
    CHECK(ticksWith(1) == internal); // (a) no play-head
    CHECK(ticksWith(2) == internal); // (b) time in samples only
}

TEST_CASE("AC-R-CLK-3.2 losing the transport position stops; regaining it while playing starts", "[seq][clock][host]")
{
    TestController c;
    setSyncHost(c);
    c.playHead().play(640, 120.0, 0.0);
    const std::int64_t lost = 19200;
    const std::int64_t back = 38400;
    c.playHead().setReport(lost, Report::timeOnly);
    c.playHead().setReport(back, Report::full);
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.render(48000);
    c.setInstrumentation(nullptr);

    CHECK(runningAt(r, 640));
    CHECK(runningAt(r, lost - 1));
    CHECK_FALSE(runningAt(r, lost));
    CHECK_FALSE(runningAt(r, back - 1));
    CHECK(runningAt(r, back));
}

TEST_CASE("AC-R-CLK-4.1 changing sync while Running stops on that sample", "[seq][clock]")
{
    TestController c;
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.press(Control::runStop, 1000);
    c.renderUntil(12800);
    c.setParameter(params::sync, 1.0f);
    c.render(6400);
    c.setInstrumentation(nullptr);

    CHECK(runningAt(r, 12799));
    CHECK_FALSE(runningAt(r, 12800));
    CHECK_FALSE(c.state().running);
}
