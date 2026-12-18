#include "EventOrder.h"

#include <array>
#include <utility>

namespace vtb3
{

namespace
{
bool before(const PanelEvent& a, const PanelEvent& b) noexcept
{
    if (a.sampleOffset != b.sampleOffset)
        return a.sampleOffset < b.sampleOffset;
    const bool releaseA = isRelease(a.type);
    const bool releaseB = isRelease(b.type);
    if (releaseA != releaseB)
        return !releaseA;
    return eventOrderRank(a.control) < eventOrderRank(b.control);
}
} // namespace

void orderPanelEvents(PanelEvent* events, int count) noexcept
{
    // Stable insertion sort: equal keys keep their queue order.
    for (int i = 1; i < count; ++i)
    {
        const PanelEvent item = events[i];
        int j = i - 1;
        while (j >= 0 && before(item, events[j]))
        {
            events[j + 1] = events[j];
            --j;
        }
        events[j + 1] = item;
    }

    // Same control on the same sample: its events take its slots in queue (seq) order.
    for (int start = 0; start < count;)
    {
        int end = start + 1;
        while (end < count && events[end].sampleOffset == events[start].sampleOffset)
            ++end;

        for (int i = start; i < end; ++i)
        {
            for (int j = i + 1; j < end; ++j)
            {
                if (events[j].control == events[i].control && events[j].seq < events[i].seq)
                    std::swap(events[i], events[j]);
            }
        }
        start = end;
    }
}

} // namespace vtb3
