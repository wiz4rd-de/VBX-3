#pragma once

#include "Types.h"

#include <cstdint>
#include <type_traits>

namespace vtb3
{

enum class PanelEventType : std::uint8_t
{
    press,
    release,
    /** A release caused by closing the editor, losing focus, opening an overlay (R-KEY-2). It ends a
        Panel sound and does nothing else. */
    cancelRelease
};

constexpr bool isRelease(PanelEventType type) noexcept { return type != PanelEventType::press; }

/** One press or release edge of a Panel control (spec 5.2, R-GEN-1). Trivially copyable so it can go
    through tmpl::SpscQueue. */
struct PanelEvent
{
    /** Shared sequence number of events and Memory images (N-14). Assigned by the processor. */
    std::uint64_t seq = 0;
    /** Sample inside the processed block on which the event takes effect. The editor always sends 0;
        the test controller (N-13) sends explicit offsets. */
    std::int32_t sampleOffset = 0;
    Control control = Control::tap;
    PanelEventType type = PanelEventType::press;
};

static_assert(std::is_trivially_copyable_v<PanelEvent>);

} // namespace vtb3
