#pragma once

// Basic vocabulary shared by the sequencer, the Voice, the engine, the processor and the Panel.
// Plain C++ only: no JUCE, so the sequencer and the Voice stay testable without a GUI.

#include <array>
#include <cstdint>

namespace vtb3
{

// ---- Panel controls (spec 2, 5.1) ----------------------------------------------------------------

/** Every Key and Button of the Panel. Note Keys come first, in semitone order 0..12. */
enum class Control : std::uint8_t
{
    noteC,
    noteCs,
    noteD,
    noteDs,
    noteE,
    noteF,
    noteFs,
    noteG,
    noteGs,
    noteA,
    noteAs,
    noteB,
    noteCHigh,
    k9,
    k0,
    k100,
    k200,
    clear,
    runStop,
    pitchMode,
    function,
    timeMode,
    back,
    tap
};

inline constexpr int numNoteKeys = 13;
inline constexpr int numControls = 24;

constexpr int index(Control control) noexcept { return static_cast<int>(control); }
constexpr Control controlFromIndex(int i) noexcept { return static_cast<Control>(i); }

constexpr bool isNoteKey(Control control) noexcept { return index(control) < numNoteKeys; }

/** Semitone value 0..12 of a Note Key (C = 0, C' = 12), or -1. */
constexpr int noteKeyValue(Control control) noexcept { return isNoteKey(control) ? index(control) : -1; }

constexpr Control noteKey(int semitone) noexcept { return static_cast<Control>(semitone); }

/** Pattern Key number 1..8 of a white Note Key (C=1, D=2, E=3, F=4, G=5, A=6, B=7, C'=8), else 0. */
constexpr int patternKeyNumber(Control control) noexcept
{
    constexpr std::array<int, numNoteKeys> numbers { 1, 0, 2, 0, 3, 4, 0, 5, 0, 6, 0, 7, 8 };
    return isNoteKey(control) ? numbers[static_cast<std::size_t>(index(control))] : 0;
}

/** The Note Key of Pattern Key 1..8. */
constexpr Control patternKey(int number) noexcept
{
    constexpr std::array<int, 8> semitones { 0, 2, 4, 5, 7, 9, 11, 12 };
    return noteKey(semitones[static_cast<std::size_t>(number - 1)]);
}

/** Processing rank of simultaneous events (R-GEN-2): FUNCTION, PITCH MODE, K9, K0, K100, K200, TAP,
    Note Keys low to high, CLEAR, TIME MODE, BACK, RUN/STOP. Lower is processed first. */
constexpr int eventOrderRank(Control control) noexcept
{
    switch (control)
    {
        case Control::function: return 0;
        case Control::pitchMode: return 1;
        case Control::k9: return 2;
        case Control::k0: return 3;
        case Control::k100: return 4;
        case Control::k200: return 5;
        case Control::tap: return 6;
        case Control::clear: return 7 + numNoteKeys;
        case Control::timeMode: return 8 + numNoteKeys;
        case Control::back: return 9 + numNoteKeys;
        case Control::runStop: return 10 + numNoteKeys;
        default: return 7 + index(control); // Note Keys
    }
}

// ---- Modes and selections (spec 2, 4.5) -----------------------------------------------------------

/** Values equal the choice index of the `mode` parameter. */
enum class Mode : std::uint8_t
{
    patternWrite,
    patternPlay,
    trackPlay,
    trackWrite
};

enum class Submode : std::uint8_t
{
    normal,
    pitch,
    time
};

/** Values equal the choice index of the `sync` parameter. */
enum class SyncSource : std::uint8_t
{
    internal,
    host
};

/** Values equal the choice index of the `waveform` parameter. */
enum class Waveform : std::uint8_t
{
    saw,
    square
};

enum class Section : std::uint8_t
{
    A,
    B
};

// ---- LEDs (spec 2, 7.10) --------------------------------------------------------------------------

/** The 21 LEDs. The first 13 are the Note Key LEDs in semitone order (LED of Pattern Key n is
    led(patternKey(n))). */
enum class Led : std::uint8_t
{
    noteC,
    noteCs,
    noteD,
    noteDs,
    noteE,
    noteF,
    noteFs,
    noteG,
    noteGs,
    noteA,
    noteAs,
    noteB,
    noteCHigh,
    k9,
    k0,
    k100,
    k200,
    pitchMode,
    normalMode,
    timeMode,
    run
};

inline constexpr int numLeds = 21;
inline constexpr int numKeyLeds = 17; // 13 Note Keys + K9, K0, K100, K200

constexpr int index(Led led) noexcept { return static_cast<int>(led); }
constexpr Led noteLed(int semitone) noexcept { return static_cast<Led>(semitone); }

/** N-8 LED Probe values. A flashing LED reports its current phase. */
enum class LedState : std::uint8_t
{
    off,
    steady,
    flashingOn,
    flashingOff
};

constexpr bool isLit(LedState state) noexcept { return state == LedState::steady || state == LedState::flashingOn; }
constexpr bool isActive(LedState state) noexcept { return state != LedState::off; }
constexpr bool isFlashing(LedState state) noexcept
{
    return state == LedState::flashingOn || state == LedState::flashingOff;
}

using LedArray = std::array<LedState, numLeds>;

} // namespace vtb3
