#pragma once

#include "../core/SequencerInterface.h"
#include "../core/Types.h"
#include "../seq/Memory.h"

#include <cstdint>
#include <type_traits>

namespace vbx3
{

/** What the audio thread publishes after each block (N-14): Memory, Panel state, LED states and
    the state Probes of N-8. Read by the editor and getStateInformation(). */
struct Snapshot
{
    std::uint64_t appliedImageSeq = 0; ///< sequence number of the last Memory image applied
    std::uint64_t appliedEventSeq = 0; ///< sequence number of the last Panel event applied
    std::uint64_t memoryRevision = 0;  ///< Sequencer::memoryRevision() of `memory` and `panel`
    std::int64_t sampleTime = 0;       ///< samples since time zero after the block
    Memory memory;
    PanelState panel;
    LedArray leds {};
    SequencerState state;
};

static_assert(std::is_trivially_copyable_v<Snapshot>);

} // namespace vbx3
