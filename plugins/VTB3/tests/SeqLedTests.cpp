// 7.10 LEDs (R-LED), with Test Memory
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

using namespace vtb3;
using namespace vtb3::test;

namespace
{
constexpr std::int64_t runAt = 1024;
constexpr std::int64_t pass = 96000;
std::int64_t stepTick(int s, int p = 0) { return runAt + 480 + p * pass + (s - 1) * 6000; }

std::vector<Led> keyLeds(std::initializer_list<Led> leds) { return std::vector<Led>(leds); }

/** Holds FUNCTION from `at` and presses the entry keys 200 samples apart. */
std::int64_t enterNumber(TestController& c, std::int64_t at, std::initializer_list<Control> keys)
{
    c.hold(Control::function, at);
    std::int64_t t = at + 200;
    for (const auto k : keys)
    {
        c.press(k, t, 100);
        t += 200;
    }
    return t;
}
} // namespace

TEST_CASE("AC-R-LED-1.1 the RUN LED is lit exactly while Running", "[seq][led]")
{
    TestController c;
    SeqRecorder r(48000 * 2);
    c.setInstrumentation(&r);
    const std::int64_t runStart = 1000, stopAt = 40000, again = 60000, stopAgain = 80000;
    c.press(Control::runStop, runStart);
    c.press(Control::runStop, stopAt);
    c.press(Control::runStop, again);
    c.press(Control::runStop, stopAgain);
    c.render(48000 * 2);
    c.setInstrumentation(nullptr);
    for (const auto& f : r.frames)
    {
        const bool running = (f.t >= runStart && f.t < stopAt) || (f.t >= again && f.t < stopAgain);
        REQUIRE(f.running == running);
        REQUIRE((ledOf(f.leds, Led::run) == LedState::steady) == running);
    }
}

TEST_CASE("AC-R-LED-0.1 Display precedence: R-TR-6, then R-TR-4, then the Shift display", "[seq][led]")
{
    TestController c;
    setMode(c, Mode::trackWrite);
    c.hold(Control::function, 100);
    c.hold(Control::clear, 300);
    c.hold(Control::pitchMode, 500);
    c.render(1024);
    auto leds = c.leds();
    CHECK(activeKeyLeds(leds) == keyLeds({ Led::noteD })); // D.C. Measure 2: LED 2
    CHECK(isFlashing(ledOf(leds, Led::noteD)));
    c.release(Control::clear, 1100);
    c.render(1024);
    leds = c.leds();
    CHECK(activeKeyLeds(leds) == keyLeds({ Led::noteC })); // current Measure 1
    CHECK(isFlashing(ledOf(leds, Led::noteC)));
    c.release(Control::function, 2100);
    c.render(1024);
    leds = c.leds();
    CHECK(activeKeyLeds(leds) == keyLeds({ Led::noteC })); // Shift 0
    CHECK(ledOf(leds, Led::noteC) == LedState::steady);
    CHECK(c.state().currentMeasure == 1);
}

TEST_CASE("AC-R-LED-2.1 NORMAL, PITCH and TIME MODE LEDs", "[seq][led]")
{
    const auto modeLeds = [](const LedArray& leds)
    {
        return std::array<bool, 3> { isLit(ledOf(leds, Led::normalMode)), isLit(ledOf(leds, Led::pitchMode)),
                                     isLit(ledOf(leds, Led::timeMode)) };
    };
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.render(640);
        CHECK(modeLeds(c.leds()) == std::array { true, false, false });
        c.press(Control::pitchMode, 700);
        c.render(640);
        CHECK(modeLeds(c.leds()) == std::array { false, true, false });
        c.press(Control::timeMode, 1400);
        c.render(640);
        CHECK(modeLeds(c.leds()) == std::array { false, false, true });
        c.press(Control::function, 2000);
        c.render(640);
        CHECK(modeLeds(c.leds()) == std::array { true, false, false });
    }
    {
        TestController c;
        c.hold(Control::pitchMode, 100);
        c.render(640);
        CHECK(modeLeds(c.leds()) == std::array { true, true, false });
    }
    {
        TestController c;
        setMode(c, Mode::patternWrite);
        c.press(Control::runStop, 100);
        c.hold(Control::pitchMode, 1000);
        c.render(2048);
        CHECK(c.state().running);
        CHECK(modeLeds(c.leds()) == std::array { true, false, false });
    }
}

TEST_CASE("AC-R-LED-3.1 Normal display: playing Pattern flashes, Section steady, pending Pattern steady",
          "[seq][led]")
{
    {
        TestController c;
        c.render(640);
        const auto leds = c.leds();
        CHECK(activeKeyLeds(leds) == keyLeds({ Led::noteC, Led::k100 }));
        CHECK(isFlashing(ledOf(leds, Led::noteC)));
        CHECK(ledOf(leds, Led::k100) == LedState::steady);
    }
    {
        TestController c;
        writeTestMemory(c);
        SeqRecorder r(static_cast<std::size_t>(pass + 20000));
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        c.press(patternKey(3), stepTick(3));
        c.render(static_cast<int>(stepTick(1, 1) + 6000));
        c.setInstrumentation(nullptr);
        for (auto t = stepTick(3) + 240; t < stepTick(1, 1); t += 100)
        {
            const auto& leds = r.at(t).leds;
            REQUIRE(patternLedOf(leds, 3) == LedState::steady);
            REQUIRE(isFlashing(patternLedOf(leds, 1)));
        }
        CHECK(isFlashing(patternLedOf(r.at(stepTick(1, 1)).leds, 3)));
        CHECK(patternLedOf(r.at(stepTick(1, 1)).leds, 1) == LedState::off);
    }
    {
        TestController c;
        writeTestMemory(c);
        SeqRecorder r(static_cast<std::size_t>(pass + 20000));
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        c.press(Control::k200, stepTick(3));
        c.render(static_cast<int>(stepTick(1, 1)));
        c.setInstrumentation(nullptr);
        for (auto t = stepTick(3) + 10; t < stepTick(1, 1); t += 100)
        {
            const auto& leds = r.at(t).leds;
            REQUIRE(isFlashing(patternLedOf(leds, 1)));
            REQUIRE(ledOf(leds, Led::k100) == LedState::steady);
            REQUIRE(ledOf(leds, Led::k200) == LedState::off);
        }
    }
}

TEST_CASE("AC-R-LED-4.1 flash timing: 250 ms from time zero or the Stop; Ticks 0..11 on while Running",
          "[seq][led]")
{
    TestController c;
    SeqRecorder r(48000 * 4);
    c.setInstrumentation(&r);
    const std::int64_t runStart = 30000;
    const std::int64_t stopAt = 120017; // arbitrary sample
    c.press(Control::runStop, runStart);
    c.press(Control::runStop, stopAt);
    c.render(48000 * 4);
    c.setInstrumentation(nullptr);

    const auto led1 = [&](std::int64_t t) { return patternLedOf(r.at(t).leds, 1); };
    for (std::int64_t t = 0; t < 12000; ++t)
        REQUIRE(led1(t) == LedState::flashingOn);
    for (std::int64_t t = 12000; t < 24000; ++t)
        REQUIRE(led1(t) == LedState::flashingOff);

    const std::int64_t firstTick = runStart + 480;
    for (std::int64_t t = runStart; t < firstTick + 12000; ++t)
        REQUIRE(led1(t) == LedState::flashingOn);
    for (std::int64_t t = firstTick + 12000; t < firstTick + 24000; ++t)
        REQUIRE(led1(t) == LedState::flashingOff);
    for (std::int64_t t = firstTick + 24000; t < firstTick + 36000; ++t)
        REQUIRE(led1(t) == LedState::flashingOn);

    for (std::int64_t t = stopAt; t < stopAt + 12000; ++t)
        REQUIRE(led1(t) == LedState::flashingOn);
    for (std::int64_t t = stopAt + 12000; t < stopAt + 24000; ++t)
        REQUIRE(led1(t) == LedState::flashingOff);
}

TEST_CASE("AC-R-LED-5.1 Pitch Submode shows the last Pitch Entry", "[seq][led]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.writePattern(0, Section::A, 2, parsePattern("C / N"));
    c.press(patternKey(2), 100);
    c.press(Control::pitchMode, 1000);
    c.render(1600);
    CHECK(activeKeyLeds(c.leds()).empty());
    c.hold(Control::k9, 2000);
    c.press(Control::noteA, 2200);
    c.render(640);
    CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::noteA, Led::k9 }));
    c.release(Control::k9, 3000);
    c.render(6400);
    CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::noteA, Led::k9 }));
    c.hold(Control::tap, 10000);
    c.press(Control::k100, 10200);
    c.press(Control::k200, 10600);
    c.renderUntil(11520);
    CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::noteC, Led::k100, Led::k200 }));
    for (const auto led : activeKeyLeds(c.leds()))
        CHECK(ledOf(c.leds(), led) == LedState::steady);
}

TEST_CASE("AC-R-LED-6.1 Time Submode shows the last Time Entry", "[seq][led]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.press(Control::timeMode, 100);
    c.render(640);
    CHECK(activeKeyLeds(c.leds()).empty());
    c.press(Control::k9, 700); // Step 1 (a Tie at pointer 0 would be stored as Note)
    c.press(Control::k0, 1500);
    c.render(1600);
    CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::k0 }));
    CHECK(ledOf(c.leds(), Led::k0) == LedState::steady);
}

TEST_CASE("AC-R-LED-7.1 the number display", "[seq][led]")
{
    struct Case
    {
        std::initializer_list<Control> keys;
        int value;
    };
    const Control k1 = patternKey(1), k3 = patternKey(3), k5 = patternKey(5), k7 = patternKey(7);
    const Case cases[] = { { { Control::k100, k3, k1 }, 131 }, { { k5, k5 }, 55 },      { { Control::k100, k1 }, 101 },
                           { { k1, Control::k0 }, 10 },         { { k7 }, 7 },           { { Control::k100 }, 100 } };
    for (const auto& kase : cases)
    {
        CAPTURE(kase.value);
        TestController c;
        setMode(c, Mode::trackWrite);
        SeqRecorder r(48000 * 2);
        c.setInstrumentation(&r);
        enterNumber(c, 100, kase.keys);
        c.render(48000 * 2);
        c.setInstrumentation(nullptr);
        REQUIRE(c.state().measureEntryValue == kase.value);

        // Phases from time zero: 250 ms on/off; for 55 the 500 ms alternation starts steady.
        for (std::int64_t t = 24000; t < 96000; t += 500)
        {
            const auto& leds = r.at(t).leds;
            const bool on = (t / 12000) % 2 == 0;
            const auto flash = on ? LedState::flashingOn : LedState::flashingOff;
            std::vector<std::pair<Led, LedState>> expected;
            switch (kase.value)
            {
                case 131:
                    expected = { { Led::k100, LedState::steady }, { Led::noteE, LedState::steady }, { Led::noteC, flash } };
                    break;
                case 55:
                    expected = { { Led::noteG, (t / 24000) % 2 == 0 ? LedState::steady : flash } };
                    break;
                case 101: expected = { { Led::k100, LedState::steady }, { Led::noteC, flash } }; break;
                case 10: expected = { { Led::noteC, LedState::steady }, { Led::k0, flash } }; break;
                case 7: expected = { { Led::noteB, flash } }; break;
                case 100: expected = { { Led::k100, LedState::steady }, { Led::k0, flash } }; break;
                default: FAIL();
            }
            REQUIRE(activeKeyLeds(leds).size() == expected.size());
            for (const auto& [led, state] : expected)
                REQUIRE(ledOf(leds, led) == state);
        }
    }
}

TEST_CASE("AC-R-LED-8.1 Track modes show the Pattern now sounding; a candidate is steady until it loops",
          "[seq][led]")
{
    {
        TestController c;
        setMode(c, Mode::trackPlay);
        SeqRecorder r(static_cast<std::size_t>(pass * 2 + 10000));
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        c.render(static_cast<int>(stepTick(1, 2)));
        c.setInstrumentation(nullptr);
        for (int p = 0; p < 2; ++p)
            for (auto t = stepTick(1, p); t < stepTick(1, p + 1); t += 500)
            {
                REQUIRE(r.at(t).measure == p + 1);
                REQUIRE(activeKeyLeds(r.at(t).leds) == keyLeds({ Led::noteC, Led::k100 }));
                REQUIRE(isFlashing(patternLedOf(r.at(t).leds, 1)));
                REQUIRE(ledOf(r.at(t).leds, Led::k100) == LedState::steady);
            }
    }
    {
        TestController c;
        setMode(c, Mode::trackWrite);
        SeqRecorder r(static_cast<std::size_t>(pass * 2 + 10000));
        c.setInstrumentation(&r);
        c.press(Control::runStop, runAt);
        c.press(patternKey(2), stepTick(3));
        c.render(static_cast<int>(stepTick(1, 1) + 20000));
        c.setInstrumentation(nullptr);
        for (auto t = stepTick(3) + 240; t < stepTick(1, 1); t += 500)
        {
            REQUIRE(patternLedOf(r.at(t).leds, 2) == LedState::steady);
            REQUIRE(isFlashing(patternLedOf(r.at(t).leds, 1)));
        }
        for (auto t = stepTick(1, 1); t < stepTick(1, 1) + 20000; t += 500)
        {
            REQUIRE(isFlashing(patternLedOf(r.at(t).leds, 2)));
            REQUIRE(patternLedOf(r.at(t).leds, 1) == LedState::off);
        }
    }
}

TEST_CASE("AC-R-LED-9.1 the K9 LED shows a Step Count gesture", "[seq][led]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.hold(Control::function, 1000);
    c.press(Control::k9, 2000);
    c.release(Control::function, 20000);
    c.render(30000);
    c.setInstrumentation(nullptr);
    CHECK(ledOf(r.at(1999).leds, Led::k9) == LedState::off);
    for (std::int64_t t = 2000; t < 20000; ++t)
    {
        REQUIRE(ledOf(r.at(t).leds, Led::k9) == LedState::steady);
        REQUIRE(isFlashing(patternLedOf(r.at(t).leds, 1)));
    }
    CHECK(ledOf(r.at(20000).leds, Led::k9) == LedState::off);
    CHECK(isFlashing(patternLedOf(r.at(20000).leds, 1)));
}

TEST_CASE("AC-R-LED-10.1 the Shift display in Track Write", "[seq][led]")
{
    {
        TestController c;
        setMode(c, Mode::trackWrite);
        c.press(Control::runStop, runAt);
        c.press(patternKey(2), stepTick(2));
        c.hold(Control::pitchMode, stepTick(3));
        c.press(Control::noteG, stepTick(3) + 200);
        c.release(Control::pitchMode, stepTick(3) + 600);
        c.hold(Control::pitchMode, stepTick(5));
        c.renderUntil(stepTick(5) + 640);
        CHECK(c.state().candidate.first == 2);
        CHECK(c.state().candidate.shift == 7);
        CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::noteG }));
    }
    {
        TestController c;
        setMode(c, Mode::trackWrite);
        enterNumber(c, 100, { patternKey(2) });
        c.release(Control::function, 1000);
        c.press(Control::runStop, 2048);
        c.hold(Control::pitchMode, 20000);
        c.render(21000);
        CHECK(c.state().currentMeasure == 2);
        CHECK(c.state().running);
        CHECK_FALSE(c.state().candidate.valid());
        CHECK(activeKeyLeds(c.leds()) == keyLeds({ Led::noteF }));
    }
}
