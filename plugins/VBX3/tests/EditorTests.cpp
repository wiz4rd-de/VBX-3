// Panel editor (spec 5, 11; AC-N-7.*, AC-R-GEN-1.1)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.
//
// The real editor is built without a display (N-13 item 10): it is never added to the desktop,
// painted with paintEntireComponent() into an Image, and driven by calling mouseDown/mouseUp,
// keyPressed and keyStateChanged directly with synthesised events. The key-state query, the
// modifier query, the focus handlers and the repaint observer are injected.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/Measure.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include "../source/editor/PanelEditor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <chrono>
#include <set>

using namespace vbx3;
using namespace vbx3::test;
using namespace vbx3::editor;
using Catch::Matchers::WithinAbs;

namespace
{
/** The real editor of a controller's processor, with injected key state, modifiers, focus and a
    repaint observer. */
struct EditorRig
{
    explicit EditorRig(TestController& controller) : c(controller)
    {
        editor.reset(dynamic_cast<PanelEditor*>(c.processor().createEditor()));
        REQUIRE(editor != nullptr);
        editor->setKeyStateQuery([this](int code) { return keysDown.count(code) > 0; });
        editor->setModifierQuery([this] { return modifiers; });
        editor->setFocusHandlers([this] { ++focusRequests; focused = true; }, [this] { return focused; });
        editor->setRepaintObserver([this](juce::Rectangle<int> r) { repaints.push_back(r); });
    }

    ~EditorRig() { closeEditor(); }

    void closeEditor() { editor.reset(); }

    // ---- Pointer (synthesised juce::MouseEvent, delivered to the target component) -------------------
    static juce::MouseEvent event(juce::Component& target, juce::Point<float> at, juce::ModifierKeys mods,
                                  int clicks = 1, juce::Point<float> downAt = {})
    {
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), at, mods,
                                juce::MouseInputSource::defaultPressure, 0.0f, 0.0f, 0.0f, 0.0f, &target, &target,
                                now, downAt, now, clicks, false);
    }

    static juce::Point<float> centre(juce::Component& target) { return target.getLocalBounds().toFloat().getCentre(); }

    void mouseDown(juce::Component& target, juce::ModifierKeys mods = juce::ModifierKeys::leftButtonModifier,
                   std::optional<juce::Point<float>> at = {})
    {
        const auto p = at.value_or(centre(target));
        target.mouseDown(event(target, p, mods, 1, p));
    }

    void mouseUp(juce::Component& target, juce::ModifierKeys mods = {})
    {
        target.mouseUp(event(target, centre(target), mods));
    }

    void drag(juce::Component& target, juce::Point<float> from, juce::Point<float> to,
              juce::ModifierKeys mods = juce::ModifierKeys::leftButtonModifier)
    {
        target.mouseDown(event(target, from, mods, 1, from));
        target.mouseDrag(event(target, to, mods, 1, from));
        target.mouseUp(event(target, to, juce::ModifierKeys(mods.getRawFlags() & ~juce::ModifierKeys::allMouseButtonModifiers), 1, from));
    }

    void click(Control control)
    {
        mouseDown(editor->getKey(control));
        mouseUp(editor->getKey(control));
    }

    // ---- Computer keys ---------------------------------------------------------------------------------
    void keyDown(int code)
    {
        keysDown.insert(code);
        editor->keyStateChanged(true);
    }

    void keyUp(int code)
    {
        keysDown.erase(code);
        editor->keyStateChanged(false);
    }

    TestController& c;
    std::unique_ptr<PanelEditor> editor;
    std::set<int> keysDown;
    juce::ModifierKeys modifiers;
    bool focused = false;
    int focusRequests = 0;
    std::vector<juce::Rectangle<int>> repaints;
};

bool heldBySequencer(TestController& c, Control control) { return (c.state().heldControls & heldBit(control)) != 0; }

juce::Image paint(PanelEditor& editor)
{
    juce::Image image(juce::Image::ARGB, editor.getWidth(), editor.getHeight(), true);
    juce::Graphics g(image);
    editor.paintEntireComponent(g, true);
    return image;
}

bool sameColour(juce::Colour a, juce::Colour b, int tolerance = 6)
{
    return std::abs(a.getRed() - b.getRed()) <= tolerance && std::abs(a.getGreen() - b.getGreen()) <= tolerance
           && std::abs(a.getBlue() - b.getBlue()) <= tolerance;
}

/** Colour of the image at a point given in base coordinates. */
juce::Colour pixelAt(const juce::Image& image, PanelEditor& editor, juce::Point<float> base)
{
    const double s = editor.getScalePercent() / 100.0;
    return image.getPixelAt(juce::roundToInt(base.x * s), juce::roundToInt(base.y * s));
}

juce::Point<float> ledCentre(Led led) { return layout::ledBounds(led).toFloat().getCentre(); }

/** Centre of a Key's or Button's cap in base coordinates. */
juce::Point<float> capCentre(Control control)
{
    return layout::capBounds(control).getCentre() + layout::controlBounds(control).getPosition().toFloat();
}

/** A point of the brushed upper face where no legend or control is drawn. */
constexpr juce::Point<float> facePoint { 560.0f, 190.0f };
} // namespace

// ---- AC-R-GEN-1.1 --------------------------------------------------------------------------------

TEST_CASE("AC-R-GEN-1.1 Given the real editor and the plugin rendering blocks of 64, when the TAP Button receives "
          "mouse-down while Stopped in Pattern Play, then the tuning tone's Latch happens 1.0 ms after the first "
          "Service Tick at or after sample 0 of the next processed block",
          "[editor][panel]")
{
    TestController c;
    SeqRecorder rec;
    c.setInstrumentation(&rec);
    EditorRig rig(c);

    c.renderUntil(1024); // the next processed block starts at 1024
    REQUIRE_FALSE(c.state().running);
    REQUIRE(c.state().effectiveMode == Mode::patternPlay);

    rig.mouseDown(rig.editor->getKey(Control::tap));
    c.render(64 * 40);
    c.setInstrumentation(nullptr);

    REQUIRE(rec.latches.size() == 1);
    const auto expected = serviceTickEdge(c, 1024, 1.0);
    CHECK(rec.latches[0].t == expected);
    CHECK(rec.latches[0].code == 35); // tuning tone, Shift 0
    REQUIRE(rec.rises.size() == 1);
    CHECK(rec.rises[0] == expected);
    CHECK(heldBySequencer(c, Control::tap));

    rig.mouseUp(rig.editor->getKey(Control::tap));
    c.render(640);
    CHECK_FALSE(heldBySequencer(c, Control::tap));
}

TEST_CASE("VBX3 Panel: with a Fresh instance (sync Internal), RUN/STOP on the real editor plays the demo content",
          "[editor][panel][dod]")
{
    TestController c;
    SeqRecorder rec;
    c.setInstrumentation(&rec);
    EditorRig rig(c);
    c.renderUntil(1024);

    rig.mouseDown(rig.editor->getKey(Control::runStop));
    c.renderUntil(1024 + 256);
    rig.mouseUp(rig.editor->getKey(Control::runStop));
    const auto out = c.render(static_cast<int>(c.samples(2.2)));
    c.setInstrumentation(nullptr);

    REQUIRE(c.state().running);
    // Run start on sample 0 of the next block (R-GEN-1): Step 1 Tick 0 is 10 ms later.
    const std::int64_t runStart = 1024;
    const auto starts = rec.stepStarts();
    REQUIRE(starts.size() >= 16);
    CHECK(starts[0].t == sampleOf(tickTime(c, runStart, 1, 0)));
    CHECK(starts[0].group == 0);
    CHECK(starts[0].section == Section::A);
    CHECK(starts[0].number == 1);

    // The demo Pattern I-A-1 (spec 15): Steps 1, 2, 3 Latch C, C Down, C.
    REQUIRE(rec.latches.size() >= 3);
    CHECK_THAT(rec.latches[0].volts(), WithinAbs(2.000, 0.0005));
    CHECK_THAT(rec.latches[1].volts(), WithinAbs(1.000, 0.0005));
    CHECK_THAT(rec.latches[2].volts(), WithinAbs(2.000, 0.0005));
    CHECK(inOnWindow(c, tickTime(c, runStart, 1, 0), rec.latches[0].t));

    // And it sounds.
    double peak = 0.0;
    for (int i = 0; i < out.getNumSamples(); ++i)
        peak = std::max(peak, static_cast<double>(std::abs(out.getSample(0, i))));
    CHECK(peak > 0.01);
}

// ---- AC-N-7.1 ------------------------------------------------------------------------------------

TEST_CASE("AC-N-7.1 The editor constructs within 500 ms (Release) and paints one frame into an Image at 50 %, 100 % "
          "and 200 % scale without a display; the scale is restored after the state is saved and loaded",
          "[editor][panel]")
{
    for (const double scale : { 50.0, 100.0, 200.0 })
    {
        CAPTURE(scale);
        VBX3AudioProcessor processor;
        processor.setEditorScale(scale);

        const auto start = std::chrono::steady_clock::now();
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        if (wallClockLimitsApply())
            CHECK(elapsed <= 500.0);

        auto* panel = dynamic_cast<PanelEditor*>(editor.get());
        REQUIRE(panel != nullptr);
        CHECK(editor->getWidth() == juce::roundToInt(1200 * scale / 100.0));
        CHECK(editor->getHeight() == juce::roundToInt(584 * scale / 100.0));

        const auto image = paint(*panel);
        CHECK(image.getWidth() == editor->getWidth());
        CHECK(sameColour(pixelAt(image, *panel, facePoint), colours::panel, 10));          // brushed face
        CHECK(sameColour(pixelAt(image, *panel, { 609.0f, 371.0f }), colours::legend));    // note-name band
        CHECK(sameColour(pixelAt(image, *panel, ledCentre(Led::run)), colours::ledUnlit)); // Stopped
        CHECK(sameColour(pixelAt(image, *panel, { 270.0f, 474.0f }), colours::whiteKey));  // C key
        CHECK(sameColour(pixelAt(image, *panel, { 307.0f, 410.0f }), colours::blackKey));  // C# key
        CHECK(sameColour(pixelAt(image, *panel, capCentre(Control::noteC)), colours::keyCap, 3)); // C key cap
        CHECK(processor.getEditorScale() == scale); // opening the editor does not change it
    }

    SECTION("resizable by the corner with a locked aspect ratio, 50 % to 200 %")
    {
        VBX3AudioProcessor processor;
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        CHECK(editor->isResizable());
        auto* constrainer = editor->getConstrainer();
        REQUIRE(constrainer != nullptr);
        CHECK_THAT(constrainer->getFixedAspectRatio(), WithinAbs(1200.0 / 584.0, 1e-9));
        CHECK(constrainer->getMinimumWidth() == 600);
        CHECK(constrainer->getMaximumWidth() == 2400);
        CHECK(constrainer->getMinimumHeight() == 292);
        CHECK(constrainer->getMaximumHeight() == 1168);
    }

    SECTION("the scale chosen by resizing is saved with the state and restored")
    {
        juce::MemoryBlock state;
        {
            VBX3AudioProcessor processor;
            std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
            editor->setSize(1800, 876); // 150 %
            CHECK(processor.getEditorScale() == 150.0);
            processor.getStateInformation(state);
        }
        VBX3AudioProcessor restored;
        restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        CHECK(restored.getEditorScale() == 150.0);
        std::unique_ptr<juce::AudioProcessorEditor> editor(restored.createEditor());
        CHECK(editor->getWidth() == 1800);
        CHECK(editor->getHeight() == 876);
        auto* panel = dynamic_cast<PanelEditor*>(editor.get());
        REQUIRE(panel != nullptr);
        const auto image = paint(*panel);
        CHECK(sameColour(pixelAt(image, *panel, facePoint), colours::panel, 10));
    }

    SECTION("an open editor resizes to the scale of a loaded state (R-STATE-2) and keeps it")
    {
        juce::MemoryBlock state;
        {
            VBX3AudioProcessor source;
            source.setEditorScale(150.0);
            source.getStateInformation(state);
        }
        VBX3AudioProcessor processor;
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        auto* panel = dynamic_cast<PanelEditor*>(editor.get());
        REQUIRE(panel != nullptr);
        REQUIRE(editor->getWidth() == 1200);

        processor.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        CHECK(processor.getEditorScale() == 150.0);
        panel->timerCallback();
        CHECK(editor->getWidth() == 1800);
        CHECK(editor->getHeight() == 876);
        CHECK(processor.getEditorScale() == 150.0);

        // A further refresh and resized() keep the loaded scale; the next save carries it.
        panel->timerCallback();
        editor->resized();
        CHECK(editor->getWidth() == 1800);
        juce::MemoryBlock saved;
        processor.getStateInformation(saved);
        VBX3AudioProcessor restored;
        restored.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
        CHECK(restored.getEditorScale() == 150.0);

        // A scale that does not map to whole pixels is kept exactly, not rounded by the window size.
        {
            VBX3AudioProcessor source;
            source.setEditorScale(133.333);
            source.getStateInformation(state);
        }
        processor.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        panel->timerCallback();
        CHECK(editor->getWidth() == 1600);
        panel->timerCallback();
        CHECK(processor.getEditorScale() == 133.333);

        // A resize by the user afterwards is written as before.
        editor->setSize(600, 292);
        CHECK(processor.getEditorScale() == 50.0);
        panel->timerCallback();
        CHECK(editor->getWidth() == 600);
    }
}

// ---- AC-N-7.2 ------------------------------------------------------------------------------------

TEST_CASE("AC-N-7.2 The editor's refresh timer interval is between 16.7 ms and 33 ms; after an LED state change in "
          "the snapshot, the next timer callback marks that LED's region for repaint, and a callback with no change "
          "marks nothing",
          "[editor][panel]")
{
    TestController c;
    c.render(640);
    EditorRig rig(c);

    CHECK(rig.editor->isTimerRunning());
    CHECK(rig.editor->getTimerInterval() >= 16.7);
    CHECK(rig.editor->getTimerInterval() <= 33.0);

    rig.editor->timerCallback();
    CHECK(rig.repaints.empty()); // nothing changed since the editor was built

    c.press(Control::runStop, c.now());
    c.render(640);
    REQUIRE(c.state().running);
    rig.editor->timerCallback();
    const auto runLed = layout::ledBounds(Led::run);
    bool runMarked = false;
    for (const auto& r : rig.repaints)
    {
        runMarked = runMarked || r.contains(runLed);
        // Only changed regions: every marked region is an LED or the RUN/STOP key that was released.
        bool isLed = false;
        for (int i = 0; i < numLeds; ++i)
            isLed = isLed || r.contains(layout::ledBounds(static_cast<Led>(i)));
        CHECK((isLed || r == layout::controlBounds(Control::runStop)));
        CHECK(r.getWidth() * r.getHeight() <= 80 * 56);
    }
    CHECK(runMarked);

    rig.repaints.clear();
    rig.editor->timerCallback();
    CHECK(rig.repaints.empty());

    // A flashing LED changing phase in the snapshot is a change too.
    c.render(static_cast<int>(c.samples(0.3)));
    rig.editor->timerCallback();
    CHECK_FALSE(rig.repaints.empty());
}

// ---- AC-N-7.3 ------------------------------------------------------------------------------------

TEST_CASE("AC-N-7.3 Given the editor without a display and its key-state query reporting the key mapped to Note Key "
          "C as down, when keyStateChanged is called three times while it stays down, then exactly one press of C "
          "occurs; when the editor then loses focus, C is released as a cancel-release; focus and overlay rules",
          "[editor][panel]")
{
    TestController c;
    setMode(c, Mode::patternWrite);
    c.press(Control::pitchMode, 128);
    c.render(640);
    REQUIRE(c.state().submode == Submode::pitch);
    REQUIRE(c.state().pitchPointer == 0);
    EditorRig rig(c);

    SECTION("one press for three keyStateChanged calls; focus loss is a cancel-release")
    {
        rig.keysDown.insert('A');
        rig.editor->keyStateChanged(true);
        rig.editor->keyStateChanged(true);
        rig.editor->keyStateChanged(true);
        CHECK(rig.editor->keyPressed(juce::KeyPress('a'))); // auto-repeat keyPressed: consumed, no new press
        c.render(640);
        // One press of C in Pitch Submode writes one Pitch Entry and moves the pointer once (R-PW-6).
        CHECK(c.state().pitchPointer == 1);
        CHECK(heldBySequencer(c, Control::noteC));

        rig.editor->focusLost(juce::Component::focusChangedDirectly);
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::noteC));
        CHECK_FALSE(c.processor().getPanelInput().isHeld(Control::noteC));
        CHECK(c.state().pitchPointer == 1);

        // The key is still down: it stays released until it goes up and is pressed again.
        rig.editor->keyStateChanged(true);
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::noteC));
        rig.keyUp('A');
        rig.keyDown('A');
        c.render(640);
        CHECK(heldBySequencer(c, Control::noteC));
        CHECK(c.state().pitchPointer == 2);
        rig.keyUp('A');
    }

    SECTION("a key that went up while the focus was away acts on its next press after focus returns")
    {
        rig.keyDown('A');
        c.render(640);
        REQUIRE(heldBySequencer(c, Control::noteC));
        REQUIRE(c.state().pitchPointer == 1);

        rig.editor->focusLost(juce::Component::focusChangedDirectly);
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::noteC));

        rig.keysDown.erase('A'); // key up while another component has the focus: no keyStateChanged
        rig.editor->focusGained(juce::Component::focusChangedDirectly);
        rig.keyDown('A');
        c.render(640);
        CHECK(heldBySequencer(c, Control::noteC));
        CHECK(c.state().pitchPointer == 2);
        rig.keyUp('A');
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::noteC));

        // A key still down when the focus returns acts only after release and a new press.
        rig.keyDown('D');
        c.render(640);
        REQUIRE(heldBySequencer(c, Control::noteE));
        rig.editor->focusLost(juce::Component::focusChangedDirectly);
        rig.editor->focusGained(juce::Component::focusChangedDirectly);
        rig.editor->keyStateChanged(true);
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::noteE));
        CHECK(c.state().pitchPointer == 3);
        rig.keyUp('D');
        rig.keyDown('D');
        c.render(640);
        CHECK(heldBySequencer(c, Control::noteE));
        CHECK(c.state().pitchPointer == 4);
        rig.keyUp('D');
    }

    SECTION("the release by focus loss is a cancel-release: a FUNCTION gesture is cancelled")
    {
        rig.keyDown('C'); // FUNCTION: leaves Pitch Submode (R-PW-9)
        rig.keyUp('C');
        c.render(640);
        REQUIRE(c.state().submode == Submode::normal);
        const auto before = c.pattern(0, Section::A, 1);
        rig.keyDown('C'); // FUNCTION hold: Step Count counter
        for (int i = 0; i < 5; ++i)
        {
            rig.keyDown('9');
            c.render(320);
            rig.keyUp('9');
            c.render(320);
        }
        rig.editor->focusLost(juce::Component::focusChangedDirectly);
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::function));
        CHECK(c.pattern(0, Section::A, 1) == before); // a normal release would set Step Count 5
        rig.keyUp('C');
        c.render(640);
        CHECK(c.pattern(0, Section::A, 1) == before);
    }

    SECTION("after a mouse-down on a Note Key the editor has keyboard focus; no control takes focus")
    {
        rig.focused = false;
        rig.mouseDown(rig.editor->getKey(Control::noteE));
        CHECK(rig.editor->hasPanelFocus());
        rig.mouseUp(rig.editor->getKey(Control::noteE));
        CHECK(rig.editor->getWantsKeyboardFocus());

        int checked = 0;
        std::function<void(juce::Component&)> visit = [&](juce::Component& parent)
        {
            for (auto* child : parent.getChildren())
            {
                CHECK_FALSE(child->getWantsKeyboardFocus());
                CHECK_FALSE(child->getMouseClickGrabsKeyboardFocus());
                ++checked;
                visit(*child);
            }
        };
        visit(rig.editor->getView());
        CHECK(checked >= 24 + 8 + 2 + 2);

        // Mouse-downs on a Knob, a Rotary, a switch, the name and the face also hand focus to the editor.
        for (juce::Component* target : { static_cast<juce::Component*>(&rig.editor->getKnob(KnobId::decay)),
                                         static_cast<juce::Component*>(&rig.editor->getRotary(RotaryId::mode)),
                                         static_cast<juce::Component*>(&rig.editor->getSwitch(SwitchId::waveform)),
                                         static_cast<juce::Component*>(&rig.editor->getNameLabel()),
                                         static_cast<juce::Component*>(&rig.editor->getView()) })
        {
            rig.focused = false;
            rig.mouseDown(*target);
            rig.mouseUp(*target);
            CHECK(rig.editor->hasPanelFocus());
        }
    }

    SECTION("the About overlay cancel-releases TAP held by the pointer and blocks Panel input")
    {
        auto& tap = rig.editor->getKey(Control::tap);
        rig.mouseDown(tap);
        c.render(640);
        REQUIRE(heldBySequencer(c, Control::tap)); // R-PW-7: sounds Pitch Entry 1

        rig.editor->menuItemChosen(PanelEditor::aboutItem);
        REQUIRE(rig.editor->isAboutOpen());
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::tap));
        // A normal TAP release would have moved the pointer (R-PW-7); the cancel-release does not.
        CHECK(c.state().pitchPointer == 0);

        const auto before = c.pattern(0, Section::A, 1);
        rig.mouseDown(rig.editor->getKey(Control::noteC));
        rig.keyDown('D');
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::noteC));
        CHECK_FALSE(heldBySequencer(c, Control::noteE));
        CHECK(c.state().pitchPointer == 0);
        CHECK(c.pattern(0, Section::A, 1) == before);
        rig.mouseUp(rig.editor->getKey(Control::noteC));
        rig.mouseUp(tap); // the pointer goes up: TAP stays released

        // Esc closes About; the key still down acts only after release and a new press.
        CHECK(rig.editor->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)));
        CHECK_FALSE(rig.editor->isAboutOpen());
        rig.editor->keyStateChanged(true);
        c.render(640);
        CHECK_FALSE(heldBySequencer(c, Control::noteE));
        CHECK(c.state().pitchPointer == 0);
        rig.keyUp('D');
        rig.keyDown('D');
        c.render(640);
        CHECK(heldBySequencer(c, Control::noteE));
        CHECK(c.state().pitchPointer == 1);
        rig.keyUp('D');
    }
}

// ---- Further Panel behaviour of spec 5.2, 5.3 and 11 ----------------------------------------------------

TEST_CASE("VBX3 Panel: computer-key map, modifiers, Space and Tab", "[editor][panel]")
{
    TestController c;
    c.render(640);
    EditorRig rig(c);
    auto& input = c.processor().getPanelInput();

    const std::vector<std::pair<int, Control>> expected {
        { 'A', Control::noteC },    { 'W', Control::noteCs },   { 'S', Control::noteD },     { 'E', Control::noteDs },
        { 'D', Control::noteE },    { 'F', Control::noteF },    { 'T', Control::noteFs },    { 'G', Control::noteG },
        { 'Y', Control::noteGs },   { 'H', Control::noteA },    { 'U', Control::noteAs },    { 'J', Control::noteB },
        { 'K', Control::noteCHigh }, { '9', Control::k9 },      { '0', Control::k0 },        { 'O', Control::k100 },
        { 'P', Control::k200 },     { juce::KeyPress::spaceKey, Control::runStop },          { juce::KeyPress::tabKey, Control::tap },
        { 'Z', Control::clear },    { 'X', Control::pitchMode }, { 'C', Control::function }, { 'V', Control::timeMode },
        { 'B', Control::back },
    };
    REQUIRE(expected.size() == 24);
    for (const auto& [code, control] : expected)
    {
        CAPTURE(code);
        rig.keyDown(code);
        CHECK(input.isHeld(control));
        rig.keyUp(code);
        CHECK_FALSE(input.isHeld(control));
    }

    SECTION("Ctrl, Cmd or Alt at the key-down: no match; Shift is ignored")
    {
        rig.modifiers = juce::ModifierKeys(juce::ModifierKeys::ctrlModifier);
        rig.keyDown('A');
        CHECK_FALSE(input.isHeld(Control::noteC));
        CHECK_FALSE(rig.editor->keyPressed(juce::KeyPress('a', juce::ModifierKeys::ctrlModifier, 0)));
        rig.keyUp('A');
        rig.modifiers = juce::ModifierKeys(juce::ModifierKeys::altModifier);
        rig.keyDown('9');
        CHECK_FALSE(input.isHeld(Control::k9));
        rig.keyUp('9');

        rig.modifiers = juce::ModifierKeys(juce::ModifierKeys::shiftModifier);
        rig.keyDown('9');
        CHECK(input.isHeld(Control::k9));
        CHECK(rig.editor->keyPressed(juce::KeyPress('9', juce::ModifierKeys::shiftModifier, '(')));
        // A held key is released only by its own key-up, whatever modifiers do meanwhile.
        rig.modifiers = juce::ModifierKeys(juce::ModifierKeys::ctrlModifier);
        rig.keyDown('A'); // with Ctrl: no match
        CHECK(input.isHeld(Control::k9));
        CHECK_FALSE(input.isHeld(Control::noteC));
        rig.modifiers = {};
        rig.keyUp('A');
        CHECK(input.isHeld(Control::k9));
        rig.keyUp('9');
        CHECK_FALSE(input.isHeld(Control::k9));
    }

    SECTION("Space and Tab are consumed; unmapped keys are not")
    {
        CHECK(rig.editor->keyPressed(juce::KeyPress(juce::KeyPress::spaceKey)));
        CHECK(rig.editor->keyPressed(juce::KeyPress(juce::KeyPress::tabKey)));
        CHECK(rig.editor->keyPressed(juce::KeyPress(juce::KeyPress::tabKey, juce::ModifierKeys::shiftModifier, 0)));
        CHECK(rig.editor->keyPressed(juce::KeyPress('k')));
        CHECK_FALSE(rig.editor->keyPressed(juce::KeyPress('q')));
        CHECK_FALSE(rig.editor->keyPressed(juce::KeyPress(juce::KeyPress::F5Key)));
    }

    SECTION("a key and the pointer hold the same control together")
    {
        rig.keyDown('A');
        rig.mouseDown(rig.editor->getKey(Control::noteC));
        rig.keyUp('A');
        CHECK(input.isHeld(Control::noteC));
        rig.mouseUp(rig.editor->getKey(Control::noteC));
        CHECK_FALSE(input.isHeld(Control::noteC));
    }
}

TEST_CASE("VBX3 Panel: latching by Shift-click or secondary click, drawn with the 2 px ring", "[editor][panel]")
{
    TestController c;
    c.render(640);
    EditorRig rig(c);
    auto& input = c.processor().getPanelInput();
    auto& function = rig.editor->getKey(Control::function);
    const auto shiftClick = juce::ModifierKeys(juce::ModifierKeys::shiftModifier | juce::ModifierKeys::leftButtonModifier);
    const auto rightClick = juce::ModifierKeys(juce::ModifierKeys::rightButtonModifier);

    rig.mouseDown(function, shiftClick);
    rig.mouseUp(function);
    CHECK(input.isLatched(Control::function));
    CHECK(input.isHeld(Control::function));
    c.render(640);
    CHECK(heldBySequencer(c, Control::function));

    auto image = paint(*rig.editor);
    const auto bounds = layout::controlBounds(Control::function).toFloat();
    CHECK(sameColour(pixelAt(image, *rig.editor, { bounds.getCentreX(), bounds.getY() + 1.0f }), colours::latchRing, 20));
    // Held: drawn 10 % darker.
    CHECK(sameColour(pixelAt(image, *rig.editor, bounds.getCentre()), heldColour(colours::keyCap), 3));

    // Any click on a latched control removes the latch on mouse-down and is not a pointer hold.
    rig.mouseDown(function);
    CHECK_FALSE(input.isLatched(Control::function));
    CHECK_FALSE(input.isHeld(Control::function));
    rig.mouseUp(function);
    c.render(640);
    CHECK_FALSE(heldBySequencer(c, Control::function));
    image = paint(*rig.editor);
    CHECK(sameColour(pixelAt(image, *rig.editor, bounds.getCentre()), colours::keyCap, 3));

    // Secondary click latches too; a key holding it keeps it held after the latch goes.
    rig.mouseDown(function, rightClick);
    rig.mouseUp(function);
    CHECK(input.isLatched(Control::function));
    rig.keyDown('C');
    rig.mouseDown(function, rightClick);
    CHECK_FALSE(input.isLatched(Control::function));
    CHECK(input.isHeld(Control::function));
    rig.mouseUp(function);
    rig.keyUp('C');
    CHECK_FALSE(input.isHeld(Control::function));

    // Closing the editor removes latches (R-KEY-2).
    rig.mouseDown(function, shiftClick);
    rig.mouseUp(function);
    rig.closeEditor();
    CHECK_FALSE(input.isLatched(Control::function));
    c.render(640);
    CHECK_FALSE(heldBySequencer(c, Control::function));
}

TEST_CASE("VBX3 Panel: Knobs, Rotaries and switches", "[editor][panel]")
{
    TestController c;
    c.render(640);
    EditorRig rig(c);
    auto& state = c.processor().getValueTreeState();
    const auto value = [&](const juce::ParameterID& id) { return state.getParameter(id.getParamID())->getValue(); };

    SECTION("Knob: 200 px vertical drag for the full range, 2000 px with Shift, wheel 0.01, double-click default")
    {
        auto& knob = rig.editor->getKnob(KnobId::cutoff);
        const auto centre = EditorRig::centre(knob);
        REQUIRE_THAT(value(params::cutoff), WithinAbs(0.5, 1e-6));
        rig.drag(knob, centre, centre.translated(0.0f, -50.0f)); // up: clockwise
        CHECK_THAT(value(params::cutoff), WithinAbs(0.75, 1e-4));
        rig.drag(knob, centre, centre.translated(0.0f, 400.0f));
        CHECK_THAT(value(params::cutoff), WithinAbs(0.0, 1e-6));
        rig.drag(knob, centre, centre.translated(0.0f, -200.0f),
                 juce::ModifierKeys(juce::ModifierKeys::shiftModifier | juce::ModifierKeys::leftButtonModifier));
        CHECK_THAT(value(params::cutoff), WithinAbs(0.1, 1e-4));

        juce::MouseWheelDetails wheel {};
        wheel.deltaY = 0.2f;
        knob.mouseWheelMove(EditorRig::event(knob, centre, {}), wheel);
        CHECK_THAT(value(params::cutoff), WithinAbs(0.11, 1e-4));
        wheel.deltaY = -0.2f;
        knob.mouseWheelMove(EditorRig::event(knob, centre, {}), wheel);
        knob.mouseWheelMove(EditorRig::event(knob, centre, {}), wheel);
        CHECK_THAT(value(params::cutoff), WithinAbs(0.09, 1e-4));

        knob.mouseDoubleClick(EditorRig::event(knob, centre, juce::ModifierKeys::leftButtonModifier, 2));
        CHECK_THAT(value(params::cutoff), WithinAbs(0.5, 1e-6));

        auto& volume = rig.editor->getKnob(KnobId::volume);
        volume.mouseDoubleClick(EditorRig::event(volume, EditorRig::centre(volume), juce::ModifierKeys::leftButtonModifier, 2));
        CHECK_THAT(state.getParameter("volume")->convertFrom0to1(value(params::volume)), WithinAbs(0.8, 1e-6));

        // The tempo Knob works on the normalised (skewed) range.
        auto& tempo = rig.editor->getKnob(KnobId::tempo);
        rig.drag(tempo, EditorRig::centre(tempo), EditorRig::centre(tempo).translated(0.0f, -400.0f));
        CHECK_THAT(state.getParameter("tempo")->convertFrom0to1(value(params::tempo)), WithinAbs(300.0, 1e-3));
    }

    SECTION("Rotary: click a position, drag 40 px per position, one position per wheel notch")
    {
        auto& mode = rig.editor->getRotary(RotaryId::mode);
        REQUIRE(mode.position() == 1); // Pattern Play
        mode.mouseDown(EditorRig::event(mode, mode.positionPoint(0, 44.0f), juce::ModifierKeys::leftButtonModifier));
        mode.mouseUp(EditorRig::event(mode, mode.positionPoint(0, 44.0f), {}));
        CHECK(mode.position() == 0); // Pattern Write
        c.render(640);
        CHECK(c.state().effectiveMode == Mode::patternWrite);

        mode.mouseDown(EditorRig::event(mode, mode.positionPoint(3, 50.0f), juce::ModifierKeys::leftButtonModifier));
        mode.mouseUp(EditorRig::event(mode, mode.positionPoint(3, 50.0f), {}));
        CHECK(mode.position() == 3); // Track Write

        auto& track = rig.editor->getRotary(RotaryId::trackgroup);
        const auto hub = track.bodyCentre();
        rig.drag(track, hub, hub.translated(0.0f, -85.0f)); // 2 positions up
        CHECK(track.position() == 2);
        CHECK(state.getParameter("trackgroup")->convertFrom0to1(value(params::trackgroup)) == 3.0f);
        rig.drag(track, hub, hub.translated(0.0f, 500.0f));
        CHECK(track.position() == 0);

        juce::MouseWheelDetails wheel {};
        wheel.deltaY = 0.2f;
        track.mouseWheelMove(EditorRig::event(track, hub, {}), wheel);
        CHECK(track.position() == 1);
        wheel.deltaY = -0.2f;
        track.mouseWheelMove(EditorRig::event(track, hub, {}), wheel);
        track.mouseWheelMove(EditorRig::event(track, hub, {}), wheel);
        CHECK(track.position() == 0);

        // Clicking on a position legend selects it: 7 is the last position.
        rig.mouseDown(track, juce::ModifierKeys::leftButtonModifier, track.positionPoint(6, 44.0f));
        rig.mouseUp(track);
        CHECK(track.position() == 6);
    }

    SECTION("switches toggle on click")
    {
        auto& waveform = rig.editor->getSwitch(SwitchId::waveform);
        auto& sync = rig.editor->getSwitch(SwitchId::sync);
        CHECK(waveform.position() == 0);
        rig.mouseDown(waveform);
        rig.mouseUp(waveform);
        CHECK(waveform.position() == 1);
        CHECK(value(params::waveform) == 1.0f);
        rig.mouseDown(waveform);
        rig.mouseUp(waveform);
        CHECK(waveform.position() == 0);
        rig.mouseDown(sync);
        rig.mouseUp(sync);
        CHECK(value(params::sync) == 1.0f); // Host
    }

    SECTION("no pointer input while an overlay is open")
    {
        rig.editor->openAboutOverlay();
        auto& knob = rig.editor->getKnob(KnobId::cutoff);
        rig.drag(knob, EditorRig::centre(knob), EditorRig::centre(knob).translated(0.0f, -50.0f));
        CHECK_THAT(value(params::cutoff), WithinAbs(0.5, 1e-6));
        rig.mouseDown(rig.editor->getSwitch(SwitchId::waveform));
        CHECK(value(params::waveform) == 0.0f);
        rig.mouseDown(rig.editor->getAboutOverlay()); // a click anywhere closes About
        CHECK_FALSE(rig.editor->isAboutOpen());
    }

    SECTION("a parameter change from the host is redrawn by the next timer callback")
    {
        rig.repaints.clear();
        state.getParameter("decay")->setValueNotifyingHost(0.9f);
        rig.editor->timerCallback();
        REQUIRE(rig.repaints.size() == 1);
        CHECK(rig.repaints[0] == rig.editor->getKnob(KnobId::decay).getBounds());
    }
}

TEST_CASE("VBX3 Panel: accessible names, handlers, press action and value get and set", "[editor][panel]")
{
    TestController c;
    c.render(640);
    EditorRig rig(c);

    const std::vector<std::pair<Control, juce::String>> keyNames {
        { Control::noteC, "C" },     { Control::noteCs, "C#" },  { Control::noteD, "D" },        { Control::noteDs, "D#" },
        { Control::noteE, "E" },     { Control::noteF, "F" },    { Control::noteFs, "F#" },      { Control::noteG, "G" },
        { Control::noteGs, "G#" },   { Control::noteA, "A" },    { Control::noteAs, "A#" },      { Control::noteB, "B" },
        { Control::noteCHigh, "C'" }, { Control::k9, "DOWN / NOTE / STEP 9" }, { Control::k0, "UP / TIE / TRIPLET 0" },
        { Control::k100, "ACCENT / REST / A 100" }, { Control::k200, "SLIDE / B 200" }, { Control::clear, "CLEAR" },
        { Control::runStop, "RUN/STOP" }, { Control::pitchMode, "PITCH MODE" }, { Control::function, "FUNCTION" },
        { Control::timeMode, "TIME MODE" }, { Control::back, "BACK" }, { Control::tap, "TAP" },
    };
    for (const auto& [control, name] : keyNames)
    {
        auto& key = rig.editor->getKey(control);
        const auto handler = key.createAccessibilityHandler();
        REQUIRE(handler != nullptr);
        CHECK(handler->getTitle() == name);
        CHECK(handler->getActions().contains(juce::AccessibilityActionType::press));
    }

    const std::vector<std::pair<KnobId, juce::String>> knobNames {
        { KnobId::tuning, "TUNING" }, { KnobId::cutoff, "CUT OFF FREQ" }, { KnobId::resonance, "RESONANCE" },
        { KnobId::envmod, "ENV MOD" }, { KnobId::decay, "DECAY" },         { KnobId::accent, "ACCENT" },
        { KnobId::tempo, "TEMPO" },   { KnobId::volume, "VOLUME" },
    };
    for (const auto& [id, name] : knobNames)
    {
        const auto handler = rig.editor->getKnob(id).createAccessibilityHandler();
        REQUIRE(handler != nullptr);
        CHECK(handler->getTitle() == name);
        REQUIRE(handler->getValueInterface() != nullptr);
    }
    for (const auto& [id, name] : { std::pair { RotaryId::trackgroup, juce::String("TRACK / PATT. GROUP") },
                                    std::pair { RotaryId::mode, juce::String("MODE") } })
    {
        const auto handler = rig.editor->getRotary(id).createAccessibilityHandler();
        REQUIRE(handler != nullptr);
        CHECK(handler->getTitle() == name);
        REQUIRE(handler->getValueInterface() != nullptr);
    }
    for (const auto& [id, name] : { std::pair { SwitchId::waveform, juce::String("WAVEFORM") },
                                    std::pair { SwitchId::sync, juce::String("SYNC IN") } })
    {
        const auto handler = rig.editor->getSwitch(id).createAccessibilityHandler();
        REQUIRE(handler != nullptr);
        CHECK(handler->getTitle() == name);
    }

    SECTION("value get and set")
    {
        const auto tempo = rig.editor->getKnob(KnobId::tempo).createAccessibilityHandler();
        CHECK_THAT(tempo->getValueInterface()->getCurrentValue(), WithinAbs(120.0, 1e-3));
        tempo->getValueInterface()->setValue(150.0);
        CHECK_THAT(c.processor().getValueTreeState().getRawParameterValue("tempo")->load(), WithinAbs(150.0, 1e-3));
        const auto track = rig.editor->getRotary(RotaryId::trackgroup).createAccessibilityHandler();
        CHECK(track->getValueInterface()->getCurrentValue() == 1.0);
        track->getValueInterface()->setValue(5.0);
        CHECK(rig.editor->getRotary(RotaryId::trackgroup).position() == 4);
    }

    SECTION("press action: a press, then a release one processed block later")
    {
        SeqRecorder rec;
        c.setInstrumentation(&rec);
        const auto handler = rig.editor->getKey(Control::runStop).createAccessibilityHandler();
        REQUIRE(handler->getActions().invoke(juce::AccessibilityActionType::press));
        CHECK(c.processor().getPanelInput().isHeld(Control::runStop));
        rig.editor->timerCallback(); // no block processed yet: still held
        CHECK(c.processor().getPanelInput().isHeld(Control::runStop));
        const auto pressBlock = c.now();
        c.render(64);
        CHECK(heldBySequencer(c, Control::runStop));
        rig.editor->timerCallback();
        CHECK_FALSE(c.processor().getPanelInput().isHeld(Control::runStop));
        c.render(64);
        CHECK_FALSE(heldBySequencer(c, Control::runStop));
        c.render(1000);
        c.setInstrumentation(nullptr);
        CHECK(c.state().running);
        REQUIRE_FALSE(rec.ticks.empty());
        CHECK(rec.ticks[0].t == sampleOf(tickTime(c, pressBlock, 1, 0)));
    }
}

TEST_CASE("VBX3 Panel: context menu, About and Reset Memory overlays", "[editor][panel][flow]")
{
    TestController c;
    c.editMemory([](Memory& m, PanelState& p)
                 {
                     m.pattern(0, Section::A, 1) = fixtures::d4();
                     p.selectedPattern = 3;
                 });
    c.setEditorScale(150.0);
    c.render(640);
    EditorRig rig(c);

    const auto menu = PanelEditor::createContextMenu();
    juce::PopupMenu::MenuItemIterator it(menu);
    std::vector<std::pair<int, juce::String>> items;
    while (it.next())
        items.emplace_back(it.getItem().itemID, it.getItem().text);
    REQUIRE(items.size() == 2);
    CHECK(items[0] == std::pair<int, juce::String> { PanelEditor::resetMemoryItem, "Reset Memory..." });
    CHECK(items[1] == std::pair<int, juce::String> { PanelEditor::aboutItem, "About VBX-3" });

    SECTION("About shows the version and the disclaimer, inside the editor")
    {
        rig.editor->menuItemChosen(PanelEditor::aboutItem);
        CHECK(rig.editor->isAboutOpen());
        CHECK(rig.editor->getView().isParentOf(&rig.editor->getAboutOverlay()));
        CHECK(AboutOverlay::versionLine() == "VBX-3 0.1.0");
        CHECK(AboutOverlay::disclaimer()
              == "Independent emulation. Not affiliated with or endorsed by Roland Corporation.");
        const auto image = paint(*rig.editor); // paints with the overlay
        CHECK(image.isValid());
        rig.editor->getAboutOverlay().mouseDown(EditorRig::event(rig.editor->getAboutOverlay(), { 5.0f, 5.0f },
                                                                 juce::ModifierKeys::leftButtonModifier));
        CHECK_FALSE(rig.editor->isAboutOpen());
    }

    SECTION("Reset Memory: Cancel, Esc and Return change nothing")
    {
        const auto before = c.snapshot();
        rig.editor->menuItemChosen(PanelEditor::resetMemoryItem);
        REQUIRE(rig.editor->isResetOpen());
        CHECK(ResetOverlay::title() == "Reset Memory");
        CHECK(ResetOverlay::text()
              == "Erase all 64 patterns and 7 tracks of this instance and load the demo pattern? This cannot be undone.");
        rig.editor->getResetOverlay().getCancelButton().onClick();
        CHECK_FALSE(rig.editor->isResetOpen());
        for (const int key : { juce::KeyPress::escapeKey, juce::KeyPress::returnKey })
        {
            rig.editor->menuItemChosen(PanelEditor::resetMemoryItem);
            REQUIRE(rig.editor->isResetOpen());
            CHECK(rig.editor->keyPressed(juce::KeyPress(key)));
            CHECK_FALSE(rig.editor->isResetOpen());
        }
        c.render(640);
        CHECK(c.memory() == before.memory);
        CHECK(c.panel() == before.panel);
        CHECK(c.processor().getEditorScale() == 150.0);
    }

    SECTION("Reset Memory confirmed: demo content, Stopped, latches released, editor scale unchanged")
    {
        auto& pitch = rig.editor->getKey(Control::pitchMode);
        rig.mouseDown(pitch, juce::ModifierKeys(juce::ModifierKeys::shiftModifier | juce::ModifierKeys::leftButtonModifier));
        rig.mouseUp(pitch);
        rig.click(Control::runStop);
        c.render(48000);
        REQUIRE(c.state().running);
        REQUIRE(heldBySequencer(c, Control::pitchMode));

        rig.editor->menuItemChosen(PanelEditor::resetMemoryItem);
        rig.editor->getResetOverlay().getResetButton().onClick();
        CHECK_FALSE(rig.editor->isResetOpen());
        c.render(640);
        CHECK(c.memory() == makeDemoMemory());
        CHECK(c.panel() == PanelState {});
        CHECK_FALSE(c.state().running);
        CHECK_FALSE(heldBySequencer(c, Control::pitchMode));
        CHECK_FALSE(c.processor().getPanelInput().isLatched(Control::pitchMode));
        CHECK(c.processor().getEditorScale() == 150.0);
    }

    SECTION("closing the editor while the Reset overlay is open changes nothing")
    {
        const auto before = c.snapshot();
        rig.editor->menuItemChosen(PanelEditor::resetMemoryItem);
        rig.closeEditor();
        c.render(640);
        CHECK(c.memory() == before.memory);
        CHECK(c.panel() == before.panel);
    }
}

TEST_CASE("VBX3 Panel: flow F-1 through the real editor's Rotary, computer keys and Keys", "[editor][panel][flow]")
{
    TestController c;
    c.render(640);
    EditorRig rig(c);
    const auto step = [&] { c.render(960); }; // every key edge lands in its own block

    // MODE Rotary to PATTERN WRITE by a click on that position.
    auto& mode = rig.editor->getRotary(RotaryId::mode);
    mode.mouseDown(EditorRig::event(mode, mode.positionPoint(0, 44.0f), juce::ModifierKeys::leftButtonModifier));
    mode.mouseUp(EditorRig::event(mode, mode.positionPoint(0, 44.0f), {}));
    step();
    REQUIRE(c.state().effectiveMode == Mode::patternWrite);

    const auto type = [&](int code)
    {
        rig.keyDown(code);
        step();
        rig.keyUp(code);
        step();
    };
    type('O'); // K100: Section A
    type('S'); // Pattern Key 2 (D)
    rig.keyDown('S'); // hold Pattern Key 2 and press CLEAR: Pattern Clear
    step();
    type('Z');
    rig.keyUp('S');
    step();
    type('X'); // PITCH MODE
    for (const int code : { 'A', 'D', 'G' })
        type(code); // C, E, G
    rig.click(Control::function); // FUNCTION by the pointer: back to Normal
    step();
    type('V'); // TIME MODE
    for (const auto entry : fixtures::d1().time)
        type(entry == TimeEntry::note ? '9' : '0');
    CHECK(c.state().submode == Submode::normal);
    CHECK(c.pattern(0, Section::A, 2) == fixtures::d1());

    SeqRecorder rec;
    c.setInstrumentation(&rec);
    const auto runStart = c.now();
    type(juce::KeyPress::spaceKey); // RUN/STOP
    c.render(static_cast<int>(c.samples(2.1)));
    c.setInstrumentation(nullptr);
    CHECK(c.state().running);
    const auto rises = SeqRecorder::in(rec.rises, runStart, runStart + 96000);
    REQUIRE(rises.size() == 3);
    CHECK(inOnWindow(c, tickTime(c, runStart, 1, 0), rises[0]));
    CHECK(inOnWindow(c, tickTime(c, runStart, 7, 0), rises[1]));
    CHECK(inOnWindow(c, tickTime(c, runStart, 13, 0), rises[2]));
}

// ---- Panel picture (not an acceptance test) -------------------------------------------------------

TEST_CASE("Panel screenshot: paints the editor at 100 % and 200 % into PNG files", "[.screenshot]")
{
    // Writes panel-100.png and panel-200.png into $VBX3_SCREENSHOT_DIR (default: the working directory),
    // with the sequencer running so that some LEDs are lit. For looking at the Panel without a host.
    const auto dirName = juce::SystemStats::getEnvironmentVariable("VBX3_SCREENSHOT_DIR", ".");
    const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(dirName);
    dir.createDirectory();

    TestController c;
    EditorRig rig(c);
    c.press(Control::runStop, c.now());
    c.render(static_cast<int>(c.samples(0.3)));
    rig.editor->timerCallback();

    for (const double scale : { 100.0, 200.0 })
    {
        rig.editor->setSize(juce::roundToInt(baseWidth * scale / 100.0), juce::roundToInt(baseHeight * scale / 100.0));
        const auto image = paint(*rig.editor);
        const auto file = dir.getChildFile("panel-" + juce::String(juce::roundToInt(scale)) + ".png");
        file.deleteFile();
        juce::FileOutputStream out(file);
        REQUIRE(out.openedOk());
        CHECK(juce::PNGImageFormat().writeImageToStream(image, out));
    }
}
