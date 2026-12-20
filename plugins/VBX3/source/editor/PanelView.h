#pragma once

// The Panel face at base size (1200 x 584): brushed face and keypad tray, legend bands, legends and LEDs. The editor
// scales it with one transform; the interactive components are its children.

#include "../core/Types.h"
#include "PanelLayout.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace vbx3::editor
{

class PanelView final : public juce::Component
{
public:
    /** `leds` is the editor's drawn LED state; `onMouseDown` hands the focus to the editor. */
    PanelView(const LedArray& leds, std::function<void()> onMouseDown);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    void paintFace(juce::Graphics& g) const;
    void paintRearLegends(juce::Graphics& g) const;
    void paintToneAndMiddleLegends(juce::Graphics& g) const;
    void paintTray(juce::Graphics& g) const;
    void paintKeyRowLegends(juce::Graphics& g) const;
    void paintLeds(juce::Graphics& g) const;

    const LedArray& drawnLeds;
    std::function<void()> mouseDownCallback;
};

} // namespace vbx3::editor
