#pragma once

// Geometry and colours of the Panel (spec 5.1, 11). All positions are in base coordinates of the
// 1200 x 584 px face (4 px/mm at 100 % scale); the editor scales the whole face with one transform.

#include "../core/Types.h"

#include <juce_graphics/juce_graphics.h>

#include <array>
#include <cstdint>

namespace vtb3::editor
{

inline constexpr int baseWidth = 1200;
inline constexpr int baseHeight = 584;
inline constexpr double minScale = 50.0;  ///< percent
inline constexpr double maxScale = 200.0; ///< percent

/** The eight Knobs, in the order of their parameters. */
enum class KnobId : std::uint8_t
{
    tuning,
    cutoff,
    resonance,
    envmod,
    decay,
    accent,
    tempo,
    volume
};
inline constexpr int numKnobs = 8;

enum class RotaryId : std::uint8_t
{
    trackgroup,
    mode
};
inline constexpr int numRotaries = 2;

enum class SwitchId : std::uint8_t
{
    waveform,
    sync
};
inline constexpr int numSwitches = 2;

/** Spec 11 colours. */
namespace colours
{
inline const juce::Colour panel { 0xffc9c9c5 };
inline const juce::Colour legend { 0xff111111 };
inline const juce::Colour knob { 0xff3a3a3a };
inline const juce::Colour whiteKey { 0xffe4e4e0 };
inline const juce::Colour blackKey { 0xff3a3a3a };
inline const juce::Colour ledLit { 0xffe0241b };
inline const juce::Colour ledUnlit { 0xff5a1512 };
inline const juce::Colour latchRing { 0xffe0241b };
inline const juce::Colour bandText { 0xffffffff };
} // namespace colours

/** A held Key or Button is drawn 10 % darker (spec 11). */
inline juce::Colour heldColour(juce::Colour c) { return c.withMultipliedBrightness(0.9f); }

/** Bold sans-serif legend font (spec 11). */
inline juce::Font legendFont(float height) { return juce::Font(juce::FontOptions(height, juce::Font::bold)); }

namespace layout
{
// ---- Key row ------------------------------------------------------------------------------------
inline constexpr int keyboardLeft = 266;
inline constexpr int whiteKeyPitch = 60;
inline constexpr int whiteKeyTop = 470;
inline constexpr int ledTop = 456;
inline constexpr int ledSize = 10;
inline constexpr int buttonTop = 486;
inline constexpr int kKeyTop = 482;

/** Index 0..7 of a white key in the keyboard, or -1 for a black key. */
inline int whiteIndex(int semitone)
{
    constexpr std::array<int, numNoteKeys> indices { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6, 7 };
    return indices[static_cast<std::size_t>(semitone)];
}

inline bool isBlackKey(int semitone) { return whiteIndex(semitone) < 0; }

/** Horizontal centre of a Note Key. */
inline int noteKeyCentreX(int semitone)
{
    if (!isBlackKey(semitone))
        return keyboardLeft + whiteIndex(semitone) * whiteKeyPitch + 28;
    // A black key sits on the boundary between the white keys below and above it.
    return keyboardLeft + (whiteIndex(semitone - 1) + 1) * whiteKeyPitch - 2;
}

/** Body of a Key or Button. */
inline juce::Rectangle<int> controlBounds(Control control)
{
    if (isNoteKey(control))
    {
        const int s = noteKeyValue(control);
        if (isBlackKey(s))
            return { noteKeyCentreX(s) - 20, whiteKeyTop, 40, 56 };
        return { keyboardLeft + whiteIndex(s) * whiteKeyPitch, whiteKeyTop, 56, 84 };
    }
    switch (control)
    {
        case Control::clear: return { 16, buttonTop, 48, 32 };
        case Control::runStop: return { 78, buttonTop, 48, 32 };
        case Control::pitchMode: return { 140, buttonTop, 48, 32 };
        case Control::function: return { 198, buttonTop, 48, 32 };
        case Control::timeMode: return { 758, buttonTop, 48, 32 };
        case Control::k9: return { 818, kKeyTop, 48, 40 };
        case Control::k0: return { 872, kKeyTop, 48, 40 };
        case Control::k100: return { 926, kKeyTop, 48, 40 };
        case Control::k200: return { 980, kKeyTop, 48, 40 };
        case Control::back: return { 1042, buttonTop, 48, 32 };
        case Control::tap: return { 1104, 474, 80, 56 };
        default: return {};
    }
}

/** One of the 21 LEDs (10 px diameter). */
inline juce::Rectangle<int> ledBounds(Led led)
{
    const int i = index(led);
    int centreX = 0;
    if (i < numNoteKeys)
        centreX = noteKeyCentreX(i);
    else
    {
        switch (led)
        {
            case Led::k9: centreX = controlBounds(Control::k9).getCentreX(); break;
            case Led::k0: centreX = controlBounds(Control::k0).getCentreX(); break;
            case Led::k100: centreX = controlBounds(Control::k100).getCentreX(); break;
            case Led::k200: centreX = controlBounds(Control::k200).getCentreX(); break;
            case Led::pitchMode: centreX = controlBounds(Control::pitchMode).getCentreX(); break;
            case Led::normalMode: centreX = controlBounds(Control::function).getCentreX(); break;
            case Led::timeMode: centreX = controlBounds(Control::timeMode).getCentreX(); break;
            case Led::run: centreX = controlBounds(Control::runStop).getCentreX(); break;
            default: break;
        }
    }
    return { centreX - ledSize / 2, ledTop, ledSize, ledSize };
}

// ---- Knobs ----------------------------------------------------------------------------------------
inline int knobDiameter(KnobId id) { return (id == KnobId::tempo || id == KnobId::volume) ? 80 : 48; }

inline juce::Point<int> knobCentre(KnobId id)
{
    switch (id)
    {
        case KnobId::tempo: return { 130, 262 };
        case KnobId::volume: return { 1070, 262 };
        default: return { 130 + static_cast<int>(id) * 188, 112 };
    }
}

/** Component bounds of a Knob: the body plus its tick marks. */
inline juce::Rectangle<int> knobBounds(KnobId id)
{
    const int size = knobDiameter(id) + 20;
    return juce::Rectangle<int>(size, size).withCentre(knobCentre(id));
}

// ---- Rotaries -------------------------------------------------------------------------------------
inline constexpr int rotaryDiameter = 64;

inline juce::Point<int> rotaryCentre(RotaryId id) { return id == RotaryId::trackgroup ? juce::Point<int> { 380, 262 } : juce::Point<int> { 650, 262 }; }

inline int rotaryPositions(RotaryId id) { return id == RotaryId::trackgroup ? 7 : 4; }

/** Angle of position p (0-based), radians clockwise from 12 o'clock. Higher positions are clockwise. */
inline float rotaryAngle(RotaryId id, int position)
{
    constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
    if (id == RotaryId::trackgroup)
        return (-135.0f + 45.0f * static_cast<float>(position)) * degree; // 1..7 over 270 degrees
    // MODE: positions on the left, bottom to top: PATTERN WRITE, PATTERN PLAY, TRACK PLAY, TRACK WRITE.
    return (-150.0f + 40.0f * static_cast<float>(position)) * degree;
}

/** Component bounds of a Rotary, relative to the face: the body plus the position legends. */
inline juce::Rectangle<int> rotaryBounds(RotaryId id)
{
    const auto c = rotaryCentre(id);
    if (id == RotaryId::trackgroup)
        return { c.x - 76, c.y - 66, 152, 132 };
    return { c.x - 172, c.y - 60, 214, 120 };
}

// ---- Switches and name ----------------------------------------------------------------------------
inline juce::Rectangle<int> switchBounds(SwitchId id)
{
    return id == SwitchId::waveform ? juce::Rectangle<int> { 196, 21, 48, 18 } : juce::Rectangle<int> { 386, 21, 48, 18 };
}

inline juce::Rectangle<int> nameBounds() { return { 752, 226, 196, 72 }; }

/** Rear-legend strip. */
inline constexpr int rearStripHeight = 46;
} // namespace layout

} // namespace vtb3::editor
