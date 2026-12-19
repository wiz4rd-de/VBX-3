#include "PanelView.h"

#include "PanelControls.h"

namespace vtb3::editor
{

namespace
{
using juce::Justification;

void text(juce::Graphics& g, const juce::String& s, juce::Rectangle<int> area, float height,
          Justification j = Justification::centred)
{
    g.setFont(legendFont(height));
    g.drawText(s, area, j, false);
}

/** Text centred horizontally on x. */
void textAt(juce::Graphics& g, const juce::String& s, int centreX, int top, float height, int width = 120)
{
    text(g, s, { centreX - width / 2, top, width, static_cast<int>(height) + 2 }, height);
}

juce::Path sawSymbol(juce::Rectangle<float> r)
{
    juce::Path p;
    p.startNewSubPath(r.getX(), r.getBottom());
    p.lineTo(r.getCentreX(), r.getY());
    p.lineTo(r.getCentreX(), r.getBottom());
    p.lineTo(r.getRight(), r.getY());
    p.lineTo(r.getRight(), r.getBottom());
    return p;
}

juce::Path squareSymbol(juce::Rectangle<float> r)
{
    juce::Path p;
    const float q = r.getWidth() / 4.0f;
    p.startNewSubPath(r.getX(), r.getBottom());
    p.lineTo(r.getX(), r.getY());
    p.lineTo(r.getX() + 2 * q, r.getY());
    p.lineTo(r.getX() + 2 * q, r.getBottom());
    p.lineTo(r.getRight(), r.getBottom());
    p.lineTo(r.getRight(), r.getY());
    return p;
}

/** A filled note head with a stem; x, y is the centre of the head. */
void note(juce::Graphics& g, float x, float y)
{
    g.fillEllipse(x - 3.5f, y - 2.5f, 7.0f, 5.0f);
    g.drawLine(x + 3.0f, y, x + 3.0f, y - 10.0f, 1.2f);
}

void restSymbol(juce::Graphics& g, float x, float y)
{
    juce::Path p;
    p.startNewSubPath(x - 2.0f, y - 7.0f);
    p.lineTo(x + 2.5f, y - 2.5f);
    p.lineTo(x - 1.5f, y + 1.0f);
    p.lineTo(x + 2.5f, y + 5.0f);
    p.quadraticTo(x - 3.0f, y + 3.0f, x - 0.5f, y + 8.0f);
    g.strokePath(p, juce::PathStrokeType(1.6f));
}

void segno(juce::Graphics& g, float x, float y)
{
    text(g, "S", juce::Rectangle<float>(x - 6.0f, y - 8.0f, 12.0f, 16.0f).toNearestInt(), 15.0f);
    g.drawLine(x - 6.0f, y + 6.0f, x + 6.0f, y - 6.0f, 1.2f);
    g.fillEllipse(x - 7.0f, y - 1.0f, 2.5f, 2.5f);
    g.fillEllipse(x + 4.5f, y - 1.0f, 2.5f, 2.5f);
}

void tripletSymbol(juce::Graphics& g, float x, float y)
{
    g.drawLine(x - 10.0f, y + 3.0f, x - 10.0f, y - 2.0f, 1.0f);
    g.drawLine(x - 10.0f, y - 2.0f, x - 5.0f, y - 2.0f, 1.0f);
    g.drawLine(x + 5.0f, y - 2.0f, x + 10.0f, y - 2.0f, 1.0f);
    g.drawLine(x + 10.0f, y - 2.0f, x + 10.0f, y + 3.0f, 1.0f);
    text(g, "3", juce::Rectangle<float>(x - 5.0f, y - 7.0f, 10.0f, 12.0f).toNearestInt(), 10.0f);
}
} // namespace

PanelView::PanelView(const LedArray& leds, std::function<void()> onMouseDown)
    : drawnLeds(leds), mouseDownCallback(std::move(onMouseDown))
{
    neverTakeFocus(*this);
    setBounds(0, 0, baseWidth, baseHeight);
}

void PanelView::mouseDown(const juce::MouseEvent&)
{
    if (mouseDownCallback)
        mouseDownCallback();
}

void PanelView::paint(juce::Graphics& g)
{
    g.fillAll(colours::panel);
    paintRearStrip(g);
    paintToneAndMiddleLegends(g);
    paintKeyRowLegends(g);
    paintLeds(g);
}

void PanelView::paintRearStrip(juce::Graphics& g) const
{
    g.setColour(colours::legend);
    g.fillRect(0, 0, baseWidth, layout::rearStripHeight);
    g.setColour(colours::bandText);

    textAt(g, "MIX IN", 70, 6, 11.0f);
    textAt(g, "WAVEFORM", 220, 4, 11.0f);
    textAt(g, "SYNC IN", 410, 4, 11.0f);
    textAt(g, "CV", 600, 6, 11.0f);
    textAt(g, "GATE", 690, 6, 11.0f);
    textAt(g, "HEADPHONE", 820, 6, 11.0f);
    textAt(g, "OUTPUT", 960, 6, 11.0f);
    textAt(g, "DC 9V", 1110, 6, 11.0f);

    const auto wave = layout::switchBounds(SwitchId::waveform).toFloat();
    g.strokePath(sawSymbol({ wave.getX() - 24.0f, wave.getY() + 4.0f, 16.0f, 10.0f }), juce::PathStrokeType(1.4f));
    g.strokePath(squareSymbol({ wave.getRight() + 8.0f, wave.getY() + 4.0f, 16.0f, 10.0f }),
                 juce::PathStrokeType(1.4f));

    const auto sync = layout::switchBounds(SwitchId::sync);
    text(g, "INT", { sync.getX() - 36, sync.getY() + 2, 32, 14 }, 11.0f, Justification::centredRight);
    text(g, "HOST", { sync.getRight() + 4, sync.getY() + 2, 40, 14 }, 11.0f, Justification::centredLeft);

    // Jack symbols for the legends that have no control (not functional, spec 12).
    for (const int x : { 70, 600, 690, 820, 960, 1110 })
        g.drawEllipse(static_cast<float>(x) - 6.0f, 24.0f, 12.0f, 12.0f, 1.4f);
}

void PanelView::paintToneAndMiddleLegends(juce::Graphics& g) const
{
    g.setColour(colours::legend);
    static const char* const toneNames[] = { "TUNING", "CUT OFF FREQ", "RESONANCE", "ENV MOD", "DECAY", "ACCENT" };
    for (int i = 0; i < 6; ++i)
    {
        const auto c = layout::knobCentre(static_cast<KnobId>(i));
        textAt(g, toneNames[i], c.x, c.y - 52, 12.0f, 140);
    }

    const auto tempo = layout::knobCentre(KnobId::tempo);
    textAt(g, "TEMPO", tempo.x, tempo.y - 74, 13.0f);
    text(g, "SLOW", { tempo.x - 76, tempo.y + 40, 44, 14 }, 10.0f, Justification::centredRight);
    text(g, "FAST", { tempo.x + 32, tempo.y + 40, 44, 14 }, 10.0f, Justification::centredLeft);

    const auto volume = layout::knobCentre(KnobId::volume);
    textAt(g, "VOLUME", volume.x, volume.y - 74, 13.0f);
    text(g, "MAX", { volume.x + 32, volume.y + 40, 44, 14 }, 10.0f, Justification::centredLeft);

    const auto track = layout::rotaryCentre(RotaryId::trackgroup);
    textAt(g, "TRACK / PATT. GROUP", track.x, track.y - 84, 12.0f, 200);
    const auto mode = layout::rotaryCentre(RotaryId::mode);
    textAt(g, "MODE", mode.x - 40, mode.y - 84, 12.0f);

    // Separator above the key row.
    g.fillRect(0, 352, baseWidth, 2);
}

void PanelView::paintKeyRowLegends(juce::Graphics& g) const
{
    g.setColour(colours::legend);
    const auto centreOf = [](Control c) { return layout::controlBounds(c).getCentreX(); };
    const int below = layout::buttonTop + 34;

    // Left block.
    textAt(g, "D.C.", centreOf(Control::clear), 410, 10.0f, 60);
    textAt(g, "BAR RESET", centreOf(Control::clear), 424, 10.0f, 60);
    textAt(g, "PATTERN", centreOf(Control::clear), 438, 9.0f, 60);
    textAt(g, "CLEAR", centreOf(Control::clear), 449, 9.0f, 60);
    textAt(g, "CLEAR", centreOf(Control::clear), below, 10.0f, 60);
    textAt(g, "RUN", centreOf(Control::runStop), 442, 10.0f, 60);
    textAt(g, "RUN/STOP", centreOf(Control::runStop), below, 10.0f, 60);

    // Mode block.
    textAt(g, "PITCH MODE", centreOf(Control::pitchMode), below, 9.0f, 60);
    textAt(g, "NORMAL", centreOf(Control::function), 430, 9.0f, 60);
    textAt(g, "MODE", centreOf(Control::function), 442, 9.0f, 60);
    textAt(g, "FUNCTION", centreOf(Control::function), below, 9.0f, 60);
    textAt(g, "BAR", centreOf(Control::function), below + 13, 8.0f, 60);

    // Keyboard: note names, DEL and INS, Pattern numbers.
    static const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C" };
    for (int s = 0; s < numNoteKeys; ++s)
        textAt(g, noteNames[s], layout::noteKeyCentreX(s), 442, 10.0f, 28);
    textAt(g, "DEL", layout::noteKeyCentreX(1), 428, 9.0f, 28);
    textAt(g, "INS", layout::noteKeyCentreX(3), 428, 9.0f, 28);
    for (int n = 1; n <= 8; ++n)
        textAt(g, juce::String(n), layout::controlBounds(patternKey(n)).getCentreX(), 558, 11.0f, 28);
    text(g, "PATTERN", { 196, 558, 64, 13 }, 10.0f, Justification::centredRight);

    // Right block.
    textAt(g, "TIME MODE", centreOf(Control::timeMode), below, 9.0f, 60);

    const int k9 = centreOf(Control::k9);
    const int k0 = centreOf(Control::k0);
    const int k100 = centreOf(Control::k100);
    const int k200 = centreOf(Control::k200);

    // Band 1: time symbols (white on black).
    g.fillRect(layout::controlBounds(Control::k9).getX() - 4, 372, k200 - k9 + 56, 20);
    g.setColour(colours::bandText);
    note(g, static_cast<float>(k9), 386.0f);
    note(g, static_cast<float>(k0) - 6.0f, 386.0f);
    note(g, static_cast<float>(k0) + 6.0f, 386.0f);
    {
        juce::Path tie;
        tie.startNewSubPath(static_cast<float>(k0) - 6.0f, 389.5f);
        tie.quadraticTo(static_cast<float>(k0), 392.0f, static_cast<float>(k0) + 6.0f, 389.5f);
        g.strokePath(tie, juce::PathStrokeType(1.0f));
    }
    restSymbol(g, static_cast<float>(k100), 382.0f);

    // Band 2: TRANSPOSE DOWN, UP, ACCENT, SLIDE.
    g.setColour(colours::legend);
    textAt(g, "TRANSPOSE", (k9 + k0) / 2, 394, 9.0f);
    textAt(g, "DOWN", k9, 406, 9.0f, 54);
    textAt(g, "UP", k0, 406, 9.0f, 54);
    textAt(g, "ACCENT", k100, 406, 9.0f, 54);
    textAt(g, "SLIDE", k200, 406, 9.0f, 54);

    // Band 3: STEP / 9, triplet / 0, A / 100, B / 200 (white on black), PATT. SECTION.
    g.fillRect(layout::controlBounds(Control::k9).getX() - 4, 420, k200 - k9 + 56, 20);
    g.setColour(colours::bandText);
    text(g, "STEP", { k9 - 26, 423, 34, 14 }, 9.0f, Justification::centredRight);
    text(g, "9", { k9 + 10, 423, 14, 14 }, 11.0f);
    tripletSymbol(g, static_cast<float>(k0) - 8.0f, 431.0f);
    text(g, "0", { k0 + 6, 423, 14, 14 }, 11.0f);
    text(g, "A", { k100 - 20, 423, 14, 14 }, 11.0f);
    text(g, "100", { k100 - 4, 423, 26, 14 }, 10.0f);
    text(g, "B", { k200 - 20, 423, 14, 14 }, 11.0f);
    text(g, "200", { k200 - 4, 423, 26, 14 }, 10.0f);
    g.setColour(colours::legend);
    textAt(g, "PATT. SECTION", (k100 + k200) / 2, 442, 9.0f);

    textAt(g, "BACK", centreOf(Control::back), below, 9.0f, 60);
    segno(g, static_cast<float>(centreOf(Control::back)), static_cast<float>(layout::buttonTop - 14));
    textAt(g, "TAP", centreOf(Control::tap), 444, 9.0f, 60);
    textAt(g, "D.S.", centreOf(Control::tap), 458, 10.0f, 60);
    textAt(g, "WRITE/NEXT", centreOf(Control::tap), 534, 10.0f, 90);
}

void PanelView::paintLeds(juce::Graphics& g) const
{
    for (int i = 0; i < numLeds; ++i)
    {
        const auto state = drawnLeds[static_cast<std::size_t>(i)];
        const auto area = layout::ledBounds(static_cast<Led>(i)).toFloat();
        g.setColour(isLit(state) ? colours::ledLit : colours::ledUnlit);
        g.fillEllipse(area);
        g.setColour(colours::legend);
        g.drawEllipse(area.reduced(0.5f), 1.0f);
    }
}

} // namespace vtb3::editor
