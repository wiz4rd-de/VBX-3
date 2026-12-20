#pragma once

// Records Probe frames (N-8) and drives Hooks (N-13) from tests. Install it with
// TestController::setInstrumentation() (or VBX3AudioProcessor::setInstrumentation()).

#include "../../source/core/Instrumentation.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace vbx3::test
{

class ProbeRecorder final : public Instrumentation
{
public:
    /** Records frames with sampleTime in [from, to). Storage for `capacity` frames is reserved now;
        frames beyond it are dropped (and counted), so recording never allocates on the audio thread. */
    explicit ProbeRecorder(std::size_t capacity, std::int64_t from = 0, std::int64_t to = INT64_MAX)
        : first(from), last(to)
    {
        frames.reserve(capacity);
    }

    /** Hook driver, called before each sample (may be empty). */
    std::function<void(std::int64_t sampleTime, VoiceHooks& hooks)> hooks;

    void hooksForSample(std::int64_t sampleTime, VoiceHooks& h) noexcept override
    {
        if (hooks)
            hooks(sampleTime, h);
    }

    void recordSample(const ProbeFrame& frame) noexcept override
    {
        if (frame.sampleTime < first || frame.sampleTime >= last)
            return;
        if (frames.size() < frames.capacity())
            frames.push_back(frame);
        else
            ++dropped;
    }

    const std::vector<ProbeFrame>& all() const noexcept { return frames; }
    std::size_t size() const noexcept { return frames.size(); }
    std::size_t droppedFrames() const noexcept { return dropped; }
    void clear() noexcept { frames.clear(); }

    /** One Voice Probe as a signal, e.g. voice(&VoiceProbes::saw). */
    std::vector<double> voice(float VoiceProbes::*member) const
    {
        std::vector<double> out;
        out.reserve(frames.size());
        for (const auto& f : frames)
            out.push_back(static_cast<double>(f.voice.*member));
        return out;
    }

    /** Any per-frame value as a signal. */
    template <typename Fn>
    std::vector<double> signal(Fn fn) const
    {
        std::vector<double> out;
        out.reserve(frames.size());
        for (const auto& f : frames)
            out.push_back(static_cast<double>(fn(f)));
        return out;
    }

    /** Any per-frame flag as a logic signal. */
    template <typename Fn>
    std::vector<bool> logic(Fn fn) const
    {
        std::vector<bool> out;
        out.reserve(frames.size());
        for (const auto& f : frames)
            out.push_back(static_cast<bool>(fn(f)));
        return out;
    }

    std::vector<bool> cpuGate() const { return logic([](const ProbeFrame& f) { return f.seq.control.cpuGate; }); }
    std::vector<bool> slideLine() const
    {
        return logic([](const ProbeFrame& f) { return f.seq.control.slideLine; });
    }
    std::vector<bool> latchEvents() const
    {
        return logic([](const ProbeFrame& f) { return f.seq.control.latchEvent; });
    }
    std::vector<bool> tickEvents() const { return logic([](const ProbeFrame& f) { return f.seq.tickEvent; }); }

    /** Sample times of frames where `fn` is true. */
    template <typename Fn>
    std::vector<std::int64_t> timesWhere(Fn fn) const
    {
        std::vector<std::int64_t> out;
        for (const auto& f : frames)
            if (fn(f))
                out.push_back(f.sampleTime);
        return out;
    }

private:
    std::vector<ProbeFrame> frames;
    std::int64_t first;
    std::int64_t last;
    std::size_t dropped = 0;
};

} // namespace vbx3::test
