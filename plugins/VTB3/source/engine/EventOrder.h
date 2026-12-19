#pragma once

#include "../core/PanelEvent.h"

namespace vtb3
{

/** Sorts the Panel events of one block, given in queue (sequence) order, into processing order:
    by sample offset; on one sample all presses first, then all releases, each in the R-GEN-2 control
    order; several events of the same control on one sample keep their queue order instead. Stable,
    allocation-free, O(n^2) for the small n of one block. */
void orderPanelEvents(PanelEvent* events, int count) noexcept;

} // namespace vtb3
