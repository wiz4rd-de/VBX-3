#pragma once

// Test rig for the Voice criteria: drives dsp::Voice (vbx3::Voice) directly with a per-sample
// ControlFrame stream, Hooks and parameter changes at block boundaries, in blocks of the given
// sizes, and records every Probe and output. Header-only, no JUCE.
//
// The sequencer is not used: Notes are synthesised as the ControlFrames the sequencer emits.
//  - "a Note at CV x" (MIDI note held, spec 13 Voice criteria): Latch and CPU Gate rise on the same
//    sample (AC-R-MIDI-1.1).
//  - Pattern playback (Sixteenth Patterns, Sync Internal): Ticks at run start + 10 ms + j x Tick
//    (R-CLK-1); Latch and gate-on edges 1.0 ms after the first Service Tick (k x 1.8 ms) at or after
//    the Step's Tick 0, gate-off 2.35 ms after the first Service Tick at or after Tick 3 of the
//    Note's last Step (R-SEQ-11, A-7, A-8); Slide and Tie per R-SEQ-5..8. This reproduces the
//    timing rules of 7.2/7.3 closely enough for the Voice criteria (which measure the Voice's
//    response to the edges, not the edge times).

#include "../source/dsp/Voice.h"
#include "../source/seq/Memory.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace vbx3::test
{

struct VoiceRecord
{
    std::vector<VoiceProbes> probes;
    std::vector<float> main;
    std::vector<ControlFrame> control;

    std::vector<double> signal(float VoiceProbes::*member) const
    {
        std::vector<double> s;
        s.reserve(probes.size());
        for (const auto& p : probes)
            s.push_back(static_cast<double>(p.*member));
        return s;
    }

    std::vector<double> output() const { return { main.begin(), main.end() }; }

    std::vector<double> smoothed(std::size_t index) const
    {
        std::vector<double> s;
        s.reserve(probes.size());
        for (const auto& p : probes)
            s.push_back(static_cast<double>(p.smoothed[index]));
        return s;
    }
};

/** A per-sample ControlFrame source. */
using ControlScript = std::function<ControlFrame(std::int64_t sample)>;

/** No Note: CPU Gate off, DAC code 23. */
inline ControlFrame idleFrame(std::int64_t) { return ControlFrame {}; }

/** A Note held from `start` for `length` samples (length < 0: held forever), DAC `code`. */
inline ControlScript heldNote(int code, std::int64_t start, std::int64_t length = -1, bool accent = false)
{
    return [=](std::int64_t n) {
        ControlFrame f;
        f.dacCode = static_cast<std::uint8_t>(code);
        f.accent = accent;
        f.cpuGate = n >= start && (length < 0 || n < start + length);
        f.latchEvent = n == start;
        if (n < start)
        {
            f.dacCode = static_cast<std::uint8_t>(initialDacCode);
            f.accent = false;
        }
        return f;
    };
}

/** DAC code of a CV that is a multiple of 1/12 V. */
inline int codeForCv(double cv) { return static_cast<int>(std::lround(cv * 12.0)) - 1; }

/** Pre-computed ControlFrames of a Pattern played from `runStart` (see the header comment). */
class PatternScript
{
public:
    PatternScript(const Pattern& pattern, double tempo, double sampleRate, std::int64_t runStart, std::int64_t length,
                  int shift = 0)
        : frames(static_cast<std::size_t>(length))
    {
        const double tick = 60.0 / (tempo * 24.0);
        const double serviceTick = 0.0018;
        const int ticksPerStep = Pattern::ticksPerStep(pattern.stepMode);
        const int gateOffTick = pattern.stepMode == StepMode::triplet ? 5 : 3;
        auto toSample = [&](double seconds) { return static_cast<std::int64_t>(std::ceil(seconds * sampleRate - 1e-9)); };
        auto edge = [&](double tickTime, double offset) {
            const double k = std::ceil(tickTime / serviceTick - 1e-9);
            return toSample(k * serviceTick + offset);
        };
        auto tickTime = [&](std::int64_t tickIndex) {
            return static_cast<double>(runStart) / sampleRate + 0.010 + static_cast<double>(tickIndex) * tick;
        };

        struct Event
        {
            std::int64_t at;
            int type; // 0 gate off, 1 latch + gate on, 2 latch with slide (gate stays on)
            int code;
            bool accent;
        };
        std::vector<Event> events;
        int slot = 0;
        bool previousSlide = false;
        bool noteSounding = false;
        std::int64_t pendingOff = -1;
        const auto lengthSeconds = static_cast<double>(runStart + length) / sampleRate;
        for (std::int64_t step = 0;; ++step)
        {
            const int s = static_cast<int>(step % pattern.stepCount);
            const std::int64_t tick0 = step * ticksPerStep;
            if (tickTime(tick0) > lengthSeconds)
                break;
            if (s == 0)
                slot = 0; // every pass starts at pitch slot 1
            const auto entry = pattern.time[static_cast<std::size_t>(s)];
            if (entry == TimeEntry::note)
            {
                const auto& pitch = pattern.pitch[static_cast<std::size_t>(slot)];
                slot = (slot + 1) % pitchSlotsPerPattern;
                const int code = std::clamp(initialDacCode + pitch.semitone() + shift, 0, 63);
                const bool slide = previousSlide && noteSounding;
                if (!slide && pendingOff >= 0)
                    events.push_back({ pendingOff, 0, 0, false });
                events.push_back({ edge(tickTime(tick0), 0.0010), slide ? 2 : 1, code, pitch.accent });
                previousSlide = pitch.slide;
                noteSounding = true;
                pendingOff = edge(tickTime(tick0 + gateOffTick), 0.00235);
            }
            else if (entry == TimeEntry::tie && noteSounding)
            {
                pendingOff = edge(tickTime(tick0 + gateOffTick), 0.00235);
            }
            else
            {
                if (pendingOff >= 0)
                    events.push_back({ pendingOff, 0, 0, false });
                pendingOff = -1;
                noteSounding = false;
                previousSlide = false;
            }
        }
        if (pendingOff >= 0)
            events.push_back({ pendingOff, 0, 0, false });

        std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.at < b.at; });
        ControlFrame state;
        std::size_t next = 0;
        for (std::int64_t n = 0; n < length; ++n)
        {
            state.latchEvent = false;
            while (next < events.size() && events[next].at <= runStart + n)
            {
                const auto& e = events[next++];
                if (e.type == 0)
                {
                    state.cpuGate = false;
                }
                else
                {
                    state.dacCode = static_cast<std::uint8_t>(e.code);
                    state.accent = e.accent;
                    state.cpuGate = true;
                    state.slideLine = e.type == 2;
                    state.latchEvent = true;
                }
            }
            frames[static_cast<std::size_t>(n)] = state;
        }
        firstSample = runStart;
        // Sample times of the triggers (gate rising edges).
        bool previous = false;
        for (std::int64_t n = 0; n < length; ++n)
        {
            const bool g = frames[static_cast<std::size_t>(n)].cpuGate;
            if (g && !previous)
                triggers.push_back(runStart + n);
            previous = g;
        }
    }

    ControlFrame operator()(std::int64_t sample) const
    {
        const auto i = sample - firstSample;
        if (i < 0 || i >= static_cast<std::int64_t>(frames.size()))
            return i < 0 ? ControlFrame {} : frames.back();
        return frames[static_cast<std::size_t>(i)];
    }

    std::vector<std::int64_t> triggers; ///< gate rising edges (absolute samples)

private:
    std::vector<ControlFrame> frames;
    std::int64_t firstSample = 0;
};

/** Renders the Voice block by block. Parameter changes take effect at the first block boundary at
    or after their sample (like the plugin's parameters). */
class VoiceRig
{
public:
    VoiceRig(double sampleRate, const VoiceParameters& initial, std::vector<int> blockSizes = { 64 })
        : fs(sampleRate), params(initial), sizes(std::move(blockSizes))
    {
        voice.prepare(fs, params);
    }

    /** Re-prepare with explicit trimmers (B.1 solve). */
    void useTrimmers(double tm3, double gRes) { voice.prepareWithTrimmers(fs, params, tm3, gRes); }

    /** A parameter change at `sample` (changes must be added in non-decreasing sample order). */
    void setParameterAt(std::int64_t sample, const VoiceParameters& p) { changes.push_back({ sample, p }); }

    /** Block sizes from now on (cycled). */
    void setBlockSizes(std::vector<int> blockSizes)
    {
        sizes = std::move(blockSizes);
        blockIndex = 0;
    }

    std::function<void(std::int64_t sample, VoiceHooks& hooks)> hooks;

    /** Called at every block start with the parameters about to be set; may change them. */
    std::function<void(std::int64_t blockStart, VoiceParameters& params)> onBlock;

    /** Renders samples [now, now + count) and appends them to the record. */
    void render(std::int64_t count, const ControlScript& script, bool recordProbes = true)
    {
        if (recordProbes)
            record.probes.reserve(record.probes.size() + static_cast<std::size_t>(count));
        record.main.reserve(record.main.size() + static_cast<std::size_t>(count));
        const std::int64_t end = now + count;
        while (now < end)
        {
            const int size = sizes[blockIndex++ % sizes.size()];
            const auto blockEnd = std::min<std::int64_t>(end, now + size);
            while (nextChange < changes.size() && changes[nextChange].first <= now)
                params = changes[nextChange++].second;
            if (onBlock)
                onBlock(now, params);
            voice.setParameters(params);
            for (; now < blockEnd; ++now)
            {
                VoiceHooks h;
                if (hooks)
                    hooks(now, h);
                const ControlFrame frame = script(now);
                VoiceProbes p;
                const auto out = voice.process(frame, hooks ? &h : nullptr, recordProbes ? &p : nullptr);
                if (recordProbes)
                {
                    record.probes.push_back(p);
                    record.control.push_back(frame);
                }
                record.main.push_back(out.main);
            }
        }
    }

    Voice voice;
    VoiceRecord record;
    double fs;
    std::int64_t now = 0;

private:
    VoiceParameters params;
    std::vector<int> sizes;
    std::size_t blockIndex = 0;
    std::size_t nextChange = 0;
    std::vector<std::pair<std::int64_t, VoiceParameters>> changes;
};

/** "Calibration settings" of 7.13: cutoff 0.5, resonance 1, envmod 0, decay 0, accent 0, Saw,
    tuning 0 (volume at its default). */
inline VoiceParameters calibrationSettings()
{
    VoiceParameters p;
    p.cutoff = 0.5f;
    p.resonance = 1.0f;
    p.envmod = 0.0f;
    p.decay = 0.0f;
    p.accent = 0.0f;
    p.waveform = Waveform::saw;
    p.tuning = 0.0f;
    return p;
}

} // namespace vbx3::test
