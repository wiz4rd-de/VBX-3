#include "Overlays.h"

#include "PanelControls.h"
#include "PanelLayout.h"

namespace vbx3::editor
{

namespace
{
void paintDimmedBox(juce::Graphics& g, juce::Rectangle<int> all, juce::Rectangle<int> box)
{
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRect(all);
    g.setColour(colours::panel);
    g.fillRect(box);
    g.setColour(colours::legend);
    g.drawRect(box, 2);
}

void styleButton(juce::TextButton& button)
{
    neverTakeFocus(button);
    button.setColour(juce::TextButton::buttonColourId, colours::whiteKey);
    button.setColour(juce::TextButton::buttonOnColourId, heldColour(colours::whiteKey));
    button.setColour(juce::TextButton::textColourOffId, colours::legend);
    button.setColour(juce::TextButton::textColourOnId, colours::legend);
}
} // namespace

// ---- About ----------------------------------------------------------------------------------------

AboutOverlay::AboutOverlay()
{
    neverTakeFocus(*this);
    setTitle("About VBX-3");
}

juce::String AboutOverlay::versionLine() { return juce::String("VBX-3 ") + JucePlugin_VersionString; }

juce::String AboutOverlay::disclaimer()
{
    return "Independent emulation. Not affiliated with or endorsed by Roland Corporation.";
}

void AboutOverlay::paint(juce::Graphics& g)
{
    const auto box = juce::Rectangle<int>(640, 180).withCentre(getLocalBounds().getCentre());
    paintDimmedBox(g, getLocalBounds(), box);
    g.setColour(colours::legend);
    g.setFont(legendFont(30.0f));
    g.drawText(versionLine(), box.withHeight(90).withY(box.getY() + 20), juce::Justification::centred);
    g.setFont(legendFont(15.0f));
    g.drawFittedText(disclaimer(), box.reduced(24, 0).withTrimmedTop(100).withHeight(50),
                     juce::Justification::centred, 2, 1.0f);
}

void AboutOverlay::mouseDown(const juce::MouseEvent&)
{
    if (onClose)
        onClose();
}

// ---- Reset Memory ---------------------------------------------------------------------------------

ResetOverlay::ResetOverlay()
{
    neverTakeFocus(*this);
    setTitle(title());
    styleButton(cancelButton);
    styleButton(resetButton);
    cancelButton.onClick = [this]
    {
        if (onCancel)
            onCancel();
    };
    resetButton.onClick = [this]
    {
        if (onReset)
            onReset();
    };
    addAndMakeVisible(cancelButton);
    addAndMakeVisible(resetButton);
}

juce::String ResetOverlay::title() { return "Reset Memory"; }

juce::String ResetOverlay::text()
{
    return "Erase all 64 patterns and 7 tracks of this instance and load the demo pattern? This cannot be undone.";
}

juce::Rectangle<int> ResetOverlay::boxBounds() const
{
    return juce::Rectangle<int>(560, 220).withCentre(getLocalBounds().getCentre());
}

void ResetOverlay::paint(juce::Graphics& g)
{
    const auto box = boxBounds();
    paintDimmedBox(g, getLocalBounds(), box);
    g.setColour(colours::legend);
    g.setFont(legendFont(24.0f));
    g.drawText(title(), box.withHeight(60).withY(box.getY() + 10), juce::Justification::centred);
    g.setFont(legendFont(15.0f));
    g.drawFittedText(text(), box.reduced(28, 0).withTrimmedTop(70).withHeight(60), juce::Justification::centred, 3, 1.0f);

    // Cancel is the default button: marked by a ring.
    g.setColour(colours::ledLit);
    g.drawRoundedRectangle(cancelButton.getBounds().toFloat().expanded(3.0f), 4.0f, 2.0f);
}

void ResetOverlay::resized()
{
    const auto box = boxBounds();
    const int y = box.getBottom() - 60;
    cancelButton.setBounds(box.getCentreX() - 150, y, 120, 36);
    resetButton.setBounds(box.getCentreX() + 30, y, 120, 36);
}

} // namespace vbx3::editor
