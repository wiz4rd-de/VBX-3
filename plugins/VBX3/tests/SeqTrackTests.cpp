// 7.7 to 7.9 Tracks (R-TR, R-TW, R-TP)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "SeqTestSupport.h"

#include <initializer_list>
#include <memory>

using namespace vbx3;
using namespace vbx3::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr std::int64_t runStart = 1024;
constexpr std::int64_t measureLen = 96000; // a 16-Step Sixteenth Pattern at tempo 120

/** Tick 0 of Step s of the n-th Pattern pass (1-based) since the run start (16-Step Sixteenth). */
std::int64_t passTick(int n, int s = 1) { return runStart + 480 + (n - 1) * measureLen + (s - 1) * 6000; }

/** Test Memory, Mode, optional current Measure. */
void setup(TestController& c, Mode mode, int currentMeasure = 0)
{
    writeTestMemory(c);
    if (currentMeasure > 0)
        c.editMemory([currentMeasure](Memory&, PanelState& p)
                     { p.currentMeasure = static_cast<std::uint16_t>(currentMeasure); });
    setMode(c, mode);
}

void setTrackgroup(TestController& c, int position)
{
    c.setParameter(params::trackgroup, static_cast<float>(position));
}

/** Holds FUNCTION at `at`, presses `keys` 500 samples apart; FUNCTION stays held. Returns the time after the
    last press. */
std::int64_t functionEntry(TestController& c, std::int64_t at, std::initializer_list<Control> keys)
{
    c.hold(Control::function, at);
    auto t = at + 500;
    for (const auto k : keys)
    {
        c.press(k, t, 200);
        t += 500;
    }
    return t;
}

/** Enters a Measure number with FUNCTION and releases FUNCTION. */
std::int64_t enterMeasure(TestController& c, std::int64_t at, std::initializer_list<Control> keys)
{
    const auto t = functionEntry(c, at, keys);
    c.release(Control::function, t);
    return t + 100;
}

Led ledOfDigit(int d)
{
    if (d == 9)
        return Led::k9;
    if (d == 0)
        return Led::k0;
    return static_cast<Led>(noteKeyValue(patternKey(d)));
}

std::vector<int> measureOrder(const SeqRecorder& r, std::int64_t from)
{
    std::vector<int> out;
    for (const auto& t : r.patternStarts())
        if (t.t >= from)
            out.push_back(t.measure);
    return out;
}

void writeMeasures(TestController& c, int track, std::initializer_list<Measure> measures, int dc, int segno)
{
    c.editMemory(
        [&](Memory& m, PanelState&)
        {
            int i = 1;
            for (const auto& x : measures)
                m.measure(track, i++) = x;
            m.track(track) = TrackMarkers { static_cast<std::uint16_t>(dc), static_cast<std::uint16_t>(segno) };
        });
}

Measure A(int n, int shift = 0)
{
    return Measure { Section::A, static_cast<std::uint8_t>(n), static_cast<std::uint8_t>(shift) };
}

/** Step 1 Latch of the pass starting at Tick `t`. */
double step1Volts(const SeqRecorder& r, std::int64_t t)
{
    const auto l = r.latchAtOrAfter(t);
    REQUIRE(l.has_value());
    CHECK(l->t < t + 200);
    return l->volts();
}
} // namespace

// ---- 7.7 ---------------------------------------------------------------------------------------------

TEST_CASE("AC-R-TR-1.1 CLEAR resets the current Measure while Stopped", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackPlay, 2);
    c.render(640);
    REQUIRE(c.state().currentMeasure == 2);
    c.press(Control::clear, 1000);
    c.render(1280);
    CHECK(c.state().currentMeasure == 1);
    CHECK(c.panel().currentMeasure == 1);
}

TEST_CASE("AC-R-TR-2.1 Measure number entry", "[seq][track]")
{
    const Control k1 = patternKey(1), k2 = patternKey(2), k3 = patternKey(3), k5 = patternKey(5);
    const struct
    {
        std::initializer_list<Control> keys;
        int value;
    } cases[] = { { { Control::k100, k3, k1 }, 131 },
                  { { k5, k5 }, 55 },
                  { { Control::k100, k1 }, 101 },
                  { { k1, Control::k0 }, 10 },
                  { { k1, k2, k3 }, 23 } };
    for (const auto& k : cases)
    {
        CAPTURE(k.value);
        TestController c;
        setup(c, Mode::trackWrite);
        const auto t = functionEntry(c, 1000, k.keys);
        c.renderUntil(t + 64);
        CHECK(c.state().measureEntryValue == k.value);
        const int units = k.value % 10;
        const int tens = (k.value / 10) % 10;
        // R-LED-7: the units digit flashes; equal to a shown tens digit it starts with 500 ms steady.
        if (tens == units)
            CHECK(ledOf(c.leds(), ledOfDigit(units)) == LedState::steady);
        else
            CHECK(isFlashing(ledOf(c.leds(), ledOfDigit(units))));
    }
}

TEST_CASE("AC-R-TR-3.1 an entered Measure applies only when valid", "[seq][track]")
{
    {
        TestController c;
        setup(c, Mode::trackWrite);
        setTrackgroup(c, 7);
        auto t = enterMeasure(c, 1000, { patternKey(6), patternKey(4) });
        c.renderUntil(t + 640);
        CHECK(c.state().currentMeasure == 64);
        t = enterMeasure(c, t + 1000, { patternKey(6), patternKey(5) });
        c.renderUntil(t + 640);
        CHECK(c.state().currentMeasure == 64);
        t = enterMeasure(c, t + 1000, { Control::k0 });
        c.renderUntil(t + 640);
        CHECK(c.state().currentMeasure == 64);
    }
    {
        TestController c;
        setup(c, Mode::trackPlay);
        const auto t = enterMeasure(c, 1000, { patternKey(3) });
        c.renderUntil(t + 640);
        CHECK(c.state().currentMeasure == 1);
    }
}

TEST_CASE("AC-R-TR-4.1 FUNCTION shows the current Measure while Running", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackPlay);
    SeqRecorder r(48000 * 6);
    c.setInstrumentation(&r);
    c.press(Control::runStop, runStart);
    c.hold(Control::function, passTick(1, 3));
    c.release(Control::function, passTick(1, 15));
    c.hold(Control::function, passTick(2, 3));
    c.release(Control::function, passTick(2, 15));
    c.renderUntil(passTick(3));
    c.setInstrumentation(nullptr);
    for (int m = 1; m <= 2; ++m)
    {
        CAPTURE(m);
        bool on = false, off = false;
        for (auto t = passTick(m, 3) + 64; t < passTick(m, 15); t += 100)
        {
            const auto& f = r.at(t);
            REQUIRE(f.measure == m);
            const auto active = activeKeyLeds(f.leds);
            REQUIRE(active.size() == 1);
            CHECK(active[0] == ledOfDigit(m));
            CHECK(isFlashing(f.leds[static_cast<std::size_t>(index(active[0]))]));
            on = on || f.leds[static_cast<std::size_t>(index(active[0]))] == LedState::flashingOn;
            off = off || f.leds[static_cast<std::size_t>(index(active[0]))] == LedState::flashingOff;
        }
        CHECK(on);
        CHECK(off);
    }
}

TEST_CASE("AC-R-TR-5.1 PITCH MODE shows the current Measure's Shift", "[seq][track]")
{
    for (const int m : { 2, 1 })
    {
        CAPTURE(m);
        TestController c;
        setup(c, Mode::trackPlay, m);
        c.hold(Control::pitchMode, 1000);
        c.renderUntil(1640);
        const auto leds = c.leds();
        CHECK(activeKeyLeds(leds) == std::vector<Led> { m == 2 ? Led::noteF : Led::noteC });
        CHECK(isLit(ledOf(leds, m == 2 ? Led::noteF : Led::noteC)));
        CHECK(isLit(ledOf(leds, Led::pitchMode)));
    }
}

TEST_CASE("AC-R-TR-6.1 FUNCTION + CLEAR / BACK show the D.C. and Segno Measures", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackPlay, 3);
    c.setDcMeasure(1, 12);
    c.setSegnoMeasure(1, 5);
    c.editMemory([](Memory&, PanelState& p) { p.currentMeasure = 3; });
    c.hold(Control::function, 1000);
    c.hold(Control::clear, 2000);
    c.renderUntil(2000 + 6400);
    {
        const auto leds = c.leds();
        CHECK(activeKeyLeds(leds).size() == 2);
        CHECK(ledOf(leds, ledOfDigit(1)) == LedState::steady);
        CHECK(isFlashing(ledOf(leds, ledOfDigit(2))));
        CHECK(c.state().currentMeasure == 3);
    }
    c.release(Control::clear, 9000);
    c.hold(Control::back, 10000);
    c.renderUntil(10000 + 6400);
    {
        const auto leds = c.leds();
        CHECK(activeKeyLeds(leds) == std::vector<Led> { ledOfDigit(5) });
        CHECK(isFlashing(ledOf(leds, ledOfDigit(5))));
    }
    c.release(Control::back, 17000);
    c.release(Control::function, 18000);
    c.renderUntil(20000);
    CHECK(c.state().currentMeasure == 3);
    CHECK(c.memory().track(1) == TrackMarkers { 12, 5 });
}

TEST_CASE("AC-R-TR-7.1 a new run starts at Step 1 of the current Measure", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackPlay);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::runStop, runStart);
    const auto stopAt = passTick(2, 7) + 3000;
    c.press(Control::runStop, stopAt);
    const std::int64_t again = stopAt + 4800;
    c.press(Control::runStop, again);
    c.renderUntil(again + 48000);
    c.setInstrumentation(nullptr);
    std::vector<TickRecord> after;
    for (const auto& t : r.ticks)
        if (t.t >= again)
            after.push_back(t);
    REQUIRE(!after.empty());
    CHECK(after[0].measure == 2);
    CHECK(after[0].step == 1);
    CHECK(after[0].tickInStep == 0);
    CHECK(after[0].t == again + 480);
    CHECK_THAT(step1Volts(r, after[0].t), WithinAbs(2.417, 1e-3));
}

TEST_CASE("AC-R-TR-8.1 a Track change resets a Measure beyond the Run-on Limit", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackWrite, 100);
    c.render(640);
    REQUIRE(c.state().currentMeasure == 100);
    setTrackgroup(c, 7);
    c.render(640);
    CHECK(c.state().currentMeasure == 1);
    CHECK(c.state().playingTrack == 7);
}

TEST_CASE("AC-R-TR-9.1 Stopped Track Write ignores Panel keys without FUNCTION", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackWrite);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.render(640);
    const auto before = c.snapshot();
    c.press(patternKey(3), 1000);
    c.press(Control::k200, 2000);
    c.press(Control::tap, 3000);
    c.hold(Control::pitchMode, 4000);
    c.press(Control::noteG, 4500);
    c.release(Control::pitchMode, 5000);
    c.render(9600);
    c.setInstrumentation(nullptr);
    const auto after = c.snapshot();
    CHECK(after.memory == before.memory);
    CHECK(after.panel == before.panel);
    CHECK(after.state.currentMeasure == 1);
    CHECK_FALSE(after.state.candidate.valid());
    CHECK(r.latches.empty());
}

// ---- 7.8 ---------------------------------------------------------------------------------------------

TEST_CASE("AC-R-TW-1.1 Track Write loops the current Measure", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackWrite);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::runStop, runStart);
    c.renderUntil(passTick(4) - 100);
    c.setInstrumentation(nullptr);
    const auto starts = r.patternStarts();
    REQUIRE(starts.size() == 3);
    for (const auto& t : starts)
    {
        CHECK(t.group == 0);
        CHECK(t.section == Section::A);
        CHECK(t.number == 1);
        CHECK(t.measure == 1);
        CHECK_THAT(step1Volts(r, t.t), WithinAbs(2.000, 1e-3));
    }
    CHECK(c.state().currentMeasure == 1);
}

TEST_CASE("AC-R-TW-2.1 the candidate takes effect at the end of the pass", "[seq][track]")
{
    SECTION("Pattern Key 2")
    {
        TestController c;
        setup(c, Mode::trackWrite);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runStart);
        c.press(patternKey(2), passTick(1, 3) + 3000);
        c.renderUntil(passTick(3) - 100);
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() == 2);
        CHECK(starts[0].number == 1);
        CHECK(starts[1].number == 2);
        CHECK(starts[1].t == passTick(2));
        CHECK_THAT(step1Volts(r, starts[1].t), WithinAbs(1.750, 1e-3));
        CHECK(c.memory().measure(1, 1) == A(1));
        CHECK(c.state().currentMeasure == 1);
    }
    SECTION("K200")
    {
        TestController c;
        setup(c, Mode::trackWrite);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runStart);
        c.press(Control::k200, passTick(1, 3) + 3000);
        c.renderUntil(passTick(3) - 100);
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() == 2);
        CHECK(starts[1].section == Section::B);
        CHECK(starts[1].number == 1);
        CHECK_THAT(step1Volts(r, starts[1].t), WithinAbs(3.000, 1e-3));
        CHECK(c.panel().selectedSection == Section::A);
        CHECK(c.state().selectedSection == Section::A);
        CHECK(c.state().candidate == SelectionRef { Section::B, 1, 1, 0 });
    }
    SECTION("Measure 1 stored as B-3, Pattern Key 1")
    {
        TestController c;
        setup(c, Mode::trackWrite);
        c.writeMeasure(1, 1, Measure { Section::B, 3, 0 });
        c.press(Control::runStop, runStart);
        c.press(patternKey(1), passTick(1, 3) + 3000);
        c.renderUntil(passTick(1, 5));
        CHECK(c.state().candidate == SelectionRef { Section::B, 1, 1, 0 });
    }
}

TEST_CASE("AC-R-TW-3.1 PITCH MODE + Note Key sets the candidate's Shift", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackWrite);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::runStop, runStart);
    c.press(patternKey(2), passTick(1, 3));
    c.renderUntil(passTick(2, 2));
    const auto before = c.memory();
    c.hold(Control::pitchMode, passTick(2, 5));
    c.press(Control::noteG, passTick(2, 6));
    c.release(Control::pitchMode, passTick(2, 7));
    c.renderUntil(passTick(4) - 100);
    c.setInstrumentation(nullptr);
    CHECK_THAT(step1Volts(r, passTick(2)), WithinAbs(1.750, 1e-3));
    CHECK_THAT(step1Volts(r, passTick(3)), WithinAbs(2.333, 1e-3));
    CHECK(c.memory() == before);
    CHECK(c.state().candidate == SelectionRef { Section::A, 2, 2, 7 });
}

TEST_CASE("AC-R-TW-4.1 TAP writes the candidate and advances the Measure", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackWrite);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::runStop, runStart);
    c.press(patternKey(2), passTick(1, 3));
    c.hold(Control::pitchMode, passTick(1, 5));
    c.press(Control::noteG, passTick(1, 6));
    c.release(Control::pitchMode, passTick(1, 7));
    c.press(Control::tap, passTick(2, 5));
    c.renderUntil(passTick(2, 6));
    CHECK(c.memory().measure(1, 1) == A(2, 7));
    CHECK(c.state().currentMeasure == 2);
    CHECK_FALSE(c.state().candidate.valid());
    c.press(Control::tap, passTick(3, 5));
    c.renderUntil(passTick(4) - 100);
    c.setInstrumentation(nullptr);
    CHECK_THAT(step1Volts(r, passTick(2)), WithinAbs(2.333, 1e-3)); // A-2 Shift 7 looping
    CHECK_THAT(step1Volts(r, passTick(3)), WithinAbs(2.417, 1e-3)); // Measure 2: A-1 Shift 5
    CHECK(c.memory().measure(1, 2) == A(1, 5));
    CHECK(c.state().currentMeasure == 3);
}

TEST_CASE("AC-R-TW-4.2 TAP writes a Chain candidate to consecutive Measures", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackWrite, 4);
    c.press(Control::runStop, runStart);
    c.hold(patternKey(1), passTick(1, 2));
    c.press(patternKey(3), passTick(1, 3));
    c.release(patternKey(1), passTick(1, 4));
    c.hold(Control::pitchMode, passTick(1, 5));
    c.press(Control::noteD, passTick(1, 6));
    c.release(Control::pitchMode, passTick(1, 7));
    c.press(Control::tap, passTick(2, 5));
    c.renderUntil(passTick(2, 6));
    const auto m = c.memory();
    CHECK(m.measure(1, 4) == A(1, 2));
    CHECK(m.measure(1, 5) == A(2, 2));
    CHECK(m.measure(1, 6) == A(3, 2));
    CHECK(c.state().currentMeasure == 7);
}

TEST_CASE("AC-R-TW-4.3 Measure numbers wrap at the Run-on Limit", "[seq][track]")
{
    {
        TestController c;
        setup(c, Mode::trackWrite, 64);
        setTrackgroup(c, 7);
        c.press(Control::runStop, runStart);
        c.press(Control::tap, passTick(1, 5));
        c.renderUntil(passTick(1, 6));
        CHECK(c.state().currentMeasure == 1);
    }
    {
        TestController c;
        setup(c, Mode::trackWrite, 63);
        setTrackgroup(c, 7);
        c.press(Control::runStop, runStart);
        c.hold(patternKey(1), passTick(1, 2));
        c.press(patternKey(3), passTick(1, 3));
        c.release(patternKey(1), passTick(1, 4));
        c.press(Control::tap, passTick(1, 5));
        c.renderUntil(passTick(1, 6));
        const auto m = c.memory();
        CHECK(m.measure(7, 63) == A(1));
        CHECK(m.measure(7, 64) == A(2));
        CHECK(m.measure(7, 1) == A(3));
        CHECK(c.state().currentMeasure == 2);
    }
}

TEST_CASE("AC-R-TW-5.1 CLEAR arms D.C. for the next TAP", "[seq][track]")
{
    {
        TestController c;
        setup(c, Mode::trackWrite, 4);
        c.press(Control::runStop, runStart);
        c.press(patternKey(2), passTick(1, 2));
        c.press(Control::clear, passTick(1, 4));
        c.press(Control::tap, passTick(1, 6));
        c.renderUntil(passTick(1, 8));
        CHECK(c.memory().track(1).dcMeasure == 4);
        CHECK(c.state().currentMeasure == 5);
        CHECK_FALSE(c.state().dcArmed);
    }
    {
        TestController c;
        setup(c, Mode::trackWrite, 4);
        c.press(Control::runStop, runStart);
        c.press(patternKey(2), passTick(1, 2));
        c.press(Control::clear, passTick(1, 4));
        c.press(Control::runStop, passTick(1, 5));
        c.renderUntil(passTick(1, 6));
        CHECK(c.memory().track(1).dcMeasure == 2);
        CHECK_FALSE(c.state().dcArmed);
        c.press(Control::runStop, passTick(1, 7));
        c.press(Control::tap, passTick(1, 11));
        c.renderUntil(passTick(1, 13));
        CHECK(c.state().running);
        CHECK(c.memory().track(1).dcMeasure == 2);
    }
}

TEST_CASE("AC-R-TW-6.1 BACK sets the Segno Measure", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackWrite, 3);
    c.press(Control::runStop, runStart);
    c.press(Control::back, passTick(1, 4));
    c.renderUntil(passTick(1, 5));
    CHECK(c.memory().track(1).segnoMeasure == 3);
    CHECK(c.state().currentMeasure == 3);
}

TEST_CASE("AC-R-TW-7.1 FUNCTION + C# deletes a Measure", "[seq][track]")
{
    auto given = [](TestController& c, int current)
    {
        setup(c, Mode::trackWrite, current);
        writeMeasures(c, 1, { A(1), A(2), A(3), A(4) }, 4, 3);
    };
    {
        TestController c;
        given(c, 2);
        const auto t = enterMeasure(c, 1000, { Control::noteCs });
        c.renderUntil(t + 640);
        const auto m = c.memory();
        CHECK(m.measure(1, 1) == A(1));
        CHECK(m.measure(1, 2) == A(3));
        CHECK(m.measure(1, 3) == A(4));
        CHECK(m.measure(1, 4) == A(4));
        CHECK(m.track(1) == TrackMarkers { 3, 3 });
        CHECK(c.state().currentMeasure == 2);
    }
    {
        TestController c;
        given(c, 4);
        c.render(64);
        const auto before = c.memory();
        const auto t = enterMeasure(c, 1000, { Control::noteCs });
        c.renderUntil(t + 640);
        CHECK(c.memory() == before);
        CHECK(c.state().currentMeasure == 4);
    }
    {
        TestController c;
        given(c, 2);
        const auto t = enterMeasure(c, 1000, { patternKey(3), Control::noteCs });
        c.renderUntil(t + 640);
        const auto m = c.memory();
        CHECK(m.measure(1, 1) == A(1));
        CHECK(m.measure(1, 2) == A(2));
        CHECK(m.measure(1, 3) == A(4));
        CHECK(m.track(1).dcMeasure == 3);
        CHECK(c.state().currentMeasure == 3);
    }
}

TEST_CASE("AC-R-TW-8.1 FUNCTION + D# inserts a Measure", "[seq][track]")
{
    {
        TestController c;
        setup(c, Mode::trackWrite, 2);
        writeMeasures(c, 1, { A(1), A(2), A(3), A(4) }, 4, 1);
        const auto t = enterMeasure(c, 1000, { Control::noteDs });
        c.renderUntil(t + 640);
        const auto m = c.memory();
        CHECK(m.measure(1, 1) == A(1));
        CHECK(m.measure(1, 2) == A(2));
        CHECK(m.measure(1, 3) == A(2));
        CHECK(m.measure(1, 4) == A(3));
        CHECK(m.measure(1, 5) == A(4));
        CHECK(m.track(1).dcMeasure == 5);
        CHECK(c.state().currentMeasure == 2);
    }
    {
        TestController c;
        setup(c, Mode::trackWrite, 2);
        setTrackgroup(c, 7);
        c.setDcMeasure(7, 64);
        c.render(64);
        const auto before = c.memory();
        const auto t = enterMeasure(c, 1000, { Control::noteDs });
        c.renderUntil(t + 640);
        CHECK(c.memory() == before);
        CHECK(c.state().currentMeasure == 2);
    }
}

// ---- 7.9 ---------------------------------------------------------------------------------------------

TEST_CASE("AC-R-TP-1.1 Track Play plays the Measures in order", "[seq][track]")
{
    TestController c;
    setup(c, Mode::trackPlay);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::runStop, runStart);
    c.renderUntil(passTick(5) - 100);
    c.setInstrumentation(nullptr);
    const auto starts = r.patternStarts();
    REQUIRE(starts.size() == 4);
    const int expected[] = { 1, 2, 1, 2 };
    for (std::size_t i = 0; i < 4; ++i)
    {
        CAPTURE(i);
        CHECK(starts[i].measure == expected[i]);
        CHECK(starts[i].t == passTick(static_cast<int>(i) + 1));
        CHECK_THAT(step1Volts(r, starts[i].t), WithinAbs(expected[i] == 1 ? 2.000 : 2.417, 1e-3));
    }
}

TEST_CASE("AC-R-TP-2.1 Track Play ignores selection keys while Running", "[seq][track]")
{
    auto run = [](bool withPresses, SeqRecorder& r)
    {
        auto c = std::make_unique<TestController>();
        setup(*c, Mode::trackPlay);
        c->setInstrumentation(&r);
        c->press(Control::runStop, runStart);
        if (withPresses)
        {
            std::int64_t t = passTick(1, 3);
            for (const auto k : { patternKey(3), Control::k200, Control::back, Control::timeMode, Control::clear })
            {
                c->press(k, t);
                t += 3000;
            }
        }
        c->renderUntil(passTick(4));
        c->setInstrumentation(nullptr);
        return c;
    };
    SeqRecorder ref, test;
    auto a = run(false, ref);
    auto b = run(true, test);
    CHECK(b->memory() == a->memory());
    CHECK(b->panel() == a->panel());
    REQUIRE(ref.latches.size() == test.latches.size());
    for (std::size_t i = 0; i < ref.latches.size(); ++i)
    {
        CHECK(ref.latches[i].t == test.latches[i].t);
        CHECK(ref.latches[i].code == test.latches[i].code);
    }
    CHECK(ref.rises == test.rises);
    CHECK(ref.falls == test.falls);
    CHECK(measureOrder(ref, 0) == measureOrder(test, 0));
}

TEST_CASE("AC-R-TP-3.1 a Track change takes effect after the D.C. Measure", "[seq][track]")
{
    SECTION("change to Track 3")
    {
        TestController c;
        setup(c, Mode::trackPlay);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runStart);
        c.renderUntil(passTick(1, 4));
        setTrackgroup(c, 3);
        c.renderUntil(passTick(4) - 100);
        c.setInstrumentation(nullptr);
        const auto starts = r.patternStarts();
        REQUIRE(starts.size() == 3);
        CHECK(starts[0].measure == 1);
        CHECK(starts[0].group == 0);
        CHECK(starts[1].measure == 2);
        CHECK(starts[1].group == 0);
        CHECK(starts[2].measure == 1);
        CHECK(starts[2].group == 1);
        CHECK_THAT(step1Volts(r, starts[2].t), WithinAbs(1.333, 1e-3));
        CHECK(c.state().playingTrack == 3);
    }
    SECTION("change to Track 3 and back")
    {
        TestController c;
        setup(c, Mode::trackPlay);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runStart);
        c.renderUntil(passTick(1, 4));
        setTrackgroup(c, 3);
        c.renderUntil(passTick(2, 4));
        setTrackgroup(c, 1);
        c.renderUntil(passTick(4) - 100);
        c.setInstrumentation(nullptr);
        CHECK(measureOrder(r, 0) == std::vector<int> { 1, 2, 1 });
        for (const auto& t : r.patternStarts())
            CHECK(t.group == 0);
        CHECK(c.state().playingTrack == 1);
    }
    SECTION("change to Track 3, then Stop")
    {
        TestController c;
        setup(c, Mode::trackPlay);
        c.press(Control::runStop, runStart);
        c.renderUntil(passTick(1, 4));
        setTrackgroup(c, 3);
        c.press(Control::runStop, passTick(2, 4));
        c.renderUntil(passTick(2, 6));
        CHECK_FALSE(c.state().running);
        CHECK(c.state().playingTrack == 3);
        CHECK(c.state().currentMeasure == 1);
    }
}

TEST_CASE("AC-R-TP-4.1 TAP makes a D.S. jump to the Segno Measure", "[seq][track]")
{
    const struct
    {
        int segno;
        int tapMeasure;
        std::vector<int> order;
    } cases[] = { { 2, 3, { 3, 2, 3, 4, 1 } }, { 2, 4, { 4, 2 } }, { 2, 1, { 1, 2 } }, { 6, 2, { 2, 1 } } };
    for (const auto& k : cases)
    {
        CAPTURE(k.segno, k.tapMeasure);
        TestController c;
        setup(c, Mode::trackPlay);
        writeMeasures(c, 1, { A(1), A(2), A(3), A(4) }, 4, k.segno);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runStart);
        c.press(Control::tap, passTick(k.tapMeasure, 5));
        const int passes = k.tapMeasure - 1 + static_cast<int>(k.order.size());
        c.renderUntil(passTick(passes) + 100);
        c.setInstrumentation(nullptr);
        CHECK(measureOrder(r, passTick(k.tapMeasure)) == k.order);
    }
}

TEST_CASE("AC-R-TP-4.2 D.S. and Track changes exclude each other", "[seq][track]")
{
    SECTION("TAP while a Track change is pending")
    {
        TestController c;
        setup(c, Mode::trackPlay);
        writeMeasures(c, 1, { A(1), A(2), A(3), A(4) }, 4, 2);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runStart);
        c.renderUntil(passTick(3, 2));
        setTrackgroup(c, 3);
        c.press(Control::tap, passTick(3, 5));
        c.renderUntil(passTick(5) + 100);
        c.setInstrumentation(nullptr);
        CHECK(measureOrder(r, passTick(3)) == std::vector<int> { 3, 4, 1 });
        CHECK(r.patternStarts().back().group == 1);
    }
    SECTION("Track change while a D.S. is pending")
    {
        TestController c;
        setup(c, Mode::trackPlay);
        writeMeasures(c, 1, { A(1), A(2), A(3), A(4) }, 4, 2);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::runStop, runStart);
        c.press(Control::tap, passTick(3, 3));
        c.renderUntil(passTick(3, 5));
        REQUIRE(c.state().pendingDs);
        setTrackgroup(c, 3);
        c.renderUntil(passTick(5) + 100);
        c.setInstrumentation(nullptr);
        CHECK_FALSE(c.state().pendingDs);
        CHECK(measureOrder(r, passTick(3)) == std::vector<int> { 3, 4, 1 });
        CHECK(r.patternStarts().back().group == 1);
    }
}

TEST_CASE("AC-R-TP-5.1 PITCH MODE + Note Key changes nothing in Track Play", "[seq][track]")
{
    {
        TestController c;
        setup(c, Mode::trackPlay);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.render(640);
        const auto before = c.snapshot();
        c.hold(Control::pitchMode, 1000);
        c.press(Control::noteG, 1500);
        c.release(Control::pitchMode, 2000);
        c.render(4800);
        c.setInstrumentation(nullptr);
        const auto after = c.snapshot();
        CHECK(after.memory == before.memory);
        CHECK(after.panel == before.panel);
        CHECK(r.latches.empty());
    }
    auto run = [](bool withPresses, SeqRecorder& r)
    {
        auto c = std::make_unique<TestController>();
        setup(*c, Mode::trackPlay);
        c->setInstrumentation(&r);
        c->press(Control::runStop, runStart);
        if (withPresses)
        {
            c->hold(Control::pitchMode, passTick(1, 3));
            c->press(Control::noteG, passTick(1, 4));
            c->release(Control::pitchMode, passTick(1, 5));
        }
        c->renderUntil(passTick(3));
        c->setInstrumentation(nullptr);
        return c;
    };
    SeqRecorder ref, test;
    auto a = run(false, ref);
    auto b = run(true, test);
    CHECK(b->memory() == a->memory());
    CHECK(b->panel() == a->panel());
    REQUIRE(ref.latches.size() == test.latches.size());
    for (std::size_t i = 0; i < ref.latches.size(); ++i)
        CHECK(ref.latches[i].code == test.latches[i].code);
    CHECK(ref.rises == test.rises);
}
