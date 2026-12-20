// 7.11 MIDI (R-MIDI), R-RUN-3 (MIDI part), E-25, F-10 and outputs (R-OUT-1, R-OUT-2, R-OUT-4)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.

#include "../source/Parameters.h"
#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <tmpl_test/OfflineRenderer.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace vbx3;
using namespace vbx3::test;
using Catch::Matchers::WithinAbs;

namespace
{
namespace m = measure;

constexpr double fs = 48000.0;
constexpr std::int64_t twoMs = 96; // 2.0 ms at 48 kHz

/** The CPU Gate Probe changes value only at the listed samples inside [from, to). */
std::vector<std::int64_t> edgesIn(const std::vector<std::int64_t>& edges, std::int64_t from, std::int64_t to)
{
    return SeqRecorder::in(edges, from, to);
}

double peakAbs(const juce::AudioBuffer<float>& b, int channel, int from = 0, int to = -1)
{
    if (to < 0)
        to = b.getNumSamples();
    double peak = 0.0;
    for (int i = from; i < to; ++i)
        peak = std::max(peak, std::abs(static_cast<double>(b.getSample(channel, i))));
    return peak;
}

/** Control outputs and CV of two recordings are equal on every sample. */
bool sameControlOutputs(const SeqRecorder& a, const SeqRecorder& b)
{
    if (a.frames.size() != b.frames.size())
        return false;
    for (std::size_t i = 0; i < a.frames.size(); ++i)
    {
        const auto& x = a.frames[i];
        const auto& y = b.frames[i];
        if (x.code != y.code || x.gate != y.gate || x.slide != y.slide || x.latch != y.latch || x.accent != y.accent
            || x.cv != y.cv)
            return false;
    }
    return true;
}

bool sameAudio(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    if (a.getNumChannels() != b.getNumChannels() || a.getNumSamples() != b.getNumSamples())
        return false;
    for (int ch = 0; ch < a.getNumChannels(); ++ch)
        for (int i = 0; i < a.getNumSamples(); ++i)
            if (a.getSample(ch, i) != b.getSample(ch, i))
                return false;
    return true;
}

std::uint64_t midiBit(int note) { return std::uint64_t { 1 } << (note - 13); }
} // namespace

// ---- R-MIDI-1 -----------------------------------------------------------------------------------------

TEST_CASE("AC-R-MIDI-1.1 Given Fresh and Stopped, when note-on 45 velocity 80 arrives at sample 1000 and note-off at "
          "sample 20000, then CV is 2.750 V, CPU Gate is on for 1000 to 19999, Accent off, fundamental 110.0 Hz",
          "[midi]")
{
    SECTION("note 45, velocity 80")
    {
        TestController c;
        ProbeRecorder probes(24000);
        c.setInstrumentation(&probes);
        c.noteOn(45, 80, 1000);
        c.noteOff(45, 20000);
        const auto out = c.render(24000);
        c.setInstrumentation(nullptr);

        const auto& f = probes.all();
        REQUIRE(f.size() == 24000);
        for (std::size_t i = 0; i < f.size(); ++i)
            REQUIRE(f[i].seq.control.cpuGate == (i >= 1000 && i < 20000));
        CHECK(f[1000].seq.control.latchEvent);
        CHECK(f[1000].seq.control.dacCode == 32);
        CHECK_FALSE(f[1000].seq.control.slideLine);
        CHECK_FALSE(f[10000].seq.control.accent);
        CHECK_THAT(dacVolts(f[10000].seq.control.dacCode), WithinAbs(2.750, 1e-9));
        CHECK_THAT(f[10000].voice.cv, WithinAbs(2.750, 0.001));
        CHECK_THAT(f[19999].voice.cv, WithinAbs(2.750, 0.001));
        CHECK(peakAbs(out, 0, 1000, 20000) > 0.01);

        // B.2: the SAW Probe rising through 8.225 V, from 0.2 s after the Note start to its end (D-I-1).
        const auto saw = probes.voice(&VoiceProbes::saw);
        const double f0 = m::frequencyFromCrossings(saw, fs, 8.225, 1000 + 9600, 20000);
        CAPTURE(f0);
        CHECK(std::abs(m::cents(f0, 110.0)) <= 2.0);
    }

    SECTION("velocity 100 sets the Accent bit, 99 does not")
    {
        TestController c;
        SeqRecorder r(20000);
        c.setInstrumentation(&r);
        c.noteOn(45, 100, 1000);
        c.noteOff(45, 5000);
        c.noteOn(45, 99, 10000);
        c.noteOff(45, 15000);
        c.render(20000);
        c.setInstrumentation(nullptr);
        CHECK(r.at(1000).latch);
        CHECK(r.at(1000).accent);
        CHECK(r.at(3000).accent);
        CHECK(r.at(10000).latch);
        CHECK_FALSE(r.at(10000).accent);
    }

    SECTION("notes 12 and 77 produce nothing (E-25)")
    {
        TestController c;
        SeqRecorder r(20000);
        c.setInstrumentation(&r);
        c.noteOn(12, 100, 1000);
        c.noteOn(77, 100, 2000);
        const auto out = c.render(10000);
        CHECK(c.state().heldMidiNotes == 0);
        c.noteOff(12, 12000);
        c.noteOff(77, 12000);
        c.render(10000);
        c.setInstrumentation(nullptr);
        CHECK(r.latches.empty());
        CHECK(r.rises.empty());
        CHECK(r.falls.empty());
        CHECK(peakAbs(out, 0) <= 1e-6);
    }

    SECTION("notes 13 and 76 are the range limits: DAC codes 0 and 63")
    {
        TestController c;
        SeqRecorder r(20000);
        c.setInstrumentation(&r);
        c.noteOn(13, 64, 1000);
        c.noteOff(13, 5000);
        c.noteOn(76, 64, 10000);
        c.noteOff(76, 15000);
        c.render(20000);
        c.setInstrumentation(nullptr);
        CHECK(r.at(1000).code == 0);
        CHECK(r.at(10000).code == 63);
        CHECK(r.rises == std::vector<std::int64_t> { 1000, 10000 });
        CHECK(r.falls == std::vector<std::int64_t> { 5000, 15000 });
    }

    SECTION("a note-on with velocity 0 acts as a note-off, on any channel")
    {
        TestController c;
        SeqRecorder r(20000);
        c.setInstrumentation(&r);
        c.noteOn(45, 80, 1000);
        c.midi(juce::MidiMessage::noteOn(5, 45, static_cast<juce::uint8>(0)), 8000);
        c.render(20000);
        c.setInstrumentation(nullptr);
        CHECK(r.rises == std::vector<std::int64_t> { 1000 });
        CHECK(r.falls == std::vector<std::int64_t> { 8000 });
        CHECK(c.state().heldMidiNotes == 0);
    }

    SECTION("a note-on for a note already held is ignored")
    {
        TestController c;
        SeqRecorder r(20000);
        c.setInstrumentation(&r);
        c.noteOn(45, 80, 1000);
        c.midi(juce::MidiMessage::noteOn(3, 45, static_cast<juce::uint8>(120)), 4000);
        c.noteOff(45, 8000);
        c.render(20000);
        c.setInstrumentation(nullptr);
        CHECK(r.latches.size() == 1);
        CHECK_FALSE(r.at(5000).accent);
        CHECK(r.rises == std::vector<std::int64_t> { 1000 });
        CHECK(r.falls == std::vector<std::int64_t> { 8000 });
    }
}

TEST_CASE("AC-R-MIDI-1.2 Given Stopped and MIDI note 36 held for 100 ms, when note-off 36 and note-on 43 arrive on "
          "the same sample, then CPU Gate falls on that sample, DAC code 30 is Latched, Slide Line off, gate rises "
          "2.0 ms later",
          "[midi]")
{
    TestController c;
    SeqRecorder r(20000);
    c.setInstrumentation(&r);
    const std::int64_t on = 1000;
    const std::int64_t s = on + 4800;
    c.noteOn(36, 80, on);
    c.noteOff(36, s);
    c.noteOn(43, 80, s);
    c.render(20000);
    c.setInstrumentation(nullptr);

    REQUIRE(r.rises.size() == 2);
    CHECK(r.rises[0] == on);
    CHECK(r.falls == std::vector<std::int64_t> { s });
    CHECK(r.at(s).latch);
    CHECK(r.at(s).code == 30);
    CHECK_FALSE(r.at(s).slide);
    CHECK(std::abs(r.rises[1] - (s + twoMs)) <= 1);
    CHECK(r.slideOn.empty());
}

TEST_CASE("VBX3: MIDI gate on waits 2.0 ms after any CPU Gate off (R-MIDI-1, A-41)", "[midi]")
{
    TestController c;
    SeqRecorder r(20000);
    c.setInstrumentation(&r);
    c.noteOn(36, 80, 1000);
    c.noteOff(36, 5000);
    c.noteOn(40, 80, 5050);  // 50 samples after the gate off: gate on at 5000 + 96
    c.noteOff(40, 5070);     // before that gate on: the pending gate on is discarded (R-SEQ-14 a)
    c.noteOn(43, 80, 5080);  // still within 2.0 ms of the off at 5000
    c.noteOff(43, 9000);
    c.noteOn(45, 80, 9000 + twoMs); // exactly 2.0 ms later: at once
    c.render(20000);
    c.setInstrumentation(nullptr);

    CHECK(r.rises == std::vector<std::int64_t> { 1000, 5000 + twoMs, 9000 + twoMs });
    CHECK(r.falls == std::vector<std::int64_t> { 5000, 9000 });
    CHECK(r.at(5050).code == 27);
    CHECK(r.at(5080).code == 30);
}

// ---- R-MIDI-2, R-MIDI-3 ----------------------------------------------------------------------------------

TEST_CASE("AC-R-MIDI-2.1 Given note 36 held, when note-on 48 arrives, then there is no gate edge, the Slide Line is "
          "on and CV glides from 2.000 V toward 3.000 V",
          "[midi]")
{
    TestController c;
    SeqRecorder r(30000);
    c.setInstrumentation(&r);
    c.noteOn(36, 80, 1000);
    const std::int64_t s = 10000;
    c.noteOn(48, 80, s);
    c.render(30000);
    c.setInstrumentation(nullptr);

    CHECK(r.rises == std::vector<std::int64_t> { 1000 });
    CHECK(r.falls.empty());
    CHECK(r.slideOn == std::vector<std::int64_t> { s });
    CHECK(r.at(s).latch);
    CHECK(r.at(s).code == 35);
    CHECK_THAT(r.at(s - 1).cv, WithinAbs(2.000, 0.001));
    for (std::int64_t t = s + 1; t < 30000; ++t)
        REQUIRE(r.at(t).cv >= r.at(t - 1).cv - 1e-6f);
    CHECK(r.at(s + 48).cv > 2.01f);
    CHECK(r.at(s + 48).cv < 2.5f); // a glide, not a jump
    CHECK_THAT(r.at(s + 14400).cv, WithinAbs(3.000, 0.005));
    CHECK(c.state().heldMidiNotes == (midiBit(36) | midiBit(48)));
}

TEST_CASE("AC-R-MIDI-3.1 Given notes 36 then 48 held, when note-off 48 arrives, then CV glides back toward 2.000 V "
          "with the gate on; note-off 36 turns the gate off; a note-off of a held note that is not sounding changes "
          "nothing",
          "[midi]")
{
    SECTION("36 then 48, note-off 48 then 36")
    {
        TestController c;
        SeqRecorder r(40000);
        c.setInstrumentation(&r);
        c.noteOn(36, 80, 1000);
        c.noteOn(48, 120, 5000);
        const std::int64_t off48 = 15000;
        const std::int64_t off36 = 30000;
        c.noteOff(48, off48);
        c.noteOff(36, off36);
        c.render(40000);
        c.setInstrumentation(nullptr);

        CHECK(r.rises == std::vector<std::int64_t> { 1000 });
        CHECK(r.falls == std::vector<std::int64_t> { off36 });
        CHECK(r.at(5000).accent);
        CHECK(r.at(off48).latch);
        CHECK(r.at(off48).code == 23);
        CHECK(r.at(off48).slide);
        CHECK_FALSE(r.at(off48).accent); // the target's own velocity sets the Accent bit
        CHECK_THAT(r.at(off48 - 1).cv, WithinAbs(3.000, 0.005));
        for (std::int64_t t = off48 + 1; t < off36; ++t)
        {
            REQUIRE(r.at(t).gate);
            REQUIRE(r.at(t).cv <= r.at(t - 1).cv + 1e-6f);
        }
        CHECK(r.at(off48 + 48).cv < 2.99f);
        CHECK_THAT(r.at(off36 - 1).cv, WithinAbs(2.000, 0.005));
        CHECK_FALSE(r.at(off36).gate);
        CHECK(r.at(off36).slide); // the Slide Line stays as it is (R-SEQ-8)
        CHECK(c.state().heldMidiNotes == 0);
    }

    SECTION("36, 40, 43 held, note-off 40")
    {
        TestController c;
        SeqRecorder r(30000);
        c.setInstrumentation(&r);
        c.noteOn(36, 80, 1000);
        c.noteOn(40, 80, 2000);
        c.noteOn(43, 80, 3000);
        const std::int64_t off40 = 15000;
        c.noteOff(40, off40);
        c.render(30000);
        c.setInstrumentation(nullptr);

        CHECK(r.rises == std::vector<std::int64_t> { 1000 });
        CHECK(r.falls.empty());
        CHECK(r.latchesIn(off40, 30000).empty());
        for (std::int64_t t = off40; t < 30000; ++t)
        {
            REQUIRE(r.at(t).code == 30);
            REQUIRE(r.at(t).gate);
            REQUIRE(std::abs(r.at(t).cv - r.at(off40 - 1).cv) <= 1e-4f);
        }
        CHECK(c.state().heldMidiNotes == (midiBit(36) | midiBit(43)));
    }

    SECTION("the most recently pressed held note becomes the target")
    {
        TestController c;
        SeqRecorder r(30000);
        c.setInstrumentation(&r);
        c.noteOn(36, 80, 1000);
        c.noteOn(50, 80, 2000);
        c.noteOn(40, 80, 3000);
        c.noteOff(50, 4000);  // not sounding: removed only
        c.noteOff(40, 10000); // sounding: target is 36 (50 is no longer held)
        c.render(20000);
        c.setInstrumentation(nullptr);
        CHECK(r.latchesIn(4000, 10000).empty());
        CHECK(r.at(10000).latch);
        CHECK(r.at(10000).code == 23);
        CHECK(r.falls.empty());
    }
}

// ---- R-MIDI-4, R-RUN-3 ---------------------------------------------------------------------------------

TEST_CASE("AC-R-MIDI-4.1 Given Running, when note-on 60 arrives, then CV, gate and Memory are unaffected", "[midi]")
{
    auto renderRun = [](bool withMidi, SeqRecorder& r, Memory& memoryAfter)
    {
        TestController c;
        c.setInstrumentation(&r);
        c.press(Control::runStop, 1000);
        if (withMidi)
        {
            c.noteOn(60, 127, 20000);
            c.noteOn(36, 64, 30000);
            c.noteOff(60, 40000);
            c.noteOff(36, 45000);
        }
        c.render(60000);
        c.setInstrumentation(nullptr);
        memoryAfter = c.memory();
        if (withMidi)
            CHECK(c.state().heldMidiNotes == 0);
    };

    SeqRecorder plain(60000), withMidi(60000);
    Memory memoryPlain, memoryMidi;
    renderRun(false, plain, memoryPlain);
    renderRun(true, withMidi, memoryMidi);
    REQUIRE(withMidi.at(20000).running);
    CHECK(sameControlOutputs(plain, withMidi));
    CHECK(memoryPlain == memoryMidi);
    CHECK(memoryMidi == makeDemoMemory());
}

TEST_CASE("AC-R-RUN-3.1 Given Stopped with MIDI note 36 held and sounding, when RUN/STOP is pressed, then the held "
          "MIDI note is released and CPU Gate is off on the run start sample until Step 1's gate on",
          "[midi][seq]")
{
    TestController c;
    SeqRecorder r(30000);
    c.setInstrumentation(&r);
    c.noteOn(36, 80, 1000);
    const std::int64_t runAt = 10000;
    c.press(Control::runStop, runAt);
    c.render(runAt - 64);
    REQUIRE(c.state().heldMidiNotes == midiBit(36));
    c.renderUntil(runAt + 64);
    CHECK(c.state().heldMidiNotes == 0);
    c.noteOff(36, runAt + 2000); // the later note-off does nothing
    c.render(30000 - static_cast<int>(runAt + 64));
    c.setInstrumentation(nullptr);

    REQUIRE(r.at(runAt - 1).gate);
    REQUIRE(r.at(runAt).running);
    CHECK_FALSE(r.at(runAt - 1).running);
    REQUIRE(r.falls.size() >= 1);
    CHECK(r.falls[0] == runAt);
    const auto rises = edgesIn(r.rises, runAt, 30000);
    REQUIRE(!rises.empty());
    CHECK(inOnWindow(c, tickTime(c, runAt, 1, 0), rises[0]));
    for (std::int64_t t = runAt; t < rises[0]; ++t)
        REQUIRE_FALSE(r.at(t).gate);
}

// ---- R-MIDI-5 ------------------------------------------------------------------------------------------

TEST_CASE("AC-R-MIDI-5.1 Given Pitch Submode and MIDI note 36 held, when the A Note Key is pressed, then the MIDI "
          "note is released and the Panel sound of A starts per R-SEQ-12; a note-on 40 while A is held changes "
          "nothing",
          "[midi][seq]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(40000);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 100);
    c.noteOn(36, 80, 2000);
    const std::int64_t pressA = 10000;
    const std::int64_t releaseA = 30000;
    c.hold(Control::noteA, pressA);
    c.noteOn(40, 127, 20000);
    c.release(Control::noteA, releaseA);
    c.render(static_cast<int>(pressA - 64));
    REQUIRE(c.state().submode == Submode::pitch);
    REQUIRE(c.state().heldMidiNotes == midiBit(36));
    c.renderUntil(pressA + 64);
    CHECK(c.state().heldMidiNotes == 0);
    c.renderUntil(25000);
    CHECK(c.state().heldMidiNotes == 0);
    c.noteOff(40, 26000);
    c.noteOff(36, 26000);
    c.renderUntil(40000);
    c.setInstrumentation(nullptr);

    // R-SEQ-12 retrigger: CPU Gate off on the press sample, Latch and gate on 1.0 ms after the next
    // Service Tick; the sound ends 2.35 ms after the Service Tick at or after the release.
    const auto latchAt = serviceTickEdge(c, pressA, 1.0);
    CHECK(r.rises == std::vector<std::int64_t> { 2000, latchAt });
    CHECK(r.falls == std::vector<std::int64_t> { pressA, serviceTickEdge(c, releaseA, 2.35) });
    const auto latches = r.latchesIn(pressA, 40000);
    REQUIRE(latches.size() == 1);
    CHECK(latches[0].t == latchAt);
    CHECK(latches[0].code == 23 + 9);
    CHECK_FALSE(latches[0].slide);
}

TEST_CASE("VBX3: MIDI events come after the Panel events of their sample (R-GEN-2); MIDI note-ons are ignored "
          "until the Panel sound's CPU Gate off has taken effect (R-MIDI-5, A-40)",
          "[midi][seq]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(40000);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 100);
    const std::int64_t s = 10000;
    c.noteOn(36, 80, s); // same sample as the A press: the Panel sound starts first, the note-on is ignored
    c.hold(Control::noteA, s);
    const std::int64_t releaseA = 20000;
    c.release(Control::noteA, releaseA);
    const auto gateOff = serviceTickEdge(c, releaseA, 2.35);
    c.noteOn(40, 80, gateOff - 1); // the Panel sound is still on: ignored
    c.noteOn(43, 80, gateOff + 10); // accepted; CPU Gate on 2.0 ms after the Panel sound's gate off
    c.noteOff(43, 30000);
    c.noteOff(40, 30000);
    c.noteOff(36, 30000);
    c.render(40000);
    c.setInstrumentation(nullptr);

    const auto panelOn = serviceTickEdge(c, s, 1.0);
    CHECK(r.rises == std::vector<std::int64_t> { panelOn, gateOff + twoMs });
    CHECK(r.falls == std::vector<std::int64_t> { gateOff, 30000 });
    const auto latches = r.latchesIn(0, 40000);
    REQUIRE(latches.size() == 2);
    CHECK(latches[0].t == panelOn);
    CHECK(latches[0].code == 32);
    CHECK(latches[1].t == gateOff + 10);
    CHECK(latches[1].code == 30);
}

TEST_CASE("VBX3: a state load and Memory Reset release held MIDI notes with CPU Gate off on the load sample "
          "(R-STATE-2, F-9)",
          "[midi][state]")
{
    juce::MemoryBlock fresh;
    {
        VBX3AudioProcessor p;
        p.getStateInformation(fresh);
    }
    for (const bool reset : { false, true })
    {
        CAPTURE(reset);
        TestController c;
        SeqRecorder r(20000);
        c.setInstrumentation(&r);
        c.noteOn(36, 80, 1000);
        c.noteOn(43, 80, 2000);
        c.render(6400);
        REQUIRE(c.state().heldMidiNotes == (midiBit(36) | midiBit(43)));
        if (reset)
            c.confirmMemoryReset();
        else
            c.processor().setStateInformation(fresh.getData(), static_cast<int>(fresh.getSize()));
        c.noteOff(43, 8000); // no longer held: nothing
        c.render(20000 - 6400);
        c.setInstrumentation(nullptr);
        CHECK(c.state().heldMidiNotes == 0);
        CHECK(r.rises == std::vector<std::int64_t> { 1000 });
        CHECK(r.falls == std::vector<std::int64_t> { 6400 });
        CHECK(r.latchesIn(6400, 20000).empty());
    }
}

// ---- R-MIDI-6, E-25 ---------------------------------------------------------------------------------------

TEST_CASE("AC-R-MIDI-6.1 Given two held MIDI notes, when CC 123 arrives, then the gate goes off on that sample; the "
          "same for CC 120. Program change, pitch bend and CC 1 change nothing",
          "[midi]")
{
    for (const int controller : { 123, 120 })
    {
        CAPTURE(controller);
        TestController c;
        SeqRecorder r(20000);
        c.setInstrumentation(&r);
        c.noteOn(36, 80, 1000);
        c.noteOn(43, 80, 2000);
        const std::int64_t at = 8000;
        c.midi(juce::MidiMessage::controllerEvent(7, controller, 0), at);
        c.render(static_cast<int>(at + 64));
        CHECK(c.state().heldMidiNotes == 0);
        c.noteOff(36, 9000); // no longer held: nothing
        c.noteOn(48, 80, 12000); // a new note starts with its own gate edge
        c.render(20000 - static_cast<int>(at + 64));
        c.setInstrumentation(nullptr);
        CHECK(r.falls == std::vector<std::int64_t> { at });
        CHECK(r.rises == std::vector<std::int64_t> { 1000, 12000 });
        CHECK(r.at(at).slide); // the Slide Line stays as it is
        CHECK_FALSE(r.at(12000).slide);
    }

    SECTION("CC 123 and CC 120 with no held note change nothing")
    {
        TestController c;
        SeqRecorder r(10000);
        c.setInstrumentation(&r);
        c.midi(juce::MidiMessage::controllerEvent(1, 123, 0), 1000);
        c.midi(juce::MidiMessage::controllerEvent(1, 120, 0), 2000);
        c.render(10000);
        c.setInstrumentation(nullptr);
        CHECK(r.rises.empty());
        CHECK(r.falls.empty());
        CHECK(r.latches.empty());
    }

    SECTION("other messages change nothing (E-25)")
    {
        auto renderWith = [](bool extra, SeqRecorder& r)
        {
            TestController c;
            c.setInstrumentation(&r);
            c.noteOn(36, 80, 1000);
            c.noteOn(43, 80, 2000);
            if (extra)
            {
                c.midi(juce::MidiMessage::programChange(1, 5), 4000);
                c.midi(juce::MidiMessage::pitchWheel(1, 16000), 5000);
                c.midi(juce::MidiMessage::controllerEvent(1, 1, 127), 6000);
                c.midi(juce::MidiMessage::controllerEvent(2, 64, 127), 6500);
                c.midi(juce::MidiMessage::aftertouchChange(1, 43, 100), 7000);
                c.midi(juce::MidiMessage::channelPressureChange(1, 90), 7500);
                c.midi(juce::MidiMessage::midiStart(), 8000);
                c.midi(juce::MidiMessage::midiStop(), 8050);
                c.midi(juce::MidiMessage::midiClock(), 8100);
                const std::uint8_t sysex[] = { 0x7e, 0x7f, 0x09, 0x01 };
                c.midi(juce::MidiMessage::createSysExMessage(sysex, static_cast<int>(sizeof(sysex))), 8200);
            }
            const auto out = c.render(20000);
            c.setInstrumentation(nullptr);
            CHECK(c.state().heldMidiNotes == (midiBit(36) | midiBit(43)));
            return out;
        };
        SeqRecorder a(20000), b(20000);
        const auto plain = renderWith(false, a);
        const auto extra = renderWith(true, b);
        CHECK(sameControlOutputs(a, b));
        CHECK(sameAudio(plain, extra));
    }
}

// ---- R-OUT -----------------------------------------------------------------------------------------------

TEST_CASE("AC-R-OUT-1.1 Given a stereo main bus, then both channels are identical sample for sample; given a mono "
          "main bus, the single channel equals them. Given no notes and Stopped for 1 s after prepare, the output "
          "is within 1e-6 of zero",
          "[outputs][midi]")
{
    auto renderNotes = [](bool mono)
    {
        ControllerOptions options;
        options.monoMain = mono;
        options.cvGateBus = !mono;
        options.blockSizes = { 64, 17, 511 };
        TestController c(options);
        c.noteOn(36, 100, 100);
        c.noteOn(48, 80, 6000);
        c.noteOff(36, 9000);
        c.noteOff(48, 20000);
        return c.render(30000);
    };
    const auto stereo = renderNotes(false);
    const auto mono = renderNotes(true);
    REQUIRE(stereo.getNumChannels() == 4);
    REQUIRE(mono.getNumChannels() == 1);
    CHECK(peakAbs(stereo, 0) > 0.05);
    bool identical = true;
    for (int i = 0; i < stereo.getNumSamples(); ++i)
        identical = identical && stereo.getSample(0, i) == stereo.getSample(1, i)
                    && mono.getSample(0, i) == stereo.getSample(0, i);
    CHECK(identical);

    for (const double rate : tmpl_test::sampleRates)
    {
        CAPTURE(rate);
        ControllerOptions options;
        options.sampleRate = rate;
        options.blockSizes = tmpl_test::oddBlockSizes;
        TestController c(options);
        const auto silent = c.render(static_cast<int>(rate));
        CHECK(peakAbs(silent, 0) <= 1e-6);
        CHECK(peakAbs(silent, 1) <= 1e-6);
    }
}

TEST_CASE("AC-R-OUT-2.1 Given the CV/Gate bus enabled and C held in Pitch Submode, then channel 1 is 0.2000 and "
          "channel 2 rises from below 0.01 to 0.95 or more within 8.0 ms of the CPU Gate rising edge; layouts",
          "[outputs]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(48000);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 100);
    const std::int64_t pressC = 10000;
    c.hold(Control::noteC, pressC);
    c.release(Control::noteC, 40000);
    const auto out = c.render(48000);
    c.setInstrumentation(nullptr);
    REQUIRE(out.getNumChannels() == 4);

    const auto rises = edgesIn(r.rises, pressC, 48000);
    REQUIRE(rises.size() == 1);
    const auto rise = static_cast<int>(rises[0]);
    for (int i = 0; i < out.getNumSamples(); ++i)
        REQUIRE_THAT(out.getSample(2, i), WithinAbs(0.2, 1e-4));
    CHECK(peakAbs(out, 3, 0, rise) < 0.01);
    const int window = static_cast<int>(std::floor(0.008 * fs));
    double reached = 0.0;
    for (int i = rise; i <= rise + window; ++i)
        reached = std::max(reached, static_cast<double>(out.getSample(3, i)));
    CHECK(reached >= 0.95);

    using tmpl_test::makeLayout;
    const auto stereo = juce::AudioChannelSet::stereo();
    const auto mono = juce::AudioChannelSet::mono();
    const auto disabled = juce::AudioChannelSet::disabled();
    auto& p = c.processor();
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({ stereo }, { stereo, stereo })));
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({ mono }, { mono, disabled })));
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({}, { stereo, mono })));
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({}, { juce::AudioChannelSet::create5point1(), disabled })));
    CHECK(p.checkBusesLayoutSupported(makeLayout({}, { mono, disabled })));
    CHECK(p.checkBusesLayoutSupported(makeLayout({}, { stereo, stereo })));
}

TEST_CASE("AC-R-OUT-4.1 Given sync Host and Running on a playing transport, when 1 s is rendered through "
          "processBlockBypassed and then 1 s through processBlock, then every bypassed output sample is 0 and the "
          "Tick times equal those of the same render without bypass",
          "[outputs][seq]")
{
    struct Result
    {
        juce::AudioBuffer<float> first, second;
        std::vector<TickRecord> ticks;
    };
    auto renderHost = [](bool bypassFirst)
    {
        TestController c;
        c.setParameter(params::sync, 1.0f);
        c.playHead().play(0, 120.0, 0.0);
        SeqRecorder r(0);
        c.setInstrumentation(&r);
        Result result;
        result.first = c.render(48000, bypassFirst);
        CHECK(c.state().running);
        result.second = c.render(48000, false);
        c.setInstrumentation(nullptr);
        result.ticks = r.ticks;
        return result;
    };
    const auto bypassed = renderHost(true);
    const auto reference = renderHost(false);

    REQUIRE(bypassed.first.getNumChannels() == 4);
    for (int ch = 0; ch < 4; ++ch)
        CHECK(peakAbs(bypassed.first, ch) == 0.0);
    CHECK(peakAbs(reference.first, 0) > 0.05); // the bypass silenced a sounding Pattern

    REQUIRE(reference.ticks.size() > 90); // 2 s at 48 Ticks per second
    REQUIRE(bypassed.ticks.size() == reference.ticks.size());
    bool sameTicks = true;
    for (std::size_t i = 0; i < reference.ticks.size(); ++i)
        sameTicks = sameTicks && bypassed.ticks[i].t == reference.ticks[i].t
                    && bypassed.ticks[i].step == reference.ticks[i].step
                    && bypassed.ticks[i].tickInStep == reference.ticks[i].tickInStep;
    CHECK(sameTicks);
    // Everything ran as in processBlock, so the next second is identical too.
    CHECK(sameAudio(bypassed.second, reference.second));
}

// ---- F-10 ----------------------------------------------------------------------------------------------

TEST_CASE("AC-F-10.1 Given Stopped, when note-on 36 at 0, 43 at 4800, note-off 36 at 9600, 43 at 14400, note-on 48 "
          "at 24000 and note-off 48 at 28800 arrive, then the gate rises only at 0 and 24000 and falls only at "
          "14400 and 28800",
          "[flow][midi]")
{
    TestController c;
    SeqRecorder r(40000);
    c.setInstrumentation(&r);
    c.noteOn(36, 64, 0);
    c.noteOn(43, 64, 4800);
    c.noteOff(36, 9600);
    c.noteOff(43, 14400);
    c.noteOn(48, 64, 24000);
    c.noteOff(48, 28800);
    c.render(40000);
    c.setInstrumentation(nullptr);

    CHECK(r.rises == std::vector<std::int64_t> { 0, 24000 });
    CHECK(r.falls == std::vector<std::int64_t> { 14400, 28800 });
    CHECK(r.slideOn == std::vector<std::int64_t> { 4800 });
    CHECK(r.slideOff == std::vector<std::int64_t> { 24000 });
    REQUIRE(r.latches.size() == 3);
    CHECK(r.latches[0].t == 0);
    CHECK(r.latches[0].code == 23);
    CHECK(r.latches[1].t == 4800);
    CHECK(r.latches[1].code == 30);
    CHECK(r.latches[2].t == 24000);
    CHECK(r.latches[2].code == 35);
    for (const auto& f : r.frames)
        REQUIRE_FALSE(f.accent);
}

// ---- Template test kept by every instrument (docs/ADDING_A_PLUGIN.md section 4, DECISIONS D-18) --------

TEST_CASE("VBX3: a MIDI note starts sample-accurately at its timestamp", "[render][midi]")
{
    const auto sampleRate = GENERATE(from_range(tmpl_test::sampleRates));
    const auto blockSizes = GENERATE(std::vector<int> { 512 }, std::vector<int> { 1 }, tmpl_test::oddBlockSizes);
    const auto timestamp = GENERATE(0, 1, 16, 17, 100, 511, 1000);
    CAPTURE(sampleRate, blockSizes, timestamp);

    VBX3AudioProcessor processor;
    const int length = 1024 + static_cast<int>(0.02 * sampleRate);
    ProbeRecorder probes(static_cast<std::size_t>(length));
    processor.setInstrumentation(&probes);
    tmpl_test::OfflineRenderer renderer(processor,
                                        tmpl_test::makeLayout({}, { juce::AudioChannelSet::stereo(),
                                                                    juce::AudioChannelSet::stereo() }),
                                        sampleRate, blockSizes);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 36, static_cast<juce::uint8>(100)), timestamp);
    const auto out = renderer.render({}, midi, length);
    processor.setInstrumentation(nullptr);

    // The Latch and the CPU Gate rising edge (the Voice's Trigger, R-MIDI-1) are on the timestamp's
    // sample; the analog GATE and the output follow from there through the circuit model (Appendix A).
    const auto& frames = probes.all();
    REQUIRE(frames.size() == static_cast<std::size_t>(length));
    int firstGate = -1, firstLatch = -1;
    for (int i = 0; i < length; ++i)
    {
        const auto& control = frames[static_cast<std::size_t>(i)].seq.control;
        if (firstGate < 0 && control.cpuGate)
            firstGate = i;
        if (firstLatch < 0 && control.latchEvent)
            firstLatch = i;
    }
    CHECK(firstGate == timestamp);
    CHECK(firstLatch == timestamp);
    CHECK(peakAbs(out, 3, 0, timestamp) == 0.0);    // GATE on the CV/Gate bus
    CHECK(peakAbs(out, 3, timestamp, length) > 0.5);
    // The main output is silent before the timestamp and sounds within 20 ms after it.
    CHECK(peakAbs(out, 0, 0, timestamp) <= 1e-6);
    CHECK(peakAbs(out, 0, timestamp, length) > 1e-3);
}
