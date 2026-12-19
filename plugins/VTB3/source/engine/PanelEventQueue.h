#pragma once

#include "../core/PanelEvent.h"

#include <tmpl/Realtime.h>

#include <array>

namespace vtb3
{

/** Panel events from the message thread to the audio thread (N-14, E-28): 256 slots for events and
    reserved room for releases. When 256 events wait, a new press is dropped together with its later
    release; the release of a queued press is never dropped. One producer, one consumer. */
class PanelEventQueue
{
public:
    static constexpr int eventCapacity = 256;
    static constexpr int capacity = eventCapacity + 2 * numControls;

    /** Producer. Returns false if the event was dropped. */
    bool push(const PanelEvent& event) noexcept
    {
        auto& dropped = pressDropped[static_cast<std::size_t>(index(event.control))];
        if (event.type == PanelEventType::press)
        {
            if (queue.getNumReady() >= eventCapacity)
            {
                dropped = true;
                return false;
            }
            dropped = false;
            return queue.push(event);
        }

        if (dropped)
        {
            dropped = false;
            return false;
        }
        return queue.push(event);
    }

    /** Consumer. */
    bool pop(PanelEvent& event) noexcept { return queue.pop(event); }

    int getNumReady() const noexcept { return queue.getNumReady(); }

private:
    tmpl::SpscQueue<PanelEvent, capacity> queue;
    std::array<bool, numControls> pressDropped {}; // producer side only
};

} // namespace vtb3
