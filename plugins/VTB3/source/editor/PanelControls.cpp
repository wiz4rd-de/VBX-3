#include "PanelControls.h"

#include <cmath>

namespace vtb3::editor
{

namespace
{
constexpr float pi = juce::MathConstants<float>::pi;

/** Value get and set of a Knob or Rotary for accessibility clients (spec 5.2). */
class ParameterValue final : public juce::AccessibilityRangedNumericValueInterface
{
public:
    explicit ParameterValue(juce::RangedAudioParameter& p) : parameter(p) {}

    bool isReadOnly() const override { return false; }
    double getCurrentValue() const override { return parameter.convertFrom0to1(parameter.getValue()); }
    void setValue(double newValue) override
    {
        const auto normalised = parameter.convertTo0to1(static_cast<float>(newValue));
        parameter.beginChangeGesture();
        parameter.setValueNotifyingHost(normalised);
        parameter.endChangeGesture();
    }
    AccessibleValueRange getRange() const override
    {
        const auto& range = parameter.getNormalisableRange();
        const double step = range.interval > 0.0f ? static_cast<double>(range.interval)
                                                  : static_cast<double>(range.end - range.start) / 100.0;
        return { { static_cast<double>(range.start), static_cast<double>(range.end) }, step };
    }

private:
    juce::RangedAudioParameter& parameter;
};

void setWithGesture(juce::RangedAudioParameter& parameter, float normalised)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, normalised));
    parameter.endChangeGesture();
}

/** One wheel event is one notch; up turns clockwise (spec 5.2). */
int wheelDirection(const juce::MouseWheelDetails& wheel)
{
    float delta = wheel.deltaY;
    if (wheel.isReversed)
        delta = -delta;
    return delta > 0.0f ? 1 : (delta < 0.0f ? -1 : 0);
}

bool isPrimaryButton(const juce::MouseEvent& e) { return e.mods.isLeftButtonDown() && !e.mods.isPopupMenu(); }
} // namespace

void neverTakeFocus(juce::Component& component)
{
    component.setWantsKeyboardFocus(false);
    component.setMouseClickGrabsKeyboardFocus(false);
}

juce::String accessibleName(Control control)
{
    static const char* const notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C'" };
    if (isNoteKey(control))
        return notes[noteKeyValue(control)];
    switch (control)
    {
        case Control::k9: return "DOWN / NOTE / STEP 9";
        case Control::k0: return "UP / TIE / TRIPLET 0";
        case Control::k100: return "ACCENT / REST / A 100";
        case Control::k200: return "SLIDE / B 200";
        case Control::clear: return "CLEAR";
        case Control::runStop: return "RUN/STOP";
        case Control::pitchMode: return "PITCH MODE";
        case Control::function: return "FUNCTION";
        case Control::timeMode: return "TIME MODE";
        case Control::back: return "BACK";
        case Control::tap: return "TAP";
        default: return {};
    }
}

// ---- KeyButton ------------------------------------------------------------------------------------

KeyButton::KeyButton(PanelHost& hostToUse, Control c) : host(hostToUse), control(c)
{
    neverTakeFocus(*this);
    setTitle(accessibleName(control));
    setBounds(layout::controlBounds(control));
}

void KeyButton::paint(juce::Graphics& g)
{
    const bool black = isNoteKey(control) && layout::isBlackKey(noteKeyValue(control));
    auto body = black ? colours::blackKey : colours::whiteKey;
    if (host.isDrawnHeld(control))
        body = heldColour(body);

    const auto area = getLocalBounds().toFloat();
    g.setColour(body);
    g.fillRoundedRectangle(area, 3.0f);
    g.setColour(colours::legend);
    g.drawRoundedRectangle(area.reduced(0.5f), 3.0f, 1.0f);

    if (host.isDrawnLatched(control))
    {
        g.setColour(colours::latchRing);
        g.drawRoundedRectangle(area.reduced(1.0f), 3.0f, 2.0f);
    }
}

void KeyButton::mouseDown(const juce::MouseEvent& e)
{
    host.takeFocus();
    if (host.isInputBlocked())
        return;

    auto& input = host.panelInput();
    const bool latchGesture = e.mods.isShiftDown() || e.mods.isPopupMenu();
    const bool wasLatched = input.isLatched(control);
    if (!wasLatched && !latchGesture && !isPrimaryButton(e))
        return; // other buttons do nothing

    input.pointerDown(control, latchGesture);
    // A click that removes a latch or sets one is not a pointer hold (spec 5.2).
    pointerHolding = !wasLatched && !latchGesture;
    host.inputChanged();
}

void KeyButton::mouseUp(const juce::MouseEvent&)
{
    if (!pointerHolding)
        return;
    pointerHolding = false;
    host.panelInput().pointerUp(control);
    host.inputChanged();
}

std::unique_ptr<juce::AccessibilityHandler> KeyButton::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler>(
        *this, juce::AccessibilityRole::button,
        juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press,
                                               [this] { host.accessibilityPress(control); }));
}

// ---- KnobControl ----------------------------------------------------------------------------------

KnobControl::KnobControl(PanelHost& hostToUse, KnobId knobId, juce::RangedAudioParameter& p, juce::String name)
    : host(hostToUse), id(knobId), parameter(p)
{
    neverTakeFocus(*this);
    setTitle(name);
    setBounds(layout::knobBounds(id));
}

void KnobControl::paint(juce::Graphics& g)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    const float radius = static_cast<float>(layout::knobDiameter(id)) * 0.5f;

    // 11 tick marks over 300 degrees.
    g.setColour(colours::legend);
    for (int i = 0; i <= 10; ++i)
    {
        const float angle = (-150.0f + 30.0f * static_cast<float>(i)) * pi / 180.0f;
        const auto inner = centre.getPointOnCircumference(radius + 3.0f, angle);
        const auto outer = centre.getPointOnCircumference(radius + 8.0f, angle);
        g.drawLine({ inner, outer }, 1.5f);
    }

    const auto body = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre);
    g.setColour(colours::knob);
    g.fillEllipse(body);
    g.setColour(colours::legend);
    g.drawEllipse(body.reduced(0.5f), 1.0f);

    const float angle = (-150.0f + 300.0f * parameter.getValue()) * pi / 180.0f;
    g.setColour(juce::Colours::white);
    g.drawLine({ centre.getPointOnCircumference(radius * 0.3f, angle), centre.getPointOnCircumference(radius * 0.9f, angle) },
               radius > 30.0f ? 3.5f : 2.5f);
}

void KnobControl::setNormalised(float value)
{
    parameter.setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, value));
    host.inputChanged();
}

void KnobControl::mouseDown(const juce::MouseEvent& e)
{
    host.takeFocus();
    if (host.isInputBlocked() || !e.mods.isLeftButtonDown())
        return;
    if (!dragging)
        parameter.beginChangeGesture();
    dragging = true;
    fine = e.mods.isShiftDown();
    anchorY = e.position.y;
    anchorValue = parameter.getValue();
}

void KnobControl::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging)
        return;
    const bool nowFine = e.mods.isShiftDown();
    if (nowFine != fine)
    {
        // Changing Shift during a drag re-anchors, so the value does not jump.
        fine = nowFine;
        anchorY = e.position.y;
        anchorValue = parameter.getValue();
        return;
    }
    const float travel = fine ? fineDragPixels : dragPixels;
    setNormalised(anchorValue + (anchorY - e.position.y) / travel); // up turns clockwise
}

void KnobControl::mouseUp(const juce::MouseEvent&)
{
    if (!dragging)
        return;
    dragging = false;
    parameter.endChangeGesture();
}

void KnobControl::mouseDoubleClick(const juce::MouseEvent&)
{
    if (host.isInputBlocked())
        return;
    if (dragging)
        setNormalised(parameter.getDefaultValue());
    else
    {
        setWithGesture(parameter, parameter.getDefaultValue());
        host.inputChanged();
    }
    anchorValue = parameter.getValue();
}

void KnobControl::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (host.isInputBlocked())
        return;
    const int direction = wheelDirection(wheel);
    if (direction == 0)
        return;
    setWithGesture(parameter, parameter.getValue() + wheelStep * static_cast<float>(direction));
    host.inputChanged();
}

std::unique_ptr<juce::AccessibilityHandler> KnobControl::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler>(*this, juce::AccessibilityRole::slider,
                                                        juce::AccessibilityActions {},
                                                        juce::AccessibilityHandler::Interfaces {
                                                            std::make_unique<ParameterValue>(parameter) });
}

// ---- RotaryControl --------------------------------------------------------------------------------

RotaryControl::RotaryControl(PanelHost& hostToUse, RotaryId rotaryId, juce::RangedAudioParameter& p, juce::String name)
    : host(hostToUse), id(rotaryId), parameter(p), positions(layout::rotaryPositions(rotaryId))
{
    neverTakeFocus(*this);
    setTitle(name);
    setBounds(layout::rotaryBounds(id));
}

int RotaryControl::position() const noexcept
{
    const auto& range = parameter.getNormalisableRange();
    const float plain = parameter.convertFrom0to1(parameter.getValue());
    return juce::jlimit(0, positions - 1, juce::roundToInt(plain - range.start));
}

void RotaryControl::setPosition(int newPosition)
{
    newPosition = juce::jlimit(0, positions - 1, newPosition);
    const auto& range = parameter.getNormalisableRange();
    const float normalised = parameter.convertTo0to1(range.start + static_cast<float>(newPosition));
    if (dragging)
        parameter.setValueNotifyingHost(normalised);
    else
        setWithGesture(parameter, normalised);
    host.inputChanged();
}

juce::Point<float> RotaryControl::bodyCentre() const
{
    return (layout::rotaryCentre(id) - getPosition()).toFloat();
}

juce::Point<float> RotaryControl::positionPoint(int p, float radius) const
{
    return bodyCentre().getPointOnCircumference(radius, layout::rotaryAngle(id, p));
}

void RotaryControl::paint(juce::Graphics& g)
{
    const auto centre = bodyCentre();
    const float radius = layout::rotaryDiameter * 0.5f;

    g.setColour(colours::legend);
    if (id == RotaryId::trackgroup)
    {
        g.setFont(legendFont(12.0f));
        for (int p = 0; p < positions; ++p)
        {
            const auto at = positionPoint(p, radius + 12.0f);
            g.drawText(juce::String(p + 1), juce::Rectangle<float>(16.0f, 14.0f).withCentre(at),
                       juce::Justification::centred);
        }
        // Group marks I (1, 2), II (3, 4), III (5, 6), IV (7).
        static const char* const groups[] = { "I", "II", "III", "IV" };
        g.setFont(legendFont(10.0f));
        for (int group = 0; group < 4; ++group)
        {
            const int first = group * 2;
            const int last = std::min(first + 1, positions - 1);
            const float a0 = layout::rotaryAngle(id, first) - 0.12f;
            const float a1 = layout::rotaryAngle(id, last) + 0.12f;
            juce::Path arc;
            arc.addCentredArc(centre.x, centre.y, radius + 22.0f, radius + 22.0f, 0.0f, a0, a1, true);
            g.strokePath(arc, juce::PathStrokeType(1.5f));
            const auto at = centre.getPointOnCircumference(radius + 30.0f, (a0 + a1) * 0.5f);
            g.drawText(groups[group], juce::Rectangle<float>(22.0f, 12.0f).withCentre(at), juce::Justification::centred);
        }
    }
    else
    {
        static const char* const names[] = { "PATTERN WRITE", "PATTERN PLAY", "TRACK PLAY", "TRACK WRITE" };
        g.setFont(legendFont(10.0f));
        for (int p = 0; p < positions; ++p)
        {
            const auto mark = positionPoint(p, radius + 4.0f);
            const auto tip = positionPoint(p, radius + 10.0f);
            g.drawLine({ mark, tip }, 1.5f);
            g.drawText(names[p], juce::Rectangle<float>(tip.x - 112.0f, tip.y - 6.0f, 108.0f, 12.0f),
                       juce::Justification::centredRight);
        }
    }

    const auto body = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre);
    g.setColour(colours::knob);
    g.fillEllipse(body);
    g.setColour(colours::legend);
    g.drawEllipse(body.reduced(0.5f), 1.0f);

    const float angle = layout::rotaryAngle(id, position());
    g.setColour(juce::Colours::white);
    g.drawLine({ centre.getPointOnCircumference(radius * 0.25f, angle), centre.getPointOnCircumference(radius * 0.92f, angle) },
               3.0f);
}

void RotaryControl::mouseDown(const juce::MouseEvent& e)
{
    host.takeFocus();
    if (host.isInputBlocked() || !e.mods.isLeftButtonDown())
        return;

    if (!dragging)
        parameter.beginChangeGesture();
    dragging = true;

    // Click a position: the position whose direction is nearest to the click (outside the hub).
    const auto offset = e.position - bodyCentre();
    if (offset.getDistanceFromOrigin() > 8.0f)
    {
        const float clickAngle = std::atan2(offset.x, -offset.y);
        int best = position();
        float bestDistance = 1e9f;
        for (int p = 0; p < positions; ++p)
        {
            float d = std::abs(clickAngle - layout::rotaryAngle(id, p));
            d = std::min(d, 2.0f * pi - d);
            if (d < bestDistance)
            {
                bestDistance = d;
                best = p;
            }
        }
        if (best != position())
            setPosition(best);
    }
    anchorY = e.position.y;
    anchorPosition = position();
}

void RotaryControl::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging)
        return;
    const int steps = static_cast<int>(std::trunc((anchorY - e.position.y) / pixelsPerPosition));
    const int target = juce::jlimit(0, positions - 1, anchorPosition + steps);
    if (target != position())
        setPosition(target);
}

void RotaryControl::mouseUp(const juce::MouseEvent&)
{
    if (!dragging)
        return;
    dragging = false;
    parameter.endChangeGesture();
}

void RotaryControl::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (host.isInputBlocked())
        return;
    const int direction = wheelDirection(wheel);
    if (direction != 0)
        setPosition(position() + direction);
}

std::unique_ptr<juce::AccessibilityHandler> RotaryControl::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler>(*this, juce::AccessibilityRole::slider,
                                                        juce::AccessibilityActions {},
                                                        juce::AccessibilityHandler::Interfaces {
                                                            std::make_unique<ParameterValue>(parameter) });
}

// ---- SwitchControl --------------------------------------------------------------------------------

SwitchControl::SwitchControl(PanelHost& hostToUse, SwitchId id, juce::RangedAudioParameter& p, juce::String name)
    : host(hostToUse), parameter(p)
{
    neverTakeFocus(*this);
    setTitle(name);
    setBounds(layout::switchBounds(id));
}

int SwitchControl::position() const noexcept { return parameter.getValue() >= 0.5f ? 1 : 0; }

void SwitchControl::toggle()
{
    setWithGesture(parameter, position() == 0 ? 1.0f : 0.0f);
    host.inputChanged();
}

void SwitchControl::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour(colours::knob);
    g.fillRoundedRectangle(area, 3.0f);
    g.setColour(colours::whiteKey);
    g.drawRoundedRectangle(area.reduced(0.5f), 3.0f, 1.0f);
    const auto thumb = area.reduced(2.0f).withWidth(area.getWidth() * 0.5f - 2.0f);
    g.fillRoundedRectangle(position() == 0 ? thumb : thumb.withX(area.getCentreX()), 2.0f);
}

void SwitchControl::mouseDown(const juce::MouseEvent& e)
{
    host.takeFocus();
    if (host.isInputBlocked() || !e.mods.isLeftButtonDown())
        return;
    toggle();
}

std::unique_ptr<juce::AccessibilityHandler> SwitchControl::createAccessibilityHandler()
{
    juce::AccessibilityActions actions;
    actions.addAction(juce::AccessibilityActionType::toggle, [this] { toggle(); });
    actions.addAction(juce::AccessibilityActionType::press, [this] { toggle(); });
    return std::make_unique<juce::AccessibilityHandler>(*this, juce::AccessibilityRole::toggleButton, std::move(actions));
}

// ---- NameLabel ------------------------------------------------------------------------------------

NameLabel::NameLabel(PanelHost& hostToUse) : host(hostToUse)
{
    neverTakeFocus(*this);
    setTitle("VTB3");
    setBounds(layout::nameBounds());
}

void NameLabel::paint(juce::Graphics& g)
{
    g.setColour(colours::legend);
    g.setFont(legendFont(60.0f));
    g.drawText("VTB3", getLocalBounds(), juce::Justification::centred);
}

void NameLabel::mouseDown(const juce::MouseEvent& e)
{
    host.takeFocus();
    if (host.isInputBlocked())
        return;
    if (e.mods.isPopupMenu())
        host.showContextMenu();
}

} // namespace vtb3::editor
