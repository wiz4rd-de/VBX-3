#include "PanelControls.h"

#include <cmath>

namespace vbx3::editor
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

/** The colour with `delta` added to each channel: symmetric shades, so a gradient between c+d and c-d
    shows c in its middle. */
juce::Colour shade(juce::Colour c, int delta)
{
    const auto channel = [delta](juce::uint8 v) { return static_cast<juce::uint8>(juce::jlimit(0, 255, v + delta)); };
    return juce::Colour::fromRGB(channel(c.getRed()), channel(c.getGreen()), channel(c.getBlue()));
}

/** A rectangular push-button cap: dark edge, silver face lit from above, darker lower lip. */
void paintCap(juce::Graphics& g, juce::Rectangle<float> cap, bool held)
{
    const auto base = held ? heldColour(colours::keyCap) : colours::keyCap;
    g.setColour(juce::Colours::black.withAlpha(0.3f));
    g.fillRoundedRectangle(cap.translated(0.0f, 1.0f), 2.5f);
    g.setColour(colours::keyCapEdge);
    g.fillRoundedRectangle(cap, 2.5f);
    const auto face = cap.reduced(1.2f);
    g.setGradientFill(juce::ColourGradient::vertical(shade(base, 24), face.getY(), shade(base, -24), face.getBottom()));
    g.fillRoundedRectangle(face, 1.8f);
    g.setColour(juce::Colours::white.withAlpha(held ? 0.35f : 0.7f));
    g.fillRect(face.getX() + 1.5f, face.getY() + 0.6f, face.getWidth() - 3.0f, 1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.16f));
    g.fillRect(face.withTop(face.getBottom() - 3.0f).reduced(1.0f, 0.0f));
}

/** A silver Knob: knurled skirt, domed cap, dark pointer line. Angle in radians clockwise from 12 o'clock. */
void paintSilverKnob(juce::Graphics& g, juce::Point<float> centre, float radius, float angle)
{
    const auto body = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre);
    g.setColour(juce::Colours::black.withAlpha(0.28f));
    g.fillEllipse(body.translated(0.0f, 2.5f).expanded(1.0f));

    // Skirt with ribs.
    g.setGradientFill(juce::ColourGradient::vertical(colours::knobLight, body.getY(), colours::knobDark, body.getBottom()));
    g.fillEllipse(body);
    const int ribs = radius > 30.0f ? 56 : 36;
    for (int i = 0; i < ribs; ++i)
    {
        const float a = 2.0f * pi * static_cast<float>(i) / static_cast<float>(ribs);
        g.setColour(i % 2 == 0 ? juce::Colours::white.withAlpha(0.45f) : juce::Colours::black.withAlpha(0.3f));
        g.drawLine({ centre.getPointOnCircumference(radius * 0.8f, a), centre.getPointOnCircumference(radius - 0.5f, a) }, 1.0f);
    }
    g.setColour(colours::knobDark.darker(0.4f));
    g.drawEllipse(body.reduced(0.5f), 1.0f);

    // Domed cap, lit from the upper left.
    const float capRadius = radius * 0.74f;
    const auto cap = juce::Rectangle<float>(2.0f * capRadius, 2.0f * capRadius).withCentre(centre);
    g.setColour(juce::Colours::black.withAlpha(0.25f));
    g.fillEllipse(cap.translated(0.0f, 1.2f));
    g.setGradientFill(juce::ColourGradient(colours::knobLight, centre.x - capRadius * 0.4f, centre.y - capRadius * 0.5f,
                                           colours::knobMid.darker(0.12f), centre.x + capRadius * 0.6f,
                                           centre.y + capRadius * 0.9f, true));
    g.fillEllipse(cap);
    if (radius > 30.0f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.12f));
        g.drawEllipse(cap.reduced(capRadius * 0.3f), 1.0f);
    }
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.drawEllipse(cap, 0.8f);

    // Pointer: a dark line from near the centre over the rim.
    g.setColour(colours::knob);
    g.drawLine({ centre.getPointOnCircumference(radius * 0.18f, angle), centre.getPointOnCircumference(radius * 0.97f, angle) },
               radius > 30.0f ? 3.2f : 2.4f);
}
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
    const auto area = getLocalBounds().toFloat();
    const bool note = isNoteKey(control);
    const bool black = note && layout::isBlackKey(noteKeyValue(control));

    // A Note Key is the lower part of its white or black column; the cap sits on it.
    if (note)
    {
        g.setColour(black ? colours::blackKey : colours::whiteKey);
        g.fillRect(area);
    }
    const auto cap = layout::capBounds(control);
    paintCap(g, cap, host.isDrawnHeld(control));

    if (control == Control::noteCs || control == Control::noteDs)
    {
        g.setColour(colours::bandText);
        g.setFont(legendFont(9.0f));
        g.drawText(control == Control::noteCs ? "DEL" : "INS", area.withTop(cap.getBottom() + 2.0f).withHeight(12.0f),
                   juce::Justification::centred);
    }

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

    // 11 tick marks over 300 degrees; the end ticks a little longer.
    g.setColour(colours::legend);
    for (int i = 0; i <= 10; ++i)
    {
        const float angle = (-150.0f + 30.0f * static_cast<float>(i)) * pi / 180.0f;
        const bool end = i == 0 || i == 10;
        const auto inner = centre.getPointOnCircumference(radius + 3.0f, angle);
        const auto outer = centre.getPointOnCircumference(radius + (end ? 9.0f : 7.0f), angle);
        g.drawLine({ inner, outer }, end ? 1.8f : 1.3f);
    }

    paintSilverKnob(g, centre, radius, (-150.0f + 300.0f * parameter.getValue()) * pi / 180.0f);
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

    // Selector: a dark recess, a silver disc and a bar-shaped grip that points at the position.
    const auto body = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre);
    g.setColour(colours::knob);
    g.fillEllipse(body);
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.drawEllipse(body.expanded(0.8f), 1.0f);
    const auto disc = body.reduced(5.0f);
    g.setGradientFill(juce::ColourGradient(colours::knobLight, disc.getX(), disc.getY(), colours::knobDark, disc.getRight(),
                                           disc.getBottom(), false));
    g.fillEllipse(disc);

    const float angle = layout::rotaryAngle(id, position());
    const auto rotation = juce::AffineTransform::rotation(angle, centre.x, centre.y);
    const float barWidth = radius * 0.62f;
    const auto bar = juce::Rectangle<float>(barWidth, 2.0f * radius - 8.0f).withCentre(centre);
    juce::Path grip;
    grip.addRoundedRectangle(bar, barWidth * 0.3f);
    grip.applyTransform(rotation);
    g.setColour(juce::Colours::black.withAlpha(0.4f));
    g.fillPath(grip, juce::AffineTransform::translation(1.5f, 2.5f));
    juce::ColourGradient sheen(colours::knobMid, bar.getX(), centre.y, colours::knobMid, bar.getRight(), centre.y, false);
    sheen.addColour(0.45, colours::knobLight);
    sheen.addColour(0.55, colours::knobLight);
    sheen.point1 = sheen.point1.transformedBy(rotation);
    sheen.point2 = sheen.point2.transformedBy(rotation);
    g.setGradientFill(sheen);
    g.fillPath(grip);
    g.setColour(colours::knobDark);
    g.strokePath(grip, juce::PathStrokeType(1.0f));

    g.setColour(colours::knob);
    g.drawLine({ centre.getPointOnCircumference(radius * 0.45f, angle), centre.getPointOnCircumference(radius * 0.86f, angle) },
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
    // A slot in the face with a ribbed silver slider.
    const auto area = getLocalBounds().toFloat();
    g.setColour(colours::knob);
    g.fillRoundedRectangle(area, 3.0f);
    g.setColour(juce::Colours::white.withAlpha(0.6f));
    g.drawRoundedRectangle(area.reduced(0.5f), 3.0f, 1.0f);
    auto thumb = area.reduced(2.0f).withWidth(area.getWidth() * 0.5f - 2.0f);
    if (position() != 0)
        thumb.setX(area.getCentreX());
    g.setGradientFill(juce::ColourGradient::vertical(colours::knobLight, thumb.getY(), colours::knobMid.darker(0.1f),
                                                     thumb.getBottom()));
    g.fillRoundedRectangle(thumb, 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    for (int i = -2; i <= 2; ++i)
    {
        const float x = thumb.getCentreX() + 3.5f * static_cast<float>(i);
        g.drawLine(x, thumb.getY() + 3.0f, x, thumb.getBottom() - 3.0f, 1.0f);
    }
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
    setTitle("VBX-3");
    setBounds(layout::nameBounds());
}

void NameLabel::paint(juce::Graphics& g)
{
    g.setColour(colours::legend);
    g.setFont(juce::Font(juce::FontOptions(68.0f, juce::Font::bold)).withExtraKerningFactor(0.08f));
    g.drawText("VBX-3", getLocalBounds(), juce::Justification::centred);
}

void NameLabel::mouseDown(const juce::MouseEvent& e)
{
    host.takeFocus();
    if (host.isInputBlocked())
        return;
    if (e.mods.isPopupMenu())
        host.showContextMenu();
}

} // namespace vbx3::editor
