#pragma once

// The Panel's interactive components (spec 5.1, 5.2): Keys and Buttons, Knobs, Rotaries, switches and
// the product name. None of them ever takes keyboard focus; every mouse-down hands the focus to the
// editor. They act only through the PanelHost (the editor).

#include "../core/Types.h"
#include "../engine/PanelInput.h"
#include "PanelLayout.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace vbx3::editor
{

/** What the Panel's components need from the editor. */
class PanelHost
{
public:
    virtual ~PanelHost() = default;

    virtual PanelInput& panelInput() = 0;
    /** The editor takes the keyboard focus (on every mouse-down on the Panel). */
    virtual void takeFocus() = 0;
    /** True while an overlay is open: the Panel takes no pointer or key input (5.3). */
    virtual bool isInputBlocked() const = 0;
    /** Accessibility press action: a press, then a release one processed block later (5.2). */
    virtual void accessibilityPress(Control control) = 0;
    /** Secondary click on the product name (5.3). */
    virtual void showContextMenu() = 0;
    /** Drawn state of a Key or Button, as last refreshed: held, latched. */
    virtual bool isDrawnHeld(Control control) const = 0;
    virtual bool isDrawnLatched(Control control) const = 0;
    /** Something the user did may have changed what is drawn: refresh changed regions now. */
    virtual void inputChanged() = 0;
};

/** Makes a component one that never takes the keyboard focus (spec 5.2). */
void neverTakeFocus(juce::Component& component);

/** Accessible name of a Key or Button (spec 5.2). */
juce::String accessibleName(Control control);

/** A Key or Button. Pointer holds, latches (Shift-click or secondary click) per spec 5.2. */
class KeyButton final : public juce::Component
{
public:
    KeyButton(PanelHost& host, Control control);

    Control getControl() const noexcept { return control; }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    PanelHost& host;
    const Control control;
    bool pointerHolding = false;
};

/** A continuous Knob backed by a parameter (spec 5.2). */
class KnobControl final : public juce::Component
{
public:
    KnobControl(PanelHost& host, KnobId id, juce::RangedAudioParameter& parameter, juce::String name);

    juce::RangedAudioParameter& getParameter() noexcept { return parameter; }
    float drawnValue() const noexcept { return parameter.getValue(); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** Pixels of vertical drag for the full range at 100 % scale (spec 5.2). */
    static constexpr float dragPixels = 200.0f;
    static constexpr float fineDragPixels = 2000.0f;
    static constexpr float wheelStep = 0.01f;

private:
    void setNormalised(float value);

    PanelHost& host;
    const KnobId id;
    juce::RangedAudioParameter& parameter;
    bool dragging = false;
    bool fine = false;
    float anchorY = 0.0f;
    float anchorValue = 0.0f;
};

/** A stepped selector backed by a choice or integer parameter (spec 5.2). */
class RotaryControl final : public juce::Component
{
public:
    RotaryControl(PanelHost& host, RotaryId id, juce::RangedAudioParameter& parameter, juce::String name);

    /** Position 0..positions-1 as the parameter holds it. */
    int position() const noexcept;
    void setPosition(int newPosition);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** Pixels of vertical drag per position (spec 5.2). */
    static constexpr float pixelsPerPosition = 40.0f;

    /** Local centre of the Rotary body. */
    juce::Point<float> bodyCentre() const;
    /** Local point of position p's marker (for tests and drawing). */
    juce::Point<float> positionPoint(int p, float radius) const;

private:
    PanelHost& host;
    const RotaryId id;
    juce::RangedAudioParameter& parameter;
    const int positions;
    bool dragging = false;
    float anchorY = 0.0f;
    int anchorPosition = 0;
};

/** WAVEFORM or SYNC IN two-position switch; toggles on click (spec 5.2). */
class SwitchControl final : public juce::Component
{
public:
    SwitchControl(PanelHost& host, SwitchId id, juce::RangedAudioParameter& parameter, juce::String name);

    int position() const noexcept;
    void toggle();

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    PanelHost& host;
    juce::RangedAudioParameter& parameter;
};

/** The product name `VBX-3`; secondary click opens the context menu (spec 5.3). */
class NameLabel final : public juce::Component
{
public:
    explicit NameLabel(PanelHost& host);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    PanelHost& host;
};

} // namespace vbx3::editor
