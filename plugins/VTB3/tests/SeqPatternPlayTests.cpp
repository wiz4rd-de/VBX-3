// 7.6 Pattern Play (R-PP), with Test Memory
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
constexpr std::int64_t pass = 96000; // 2 s at tempo 120

/** Tick 0 of Step s in pass p (0-based) of 16-Step Patterns from runAt. */
std::int64_t stepTick(int s, int p = 0) { return runAt + 480 + p * pass + (s - 1) * 6000; }
/** "During Step s": Tick 0 plus half a Step. */
std::int64_t during(int s, int p = 0) { return stepTick(s, p) + 3000; }

void selectChain(TestController& c, int first, int last, std::int64_t at)
{
    c.hold(patternKey(first), at);
    c.press(patternKey(last), at + 100);
    c.release(patternKey(first), at + 400);
}

void shiftGesture(TestController& c, int shift, std::int64_t at)
{
    c.hold(Control::pitchMode, at);
    c.press(noteKey(shift), at + 100);
    c.release(Control::pitchMode, at + 400);
}

/** Step 1 Latch voltages and Pattern numbers of the first `n` Pattern starts. */
struct Starts
{
    std::vector<int> numbers;
    std::vector<double> volts;
};

Starts starts(const SeqRecorder& r, std::size_t n)
{
    Starts s;
    for (const auto& t : r.patternStarts())
    {
        if (s.numbers.size() == n)
            break;
        s.numbers.push_back(t.number);
        const auto l = r.latchAtOrAfter(t.t);
        s.volts.push_back(l && l->t < t.t + 200 ? l->volts() : -1.0);
    }
    return s;
}

TestController& withTestMemory(TestController& c)
{
    writeTestMemory(c);
    return c;
}
} // namespace

TEST_CASE("AC-R-PP-1.1 a pending Pattern waits for the end of the pass and resets the Shift", "[seq][pp]")
{
    TestController c;
    withTestMemory(c);
    SeqRecorder r;
    c.setInstrumentation(&r);
    shiftGesture(c, 3, 100);
    c.press(Control::runStop, runAt);
    c.press(patternKey(2), during(5));
    c.render(static_cast<int>(stepTick(1, 2)));
    c.setInstrumentation(nullptr);

    const auto s = starts(r, 2);
    REQUIRE(s.numbers.size() == 2);
    CHECK(s.numbers == std::vector<int> { 1, 2 });
    CHECK_THAT(s.volts[0], WithinAbs(dacVolts(23 + 3), 0.001));
    CHECK_THAT(s.volts[1], WithinAbs(1.750, 0.001));
    CHECK(r.patternStarts()[1].t == stepTick(1, 1));
    // I-A-1 played all 16 Steps first.
    int steps = 0;
    for (const auto& t : r.stepStarts())
        if (t.number == 1 && t.t < stepTick(1, 1))
            ++steps;
    CHECK(steps == 16);
}

TEST_CASE("AC-R-PP-1.2 a Shift gesture after the selection gesture applies to the new Pattern", "[seq][pp]")
{
    for (const bool shiftLast : { true, false })
    {
        CAPTURE(shiftLast);
        TestController c;
        withTestMemory(c);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        if (shiftLast)
        {
            c.press(patternKey(3), during(3));
            shiftGesture(c, 7, during(5));
        }
        else
        {
            shiftGesture(c, 7, during(3));
            c.press(patternKey(3), during(5));
        }
        c.render(static_cast<int>(stepTick(1, 2)));
        c.setInstrumentation(nullptr);
        const auto s = starts(r, 2);
        REQUIRE(s.numbers.size() == 2);
        CHECK(s.numbers[1] == 3);
        CHECK_THAT(s.volts[1], WithinAbs(shiftLast ? 3.167 : 2.583, 0.001));
    }
}

TEST_CASE("AC-R-PP-2.1 Chains play in ascending order as a loop", "[seq][pp]")
{
    for (const auto& [a, b] : { std::pair { 1, 3 }, std::pair { 3, 1 } })
    {
        TestController c;
        withTestMemory(c);
        SeqRecorder r(static_cast<std::size_t>(pass * 6 + 2000));
        c.setInstrumentation(&r);
        selectChain(c, a, b, 100);
        c.press(Control::runStop, runAt);
        c.render(static_cast<int>(stepTick(1, 6)));
        c.setInstrumentation(nullptr);

        const auto s = starts(r, 6);
        CHECK(s.numbers == std::vector<int> { 1, 2, 3, 1, 2, 3 });
        REQUIRE(s.volts.size() == 6);
        CHECK_THAT(s.volts[0], WithinAbs(2.000, 0.001));
        CHECK_THAT(s.volts[1], WithinAbs(1.750, 0.001));
        CHECK_THAT(s.volts[2], WithinAbs(2.583, 0.001));
        // During Pattern 2: LED 2 flashes, LEDs 1 and 3 are steady.
        const auto& leds = r.at(during(4, 1)).leds;
        CHECK(isFlashing(patternLedOf(leds, 2)));
        CHECK(patternLedOf(leds, 1) == LedState::steady);
        CHECK(patternLedOf(leds, 3) == LedState::steady);
    }

    TestController c;
    selectChain(c, 3, 6, 100);
    c.render(1000);
    CHECK(c.state().selectedPattern == 3);
    CHECK(c.state().chainEnd == 0);
}

TEST_CASE("AC-R-PP-2.2 a selection made during a Chain waits for the Chain's end", "[seq][pp]")
{
    TestController c;
    withTestMemory(c);
    SeqRecorder r;
    c.setInstrumentation(&r);
    selectChain(c, 1, 2, 100);
    c.press(Control::runStop, runAt);
    c.press(patternKey(4), during(5));
    c.render(static_cast<int>(stepTick(1, 3)));
    c.setInstrumentation(nullptr);
    CHECK(starts(r, 3).numbers == std::vector<int> { 1, 2, 4 });
}

TEST_CASE("AC-R-PP-3.1 a Section key while Running switches at the end of the pass", "[seq][pp]")
{
    TestController c;
    withTestMemory(c);
    SeqRecorder r(static_cast<std::size_t>(pass * 2 + 2000));
    c.setInstrumentation(&r);
    c.press(Control::runStop, runAt);
    const auto k200At = during(3);
    c.press(Control::k200, k200At);
    c.render(static_cast<int>(stepTick(1, 1) + 6000));
    c.setInstrumentation(nullptr);

    const auto all = r.patternStarts();
    REQUIRE(all.size() == 2);
    CHECK(all[1].section == Section::B);
    CHECK(all[1].number == 1);
    const auto l = r.latchAtOrAfter(all[1].t);
    REQUIRE(l);
    CHECK_THAT(l->volts(), WithinAbs(3.000, 0.001));
    for (auto t = k200At; t < all[1].t; t += 50)
    {
        REQUIRE(ledOf(r.at(t).leds, Led::k100) == LedState::steady);
        REQUIRE(ledOf(r.at(t).leds, Led::k200) == LedState::off);
    }
    for (auto t = all[1].t; t < all[1].t + 6000; t += 50)
    {
        REQUIRE(ledOf(r.at(t).leds, Led::k200) == LedState::steady);
        REQUIRE(ledOf(r.at(t).leds, Led::k100) == LedState::off);
    }
}

TEST_CASE("AC-R-PP-4.1 PITCH MODE + Note Key sets the Shift: at once Stopped, from the next Pattern start Running",
          "[seq][pp]")
{
    SECTION("Stopped")
    {
        TestController c;
        withTestMemory(c);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.hold(Control::pitchMode, 100);
        c.press(Control::noteF, 200);
        c.render(640);
        CHECK(c.state().patternPlayShift == 5);
        const auto leds = c.leds();
        CHECK(isLit(ledOf(leds, Led::pitchMode)));
        CHECK(isLit(ledOf(leds, Led::normalMode)));
        CHECK(activeKeyLeds(leds) == std::vector<Led> { Led::noteF });
        c.release(Control::pitchMode, 700);
        c.press(Control::runStop, 1024);
        c.render(12000);
        c.setInstrumentation(nullptr);
        REQUIRE(!r.latches.empty());
        CHECK_THAT(r.latches[0].volts(), WithinAbs(2.417, 0.001));
    }
    SECTION("Running: from the next pass")
    {
        TestController c;
        withTestMemory(c);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        shiftGesture(c, 5, during(2));
        c.render(static_cast<int>(stepTick(1, 2)));
        c.setInstrumentation(nullptr);
        const auto s = starts(r, 2);
        CHECK_THAT(s.volts[0], WithinAbs(2.000, 0.001));
        CHECK_THAT(s.volts[1], WithinAbs(2.417, 0.001));
        // Within the first pass nothing is shifted: Step 2 (C Down) still Latches 1.000 V.
        const auto l2 = r.latchAtOrAfter(stepTick(2));
        REQUIRE(l2);
        CHECK_THAT(l2->volts(), WithinAbs(1.000, 0.001));
    }
    SECTION("Chain 1 to 2: the next member is shifted, and every Pattern after it")
    {
        TestController c;
        withTestMemory(c);
        SeqRecorder r;
        c.setInstrumentation(&r);
        selectChain(c, 1, 2, 100);
        c.press(Control::runStop, runAt);
        shiftGesture(c, 5, during(5));
        c.render(static_cast<int>(stepTick(1, 3)));
        c.setInstrumentation(nullptr);
        const auto s = starts(r, 3);
        CHECK(s.numbers == std::vector<int> { 1, 2, 1 });
        CHECK_THAT(s.volts[1], WithinAbs(2.167, 0.001));
        CHECK_THAT(s.volts[2], WithinAbs(2.417, 0.001));
    }
    SECTION("Chain 1 to 2: Pattern Key 3 then a Shift gesture")
    {
        TestController c;
        withTestMemory(c);
        SeqRecorder r;
        c.setInstrumentation(&r);
        selectChain(c, 1, 2, 100);
        c.press(Control::runStop, runAt);
        c.press(patternKey(3), during(3));
        shiftGesture(c, 7, during(5));
        c.render(static_cast<int>(stepTick(1, 3)));
        c.setInstrumentation(nullptr);
        const auto s = starts(r, 3);
        CHECK(s.numbers == std::vector<int> { 1, 2, 3 });
        CHECK_THAT(s.volts[1], WithinAbs(2.333, 0.001));
        CHECK_THAT(s.volts[2], WithinAbs(3.167, 0.001));
    }
}

TEST_CASE("AC-R-PP-5.1 the tuning tone is DAC code 35 + Shift while TAP is held", "[seq][pp]")
{
    std::vector<measure::Signal> outputs;
    float level = 0.0f;
    const std::int64_t tapAt = 1024;
    const std::int64_t tapLength = 24000; // 500 ms
    for (int shift = 0; shift <= 12; ++shift)
    {
        CAPTURE(shift);
        TestController c;
        ProbeRecorder probes(48000);
        c.setInstrumentation(&probes);
        shiftGesture(c, shift, 100);
        c.press(Control::tap, tapAt, static_cast<int>(tapLength));
        const auto out = c.render(static_cast<int>(tapAt + tapLength + 4800));
        c.setInstrumentation(nullptr);

        const auto& frames = probes.all();
        const auto mid = static_cast<std::size_t>(tapAt + tapLength / 2);
        CHECK(frames[mid].seq.control.cpuGate);
        CHECK(frames[mid].seq.control.dacCode == 35 + shift);
        CHECK_FALSE(frames[mid].seq.control.accent);
        if (shift == 9)
            CHECK_THAT(dacVolts(frames[mid].seq.control.dacCode), WithinAbs(3.750, 0.0005));

        const auto* main = out.getReadPointer(0);
        for (int i = 0; i < out.getNumSamples(); ++i)
            level = std::max(level, std::abs(main[i]));
        // B.2: the output's fundamental is the SAW-based value (output and SAW share the VCO). TAP is held
        // only 500 ms here, so the window is 0.2 s after the Note start to the TAP release (DECISIONS D-I-1).
        outputs.push_back(probes.voice(&VoiceProbes::saw));
    }

    // The output's fundamental needs the analog Voice (Appendix A); with the placeholder Voice the main
    // output is silent and this part is skipped (DECISIONS D-S-3).
    if (level == 0.0f)
        SKIP("fundamental needs the Voice (placeholder Voice is silent)");
    for (int shift = 0; shift <= 12; ++shift)
    {
        CAPTURE(shift);
        const double f = measure::frequencyFromCrossings(outputs[static_cast<std::size_t>(shift)], 48000.0, 8.225,
                                                         static_cast<std::size_t>(tapAt + 9600),
                                                         static_cast<std::size_t>(tapAt + tapLength));
        CHECK(std::abs(measure::cents(f, fixtures::d11[shift])) <= 2.0);
    }
}

TEST_CASE("AC-R-PP-5.2 the tuning tone's DAC code is fixed on the TAP press", "[seq][pp]")
{
    TestController c;
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.hold(Control::tap, 1000);
    c.hold(Control::pitchMode, 10000);
    c.press(Control::noteD, 10100);
    c.release(Control::pitchMode, 10500);
    const std::int64_t tapUp = 30000;
    c.release(Control::tap, tapUp);
    c.render(40000);
    c.setInstrumentation(nullptr);
    CHECK(c.state().patternPlayShift == 2);
    REQUIRE(r.latches.size() == 1);
    for (auto t = r.latches[0].t; t < tapUp; ++t)
    {
        REQUIRE(r.at(t).code == 35);
        REQUIRE(r.at(t).gate);
    }
}

TEST_CASE("AC-R-PP-6.1 CLEAR, TIME MODE, BACK, FUNCTION are ignored in Pattern Play; TAP while Running too",
          "[seq][pp]")
{
    {
        TestController c;
        SeqRecorder r(48000);
        c.setInstrumentation(&r);
        c.render(1024);
        const auto before = c.snapshot();
        c.press(Control::clear, 2000);
        c.press(Control::timeMode, 3000);
        c.press(Control::back, 4000);
        c.press(Control::function, 5000);
        c.hold(Control::function, 6000);
        c.press(Control::k9, 6200);
        c.release(Control::function, 6600);
        c.hold(patternKey(1), 7000);
        c.press(Control::clear, 7200);
        c.release(patternKey(1), 7600);
        c.renderUntil(24000); // a multiple of the 500 ms flash period from time zero
        c.setInstrumentation(nullptr);
        const auto after = c.snapshot();
        CHECK(after.memory == before.memory);
        CHECK(after.panel == before.panel);
        CHECK(after.leds == r.at(0).leds);
        CHECK(r.latches.empty());
        CHECK(r.rises.empty());
    }
    {
        const auto run = [](bool tap)
        {
            TestController c;
            SeqRecorder r;
            c.setInstrumentation(&r);
            c.press(Control::runStop, runAt);
            if (tap)
                c.press(Control::tap, during(2));
            c.render(static_cast<int>(stepTick(1, 1) + 6000));
            c.setInstrumentation(nullptr);
            return std::pair { r.latches.size(), c.snapshot() };
        };
        const auto [withTap, a] = run(true);
        const auto [without, b] = run(false);
        CHECK(withTap == without);
        CHECK(a.memory == b.memory);
        CHECK(a.panel == b.panel);
        CHECK(a.state.running == b.state.running);
    }
}
