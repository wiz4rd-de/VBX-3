#include "PanelEditor.h"

#include "../Parameters.h"

#include <cmath>

namespace vbx3::editor
{

namespace
{
juce::RangedAudioParameter& parameter(VBX3AudioProcessor& p, const juce::ParameterID& id)
{
    auto* result = p.getValueTreeState().getParameter(id.getParamID());
    jassert(result != nullptr);
    return *result;
}

const juce::ParameterID& knobParameter(KnobId id)
{
    switch (id)
    {
        case KnobId::tuning: return params::tuning;
        case KnobId::cutoff: return params::cutoff;
        case KnobId::resonance: return params::resonance;
        case KnobId::envmod: return params::envmod;
        case KnobId::decay: return params::decay;
        case KnobId::accent: return params::accent;
        case KnobId::tempo: return params::tempo;
        case KnobId::volume: break;
    }
    return params::volume;
}

const char* knobName(KnobId id)
{
    static const char* const names[] = { "TUNING", "CUT OFF FREQ", "RESONANCE", "ENV MOD",
                                         "DECAY",  "ACCENT",       "TEMPO",     "VOLUME" };
    return names[static_cast<int>(id)];
}
} // namespace

PanelEditor::PanelEditor(VBX3AudioProcessor& p)
    : AudioProcessorEditor(p),
      processor(p),
      snapshot(std::make_unique<Snapshot>()),
      view(drawnLeds, [this] { takeFocus(); }),
      nameLabel(*this)
{
    keyStateQuery = [](int keyCode) { return juce::KeyPress::isKeyCurrentlyDown(keyCode); };
    modifierQuery = [] { return juce::ModifierKeys::currentModifiers; };
    focusGrabber = [this] { grabKeyboardFocus(); };
    focusQuery = [this] { return hasKeyboardFocus(true); };

    setWantsKeyboardFocus(true);
    setMouseClickGrabsKeyboardFocus(true);
    setTitle("VBX-3");

    addAndMakeVisible(view);
    PanelHost& host = *this;

    // Keys: white Note Keys first, so the black keys lie on top of them.
    for (int i = 0; i < numControls; ++i)
    {
        const auto control = controlFromIndex(i);
        keys[static_cast<std::size_t>(i)] = std::make_unique<KeyButton>(host, control);
    }
    for (int pass = 0; pass < 2; ++pass)
        for (auto& key : keys)
        {
            const auto control = key->getControl();
            const bool black = isNoteKey(control) && layout::isBlackKey(noteKeyValue(control));
            if (black == (pass == 1))
                view.addAndMakeVisible(*key);
        }

    for (int i = 0; i < numKnobs; ++i)
    {
        const auto id = static_cast<KnobId>(i);
        knobs[static_cast<std::size_t>(i)] = std::make_unique<KnobControl>(host, id, parameter(p, knobParameter(id)), knobName(id));
        view.addAndMakeVisible(*knobs[static_cast<std::size_t>(i)]);
    }

    rotaries[0] = std::make_unique<RotaryControl>(host, RotaryId::trackgroup, parameter(p, params::trackgroup),
                                                  "TRACK / PATT. GROUP");
    rotaries[1] = std::make_unique<RotaryControl>(host, RotaryId::mode, parameter(p, params::mode), "MODE");
    switches[0] = std::make_unique<SwitchControl>(host, SwitchId::waveform, parameter(p, params::waveform), "WAVEFORM");
    switches[1] = std::make_unique<SwitchControl>(host, SwitchId::sync, parameter(p, params::sync), "SYNC IN");
    for (auto& r : rotaries)
        view.addAndMakeVisible(*r);
    for (auto& s : switches)
        view.addAndMakeVisible(*s);
    view.addAndMakeVisible(nameLabel);

    about.onClose = [this] { closeOverlay(); };
    reset.onCancel = [this] { closeOverlay(); };
    reset.onReset = [this]
    {
        closeOverlay();
        processor.resetMemory(); // F-9 step 3
        refresh(true);
    };
    for (auto* overlay : { static_cast<juce::Component*>(&about), static_cast<juce::Component*>(&reset) })
    {
        overlay->setBounds(0, 0, baseWidth, baseHeight);
        view.addChildComponent(*overlay);
    }

    // Initial drawn state, so the first timer callback marks only real changes.
    refresh(true);

    // Size: base x scale (4.4), resizable by the corner with a locked aspect ratio (5.1).
    setResizeLimits(baseWidth / 2, baseHeight / 2, baseWidth * 2, baseHeight * 2);
    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio(static_cast<double>(baseWidth) / static_cast<double>(baseHeight));
    setResizable(true, true);
    knownScale = processor.getEditorScale();
    setSize(juce::roundToInt(baseWidth * knownScale / 100.0), juce::roundToInt(baseHeight * knownScale / 100.0));

    constructed = true;
    startTimer(refreshIntervalMs);
}

PanelEditor::~PanelEditor()
{
    stopTimer();
    // R-KEY-2, E-19: closing the editor cancel-releases every held control and removes latches.
    processor.getPanelInput().editorClosed();
}

// ---- Size ---------------------------------------------------------------------------------------

double PanelEditor::getScalePercent() const noexcept
{
    return 100.0 * static_cast<double>(getWidth()) / static_cast<double>(baseWidth);
}

void PanelEditor::resized()
{
    const auto scale = static_cast<float>(getWidth()) / static_cast<float>(baseWidth);
    view.setTransform(juce::AffineTransform::scale(scale));
    if (constructed && !applyingScale)
    {
        processor.setEditorScale(juce::jlimit(minScale, maxScale, getScalePercent()));
        knownScale = processor.getEditorScale();
    }
}

void PanelEditor::followEditorScale()
{
    const double wanted = processor.getEditorScale();
    if (wanted == knownScale)
        return;
    knownScale = wanted;
    // The loaded scale is kept exactly; the window size is rounded from it and not written back.
    const juce::ScopedValueSetter<bool> guard(applyingScale, true);
    setSize(juce::roundToInt(baseWidth * wanted / 100.0), juce::roundToInt(baseHeight * wanted / 100.0));
}

void PanelEditor::paint(juce::Graphics& g) { g.fillAll(colours::panel); }

// ---- Focus ----------------------------------------------------------------------------------------

void PanelEditor::setFocusHandlers(std::function<void()> grab, std::function<bool()> query)
{
    focusGrabber = std::move(grab);
    focusQuery = std::move(query);
}

bool PanelEditor::hasPanelFocus() const { return focusQuery(); }

void PanelEditor::takeFocus() { focusGrabber(); }

void PanelEditor::mouseDown(const juce::MouseEvent&) { takeFocus(); }

void PanelEditor::parentHierarchyChanged()
{
    if (!initialFocusDone && isShowing())
    {
        initialFocusDone = true;
        takeFocus();
    }
}

void PanelEditor::visibilityChanged() { parentHierarchyChanged(); }

void PanelEditor::focusLost(FocusChangeType)
{
    // Spec 5.2: every control held by a computer key is released as a cancel-release.
    auto& input = processor.getPanelInput();
    input.focusLost();
    // The tracks stop acting: the key-up may arrive while another component has the focus, so the
    // key's down state in PanelInput is cleared now (no event: the hold was just cancel-released).
    const auto& map = keyMap();
    for (std::size_t i = 0; i < map.size(); ++i)
    {
        if (keyTracks[i].active)
            input.keyUp(map[i].control);
        keyTracks[i].active = false;
    }
    refresh(false);
}

void PanelEditor::focusGained(FocusChangeType) { resyncKeys(); }

void PanelEditor::resyncKeys()
{
    // Key events went elsewhere while the focus was away. A key that is down now acts only after it
    // has been released and pressed again (R-KEY-2); a key that went up meanwhile can be pressed again.
    const auto& map = keyMap();
    for (std::size_t i = 0; i < map.size(); ++i)
        keyTracks[i] = { keyStateQuery(map[i].keyCode), false };
}

// ---- Computer keys (5.2) --------------------------------------------------------------------------

void PanelEditor::setKeyStateQuery(std::function<bool(int)> query) { keyStateQuery = std::move(query); }

void PanelEditor::setModifierQuery(std::function<juce::ModifierKeys()> query) { modifierQuery = std::move(query); }

bool PanelEditor::updateKeys()
{
    bool any = false;
    const auto& map = keyMap();
    for (std::size_t i = 0; i < map.size(); ++i)
    {
        auto& track = keyTracks[i];
        const bool down = keyStateQuery(map[i].keyCode);
        if (down == track.down)
            continue; // no transition (auto-repeat or another key's event)
        any = true;
        if (down)
        {
            // A key-down acts only while no overlay is open and no Ctrl, Cmd or Alt key is down.
            track.down = true;
            track.active = !isInputBlocked() && !blocksKeyMatch(modifierQuery());
            if (track.active)
                processor.getPanelInput().keyDown(map[i].control);
        }
        else
        {
            // Released only by its own key-up, whatever modifiers did meanwhile.
            if (track.active)
                processor.getPanelInput().keyUp(map[i].control);
            track = {};
        }
    }
    if (any)
        refresh(false);
    return any;
}

bool PanelEditor::keyStateChanged(bool) { return updateKeys(); }

bool PanelEditor::keyPressed(const juce::KeyPress& key)
{
    updateKeys();

    const int code = key.getKeyCode();
    if (isAboutOpen() && code == juce::KeyPress::escapeKey)
    {
        closeOverlay();
        return true;
    }
    if (isResetOpen() && (code == juce::KeyPress::escapeKey || code == juce::KeyPress::returnKey))
    {
        closeOverlay(); // Cancel is the default button
        return true;
    }

    // Space and Tab are always consumed (Tab must not move the focus).
    if (code == juce::KeyPress::spaceKey || code == juce::KeyPress::tabKey)
        return true;
    return findBinding(key) != nullptr && !blocksKeyMatch(key.getModifiers());
}

// ---- Accessibility press (5.2) --------------------------------------------------------------------

void PanelEditor::accessibilityPress(Control control)
{
    auto& input = processor.getPanelInput();
    if (isInputBlocked() || input.isHeld(control))
        return;
    processor.copySnapshot(*snapshot);
    const auto appliedBefore = snapshot->appliedEventSeq;
    input.pointerDown(control);
    pendingReleases.push_back({ control, appliedBefore });
    refresh(false);
}

// ---- Context menu and overlays (5.3) --------------------------------------------------------------

juce::PopupMenu PanelEditor::createContextMenu()
{
    juce::PopupMenu menu;
    menu.addItem(resetMemoryItem, "Reset Memory...");
    menu.addItem(aboutItem, "About VBX-3");
    return menu;
}

void PanelEditor::showContextMenu()
{
    createContextMenu().showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&nameLabel),
                                      [safe = juce::Component::SafePointer<PanelEditor>(this)](int result)
                                      {
                                          if (safe != nullptr)
                                              safe->menuItemChosen(result);
                                      });
}

void PanelEditor::menuItemChosen(int itemId)
{
    if (itemId == resetMemoryItem)
        openResetOverlay();
    else if (itemId == aboutItem)
        openAboutOverlay();
}

void PanelEditor::openOverlay(juce::Component& overlay)
{
    if (isInputBlocked())
        return;
    // Spec 5.3: pointer and key holds end as cancel-releases; latches stay.
    processor.getPanelInput().overlayOpened();
    overlay.setVisible(true);
    overlay.toFront(false);
    refresh(false);
}

void PanelEditor::openAboutOverlay() { openOverlay(about); }

void PanelEditor::openResetOverlay() { openOverlay(reset); }

void PanelEditor::closeOverlay()
{
    about.setVisible(false);
    reset.setVisible(false);
    // Keys still down now act only after they have been released and pressed again: their
    // key-down was not active (updateKeys), or was cancel-released by overlayOpened().
}

// ---- Refresh (N-7) --------------------------------------------------------------------------------

void PanelEditor::setRepaintObserver(std::function<void(juce::Rectangle<int>)> observer)
{
    repaintObserver = std::move(observer);
}

void PanelEditor::repaintRegion(juce::Rectangle<int> area)
{
    view.repaint(area);
    if (repaintObserver)
        repaintObserver(area);
}

void PanelEditor::timerCallback()
{
    if (!initialFocusDone && isShowing())
    {
        initialFocusDone = true;
        takeFocus();
    }
    followEditorScale();
    refresh(true);
}

void PanelEditor::refresh(bool readSnapshot)
{
    if (readSnapshot)
    {
        processor.copySnapshot(*snapshot);

        // Accessibility presses: release once the block that applied the press has been processed.
        for (auto it = pendingReleases.begin(); it != pendingReleases.end();)
        {
            if (snapshot->appliedEventSeq > it->appliedEventSeqAtPress)
            {
                processor.getPanelInput().pointerUp(it->control);
                it = pendingReleases.erase(it);
            }
            else
                ++it;
        }

        for (int i = 0; i < numLeds; ++i)
        {
            const auto now = snapshot->leds[static_cast<std::size_t>(i)];
            auto& drawn = drawnLeds[static_cast<std::size_t>(i)];
            if (now != drawn)
            {
                drawn = now;
                repaintRegion(layout::ledBounds(static_cast<Led>(i)).expanded(1));
            }
        }
    }

    auto& input = processor.getPanelInput();
    for (int i = 0; i < numControls; ++i)
    {
        const auto control = controlFromIndex(i);
        const auto now = static_cast<std::uint8_t>((input.isDrawnPressed(control) ? 1u : 0u)
                                                   | (input.isLatched(control) ? 2u : 0u));
        auto& drawn = drawnKeys[static_cast<std::size_t>(i)];
        if (now != drawn)
        {
            drawn = now;
            repaintRegion(keys[static_cast<std::size_t>(i)]->getBounds());
        }
    }

    for (std::size_t i = 0; i < knobs.size(); ++i)
    {
        const float now = knobs[i]->drawnValue();
        if (now != drawnKnobs[i])
        {
            drawnKnobs[i] = now;
            repaintRegion(knobs[i]->getBounds());
        }
    }
    for (std::size_t i = 0; i < rotaries.size(); ++i)
    {
        const int now = rotaries[i]->position();
        if (now != drawnRotaries[i])
        {
            drawnRotaries[i] = now;
            repaintRegion(rotaries[i]->getBounds());
        }
    }
    for (std::size_t i = 0; i < switches.size(); ++i)
    {
        const int now = switches[i]->position();
        if (now != drawnSwitches[i])
        {
            drawnSwitches[i] = now;
            repaintRegion(switches[i]->getBounds());
        }
    }
}

} // namespace vbx3::editor
