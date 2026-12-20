#pragma once

// Combines the three ways a Panel control can be held (spec 5.2): the primary pointer button, a
// latch, a computer key. Emits a press when the combined state becomes true and a release when it
// becomes false, plus cancel-releases (R-KEY-2). Used by the editor and by the test controller, so
// both drive the same code path (N-13). Message thread only. Plain C++ (no JUCE).

#include "../core/PanelEvent.h"
#include "../core/Types.h"

#include <array>
#include <cstdint>

namespace vbx3
{

/** Receives the events PanelInput produces. The processor assigns sequence numbers. */
class PanelEventSink
{
public:
    virtual ~PanelEventSink() = default;
    virtual void pushPanelEvent(const PanelEvent& event) = 0;
};

class PanelInput
{
public:
    explicit PanelInput(PanelEventSink& sinkToUse) : sink(sinkToUse) {}

    /** Primary pointer button down on a control. `latchGesture` is Shift-click or secondary click.
        A click on a latched control removes the latch and does not count as a pointer hold.
        `sampleOffset` is used by the test controller only (N-13); the editor leaves it at 0. */
    void pointerDown(Control control, bool latchGesture = false, int sampleOffset = 0);
    void pointerUp(Control control, int sampleOffset = 0);

    /** Computer key transitions (auto-repeat already filtered out by the caller). */
    void keyDown(Control control, int sampleOffset = 0);
    void keyUp(Control control, int sampleOffset = 0);

    /** Keyboard focus lost: key holds end as cancel-releases; pointer holds and latches stay. */
    void focusLost(int sampleOffset = 0);

    /** An overlay opened (5.3): pointer and key holds end as cancel-releases; latches stay. */
    void overlayOpened(int sampleOffset = 0);

    /** The editor closed (E-19): pointer and key holds end as cancel-releases, latches are removed. */
    void editorClosed(int sampleOffset = 0);

    /** State load, Memory Reset or re-prepare: the sequencer has already released everything as
        cancel-releases; forget holds and latches without sending events. */
    void resetWithoutEvents();

    bool isHeld(Control control) const noexcept { return held(state(control)); }
    bool isLatched(Control control) const noexcept { return state(control).latched; }
    /** Drawn pressed (held) for the Panel: same as isHeld(). */
    bool isDrawnPressed(Control control) const noexcept { return isHeld(control); }

private:
    struct ControlState
    {
        bool pointer = false;
        bool pointerCancelled = false;
        bool key = false;
        bool keyCancelled = false;
        bool latched = false;
    };

    static bool held(const ControlState& s) noexcept
    {
        return (s.pointer && !s.pointerCancelled) || (s.key && !s.keyCancelled) || s.latched;
    }

    ControlState& state(Control control) noexcept { return states[static_cast<std::size_t>(index(control))]; }
    const ControlState& state(Control control) const noexcept
    {
        return states[static_cast<std::size_t>(index(control))];
    }

    /** Sends press/release if the held state changed from `wasHeld`. */
    void emitTransition(Control control, bool wasHeld, PanelEventType releaseType, int sampleOffset);

    PanelEventSink& sink;
    std::array<ControlState, numControls> states {};
};

} // namespace vbx3
