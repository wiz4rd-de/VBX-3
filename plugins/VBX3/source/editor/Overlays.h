#pragma once

// In-editor overlays of spec 5.3 and F-9: About and Reset Memory. Child components of the editor
// (never separate windows, never modal loops). They cover the whole Panel while visible.

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace vbx3::editor
{

/** "VBX-3 <version>" and the disclaimer sentence; closed by a click anywhere or Esc. */
class AboutOverlay final : public juce::Component
{
public:
    AboutOverlay();

    static juce::String versionLine();
    static juce::String disclaimer();

    std::function<void()> onClose;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
};

/** F-9 step 2: title, text, `Cancel` (default, also Esc and Return) and `Reset`. */
class ResetOverlay final : public juce::Component
{
public:
    ResetOverlay();

    static juce::String title();
    static juce::String text();

    std::function<void()> onCancel;
    std::function<void()> onReset;

    juce::TextButton& getCancelButton() noexcept { return cancelButton; }
    juce::TextButton& getResetButton() noexcept { return resetButton; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::Rectangle<int> boxBounds() const;

    juce::TextButton cancelButton { "Cancel" };
    juce::TextButton resetButton { "Reset" };
};

} // namespace vbx3::editor
