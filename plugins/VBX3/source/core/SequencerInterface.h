#pragma once

// Types the sequencer exchanges with the engine and with tests (N-8 state Probes).

#include "Types.h"
#include "VoiceInterface.h"

#include <cstdint>

namespace vbx3
{

/** What the host play-head reported for one processed block (R-CLK-2, R-CLK-3). */
struct TransportInfo
{
    /** false when there is no play-head, getPosition() is empty, or ppq or bpm is missing or not
        finite (R-CLK-3). Then `playing`, `ppqStart` and `bpm` are meaningless. */
    bool hasPosition = false;
    bool playing = false;
    double ppqStart = 0.0;
    double bpm = 120.0;
};

/** Values the sequencer reads at sample 0 of each block, before the Panel events of that sample. */
struct SequencerBlockInput
{
    int numSamples = 0;
    double tempo = 120.0; ///< `tempo` parameter, BPM
    SyncSource sync = SyncSource::internal;
    Mode mode = Mode::patternPlay; ///< `mode` parameter (Rotary position)
    int trackgroup = 1;            ///< `trackgroup` parameter (Rotary position) 1..7
    TransportInfo transport;
};

/** A Pattern or Chain reference used by state Probes. `first == 0` means none. */
struct SelectionRef
{
    Section section = Section::A;
    std::int8_t first = 0; ///< Pattern number 1..8, 0 = none
    std::int8_t last = 0;  ///< last Chain member, equal to `first` for a single Pattern
    std::int8_t shift = 0; ///< used by the Track Write candidate only

    constexpr bool valid() const noexcept { return first != 0; }
    friend constexpr bool operator==(const SelectionRef&, const SelectionRef&) = default;
};

/** Per-block state Probes of the sequencer (N-8). Published with every snapshot. */
struct SequencerState
{
    bool running = false;
    Mode effectiveMode = Mode::patternPlay;
    Submode submode = Submode::normal;
    std::int8_t group = 0;              ///< 0..3 = Group I..IV
    std::int8_t trackgroupPosition = 1; ///< effective Track/Group position 1..7 (R-MODE-3)

    // Panel state (4.4) as the sequencer holds it.
    Section selectedSection = Section::A;
    std::int8_t selectedPattern = 1;
    std::int8_t chainEnd = 0; ///< 0 = no Chain
    std::int8_t patternPlayShift = 0;

    SelectionRef pendingSelection;  ///< Pattern Play pending selection (R-PP-1)
    std::int8_t pendingShift = -1;  ///< -1 = none
    std::int8_t pitchPointer = 0;   ///< 0-based
    std::int8_t stepPointer = 0;    ///< 0-based
    bool tapArmed = false;
    std::int32_t recordingPass = -1; ///< pass number since the run start, -1 = none yet
    std::int16_t tapCounter = 0;

    std::int8_t playingGroup = -1; ///< Pattern now playing (Group 0..3), -1 = none
    Section playingSection = Section::A;
    std::int8_t playingNumber = 0; ///< 1..8, 0 = none
    std::int8_t stepNumber = 0;    ///< 1-based Step now playing, 0 = none

    std::int16_t currentMeasure = 1;
    std::int8_t playingTrack = 1;
    SelectionRef candidate; ///< Track Write candidate
    bool dcArmed = false;
    std::int8_t pendingTrack = 0; ///< 0 = no Track change pending
    bool pendingDs = false;
    std::int16_t measureEntryValue = -1; ///< -1 = no entry in progress

    std::uint32_t heldControls = 0;  ///< bit index(Control): held as the sequencer sees it
    std::uint64_t heldMidiNotes = 0; ///< bit (note - 13) for MIDI notes 13..76
};

/** Per-sample sequencer Probes (N-8). Filled only while an Instrumentation is installed. */
struct SequencerSampleProbes
{
    ControlFrame control;
    bool tickEvent = false;
    std::int8_t tickInStep = -1; ///< Tick index inside the Step on a Tick sample
    bool running = false;
    std::int8_t playingGroup = -1;
    Section playingSection = Section::A;
    std::int8_t playingNumber = 0;
    std::int8_t stepNumber = 0;
    std::int16_t currentMeasure = 1;
    LedArray leds {};
};

} // namespace vbx3
