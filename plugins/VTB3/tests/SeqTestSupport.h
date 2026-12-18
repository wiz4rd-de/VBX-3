#pragma once

// Helpers shared by the sequencer tests (Seq*Tests.cpp, EdgeCaseTests.cpp): a compact recorder of the
// sequencer Probes (N-8) and the timing terms of spec 13 ("Common terms").

#include "../source/Parameters.h"
#include "../source/core/Instrumentation.h"
#include "support/Fixtures.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace vtb3::test
{

/** One sample of the sequencer Probes. */
struct SeqFrame
{
    std::int64_t t = 0;
    std::uint8_t code = 0;
    bool gate = false;
    bool slide = false;
    bool latch = false;
    bool accent = false;
    bool tick = false;
    bool running = false;
    std::int8_t tickInStep = -1;
    std::int8_t group = -1;
    std::int8_t number = 0;
    std::int8_t step = 0;
    Section section = Section::A;
    std::int16_t measure = 1;
    float cv = 0.0f; ///< Voice CV Probe
    LedArray leds {};
};

struct TickRecord
{
    std::int64_t t = 0;
    int tickInStep = 0;
    int step = 0; ///< 1-based
    int group = -1;
    Section section = Section::A;
    int number = 0;
    int measure = 1;
};

struct LatchRecord
{
    std::int64_t t = 0;
    int code = 0;
    bool accent = false;
    bool slide = false;
    double volts() const { return (code + 1) / 12.0; }
};

/** Records the sequencer Probes. Frames are kept only when `keepFrames` (storage is reserved). Event
    lists (Ticks, Latches, gate and slide edges) are always kept. */
class SeqRecorder final : public Instrumentation
{
public:
    explicit SeqRecorder(std::size_t frameCapacity = 0, std::size_t eventCapacity = 200000)
    {
        frames.reserve(frameCapacity);
        ticks.reserve(eventCapacity);
        latches.reserve(eventCapacity);
        rises.reserve(eventCapacity);
        falls.reserve(eventCapacity);
        slideOn.reserve(eventCapacity);
        slideOff.reserve(eventCapacity);
    }

    void recordSample(const ProbeFrame& f) noexcept override
    {
        const auto& s = f.seq;
        if (frames.size() < frames.capacity())
        {
            SeqFrame x;
            x.t = f.sampleTime;
            x.code = s.control.dacCode;
            x.gate = s.control.cpuGate;
            x.slide = s.control.slideLine;
            x.latch = s.control.latchEvent;
            x.accent = s.control.accent;
            x.tick = s.tickEvent;
            x.running = s.running;
            x.tickInStep = s.tickInStep;
            x.group = s.playingGroup;
            x.number = s.playingNumber;
            x.step = s.stepNumber;
            x.section = s.playingSection;
            x.measure = s.currentMeasure;
            x.cv = f.voice.cv;
            x.leds = s.leds;
            frames.push_back(x);
        }
        if (s.tickEvent && ticks.size() < ticks.capacity())
            ticks.push_back({ f.sampleTime, s.tickInStep, s.stepNumber, s.playingGroup, s.playingSection,
                              s.playingNumber, s.currentMeasure });
        if (s.control.latchEvent && latches.size() < latches.capacity())
            latches.push_back({ f.sampleTime, s.control.dacCode, s.control.accent, s.control.slideLine });
        if (s.control.cpuGate != lastGate && rises.size() < rises.capacity() && falls.size() < falls.capacity())
            (s.control.cpuGate ? rises : falls).push_back(f.sampleTime);
        if (s.control.slideLine != lastSlide && slideOn.size() < slideOn.capacity()
            && slideOff.size() < slideOff.capacity())
            (s.control.slideLine ? slideOn : slideOff).push_back(f.sampleTime);
        lastGate = s.control.cpuGate;
        lastSlide = s.control.slideLine;
    }

    /** The frame of sample t (frames must be kept from the start of the recording). */
    const SeqFrame& at(std::int64_t t) const
    {
        REQUIRE(!frames.empty());
        const auto i = t - frames.front().t;
        REQUIRE(i >= 0);
        REQUIRE(static_cast<std::size_t>(i) < frames.size());
        return frames[static_cast<std::size_t>(i)];
    }

    /** Step-start Ticks (Tick 0 of each Step). */
    std::vector<TickRecord> stepStarts() const
    {
        std::vector<TickRecord> out;
        for (const auto& t : ticks)
            if (t.tickInStep == 0)
                out.push_back(t);
        return out;
    }

    /** Step 1 Ticks (Pattern starts). */
    std::vector<TickRecord> patternStarts() const
    {
        std::vector<TickRecord> out;
        for (const auto& t : ticks)
            if (t.tickInStep == 0 && t.step == 1)
                out.push_back(t);
        return out;
    }

    /** First Latch at or after t, if any. */
    std::optional<LatchRecord> latchAtOrAfter(std::int64_t t) const
    {
        for (const auto& l : latches)
            if (l.t >= t)
                return l;
        return std::nullopt;
    }

    std::vector<LatchRecord> latchesIn(std::int64_t from, std::int64_t to) const
    {
        std::vector<LatchRecord> out;
        for (const auto& l : latches)
            if (l.t >= from && l.t < to)
                out.push_back(l);
        return out;
    }

    static std::vector<std::int64_t> in(const std::vector<std::int64_t>& v, std::int64_t from, std::int64_t to)
    {
        std::vector<std::int64_t> out;
        for (auto x : v)
            if (x >= from && x < to)
                out.push_back(x);
        return out;
    }

    void clearEvents()
    {
        ticks.clear();
        latches.clear();
        rises.clear();
        falls.clear();
        slideOn.clear();
        slideOff.clear();
    }

    std::vector<SeqFrame> frames;
    std::vector<TickRecord> ticks;
    std::vector<LatchRecord> latches;
    std::vector<std::int64_t> rises;
    std::vector<std::int64_t> falls;
    std::vector<std::int64_t> slideOn;
    std::vector<std::int64_t> slideOff;

private:
    bool lastGate = false;
    bool lastSlide = false;
};

// ---- Timing terms of spec 13 ----------------------------------------------------------------------

/** Samples per millisecond at the controller's rate. */
inline double msToSamples(const TestController& c, double ms) { return ms * c.sampleRate() / 1000.0; }

/** On-window: 1.0 to 2.8 ms after a Tick time, widened by 1 sample on each side. */
inline bool inOnWindow(const TestController& c, double tickTime, std::int64_t edge)
{
    const auto d = static_cast<double>(edge) - tickTime;
    return d >= msToSamples(c, 1.0) - 1.0 && d <= msToSamples(c, 2.8) + 1.0;
}

/** Off-window: 2.35 to 4.15 ms after a Tick time, widened by 1 sample on each side. */
inline bool inOffWindow(const TestController& c, double tickTime, std::int64_t edge)
{
    const auto d = static_cast<double>(edge) - tickTime;
    return d >= msToSamples(c, 2.35) - 1.0 && d <= msToSamples(c, 4.15) + 1.0;
}

/** Edge `offsetMs` after the first Service Tick (k x 1.8 ms) at or after sample `cause`. */
inline std::int64_t serviceTickEdge(const TestController& c, std::int64_t cause, double offsetMs)
{
    const double period = 0.0018 * c.sampleRate();
    const double k = std::ceil(static_cast<double>(cause) / period - 1e-7);
    return static_cast<std::int64_t>(std::ceil(k * period + offsetMs * c.sampleRate() / 1000.0 - 1e-6));
}

/** Tick j of Step s (1-based) of the first pass, Sync Internal, Sixteenth: run start + 10 ms + ... */
inline double tickTime(const TestController& c, std::int64_t runStart, int s, int j, double tempo = 120.0,
                       int ticksPerStep = 6)
{
    const double tick = 60.0 / (24.0 * tempo) * c.sampleRate();
    return static_cast<double>(runStart) + 0.010 * c.sampleRate() + ((s - 1) * ticksPerStep + j) * tick;
}

/** The sample on which a continuous time takes effect. */
inline std::int64_t sampleOf(double time) { return static_cast<std::int64_t>(std::ceil(time - 1e-6)); }

/** Pattern-Play Mode etc.: set the `mode` parameter (takes effect at the next block start). */
inline void setMode(TestController& c, Mode mode) { c.setParameter(params::mode, static_cast<float>(mode)); }

/** "Pattern P is played": written into I-A-2, selected with Pattern Key 2 while Stopped in Pattern
    Play, then RUN/STOP pressed at `runAt`. Returns the run start sample. */
inline std::int64_t playPattern(TestController& c, const Pattern& p, std::int64_t selectAt = 64,
                                std::int64_t runAt = 1024)
{
    c.writePattern(0, Section::A, 2, p);
    c.press(patternKey(2), selectAt);
    c.press(Control::runStop, runAt);
    return runAt;
}

/** Test Memory of spec 13. */
inline void writeTestMemory(TestController& c)
{
    c.editMemory([](Memory& m, PanelState&) { writeTestMemory(m); });
}

inline constexpr std::uint32_t heldBit(Control c) { return std::uint32_t { 1 } << index(c); }

inline LedState ledOf(const LedArray& leds, Led led) { return leds[static_cast<std::size_t>(index(led))]; }
inline LedState patternLedOf(const LedArray& leds, int n)
{
    return leds[static_cast<std::size_t>(noteKeyValue(patternKey(n)))];
}

/** Key LEDs (13 Note Keys + K9, K0, K100, K200) that are active (not off). */
inline std::vector<Led> activeKeyLeds(const LedArray& leds)
{
    std::vector<Led> out;
    for (int i = 0; i < numKeyLeds; ++i)
        if (isActive(leds[static_cast<std::size_t>(i)]))
            out.push_back(static_cast<Led>(i));
    return out;
}

} // namespace vtb3::test
