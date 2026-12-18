#include "PanelInput.h"

namespace vtb3
{

void PanelInput::emitTransition(Control control, bool wasHeld, PanelEventType releaseType, int sampleOffset)
{
    const bool nowHeld = held(state(control));
    if (nowHeld == wasHeld)
        return;

    PanelEvent event;
    event.control = control;
    event.sampleOffset = sampleOffset;
    event.type = nowHeld ? PanelEventType::press : releaseType;
    sink.pushPanelEvent(event);
}

void PanelInput::pointerDown(Control control, bool latchGesture, int sampleOffset)
{
    auto& s = state(control);
    const bool wasHeld = held(s);

    if (s.latched)
    {
        s.latched = false; // removing a latch is not a pointer hold
    }
    else if (latchGesture)
    {
        s.latched = true;
    }
    else
    {
        s.pointer = true;
        s.pointerCancelled = false;
    }
    emitTransition(control, wasHeld, PanelEventType::release, sampleOffset);
}

void PanelInput::pointerUp(Control control, int sampleOffset)
{
    auto& s = state(control);
    const bool wasHeld = held(s);
    s.pointer = false;
    s.pointerCancelled = false;
    emitTransition(control, wasHeld, PanelEventType::release, sampleOffset);
}

void PanelInput::keyDown(Control control, int sampleOffset)
{
    auto& s = state(control);
    if (s.key)
        return; // already down (auto-repeat or a second report)
    const bool wasHeld = held(s);
    s.key = true;
    s.keyCancelled = false;
    emitTransition(control, wasHeld, PanelEventType::release, sampleOffset);
}

void PanelInput::keyUp(Control control, int sampleOffset)
{
    auto& s = state(control);
    const bool wasHeld = held(s);
    s.key = false;
    s.keyCancelled = false;
    emitTransition(control, wasHeld, PanelEventType::release, sampleOffset);
}

void PanelInput::focusLost(int sampleOffset)
{
    for (int i = 0; i < numControls; ++i)
    {
        const auto control = controlFromIndex(i);
        auto& s = state(control);
        const bool wasHeld = held(s);
        if (s.key)
            s.keyCancelled = true;
        emitTransition(control, wasHeld, PanelEventType::cancelRelease, sampleOffset);
    }
}

void PanelInput::overlayOpened(int sampleOffset)
{
    for (int i = 0; i < numControls; ++i)
    {
        const auto control = controlFromIndex(i);
        auto& s = state(control);
        const bool wasHeld = held(s);
        if (s.key)
            s.keyCancelled = true;
        if (s.pointer)
            s.pointerCancelled = true;
        emitTransition(control, wasHeld, PanelEventType::cancelRelease, sampleOffset);
    }
}

void PanelInput::editorClosed(int sampleOffset)
{
    for (int i = 0; i < numControls; ++i)
    {
        const auto control = controlFromIndex(i);
        auto& s = state(control);
        const bool wasHeld = held(s);
        if (s.key)
            s.keyCancelled = true;
        if (s.pointer)
            s.pointerCancelled = true;
        s.latched = false;
        emitTransition(control, wasHeld, PanelEventType::cancelRelease, sampleOffset);
    }
}

void PanelInput::resetWithoutEvents()
{
    for (auto& s : states)
    {
        if (s.key)
            s.keyCancelled = true;
        if (s.pointer)
            s.pointerCancelled = true;
        s.latched = false;
    }
}

} // namespace vtb3
