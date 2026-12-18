// Section 6 flows (AC-F-*)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace vtb3;
using namespace vtb3::test;
using Catch::Matchers::WithinAbs;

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

// ---- AC-F-1.1 to AC-F-8.1: the flows of section 6 through Panel presses (controller of N-13, the same
// PanelInput path as the editor) -------------------------------------------------------------------

namespace
{
constexpr std::int64_t gap = 960; ///< spacing of consecutive presses (20 ms)

/** Records the sequencer Probes and the samples on which the sequencer becomes Stopped. */
class FlowRecorder final : public Instrumentation
{
public:
    void recordSample(const ProbeFrame& frame) noexcept override
    {
        seq.recordSample(frame);
        if (lastRunning && !frame.seq.running && stops.size() < stops.capacity())
            stops.push_back(frame.sampleTime);
        lastRunning = frame.seq.running;
    }

    FlowRecorder() { stops.reserve(64); }

    SeqRecorder seq;
    std::vector<std::int64_t> stops;

private:
    bool lastRunning = false;
};

/** Hold `held`, press `pressed` while it is down, release `held`. Returns the next free sample. */
std::int64_t holdAndPress(TestController& c, Control held, Control pressed, std::int64_t at)
{
    c.hold(held, at);
    c.press(pressed, at + 240);
    c.release(held, at + 720);
    return at + 2 * gap;
}

std::int64_t pressAll(TestController& c, std::initializer_list<Control> controls, std::int64_t at)
{
    for (const auto control : controls)
    {
        c.press(control, at);
        at += gap;
    }
    return at;
}

Control timeKey(TimeEntry entry)
{
    switch (entry)
    {
        case TimeEntry::note: return Control::k9;
        case TimeEntry::tie: return Control::k0;
        case TimeEntry::rest: break;
    }
    return Control::k100;
}

Led timeLed(TimeEntry entry)
{
    switch (entry)
    {
        case TimeEntry::note: return Led::k9;
        case TimeEntry::tie: return Led::k0;
        case TimeEntry::rest: break;
    }
    return Led::k100;
}

constexpr std::int64_t passLength = 96000; ///< 16 Sixteenth Steps at tempo 120, 48 kHz
} // namespace

TEST_CASE("AC-F-1.1 Following F-1 on Pattern I-A-2 (TRACK/GROUP 1, K100, Pattern Key 2) with fixture D-1 through "
          "Panel presses only, then the stored Pattern equals the fixture and playing gives gates starting on Steps "
          "1, 7, 13 with CV 2.000, 2.333, 2.583 V",
          "[flow]")
{
    TestController c;
    FlowRecorder rec;
    c.setInstrumentation(&rec);

    // 1. Stopped; MODE Pattern Write, TRACK/GROUP 1, Section A, Pattern Key 2.
    setMode(c, Mode::patternWrite);
    c.setParameter(params::trackgroup, 1.0f);
    auto t = pressAll(c, { Control::k100, patternKey(2) }, gap);
    // 2. Hold the Pattern Key and press CLEAR: the Pattern is cleared.
    t = holdAndPress(c, patternKey(2), Control::clear, t);
    // 3. The Step Count is already 16 (Pattern Clear): no FUNCTION gesture.
    // 4. PITCH MODE, the Note Keys in playing order, FUNCTION back to Normal.
    t = pressAll(c, { Control::pitchMode, Control::noteC, Control::noteE, Control::noteG, Control::function }, t);
    // 5. TIME MODE, then one K9 (Note), K0 (Tie) or K100 (Rest) per Step.
    t = pressAll(c, { Control::timeMode }, t);
    const auto d1 = fixtures::d1();
    for (const auto entry : d1.time)
        t = pressAll(c, { timeKey(entry) }, t);
    c.renderUntil(t + gap);

    CHECK(c.state().submode == Submode::normal); // R-PW-11: back to Normal after the last Step
    CHECK(c.state().selectedSection == Section::A);
    CHECK(c.state().selectedPattern == 2);
    CHECK(c.pattern(0, Section::A, 2) == d1);

    // 6. RUN/STOP: the Pattern loops.
    const auto runAt = c.now() + 100;
    c.press(Control::runStop, runAt);
    rec.seq.clearEvents();
    c.renderUntil(runAt + passLength + 6000);
    c.setInstrumentation(nullptr);

    const auto rises = SeqRecorder::in(rec.seq.rises, runAt, runAt + passLength);
    REQUIRE(rises.size() == 3);
    const int steps[] = { 1, 7, 13 };
    const double volts[] = { 2.000, 2.333, 2.583 };
    for (std::size_t i = 0; i < 3; ++i)
    {
        CAPTURE(i);
        CHECK(inOnWindow(c, tickTime(c, runAt, steps[i], 0), rises[i]));
        const auto latch = rec.seq.latchAtOrAfter(sampleOf(tickTime(c, runAt, steps[i], 0)));
        REQUIRE(latch.has_value());
        CHECK(latch->t == rises[i]);
        CHECK_THAT(latch->volts(), WithinAbs(volts[i], 0.0005));
    }
}

TEST_CASE("AC-F-2.1 Given D-4 written without Accent or Slide flags (Memory access), following F-2, then Accent is on "
          "Pitch Entry 3 and Slide on Pitch Entry 4 only, and time-check TAPs show the 16 Time Entries of D-4 in order",
          "[flow]")
{
    TestController c;
    auto plain = fixtures::d4();
    for (auto& entry : plain.pitch)
        entry.accent = entry.slide = false;
    c.writePattern(0, Section::A, 2, plain);
    setMode(c, Mode::patternWrite);

    // 1. Stopped, Pattern Write, Pattern selected. PITCH MODE.
    auto t = pressAll(c, { patternKey(2), Control::pitchMode }, gap);
    // 2. TAP twice: entries 1 and 2 sound in turn.
    t = pressAll(c, { Control::tap, Control::tap }, t);
    // 3. Hold TAP, K100 (Accent of entry 3), release; hold TAP, K200 (Slide of entry 4), release.
    t = holdAndPress(c, Control::tap, Control::k100, t);
    t = holdAndPress(c, Control::tap, Control::k200, t);
    // 4. FUNCTION.
    t = pressAll(c, { Control::function }, t);
    c.renderUntil(t);

    CHECK(c.state().submode == Submode::normal);
    const auto written = c.pattern(0, Section::A, 2);
    CHECK(written == fixtures::d4());
    for (std::size_t i = 0; i < written.pitch.size(); ++i)
    {
        CAPTURE(i);
        CHECK(written.pitch[i].accent == (i == 2));
        CHECK(written.pitch[i].slide == (i == 3));
    }

    // 5. TIME MODE, then one TAP per Step: each shows that Step's entry on the LED of K9, K0 or K100.
    t = pressAll(c, { Control::timeMode }, t);
    c.renderUntil(t);
    REQUIRE(c.state().submode == Submode::time);
    for (std::size_t s = 0; s < 16; ++s)
    {
        CAPTURE(s);
        c.press(Control::tap, t);
        c.renderUntil(t + 128); // while TAP is down
        const auto active = activeKeyLeds(c.leds());
        REQUIRE(active.size() == 1);
        CHECK(active[0] == timeLed(fixtures::d4().time[s]));
        CHECK(ledOf(c.leds(), active[0]) == LedState::steady);
        t += gap;
        c.renderUntil(t);
    }
    CHECK(c.state().submode == Submode::normal); // R-PW-11 after the 16th TAP
    CHECK(c.pattern(0, Section::A, 2) == fixtures::d4());
}

TEST_CASE("AC-F-3.1 Given slots holding the pitches of D-3, following F-3 (RUN/STOP; CLEAR during Step 9; Pattern Key "
          "1 held throughout the next pass; TAP presses 15 ms after the Tick 0 of each Note Step of D-3), then the "
          "stored time data equals fixture D-3",
          "[flow]")
{
    TestController c;
    auto pitchesOnly = fixtures::d3();
    pitchesOnly.time.fill(TimeEntry::rest);
    c.writePattern(0, Section::A, 2, pitchesOnly);
    setMode(c, Mode::patternWrite);
    c.press(patternKey(2), gap);

    // 1. RUN/STOP.
    const std::int64_t runAt = 4 * gap;
    c.press(Control::runStop, runAt);
    // 2. CLEAR during Step 9: time data erased, metronome on.
    c.press(Control::clear, sampleOf(tickTime(c, runAt, 9, 0)) + 3000);
    // 3. Tap in time; Pattern Key 1 held throughout the next pass sustains each Note to the next tap.
    const auto pass2 = [&](int step) { return sampleOf(tickTime(c, runAt, 16 + step, 0)); };
    c.hold(patternKey(1), pass2(1) - 3000);
    for (int step = 1; step <= 16; ++step)
        if (fixtures::d3().time[static_cast<std::size_t>(step - 1)] == TimeEntry::note)
            c.press(Control::tap, pass2(step) + c.samples(0.015));
    c.release(patternKey(1), pass2(17) + 3000);
    // 4. The pass in which the first tap fell ends: tap writing ends and the Pattern loops.
    c.renderUntil(pass2(17) + 6000);

    CHECK(c.state().running);
    CHECK_FALSE(c.state().tapArmed);
    CHECK(c.pattern(0, Section::A, 2) == fixtures::d3());
}

TEST_CASE("AC-F-4.1 Given Test Memory, when Pattern Key 1 is held and 2 pressed, RUN/STOP pressed, Pattern Key 3 "
          "pressed during the first pass of Pattern 1, PITCH MODE + G during the first pass of Pattern 3, and "
          "RUN/STOP during the third pass of Pattern 3, then Step 1 Latches 2.000, 1.750, 2.583, 3.167, 3.167 V and "
          "play stops on the press sample",
          "[flow]")
{
    TestController c;
    FlowRecorder rec;
    c.setInstrumentation(&rec);
    writeTestMemory(c);

    // 1. Stopped, Pattern Play: Chain 1 to 2.
    holdAndPress(c, patternKey(1), patternKey(2), gap);
    // 2. RUN/STOP.
    const std::int64_t runAt = 4 * gap;
    c.press(Control::runStop, runAt);
    const auto passStart = [&](int pass) { return sampleOf(tickTime(c, runAt, 1 + 16 * pass, 0)); };
    // 3. Pattern Key 3 during the first pass of Pattern 1; PITCH MODE + G during the first pass of Pattern 3.
    c.press(patternKey(3), passStart(0) + 30000);
    holdAndPress(c, Control::pitchMode, Control::noteG, passStart(2) + 30000);
    // 4. Stop during the third pass of Pattern 3.
    const auto stopAt = passStart(4) + 30001;
    c.press(Control::runStop, stopAt);
    c.renderUntil(stopAt + 4800);
    c.setInstrumentation(nullptr);

    const auto starts = rec.seq.patternStarts();
    REQUIRE(starts.size() == 5);
    const int numbers[] = { 1, 2, 3, 3, 3 };
    const double volts[] = { 2.000, 1.750, 2.583, 3.167, 3.167 };
    for (std::size_t i = 0; i < 5; ++i)
    {
        CAPTURE(i);
        CHECK(starts[i].t == passStart(static_cast<int>(i)));
        CHECK(starts[i].number == numbers[i]);
        const auto latch = rec.seq.latchAtOrAfter(starts[i].t);
        REQUIRE(latch.has_value());
        CHECK(inOnWindow(c, tickTime(c, runAt, 1 + 16 * static_cast<int>(i), 0), latch->t));
        CHECK_THAT(latch->volts(), WithinAbs(volts[i], 0.0005));
    }
    REQUIRE(rec.stops.size() == 1);
    CHECK(rec.stops[0] == stopAt);
    CHECK_FALSE(c.state().running);
}

TEST_CASE("AC-F-5.1 Following F-5, then 220.0 Hz within 2 cents at tuning 0, and higher when tuning is raised", "[flow]")
{
    const auto tuningTone = [](float tuning)
    {
        TestController c;
        c.setParameter(params::tuning, tuning);
        // 1. Stopped, Pattern Play: hold PITCH MODE, press A, release.
        holdAndPress(c, Control::pitchMode, Control::noteA, gap);
        // 2. TAP: the tuning tone sounds while TAP is down.
        const std::int64_t tapAt = 4 * gap;
        const auto tapLength = c.samples(1.3);
        ProbeRecorder probes(static_cast<std::size_t>(tapLength) + 1000, tapAt, tapAt + tapLength);
        c.setInstrumentation(&probes);
        c.press(Control::tap, tapAt, static_cast<int>(tapLength));
        const auto out = c.renderUntil(tapAt + tapLength + 4800);
        c.setInstrumentation(nullptr);
        CHECK(c.state().patternPlayShift == 9);

        double peak = 0.0;
        for (int i = 0; i < out.getNumSamples(); ++i)
            peak = std::max(peak, static_cast<double>(std::abs(out.getSample(0, i))));
        CHECK(peak > 0.01);

        // B.2: SAW rising through 8.225 V over 1.0 s starting 0.2 s after the Note start.
        const auto saw = probes.voice(&VoiceProbes::saw);
        const auto start = static_cast<std::size_t>(c.samples(0.2));
        return measure::frequencyFromCrossings(saw, 48000.0, 8.225, start, start + static_cast<std::size_t>(c.samples(1.0)));
    };

    const double centred = tuningTone(0.0f);
    CHECK(std::abs(measure::cents(centred, 220.0)) <= 2.0);
    // 3. Turn TUNING: higher (+0.1 is +70 cents, A-2).
    const double raised = tuningTone(0.1f);
    CHECK(measure::cents(raised, centred) > 50.0);
}

namespace
{
void writeD10Patterns(TestController& c)
{
    c.editMemory(
        [](Memory& m, PanelState&)
        {
            m.pattern(0, Section::A, 1) = fixtures::d1();
            m.pattern(0, Section::A, 2) = fixtures::d2();
        });
}

const Measure d10[] = { { Section::A, 1, 0 }, { Section::A, 2, 0 }, { Section::A, 2, 5 }, { Section::A, 1, 7 } };
} // namespace

TEST_CASE("AC-F-6.1 Given I-A-1 = D-1 and I-A-2 = D-2, following F-6 with fixture D-10 through Panel presses only, "
          "then Track 1 holds those 4 Measures with D.C. Measure 4",
          "[flow]")
{
    TestController c;
    writeD10Patterns(c);
    setMode(c, Mode::trackWrite);
    c.setParameter(params::trackgroup, 1.0f);

    // 1. Stopped, Track Write, Track 1: CLEAR (bar reset).
    auto t = pressAll(c, { Control::clear }, gap);
    // 2. RUN/STOP: the stored Pattern of the current Measure loops.
    t = pressAll(c, { Control::runStop }, t);
    // 3. to 5. per Measure: Pattern Key, optional Shift, CLEAR (D.C. arm) on the last one, TAP.
    t = pressAll(c, { patternKey(1), Control::tap }, t);                            // A-1
    t = pressAll(c, { patternKey(2), Control::tap }, t);                            // A-2
    t = pressAll(c, { patternKey(2) }, t);                                          // A-2 Shift 5 (F)
    t = holdAndPress(c, Control::pitchMode, Control::noteF, t);
    t = pressAll(c, { Control::tap }, t);
    t = pressAll(c, { patternKey(1) }, t);                                          // A-1 Shift 7 (G), D.C.
    t = holdAndPress(c, Control::pitchMode, Control::noteG, t);
    t = pressAll(c, { Control::clear, Control::tap }, t);
    // 6. RUN/STOP when finished.
    t = pressAll(c, { Control::runStop }, t);
    c.renderUntil(t);

    CHECK_FALSE(c.state().running);
    const auto memory = c.memory();
    for (int m = 1; m <= 4; ++m)
    {
        CAPTURE(m);
        CHECK(memory.measure(1, m) == d10[m - 1]);
    }
    CHECK(memory.track(1).dcMeasure == 4);
}

TEST_CASE("AC-F-7.1 Following F-7 on that Track, then Measures play 1, 2, 3, 4, 1 with Step 1 CV 2.000, 1.750, 2.167, "
          "2.583, 2.000 V and the LEDs of Pattern Keys 1, 2, 2, 1, 1 flash in turn",
          "[flow]")
{
    TestController c;
    FlowRecorder rec;
    c.setInstrumentation(&rec);
    writeD10Patterns(c);
    c.editMemory(
        [](Memory& m, PanelState&)
        {
            for (int i = 1; i <= 4; ++i)
                m.measure(1, i) = d10[i - 1];
            m.track(1).dcMeasure = 4;
        });

    // 1. Stopped, Track Play, Track 1, CLEAR.
    setMode(c, Mode::trackPlay);
    c.setParameter(params::trackgroup, 1.0f);
    c.press(Control::clear, gap);
    // 2. RUN/STOP.
    const std::int64_t runAt = 4 * gap;
    c.press(Control::runStop, runAt);

    const int measures[] = { 1, 2, 3, 4, 1 };
    const int patternKeys[] = { 1, 2, 2, 1, 1 };
    const double volts[] = { 2.000, 1.750, 2.167, 2.583, 2.000 };
    for (int i = 0; i < 5; ++i)
    {
        CAPTURE(i);
        // Mid-Measure: the Pattern Key LED of the Measure now playing flashes, no other Pattern Key LED does.
        c.renderUntil(sampleOf(tickTime(c, runAt, 1 + 16 * i, 0)) + passLength / 2);
        const auto leds = c.leds();
        for (int n = 1; n <= 8; ++n)
        {
            CAPTURE(n);
            CHECK(isFlashing(patternLedOf(leds, n)) == (n == patternKeys[i]));
        }
        CHECK(c.state().currentMeasure == measures[i]);
    }
    c.setInstrumentation(nullptr);

    const auto starts = rec.seq.patternStarts();
    REQUIRE(starts.size() == 5);
    for (std::size_t i = 0; i < 5; ++i)
    {
        CAPTURE(i);
        CHECK(starts[i].measure == measures[i]);
        CHECK(starts[i].number == patternKeys[i]);
        const auto latch = rec.seq.latchAtOrAfter(starts[i].t);
        REQUIRE(latch.has_value());
        CHECK_THAT(latch->volts(), WithinAbs(volts[i], 0.0005));
    }
}

TEST_CASE("AC-F-8.1 Given Track 1 = A-1 to A-5, D.C. 5, Segno 1, Track Write, Stopped, when Measure entry, DEL, INS, "
          "then RUN/STOP, Pattern Key 3, TAP, BACK, RUN/STOP, then the Track is edited as F-8 describes",
          "[flow]")
{
    const auto given = [](TestController& c)
    {
        c.editMemory(
            [](Memory& m, PanelState&)
            {
                for (int i = 1; i <= 5; ++i)
                    m.measure(1, i) = Measure { Section::A, static_cast<std::uint8_t>(i), 0 };
                m.track(1).dcMeasure = 5;
                m.track(1).segnoMeasure = 1;
            });
        setMode(c, Mode::trackWrite);
        c.setParameter(params::trackgroup, 1.0f);
    };
    const auto trackIs = [](TestController& c, std::initializer_list<int> numbers, int dc)
    {
        const auto memory = c.memory();
        int m = 1;
        for (const int n : numbers)
        {
            CAPTURE(m);
            CHECK(memory.measure(1, m) == Measure { Section::A, static_cast<std::uint8_t>(n), 0 });
            ++m;
        }
        CHECK(memory.track(1).dcMeasure == dc);
    };

    TestController c;
    given(c);
    // (1) FUNCTION held, Pattern Key 3, released: current Measure 3.
    auto t = holdAndPress(c, Control::function, patternKey(3), gap);
    c.renderUntil(t);
    CHECK(c.state().currentMeasure == 3);
    // (2) FUNCTION held, C# (DEL), released.
    t = holdAndPress(c, Control::function, Control::noteCs, t);
    c.renderUntil(t);
    trackIs(c, { 1, 2, 4, 5 }, 4);
    // (3) FUNCTION held, D# (INS), released.
    t = holdAndPress(c, Control::function, Control::noteDs, t);
    c.renderUntil(t);
    trackIs(c, { 1, 2, 4, 4, 5 }, 5);
    // (4) RUN/STOP, Pattern Key 3, TAP, BACK, RUN/STOP.
    t = pressAll(c, { Control::runStop, patternKey(3), Control::tap, Control::back, Control::runStop }, t);
    c.renderUntil(t);
    CHECK_FALSE(c.state().running);
    trackIs(c, { 1, 2, 3, 4, 5 }, 5);
    CHECK(c.memory().track(1).segnoMeasure == 4);
    CHECK(c.state().currentMeasure == 4);

    SECTION("(1) and (2) in one FUNCTION hold (3, then C#) give the same result")
    {
        TestController one;
        given(one);
        one.hold(Control::function, gap);
        one.press(patternKey(3), gap + 240);
        one.press(Control::noteCs, gap + 720);
        one.release(Control::function, gap + 1200);
        one.renderUntil(gap + 2400);
        CHECK(one.state().currentMeasure == 3);
        trackIs(one, { 1, 2, 4, 5 }, 4);
    }
}
