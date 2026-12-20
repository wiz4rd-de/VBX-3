#pragma once

// Probes (N-8) and Hooks (N-13): a runtime hook that costs one pointer test per sample when unset.
// The plugin binaries and VBX3Tests link the same compiled code; tests install an Instrumentation
// on the processor before rendering (VBX3AudioProcessor::setInstrumentation).

#include "SequencerInterface.h"
#include "VoiceInterface.h"

#include <cstdint>

namespace vbx3
{

/** Everything observable on one host sample. */
struct ProbeFrame
{
    std::int64_t sampleTime = 0; ///< samples since time zero (the last prepare)
    SequencerSampleProbes seq;
    VoiceProbes voice;
    float mainOut = 0.0f; ///< main bus channel 0 value (before bypass muting)
    float cvBus = 0.0f;   ///< CV/Gate bus channel 1 value (CV x 0.1)
    float gateBus = 0.0f; ///< CV/Gate bus channel 2 value (GATE / 12)
};

/** Implemented by tests. Called on the audio thread; implementations must not allocate while
    recording (reserve storage before the render). */
class Instrumentation
{
public:
    virtual ~Instrumentation() = default;

    /** Called for every sample after its Panel and MIDI events and before the Voice runs. Set the
        Hooks that apply to this sample; `hooks` starts all-off on every sample. */
    virtual void hooksForSample(std::int64_t sampleTime, VoiceHooks& hooks) noexcept
    {
        (void) sampleTime;
        (void) hooks;
    }

    /** Called for every sample after it has been computed. */
    virtual void recordSample(const ProbeFrame& frame) noexcept { (void) frame; }
};

} // namespace vbx3
