#pragma once

// The Panel editor (spec 5, 11, N-7): one window showing the Unit's face, scaled 50..200 % with a
// locked aspect ratio. Pointer and computer-key holds go through the processor's PanelInput (the
// same code path as the test controller, N-13); LEDs come from the processor's snapshot (N-14).

#include "../PluginProcessor.h"
#include "KeyMap.h"
#include "Overlays.h"
#include "PanelControls.h"
#include "PanelLayout.h"
#include "PanelView.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace vbx3::editor
{

class PanelEditor final : public juce::AudioProcessorEditor, public juce::Timer, private PanelHost
{
public:
    explicit PanelEditor(VBX3AudioProcessor& processor);
    ~PanelEditor() override;

    /** Refresh timer interval (N-7: a 30 Hz or faster timer). */
    static constexpr int refreshIntervalMs = 25;

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;
    void focusLost(FocusChangeType cause) override;
    void focusGained(FocusChangeType cause) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

    /** Reads the snapshot and parameters and repaints only the regions that changed (N-7). */
    void timerCallback() override;

    // ---- Context menu and overlays (5.3, F-9) -------------------------------------------------------
    enum MenuItem
    {
        resetMemoryItem = 1,
        aboutItem = 2
    };
    /** The context menu of the product name (shown asynchronously by a secondary click). */
    static juce::PopupMenu createContextMenu();
    void menuItemChosen(int itemId);

    void openAboutOverlay();
    void openResetOverlay();
    void closeOverlay();
    bool isAboutOpen() const noexcept { return about.isVisible(); }
    bool isResetOpen() const noexcept { return reset.isVisible(); }
    AboutOverlay& getAboutOverlay() noexcept { return about; }
    ResetOverlay& getResetOverlay() noexcept { return reset; }

    // ---- Test interface (N-13 item 10) ---------------------------------------------------------------
    /** Key-state query used by keyStateChanged (default: juce::KeyPress::isKeyCurrentlyDown). */
    void setKeyStateQuery(std::function<bool(int keyCode)> query);
    /** Modifier query used at key-down (default: juce::ModifierKeys::currentModifiers). */
    void setModifierQuery(std::function<juce::ModifierKeys()> query);
    /** Receives every region the editor marks for repaint, in base (100 %) coordinates. */
    void setRepaintObserver(std::function<void(juce::Rectangle<int>)> observer);
    /** Focus handling (default: grabKeyboardFocus() and hasKeyboardFocus(true)). A component that
        is not on the desktop cannot hold the real keyboard focus, so tests inject both. */
    void setFocusHandlers(std::function<void()> grab, std::function<bool()> query);
    bool hasPanelFocus() const;

    KeyButton& getKey(Control control) noexcept { return *keys[static_cast<std::size_t>(index(control))]; }
    KnobControl& getKnob(KnobId id) noexcept { return *knobs[static_cast<std::size_t>(id)]; }
    RotaryControl& getRotary(RotaryId id) noexcept { return *rotaries[static_cast<std::size_t>(id)]; }
    SwitchControl& getSwitch(SwitchId id) noexcept { return *switches[static_cast<std::size_t>(id)]; }
    NameLabel& getNameLabel() noexcept { return nameLabel; }
    PanelView& getView() noexcept { return view; }

    /** Current scale in percent (from the window width). */
    double getScalePercent() const noexcept;

private:
    // PanelHost
    PanelInput& panelInput() override { return processor.getPanelInput(); }
    void takeFocus() override;
    bool isInputBlocked() const override { return isAboutOpen() || isResetOpen(); }
    void accessibilityPress(Control control) override;
    void showContextMenu() override;
    bool isDrawnHeld(Control control) const override { return (drawnKeys[static_cast<std::size_t>(index(control))] & 1u) != 0; }
    bool isDrawnLatched(Control control) const override { return (drawnKeys[static_cast<std::size_t>(index(control))] & 2u) != 0; }
    void inputChanged() override { refresh(false); }

    /** Resizes to the processor's editor scale when it differs from the one last applied or written
        here (a state load while the editor is open, R-STATE-2). */
    void followEditorScale();
    /** Sets the computer-key tracks to the keys' current state, none active (focus gained). */
    void resyncKeys();

    /** Diff of the drawn state; `readSnapshot` false skips the snapshot copy (pointer actions). */
    void refresh(bool readSnapshot);
    void repaintRegion(juce::Rectangle<int> area);
    bool updateKeys();
    void openOverlay(juce::Component& overlay);

    VBX3AudioProcessor& processor;

    // Drawn state (what the last refresh saw).
    LedArray drawnLeds {};
    std::array<std::uint8_t, numControls> drawnKeys {};
    std::array<float, numKnobs> drawnKnobs {};
    std::array<int, numRotaries> drawnRotaries {};
    std::array<int, numSwitches> drawnSwitches {};
    std::unique_ptr<Snapshot> snapshot;

    PanelView view;
    std::array<std::unique_ptr<KeyButton>, numControls> keys;
    std::array<std::unique_ptr<KnobControl>, numKnobs> knobs;
    std::array<std::unique_ptr<RotaryControl>, numRotaries> rotaries;
    std::array<std::unique_ptr<SwitchControl>, numSwitches> switches;
    NameLabel nameLabel;
    AboutOverlay about;
    ResetOverlay reset;

    /** Computer keys: down as last seen, and whether that down acts as a hold. */
    struct KeyTrack
    {
        bool down = false;
        bool active = false;
    };
    std::array<KeyTrack, numKeyBindings> keyTracks {};

    /** Accessibility presses waiting for their release (one processed block later). */
    struct PendingRelease
    {
        Control control;
        std::uint64_t appliedEventSeqAtPress;
    };
    std::vector<PendingRelease> pendingReleases;

    std::function<bool(int)> keyStateQuery;
    std::function<juce::ModifierKeys()> modifierQuery;
    std::function<void(juce::Rectangle<int>)> repaintObserver;
    std::function<void()> focusGrabber;
    std::function<bool()> focusQuery;

    bool constructed = false;
    /** Editor scale (percent) last applied from or written to the processor. */
    double knownScale = 100.0;
    /** True while followEditorScale() resizes, so resized() does not write the scale back. */
    bool applyingScale = false;
    bool initialFocusDone = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PanelEditor)
};

} // namespace vbx3::editor
