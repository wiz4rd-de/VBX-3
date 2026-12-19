#pragma once

// Drives the sequencer and the Voice sample by sample. Used by VTB3AudioProcessor on the audio
// thread (and on the message thread for direct Memory access while not prepared, E-28). Tests reach
// it through the processor (TestController) or construct it directly.
//
// Order on each sample (R-GEN-1, R-GEN-2): [sample 0: parameters, events queued before an image,
// the image], Panel events of the sample (presses first, R-GEN-2 order), MIDI events of the sample
// (buffer order), Hooks, Tick action and scheduled edges (Sequencer::processSample), Voice, outputs,
// Probes.

#include "../core/Instrumentation.h"
#include "../core/PanelEvent.h"
#include "../core/SequencerInterface.h"
#include "../core/VoiceInterface.h"
#include "../dsp/Voice.h"
#include "../seq/MemoryImage.h"
#include "../seq/Sequencer.h"
#include "PanelEventQueue.h"
#include "Snapshot.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace vtb3
{

/** Parameter values read at a block boundary. */
struct BlockParameters
{
    VoiceParameters voice;
    double tempo = 120.0;
    SyncSource sync = SyncSource::internal;
    Mode mode = Mode::patternPlay;
    int trackgroup = 1;
};

/** Everything one processed block needs. Output pointers may be null (bus absent). */
struct EngineBlock
{
    int numSamples = 0;
    BlockParameters parameters;
    TransportInfo transport;

    /** Panel events popped for this block, in sequence order. */
    const PanelEvent* events = nullptr;
    int numEvents = 0;

    /** A Memory image to apply at sample 0, or null. Events with a lower sequence number are applied
        before it on sample 0, whatever their offset (N-14 order). */
    const MemoryImage* image = nullptr;

    const juce::MidiBuffer* midi = nullptr;

    float* const* mainChannels = nullptr;
    int numMainChannels = 0;
    float* cvChannel = nullptr;   ///< CV/Gate bus channel 1: CV x 0.1
    float* gateChannel = nullptr; ///< CV/Gate bus channel 2: GATE / 12
};

class Engine
{
public:
    static constexpr int maxEventsPerBlock = PanelEventQueue::capacity;
    /** N-1: a larger host block is processed as consecutive sub-blocks of at most this size. */
    static constexpr int maxSubBlock = 8192;

    Engine() = default;

    /** Prepare or re-prepare (E-22). Not called on the audio thread. */
    void prepare(double sampleRate, const BlockParameters& current);

    /** One host block. Blocks longer than maxSubBlock run as consecutive sub-blocks (N-1): each
        later sub-block starts with the block-start reads of the sequencer (same parameters, the
        transport position advanced by the samples already processed); Panel events, the image and
        the parameter change of the Voice belong to the host block's start (sample 0). */
    void process(const EngineBlock& block) noexcept;

    /** Message thread while not prepared (E-28): act on the sequencer directly. */
    void applyImageNow(const MemoryImage& image) noexcept;
    void applyEventNow(const PanelEvent& event) noexcept;

    /** Copies the observable state into `snapshot`; Memory only if it changed since `snapshot` was
        last filled. */
    void fillSnapshot(Snapshot& snapshot) const noexcept;

    /** Probes and Hooks (N-8, N-13). Null to disable. Set it while no block is being processed. */
    void setInstrumentation(Instrumentation* instrumentation) noexcept
    {
        instrumentationPointer.store(instrumentation, std::memory_order_release);
    }

    Sequencer& sequencer() noexcept { return seq; }
    const Sequencer& sequencer() const noexcept { return seq; }
    Voice& voice() noexcept { return voiceModel; }

    bool hasBeenPrepared() const noexcept { return everPrepared; }

private:
    Sequencer seq;
    Voice voiceModel;
    std::atomic<Instrumentation*> instrumentationPointer { nullptr };
    std::array<PanelEvent, static_cast<std::size_t>(maxEventsPerBlock)> ordered {};
    double hostRate = 48000.0;
    std::uint64_t appliedImageSeq = 0;
    std::uint64_t appliedEventSeq = 0;
    bool everPrepared = false;
};

} // namespace vtb3
