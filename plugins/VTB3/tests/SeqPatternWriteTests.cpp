// 7.4 Pattern Write (R-PW)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "SeqTestSupport.h"

#include <algorithm>
#include <initializer_list>
#include <memory>

using namespace vtb3;
using namespace vtb3::test;
using Catch::Matchers::WithinAbs;

namespace
{
const Pattern& demoPattern()
{
    static const Pattern p = makeDemoMemory().pattern(0, Section::A, 1);
    return p;
}

std::vector<Led> keyLeds(std::initializer_list<Led> leds)
{
    std::vector<Led> v(leds);
    std::sort(v.begin(), v.end());
    return v;
}

void checkAllRest(const Pattern& p)
{
    for (const auto t : p.time)
        CHECK(t == TimeEntry::rest);
}

/** Holds FUNCTION from `at`, presses `key` n times (1000 samples apart) and releases FUNCTION. Returns the
    release sample. */
std::int64_t functionPresses(TestController& c, std::int64_t at, Control key, int n)
{
    c.hold(Control::function, at);
    for (int i = 0; i < n; ++i)
        c.press(key, at + 500 + i * 500, 200);
    const auto end = at + 500 + n * 500 + 200;
    c.release(Control::function, end);
    return end;
}

/** Pattern Clear of Pattern n (hold Pattern Key n, press CLEAR). */
void patternClear(TestController& c, int n, std::int64_t at)
{
    c.hold(patternKey(n), at);
    c.press(Control::clear, at + 200);
    c.release(patternKey(n), at + 600);
}

PitchEntry entry(int key, bool down = false, bool up = false, bool accent = false, bool slide = false)
{
    return PitchEntry { static_cast<std::uint8_t>(key), down, up, accent, slide };
}
} // namespace

TEST_CASE("AC-R-PW-1.1 Pattern Write selects single Patterns only", "[seq][pw]")
{
    SECTION("two Pattern Keys select the newly pressed Pattern")
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.hold(patternKey(2), 1000);
        c.press(patternKey(4), 2000);
        c.release(patternKey(2), 3000);
        c.render(4800);
        CHECK(c.state().selectedPattern == 4);
        CHECK(c.state().chainEnd == 0);
    }
    SECTION("a Chain from Pattern Play is shown as its first member and restored")
    {
        TestController c;
        c.hold(patternKey(1), 1000);
        c.press(patternKey(2), 1500);
        c.release(patternKey(1), 2000);
        c.renderUntil(64 * 50);
        REQUIRE(c.state().chainEnd == 2);
        setMode(c, Mode::patternWrite);
        SeqRecorder r(48000);
        c.setInstrumentation(&r);
        c.render(48000);
        c.setInstrumentation(nullptr);
        bool sawOn = false, sawOff = false;
        for (const auto& f : r.frames)
        {
            const auto l1 = patternLedOf(f.leds, 1);
            CHECK(isFlashing(l1));
            sawOn = sawOn || l1 == LedState::flashingOn;
            sawOff = sawOff || l1 == LedState::flashingOff;
            CHECK(patternLedOf(f.leds, 2) == LedState::off);
        }
        CHECK(sawOn);
        CHECK(sawOff);
        CHECK(c.state().chainEnd == 2);
        setMode(c, Mode::patternPlay);
        c.render(640);
        CHECK(isFlashing(patternLedOf(c.leds(), 1)));
        CHECK(patternLedOf(c.leds(), 2) == LedState::steady);
        CHECK(c.state().selectedPattern == 1);
        CHECK(c.state().chainEnd == 2);
    }
}

TEST_CASE("AC-R-PW-2.1 Pattern Clear", "[seq][pw]")
{
    SECTION("Pattern Key 1 held and CLEAR pressed")
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        patternClear(c, 1, 1000);
        c.render(4800);
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.stepCount == 16);
        CHECK(p.stepMode == StepMode::sixteenth);
        checkAllRest(p);
        CHECK(p.pitch == demoPattern().pitch);
    }
    SECTION("CLEAR alone changes nothing")
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.render(64);
        const auto before = c.snapshot();
        c.press(Control::clear, 1000);
        c.render(4800);
        const auto after = c.snapshot();
        CHECK(after.memory == before.memory);
        CHECK(after.panel == before.panel);
    }
    SECTION("Pattern Keys 2 and 3 held: only the last pressed is cleared and selected")
    {
        TestController c;
        writeTestMemory(c);
        setMode(c, Mode::patternWrite);
        c.hold(patternKey(2), 1000);
        c.hold(patternKey(3), 1500);
        c.press(Control::clear, 2000);
        c.release(patternKey(2), 3000);
        c.release(patternKey(3), 3000);
        c.render(4800);
        CHECK(c.pattern(0, Section::A, 2) == fixtures::d2());
        auto expected = fixtures::d7();
        expected.clearTime();
        CHECK(c.pattern(0, Section::A, 3) == expected);
        CHECK(c.state().selectedPattern == 3);
    }
}

TEST_CASE("AC-R-PW-3.1 FUNCTION + K9 presses set the Step Count", "[seq][pw]")
{
    const struct
    {
        int presses;
        int expected;
    } cases[] = { { 12, 12 }, { 20, 16 }, { 0, 16 } };
    for (const auto& k : cases)
    {
        CAPTURE(k.presses);
        TestController c;
        c.writePattern(0, Section::A, 1, Pattern {});
        setMode(c, Mode::patternWrite);
        const auto end = functionPresses(c, 1000, Control::k9, k.presses);
        c.renderUntil(end + 640);
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.stepCount == k.expected);
        CHECK(p.stepMode == StepMode::sixteenth);
        checkAllRest(p);
        if (k.presses == 0)
            CHECK(p == Pattern {});
    }
}

TEST_CASE("AC-R-PW-3.2 setting the Step Count makes all Time Entries Rest", "[seq][pw]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    const auto end = functionPresses(c, 1000, Control::k9, 8);
    c.renderUntil(end + 640);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.stepCount == 8);
    checkAllRest(p);
    CHECK(p.pitch == demoPattern().pitch);
}

TEST_CASE("AC-R-PW-3.3 FUNCTION leaving Time Submode starts no counter", "[seq][pw]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.press(Control::timeMode, 500);
    c.renderUntil(1000);
    REQUIRE(c.state().submode == Submode::time);
    const auto end = functionPresses(c, 1000, Control::k9, 5);
    c.renderUntil(end + 640);
    CHECK(c.state().submode == Submode::normal);
    CHECK(c.pattern(0, Section::A, 1) == demoPattern());
}

TEST_CASE("AC-R-PW-4.1 FUNCTION + K0 sets Triplet", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, Pattern {});
    setMode(c, Mode::patternWrite);
    c.hold(Control::function, 1000);
    c.press(Control::k0, 1500);
    c.renderUntil(2400);
    {
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.stepMode == StepMode::triplet);
        CHECK(p.stepCount == 12);
    }
    c.release(Control::function, 2400);
    const auto end = functionPresses(c, 3000, Control::k9, 20);
    c.renderUntil(end + 640);
    {
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.stepMode == StepMode::triplet);
        CHECK(p.stepCount == 15);
    }
    patternClear(c, 1, end + 1000);
    c.renderUntil(end + 4800);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.stepMode == StepMode::sixteenth);
    CHECK(p.stepCount == 16);
}

TEST_CASE("AC-R-PW-5.1 PITCH MODE resets the pitch pointer", "[seq][pw]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.press(Control::pitchMode, 500);
    for (int i = 0; i < 5; ++i)
        c.press(Control::noteC, 1000 + i * 1000);
    c.renderUntil(6400);
    REQUIRE(c.state().pitchPointer == 5);
    c.press(Control::pitchMode, 7000);
    c.renderUntil(8000);
    CHECK(c.state().pitchPointer == 0);
    CHECK(c.state().submode == Submode::pitch);
    CHECK(isLit(ledOf(c.leds(), Led::pitchMode)));
}

TEST_CASE("AC-R-PW-6.1 Note Keys write Pitch Entries with K9/K0 octave flags", "[seq][pw]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 500);
    const std::int64_t pressAt[] = { 2000, 4000, 6000, 8000 };
    c.press(Control::noteC, pressAt[0]);
    c.press(Control::noteE, pressAt[1]);
    c.hold(Control::k9, pressAt[2] - 200);
    c.press(Control::noteA, pressAt[2]);
    c.release(Control::k9, pressAt[2] + 400);
    c.hold(Control::k0, pressAt[3] - 200);
    c.press(Control::noteDs, pressAt[3]);
    c.release(Control::k0, pressAt[3] + 400);
    c.render(12000);
    c.setInstrumentation(nullptr);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.pitch[0] == entry(0));
    CHECK(p.pitch[1] == entry(4));
    CHECK(p.pitch[2] == entry(9, true));
    CHECK(p.pitch[3] == entry(3, false, true));
    const double volts[] = { 2.000, 2.333, 1.750, 3.250 };
    for (int i = 0; i < 4; ++i)
    {
        CAPTURE(i);
        const auto l = r.latchesIn(pressAt[i], pressAt[i] + TestController::pressLength);
        REQUIRE(l.size() == 1);
        CHECK(l[0].t == serviceTickEdge(c, pressAt[i], 1.0));
        CHECK_THAT(l[0].volts(), WithinAbs(volts[i], 1e-3));
        CHECK_FALSE(l[0].accent);
    }
}

TEST_CASE("AC-R-PW-6.2 rewriting a pitch clears Accent and Slide", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, parsePattern("Cas E / N"));
    setMode(c, Mode::patternWrite);
    c.press(Control::pitchMode, 500);
    c.press(Control::noteD, 1000);
    c.render(4800);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.pitch[0] == entry(2));
    CHECK(p.pitch[1] == entry(4));
}

TEST_CASE("AC-R-PW-6.3 the pitch pointer wraps after 16 entries", "[seq][pw]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.press(Control::pitchMode, 500);
    for (int i = 0; i < 16; ++i)
        c.press(Control::noteE, 1000 + i * 500);
    c.press(Control::noteG, 1000 + 16 * 500);
    c.render(48000 / 4);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.pitch[0] == entry(7));
    for (int i = 1; i < 16; ++i)
        CHECK(p.pitch[static_cast<std::size_t>(i)] == entry(4));
    CHECK(c.state().pitchPointer == 1);
}

TEST_CASE("AC-R-PW-6.4 the last Note Key leaves its value as the Pattern Play Shift", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 2, parsePattern("C / N"));
    setMode(c, Mode::patternWrite);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(patternKey(2), 500);
    c.press(Control::pitchMode, 1000);
    c.press(Control::noteG, 2000);
    const std::int64_t run1 = 4000;
    c.press(Control::runStop, run1);
    c.renderUntil(48000);
    const auto l1 = r.latchesIn(run1, 48000);
    REQUIRE(!l1.empty());
    CHECK_THAT(l1[0].volts(), WithinAbs(2.583, 1e-3));
    CHECK(c.pattern(0, Section::A, 2).pitch[0] == entry(7));

    c.press(Control::runStop, 48000);
    c.renderUntil(50000);
    REQUIRE_FALSE(c.state().running);
    setMode(c, Mode::patternPlay);
    const std::int64_t run2 = 52000;
    c.press(Control::runStop, run2);
    c.renderUntil(96000);
    const auto l2 = r.latchesIn(run2, 96000);
    REQUIRE(!l2.empty());
    CHECK_THAT(l2[0].volts(), WithinAbs(3.167, 1e-3));

    c.press(Control::runStop, 96000);
    c.press(patternKey(2), 98000);
    const std::int64_t run3 = 100000;
    c.press(Control::runStop, run3);
    c.renderUntil(144000);
    c.setInstrumentation(nullptr);
    const auto l3 = r.latchesIn(run3, 144000);
    REQUIRE(!l3.empty());
    CHECK_THAT(l3[0].volts(), WithinAbs(2.583, 1e-3));
}

TEST_CASE("AC-R-PW-7.1 TAP in Pitch Submode edits flags", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, parsePattern("C E G / N"));
    setMode(c, Mode::patternWrite);
    c.press(Control::pitchMode, 500);
    c.press(Control::tap, 2000);
    c.press(Control::tap, 4000);
    c.hold(Control::tap, 6000);
    c.press(Control::k100, 7000);
    c.press(Control::k200, 8000);
    c.release(Control::tap, 9000);
    c.renderUntil(10000);
    {
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.pitch[0] == entry(0));
        CHECK(p.pitch[1] == entry(4));
        CHECK(p.pitch[2] == entry(7, false, false, true, true));
        CHECK(c.state().pitchPointer == 3);
    }
    c.press(Control::back, 11000);
    c.hold(Control::tap, 12000);
    c.press(Control::k100, 13000);
    c.press(Control::noteA, 14000);
    c.release(Control::tap, 16000);
    c.renderUntil(17000);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.pitch[0] == entry(0));
    CHECK(p.pitch[1] == entry(4));
    CHECK(p.pitch[2] == entry(7, false, false, false, true));
    CHECK(p.pitch[3] == entry(0));
    CHECK(c.state().pitchPointer == 3);
}

TEST_CASE("AC-R-PW-7.2 a flag edit during the TAP hold re-Latches without a gate edge", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, parsePattern("Aa / N"));
    setMode(c, Mode::patternWrite);
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 500);
    const std::int64_t down = 4800, k9At = 9600, up = down + 9600;
    c.hold(Control::tap, down);
    c.press(Control::k9, k9At);
    c.release(Control::tap, up);
    c.render(48000);
    c.setInstrumentation(nullptr);

    const auto latchOn = serviceTickEdge(c, down, 1.0);
    REQUIRE(r.rises.size() == 1);
    CHECK(r.rises[0] == latchOn);
    REQUIRE(r.falls.size() == 1);
    CHECK(r.falls[0] == serviceTickEdge(c, up, 2.35));
    const auto ls = r.latchesIn(0, 48000);
    REQUIRE(ls.size() == 2);
    CHECK(ls[0].t == latchOn);
    CHECK_THAT(ls[0].volts(), WithinAbs(2.750, 1e-3));
    CHECK(ls[0].accent);
    CHECK(ls[1].t == serviceTickEdge(c, k9At, 1.0));
    CHECK(ls[1].code == 20);
    CHECK(ls[1].accent);
    CHECK_THAT(r.at(ls[1].t + c.samples(0.0002)).cv, WithinAbs(1.750, 1e-3));
    for (auto t = latchOn; t < r.falls[0]; t += 7)
        CHECK(r.at(t).gate);
    CHECK_THAT(r.at(latchOn + 2000).cv, WithinAbs(2.750, 1e-3));
    CHECK(r.at(latchOn + 2000).accent);
}

TEST_CASE("AC-R-PW-8.1 BACK moves the pointer back", "[seq][pw]")
{
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.press(Control::pitchMode, 500);
        c.press(Control::noteC, 1000);
        c.press(Control::noteD, 2000);
        c.press(Control::noteE, 3000);
        c.press(Control::back, 4000);
        c.renderUntil(4500);
        CHECK(c.state().pitchPointer == 2);
        CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::noteD }));
        c.press(Control::noteF, 5000);
        c.renderUntil(6000);
        CHECK(c.pattern(0, Section::A, 1).pitch[2] == entry(5));
        CHECK(c.state().pitchPointer == 3);
    }
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.press(Control::pitchMode, 500);
        c.press(Control::back, 1000);
        c.renderUntil(2000);
        CHECK(c.state().pitchPointer == 0);
        CHECK(activeKeyLeds(c.leds()).empty());
        CHECK(c.pattern(0, Section::A, 1) == demoPattern());
    }
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.press(Control::timeMode, 500);
        c.press(Control::k9, 1000);
        c.press(Control::k0, 2000);
        c.press(Control::k9, 3000);
        c.press(Control::back, 4000);
        c.press(Control::k100, 5000);
        c.renderUntil(6000);
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.time[0] == TimeEntry::note);
        CHECK(p.time[1] == TimeEntry::tie);
        CHECK(p.time[2] == TimeEntry::rest);
        CHECK(c.state().stepPointer == 3);
    }
}

TEST_CASE("AC-R-PW-9.1 FUNCTION leaves Time Submode and keeps the entries", "[seq][pw]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.press(Control::timeMode, 500);
    c.press(Control::k100, 1000);
    c.press(Control::k100, 2000);
    c.press(Control::k0, 3000);
    c.press(Control::k9, 4000);
    c.press(Control::function, 5000);
    c.renderUntil(6000);
    CHECK(c.state().submode == Submode::normal);
    const auto p = c.pattern(0, Section::A, 1);
    CHECK(p.time[0] == TimeEntry::rest);
    CHECK(p.time[1] == TimeEntry::rest);
    CHECK(p.time[2] == TimeEntry::tie);
    CHECK(p.time[3] == TimeEntry::note);
    for (std::size_t i = 4; i < 16; ++i)
        CHECK(p.time[i] == demoPattern().time[i]);
    CHECK(p.stepCount == 16);
    CHECK(p.pitch == demoPattern().pitch);
}

TEST_CASE("AC-R-PW-10.1 Time Submode writes Note, Tie, Rest silently", "[seq][pw]")
{
    {
        TestController c;
        c.writePattern(0, Section::A, 1, Pattern {});
        setMode(c, Mode::patternWrite);
        SeqRecorder r;
        c.setInstrumentation(&r);
        c.press(Control::timeMode, 500);
        c.press(Control::k9, 1000);
        c.press(Control::k0, 2000);
        c.press(Control::k0, 3000);
        c.press(Control::k100, 4000);
        c.render(9600);
        c.setInstrumentation(nullptr);
        const auto p = c.pattern(0, Section::A, 1);
        CHECK(p.time[0] == TimeEntry::note);
        CHECK(p.time[1] == TimeEntry::tie);
        CHECK(p.time[2] == TimeEntry::tie);
        CHECK(p.time[3] == TimeEntry::rest);
        CHECK(r.latches.empty());
        CHECK(r.rises.empty());
        CHECK(r.falls.empty());
    }
    {
        TestController c;
        c.writePattern(0, Section::A, 1, Pattern {});
        setMode(c, Mode::patternWrite);
        c.press(Control::timeMode, 500);
        c.press(Control::k0, 1000);
        c.renderUntil(1100);
        CHECK(c.pattern(0, Section::A, 1).time[0] == TimeEntry::note);
        CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::k9 }));
    }
}

TEST_CASE("AC-R-PW-10.1 Time Submode keeps the CV and the output unchanged", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, Pattern {});
    setMode(c, Mode::patternWrite);
    SeqRecorder r(9600);
    c.setInstrumentation(&r);
    c.press(Control::timeMode, 500);
    c.press(Control::k9, 1000);
    c.press(Control::k0, 2000);
    c.press(Control::k0, 3000);
    c.press(Control::k100, 4000);
    const auto out = c.render(9600);
    c.setInstrumentation(nullptr);
    for (const auto& f : r.frames)
        CHECK(f.cv == r.frames.front().cv);
    float peak = 0.0f;
    for (int i = 0; i < out.getNumSamples(); ++i)
        peak = std::max(peak, std::abs(out.getSample(0, i)));
    CHECK(peak < 1e-3f);
}

TEST_CASE("AC-R-PW-11.1 the Submode returns to Normal on the release of the last entry", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, parsePattern("C / N", StepMode::sixteenth, 12));
    setMode(c, Mode::patternWrite);
    c.press(Control::timeMode, 500);
    for (int i = 0; i < 11; ++i)
        c.press(Control::k9, 1000 + i * 500);
    const std::int64_t last = 1000 + 11 * 500;
    c.hold(Control::k100, last);
    c.renderUntil(last + 640);
    CHECK(c.state().submode == Submode::time);
    CHECK(isLit(ledOf(c.leds(), Led::timeMode)));
    CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::k100 }));
    c.release(Control::k100, last + 1000);
    c.renderUntil(last + 1640);
    CHECK(c.state().submode == Submode::normal);
    CHECK(isLit(ledOf(c.leds(), Led::normalMode)));
    const auto p = c.pattern(0, Section::A, 1);
    for (int i = 0; i < 11; ++i)
        CHECK(p.time[static_cast<std::size_t>(i)] == TimeEntry::note);
    CHECK(p.time[11] == TimeEntry::rest);
}

TEST_CASE("AC-R-PW-12.1 TAP in Time Submode steps through the Time Entries", "[seq][pw]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, parsePattern("C / N T R"));
    setMode(c, Mode::patternWrite);
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.press(Control::timeMode, 500);
    const Led expected[] = { Led::k9, Led::k0, Led::k100 };
    std::int64_t t = 1000;
    for (int i = 0; i < 16; ++i, t += 1000)
    {
        c.press(Control::tap, t);
        c.renderUntil(t + 100);
        CAPTURE(i);
        if (i < 3)
            CHECK(activeKeyLeds(c.leds()) == keyLeds({ expected[i] }));
        if (i < 15)
        {
            c.renderUntil(t + 600);
            CHECK(c.state().submode == Submode::time);
        }
    }
    c.renderUntil(t + 1000);
    c.setInstrumentation(nullptr);
    CHECK(c.state().submode == Submode::normal);
    CHECK(r.latches.empty());
    CHECK(r.rises.empty());
    CHECK(c.pattern(0, Section::A, 1) == parsePattern("C / N T R"));
}

TEST_CASE("AC-R-PW-13.1 only RUN/STOP, CLEAR and armed TAP act while Running in Pattern Write", "[seq][pw]")
{
    auto run = [](bool withPresses, SeqRecorder& r)
    {
        auto c = std::make_unique<TestController>();
        setMode(*c, Mode::patternWrite);
        c->setInstrumentation(&r);
        c->press(Control::runStop, 1024);
        if (withPresses)
        {
            std::int64_t t = 10000;
            for (const auto control : { Control::pitchMode, Control::timeMode, Control::back, Control::k9,
                                        Control::k200, Control::noteA, patternKey(3), Control::tap })
            {
                c->press(control, t);
                t += 3000;
            }
            c->hold(Control::function, t);
            c->press(Control::k9, t + 1000);
            c->release(Control::function, t + 2000);
        }
        c->render(48000 * 3);
        c->setInstrumentation(nullptr);
        return c;
    };
    SeqRecorder ref, test;
    auto a = run(false, ref);
    auto b = run(true, test);
    const auto sa = a->snapshot(), sb = b->snapshot();
    CHECK(sb.memory == sa.memory);
    CHECK(sb.panel == sa.panel);
    CHECK(sb.state.submode == Submode::normal);
    CHECK(sb.state.selectedPattern == 1);
    CHECK(sb.state.selectedSection == Section::A);
    CHECK(sb.state.running);
    REQUIRE(ref.latches.size() == test.latches.size());
    for (std::size_t i = 0; i < ref.latches.size(); ++i)
    {
        CHECK(ref.latches[i].t == test.latches[i].t);
        CHECK(ref.latches[i].code == test.latches[i].code);
    }
    CHECK(ref.rises == test.rises);
    CHECK(ref.falls == test.falls);
    CHECK(ref.ticks.size() == test.ticks.size());
}

TEST_CASE("AC-R-PW-14.1 the Shift is 0 in Pattern Write and kept for Pattern Play", "[seq][pw]")
{
    TestController c;
    SeqRecorder r;
    c.setInstrumentation(&r);
    c.hold(Control::pitchMode, 500);
    c.press(Control::noteA, 1000);
    c.release(Control::pitchMode, 1500);
    c.renderUntil(2048);
    REQUIRE(c.state().patternPlayShift == 9);
    setMode(c, Mode::patternWrite);
    c.press(Control::runStop, 4000);
    c.renderUntil(48000);
    const auto l1 = r.latchesIn(4000, 48000);
    REQUIRE(!l1.empty());
    CHECK_THAT(l1[0].volts(), WithinAbs(2.000, 1e-3));
    c.press(Control::runStop, 48000);
    c.renderUntil(50048);
    setMode(c, Mode::patternPlay);
    c.press(Control::runStop, 52000);
    c.renderUntil(96000);
    c.setInstrumentation(nullptr);
    const auto l2 = r.latchesIn(52000, 96000);
    REQUIRE(!l2.empty());
    CHECK_THAT(l2[0].volts(), WithinAbs(2.750, 1e-3));
}
