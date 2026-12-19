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

/** Fine horizontal grain of brushed metal: thin lines a little lighter or darker than the plate.
    Deterministic, so every repaint of a region draws the same grain. */
void paintBrushed(juce::Graphics& g, juce::Rectangle<int> area, juce::int64 seed)
{
    juce::Random random(seed);
    const auto clip = g.getClipBounds();
    for (int y = area.getY(); y < area.getBottom(); ++y)
    {
        const float strength = random.nextFloat();
        const bool light = random.nextBool();
        if (y < clip.getY() || y >= clip.getBottom())
            continue;
        g.setColour((light ? juce::Colours::white : juce::Colours::black).withAlpha(0.03f * strength));
        g.fillRect(area.getX(), y, area.getWidth(), 1);
    }
}

/** A line pressed into the metal: dark, with a light edge below or right of it. */
void engravedLine(juce::Graphics& g, juce::Point<float> from, juce::Point<float> to)
{
    const bool vertical = from.x == to.x;
    const juce::Point<float> edge = vertical ? juce::Point<float> { 1.2f, 0.0f } : juce::Point<float> { 0.0f, 1.2f };
    g.setColour(juce::Colours::white.withAlpha(0.7f));
    g.drawLine({ from + edge, to + edge }, 1.2f);
    g.setColour(colours::legend.withAlpha(0.75f));
    g.drawLine({ from, to }, 1.2f);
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
    paintFace(g);
    paintRearLegends(g);
    paintToneAndMiddleLegends(g);
    paintTray(g);
    paintKeyRowLegends(g);
    paintLeds(g);
}

void PanelView::paintFace(juce::Graphics& g) const
{
    // Upper face: brushed silver, a little lighter at the top.
    const auto upper = juce::Rectangle<int>(0, 0, baseWidth, layout::trayTop);
    g.setGradientFill(juce::ColourGradient::vertical(colours::panel.brighter(0.06f), 0.0f,
                                                     colours::panel.darker(0.06f), static_cast<float>(layout::trayTop)));
    g.fillRect(upper);
    paintBrushed(g, upper, 303);

    // Engraved frame around the tone Knobs and the edge between the tone row and the middle row.
    engravedLine(g, { static_cast<float>(layout::toneFrameLeft), 8.0f },
                 { static_cast<float>(layout::toneFrameLeft), static_cast<float>(layout::toneRowBottom) - 10.0f });
    engravedLine(g, { static_cast<float>(layout::toneFrameRight), 8.0f },
                 { static_cast<float>(layout::toneFrameRight), static_cast<float>(layout::toneRowBottom) - 10.0f });
    engravedLine(g, { 0.0f, static_cast<float>(layout::toneRowBottom) },
                 { static_cast<float>(baseWidth), static_cast<float>(layout::toneRowBottom) });
}

void PanelView::paintRearLegends(juce::Graphics& g) const
{
    g.setColour(colours::legend);

    // Sockets on the rear: a small triangle pointing back, the legend under it (not functional, spec 12).
    const auto socket = [&g](const char* name, int centreX)
    {
        const float x = static_cast<float>(centreX);
        const float y = static_cast<float>(layout::rearLegendTop);
        juce::Path triangle;
        triangle.addTriangle(x - 4.0f, y + 6.0f, x + 4.0f, y + 6.0f, x, y);
        g.fillPath(triangle);
        textAt(g, name, centreX, layout::rearLegendTop + 8, 10.0f, 80);
    };
    socket("MIX IN", 40);
    socket("CV", 966);
    socket("GATE", 1006);
    socket("HEADPHONE", 1066);
    socket("OUTPUT", 1130);
    socket("DC 9V", 1176);

    // WAVEFORM and SYNC IN switches, left of the tone Knobs.
    const auto wave = layout::switchBounds(SwitchId::waveform);
    textAt(g, "WAVEFORM", wave.getCentreX(), wave.getY() - 18, 11.0f);
    const auto waveF = wave.toFloat();
    g.strokePath(sawSymbol({ waveF.getX() - 26.0f, waveF.getY() + 4.0f, 16.0f, 10.0f }), juce::PathStrokeType(1.4f));
    g.strokePath(squareSymbol({ waveF.getRight() + 10.0f, waveF.getY() + 4.0f, 16.0f, 10.0f }),
                 juce::PathStrokeType(1.4f));

    const auto sync = layout::switchBounds(SwitchId::sync);
    textAt(g, "SYNC IN", sync.getCentreX(), sync.getY() - 18, 11.0f);
    text(g, "INT", { sync.getX() - 40, sync.getY() + 2, 34, 14 }, 11.0f, Justification::centredRight);
    text(g, "HOST", { sync.getRight() + 6, sync.getY() + 2, 44, 14 }, 11.0f, Justification::centredLeft);
}

void PanelView::paintToneAndMiddleLegends(juce::Graphics& g) const
{
    g.setColour(colours::legend);
    static const char* const toneNames[] = { "TUNING", "CUT OFF FREQ", "RESONANCE", "ENV MOD", "DECAY", "ACCENT" };
    for (int i = 0; i < 6; ++i)
    {
        const auto c = layout::knobCentre(static_cast<KnobId>(i));
        textAt(g, toneNames[i], c.x, c.y - 54, 11.0f, 110);
        g.fillRect(c.x - 2, c.y - 37, 4, 3); // top mark
    }

    const auto tempo = layout::knobCentre(KnobId::tempo);
    textAt(g, "TEMPO", tempo.x, tempo.y - 74, 13.0f);
    text(g, "SLOW", { tempo.x - 78, tempo.y + 40, 44, 14 }, 10.0f, Justification::centredRight);
    text(g, "FAST", { tempo.x + 34, tempo.y + 40, 44, 14 }, 10.0f, Justification::centredLeft);

    const auto volume = layout::knobCentre(KnobId::volume);
    textAt(g, "VOLUME", volume.x, volume.y - 74, 13.0f);
    text(g, "MAX", { volume.x + 34, volume.y + 40, 44, 14 }, 10.0f, Justification::centredLeft);

    // TRACK / PATT. GROUP: TRACK white on black, as the Unit marks the Track groups.
    const auto track = layout::rotaryCentre(RotaryId::trackgroup);
    const juce::Rectangle<int> trackBox { track.x - 74, track.y - 86, 50, 16 };
    g.fillRect(trackBox);
    g.setColour(colours::bandText);
    text(g, "TRACK", trackBox, 11.0f);
    g.setColour(colours::legend);
    text(g, "/ PATT. GROUP", { trackBox.getRight() + 4, trackBox.getY(), 110, 16 }, 12.0f, Justification::centredLeft);
    const auto mode = layout::rotaryCentre(RotaryId::mode);
    textAt(g, "MODE", mode.x - 40, mode.y - 84, 13.0f);

    // Descriptive legend between MODE and VOLUME: a line, a rule, a line.
    const auto sub = layout::subtitleBounds();
    g.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)).withExtraKerningFactor(0.02f));
    g.drawText("Bass Synthesizer", sub.withHeight(34), Justification::centredLeft, false);
    g.fillRect(sub.getX(), sub.getY() + 38, sub.getWidth(), 2);
    g.setFont(juce::Font(juce::FontOptions(15.0f)).withExtraKerningFactor(0.04f));
    g.drawText("Pattern & Track Sequencer", sub.withTrimmedTop(44).withHeight(20), Justification::centredLeft, false);
}

void PanelView::paintTray(juce::Graphics& g) const
{
    // The keypad tray sits lower than the face: a shadow under the face's edge, then a darker brushed plate.
    const auto tray = juce::Rectangle<int>(0, layout::trayTop, baseWidth, baseHeight - layout::trayTop);
    g.setColour(colours::tray);
    g.fillRect(tray);
    paintBrushed(g, tray, 909);
    g.setGradientFill(juce::ColourGradient::vertical(juce::Colours::black.withAlpha(0.45f), static_cast<float>(layout::trayTop),
                                                     juce::Colours::transparentBlack, static_cast<float>(layout::trayTop + 6)));
    g.fillRect(tray.withHeight(6));

    // Sub-panels of the keypad, outlined.
    const auto box = [&g](int x0, int x1)
    {
        const auto r = juce::Rectangle<int>(x0, layout::trayTop + 8, x1 - x0, baseHeight - layout::trayTop - 14).toFloat();
        g.setColour(colours::whiteKey.withAlpha(0.35f));
        g.drawRoundedRectangle(r.translated(1.0f, 1.0f), 3.0f, 1.0f);
        g.setColour(colours::legend.withAlpha(0.65f));
        g.drawRoundedRectangle(r, 3.0f, 1.2f);
    };
    box(8, 134);
    box(138, 256);
    box(260, 752);
    box(756, 1036);
    box(1040, 1192);

    // Keyboard: note-name band, white and black columns (the Keys paint their own lower part), pattern band.
    const int left = layout::keyboardLeft;
    const int right = layout::keyboardLeft + 8 * layout::whiteKeyPitch - 4;
    g.setColour(colours::legend);
    g.fillRect(left - 4, layout::noteBandTop, right - left + 8, layout::patternBandBottom - layout::noteBandTop);
    for (int s = 0; s < numNoteKeys; ++s)
    {
        if (layout::isBlackKey(s))
            continue;
        const auto key = layout::controlBounds(noteKey(s));
        g.setColour(colours::whiteKey);
        g.fillRect(key.getX(), layout::noteBandBottom, key.getWidth(), key.getY() - layout::noteBandBottom);
    }
    for (int s = 0; s < numNoteKeys; ++s)
    {
        if (!layout::isBlackKey(s))
            continue;
        const auto key = layout::controlBounds(noteKey(s));
        g.setColour(colours::blackKey);
        g.fillRect(key.getX(), layout::noteBandBottom, key.getWidth(), key.getY() - layout::noteBandBottom);
    }

    // FUNCTION's BAR legend and the pattern band start under FUNCTION, as on the Unit.
    g.setColour(colours::legend);
    g.fillRect(layout::controlBounds(Control::function).getX() - 2, layout::patternBandTop,
               left - layout::controlBounds(Control::function).getX() + 2, layout::patternBandBottom - layout::patternBandTop);
}

void PanelView::paintKeyRowLegends(juce::Graphics& g) const
{
    const auto centreOf = [](Control c) { return layout::controlBounds(c).getCentreX(); };
    const int below = layout::buttonTop + 34;

    // Left block.
    g.setColour(colours::legend);
    const auto boxedLabel = [&g](const char* s, juce::Rectangle<int> r)
    {
        g.drawRect(r, 1);
        text(g, s, r, 10.0f);
    };
    boxedLabel("D.C.", { 14, 368, 34, 15 });
    boxedLabel("BAR RESET", { 52, 368, 76, 15 });
    textAt(g, "PATTERN CLEAR", 71, 392, 9.0f, 110);
    textAt(g, "CLEAR", centreOf(Control::clear), below, 10.0f, 60);
    textAt(g, "RUN", centreOf(Control::runStop), 442, 10.0f, 60);
    textAt(g, "RUN/STOP", centreOf(Control::runStop), below, 10.0f, 60);

    // Mode block: PITCH MODE white on black, as a header.
    const juce::Rectangle<int> pitchHeader { 142, 368, 108, 16 };
    g.fillRect(pitchHeader);
    g.setColour(colours::bandText);
    text(g, "PITCH MODE", pitchHeader, 10.0f);
    g.setColour(colours::legend);
    textAt(g, "NORMAL", centreOf(Control::function), 418, 9.0f, 60);
    textAt(g, "MODE", centreOf(Control::function), 430, 9.0f, 60);
    textAt(g, "FUNCTION", centreOf(Control::function), below, 9.0f, 60);
    const juce::Rectangle<int> barBox { centreOf(Control::function) - 14, below + 14, 28, 13 };
    g.fillRect(barBox);
    g.setColour(colours::bandText);
    text(g, "BAR", barBox, 8.5f);

    // Keyboard: note names on the band, Pattern numbers in orange on the lower band.
    static const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C" };
    for (int s = 0; s < numNoteKeys; ++s)
        textAt(g, noteNames[s], layout::noteKeyCentreX(s), layout::noteBandTop + 3, 11.0f, 28);
    g.setColour(colours::accentText);
    for (int n = 1; n <= 8; ++n)
        textAt(g, juce::String(n), layout::controlBounds(patternKey(n)).getCentreX(), layout::patternBandTop + 2, 12.0f, 28);
    text(g, "PATTERN", { 196, layout::patternBandTop + 2, 66, 14 }, 10.0f, Justification::centred);

    // Right block.
    g.setColour(colours::legend);
    textAt(g, "TIME MODE", centreOf(Control::timeMode), below, 9.0f, 60);

    const int k9 = centreOf(Control::k9);
    const int k0 = centreOf(Control::k0);
    const int k100 = centreOf(Control::k100);
    const int k200 = centreOf(Control::k200);
    const int bandX = layout::controlBounds(Control::k9).getX() - 4;
    const int bandW = k200 - k9 + 56;

    // Band 1: time symbols (white on black).
    g.fillRect(bandX, 372, bandW, 20);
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
    textAt(g, "TRANSPOSE", (k9 + k0) / 2, 395, 9.0f);
    g.fillRect((k9 + k0) / 2 - 50, 406, 100, 1);
    textAt(g, "DOWN", k9, 407, 9.0f, 54);
    textAt(g, "UP", k0, 407, 9.0f, 54);
    textAt(g, "ACCENT", k100, 401, 10.0f, 54);
    textAt(g, "SLIDE", k200, 401, 10.0f, 54);

    // Band 3: STEP / 9, triplet / 0, A / 100, B / 200 (white on black; A and B orange), PATT. SECTION.
    g.fillRect(bandX, 420, bandW, 20);
    g.setColour(colours::bandText);
    text(g, "STEP", { k9 - 26, 423, 34, 14 }, 9.0f, Justification::centredRight);
    text(g, "9", { k9 + 10, 423, 14, 14 }, 11.0f);
    tripletSymbol(g, static_cast<float>(k0) - 8.0f, 431.0f);
    text(g, "0", { k0 + 6, 423, 14, 14 }, 11.0f);
    text(g, "100", { k100 - 4, 423, 26, 14 }, 10.0f);
    text(g, "200", { k200 - 4, 423, 26, 14 }, 10.0f);
    g.setColour(colours::accentText);
    text(g, "A", { k100 - 20, 423, 14, 14 }, 11.0f);
    text(g, "B", { k200 - 20, 423, 14, 14 }, 11.0f);
    g.setColour(colours::legend);
    textAt(g, "PATT. SECTION", (k100 + k200) / 2, 442, 9.0f);

    textAt(g, "BACK", centreOf(Control::back), below, 9.0f, 60);
    segno(g, static_cast<float>(centreOf(Control::back)), static_cast<float>(layout::buttonTop - 14));
    textAt(g, "TAP", centreOf(Control::tap), 442, 9.0f, 60);
    const juce::Rectangle<int> dsBox { centreOf(Control::tap) - 16, 455, 32, 15 };
    g.drawRect(dsBox, 1);
    text(g, "D.S.", dsBox, 10.0f);
    const juce::Rectangle<int> writeBox { centreOf(Control::tap) - 40, 535, 80, 16 };
    g.drawRect(writeBox, 1);
    text(g, "WRITE/NEXT", writeBox, 10.0f);
}

void PanelView::paintLeds(juce::Graphics& g) const
{
    for (int i = 0; i < numLeds; ++i)
    {
        const auto state = drawnLeds[static_cast<std::size_t>(i)];
        const auto area = layout::ledBounds(static_cast<Led>(i)).toFloat();
        const auto body = isLit(state) ? colours::ledLit : colours::ledUnlit;

        // A domed lens in a dark bezel; the highlight sits off-centre, so the centre shows the LED colour.
        g.setColour(colours::legend);
        g.fillEllipse(area);
        const auto lens = area.reduced(1.2f);
        g.setGradientFill(juce::ColourGradient(body, lens.getCentreX(), lens.getCentreY(), body.darker(0.45f),
                                               lens.getCentreX(), lens.getBottom() + 1.0f, true));
        g.fillEllipse(lens);
        g.setColour(juce::Colours::white.withAlpha(isLit(state) ? 0.75f : 0.35f));
        g.fillEllipse(lens.getX() + 1.6f, lens.getY() + 1.2f, 2.6f, 2.0f);
    }
}

} // namespace vtb3::editor
