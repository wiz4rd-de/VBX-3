#pragma once

#include "Memory.h"

#include <cstdint>
#include <type_traits>

namespace vbx3
{

enum class ImageKind : std::uint8_t
{
    /** setStateInformation() with a Memory element: R-STATE-2 (Stop, cancel-release and unlatch
        all controls, release MIDI notes, CPU Gate off, Submode Normal, clear pending items). */
    stateLoad,
    /** Memory Reset confirmed (F-9 step 3): the same resets as stateLoad. */
    memoryReset,
    /** Test-only Memory access (N-13 item 3): replaces Memory, and Panel state if `replacePanel`,
        nothing else. */
    memoryAccess
};

/** A complete Memory and Panel state image sent to the audio thread (N-14). */
struct MemoryImage
{
    std::uint64_t seq = 0; ///< shared sequence number with Panel events
    ImageKind kind = ImageKind::stateLoad;
    Memory memory;
    PanelState panel;
    /** Memory access only: false keeps the sequencer's Panel state (stateLoad and memoryReset
        always replace it). */
    bool replacePanel = true;
};

static_assert(std::is_trivially_copyable_v<MemoryImage>);

} // namespace vbx3
