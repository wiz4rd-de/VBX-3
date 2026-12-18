#pragma once

// The emulated CPU: Panel rules of section 7.0 to 7.10, MIDI of 7.11, Clock and host sync of 7.2,
// edge timing (Service Tick) and LEDs. Owns the live Memory and Panel state on the audio thread.
// Plain C++ (no JUCE), so it can be tested directly.
//
// Call order per sample (driven by Engine, R-GEN-2):
//   [sample 0 only] beginBlock(input)       parameter changes, transport (before Panel events)
//   handlePanelEvent(e)...                    Panel events of this sample, already ordered
//   handleMidi(bytes)...                      MIDI events of this sample, in buffer order
//   processSample(probes)                     Tick action, then scheduled edges; returns the
//                                             ControlFrame of this sample and advances time
//
// STATUS: placeholder behind the final interface. Memory, Panel state, images and state Probes are
// real; Panel rules, Clock, playback, MIDI and LEDs are not implemented yet (see PLAN.md).

#include "../core/PanelEvent.h"
#include "../core/SequencerInterface.h"
#include "../core/VoiceInterface.h"
#include "Memory.h"
#include "MemoryImage.h"

#include <cstdint>

namespace vtb3
{

class Sequencer
{
public:
    /** A Fresh unit: defaults of 4.1 to 4.4 plus the demo content of section 15. */
    Sequencer() noexcept;

    /** Prepare or re-prepare (E-22): time zero restarts, Stopped, CPU Gate and Slide Line off, held
        MIDI notes released, Panel controls released as cancel-releases. Memory and Panel state stay.
        `firstPrepare` is false for every call after the first. Not called on the audio thread. */
    void prepare(double sampleRate, bool firstPrepare) noexcept;

    // ---- Memory (audio thread; message thread only while the processor is not prepared) ----------

    const Memory& memory() const noexcept { return mem; }
    const PanelState& panelState() const noexcept { return panel; }

    /** Increments whenever Memory or Panel state may have changed (snapshot copies use it). */
    std::uint64_t memoryRevision() const noexcept { return revision; }

    /** Applies a Memory image at the current sample (N-14, R-STATE-2, F-9, N-13 item 3). */
    void applyImage(const MemoryImage& image) noexcept;

    // ---- Per block and per sample ------------------------------------------------------------------

    void beginBlock(const SequencerBlockInput& input) noexcept;
    void handlePanelEvent(const PanelEvent& event) noexcept;
    void handleMidi(const std::uint8_t* data, int size) noexcept;

    /** Runs the Tick action and the scheduled edges of the current sample, fills `probes` if not
        null, and advances to the next sample. */
    ControlFrame processSample(SequencerSampleProbes* probes) noexcept;

    // ---- Observation -------------------------------------------------------------------------------

    void fillState(SequencerState& state) const noexcept;
    /** LED states at the current sample time (R-LED-0..10). */
    void fillLeds(LedArray& leds) const noexcept;

    /** Samples since time zero. */
    std::int64_t sampleTime() const noexcept { return now; }
    double sampleRate() const noexcept { return fs; }

private:
    /** Mutable access to Memory/Panel state; marks the snapshot copy as stale. */
    Memory& editMemory() noexcept
    {
        ++revision;
        return mem;
    }
    PanelState& editPanel() noexcept
    {
        ++revision;
        return panel;
    }

    Memory mem;
    PanelState panel;
    std::uint64_t revision = 1;

    double fs = 48000.0;
    std::int64_t now = 0;
    SequencerBlockInput block;
    Mode effectiveMode = Mode::patternPlay;
    int effectiveTrackgroup = 1;
    std::uint32_t held = 0;
    ControlFrame output;
};

} // namespace vtb3
