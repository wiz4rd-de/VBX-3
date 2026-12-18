#pragma once

// The emulated CPU: Panel rules of section 7.0 to 7.10, Clock and host sync of 7.2, edge timing
// (Service Tick, R-SEQ-11, R-SEQ-14) and LEDs. Owns the live Memory and Panel state on the audio
// thread. Plain C++ (no JUCE), so it can be tested directly. MIDI (7.11) enters through handleMidi.
//
// Call order per sample (driven by Engine, R-GEN-2):
//   [sample 0 only] beginBlock(input)       parameter changes, transport (before Panel events)
//   handlePanelEvent(e)...                    Panel events of this sample, already ordered
//   handleMidi(bytes)...                      MIDI events of this sample, in buffer order
//   processSample(probes)                     Tick action, then scheduled edges; returns the
//                                             ControlFrame of this sample and advances time
//
// Implementation files: Sequencer.cpp (time, Clock, playback, edges), SequencerPanel.cpp (Panel
// rules 7.0, 7.1, 7.4 to 7.9), SequencerLeds.cpp (7.10 and the state Probes).

#include "../core/PanelEvent.h"
#include "../core/SequencerInterface.h"
#include "../core/VoiceInterface.h"
#include "Memory.h"
#include "MemoryImage.h"

#include <array>
#include <cstdint>

namespace vtb3
{

class Sequencer
{
public:
    /** A Fresh unit: defaults of 4.1 to 4.4 plus the demo content of section 15. */
    Sequencer() noexcept;

    /** Prepare or re-prepare (E-22): time zero restarts, Stopped, CPU Gate and Slide Line off, held
        MIDI notes released, Panel controls released as cancel-releases. Memory and Panel state stay.
        `firstPrepare` is false for every call after the first. Not called on the audio thread. */
    void prepare(double sampleRate, bool firstPrepare) noexcept;

    // ---- Memory (audio thread; message thread only while the processor is not prepared) ----------

    const Memory& memory() const noexcept { return mem; }
    const PanelState& panelState() const noexcept { return panel; }

    /** Increments whenever Memory or Panel state may have changed (snapshot copies use it). */
    std::uint64_t memoryRevision() const noexcept { return revision; }

    /** Applies a Memory image at the current sample (N-14, R-STATE-2, F-9, N-13 item 3). */
    void applyImage(const MemoryImage& image) noexcept;

    // ---- Per block and per sample ------------------------------------------------------------------

    void beginBlock(const SequencerBlockInput& input) noexcept;
    void handlePanelEvent(const PanelEvent& event) noexcept;
    void handleMidi(const std::uint8_t* data, int size) noexcept;

    /** Runs the Tick action and the scheduled edges of the current sample, fills `probes` if not
        null, and advances to the next sample. */
    ControlFrame processSample(SequencerSampleProbes* probes) noexcept;

    // ---- Observation -------------------------------------------------------------------------------

    void fillState(SequencerState& state) const noexcept;
    /** LED states at the current sample time (R-LED-0..10). */
    void fillLeds(LedArray& leds) const noexcept;

    /** Samples since time zero. */
    std::int64_t sampleTime() const noexcept { return now; }
    double sampleRate() const noexcept { return fs; }

private:
    // ---- Types -------------------------------------------------------------------------------------

    /** What plays (or loops): a Pattern or a Chain of one Group and Section, the member now playing
        and the Shift in effect (R-SEQ-13). */
    struct PlayRef
    {
        std::int8_t group = 0;
        Section section = Section::A;
        std::int8_t first = 1;
        std::int8_t last = 1;
        std::int8_t member = 1;
        std::int8_t shift = 0;
    };

    enum class EdgeKind : std::uint8_t
    {
        latch,         ///< DAC code, Accent bit and Slide Line (R-SEQ-11: the Slide Line switches with the Latch)
        latchKeepSlide, ///< re-Latch of R-PW-7: DAC code and Accent only
        gateOn,
        gateOff
    };

    /** Which sound scheduled an edge or owns CPU Gate. */
    enum class Owner : std::uint8_t
    {
        none,
        playback, ///< Pattern playback (R-SEQ-4..8)
        panel,    ///< Panel sound (R-PW-6, R-PW-7, R-PP-5)
        tap,      ///< tap Note (R-TAPW-3)
        click,    ///< metronome click (R-TAPW-2)
        midi      ///< MIDI note (7.11)
    };

    struct Edge
    {
        std::int64_t at = 0;
        EdgeKind kind = EdgeKind::latch;
        Owner owner = Owner::none;
        std::uint8_t code = initialDacCode;
        bool accent = false;
        bool slide = false;
    };

    enum class FunctionKind : std::uint8_t
    {
        none,         ///< FUNCTION only held (display, modifier priority)
        stepCount,    ///< R-PW-3, R-PW-4
        measureEntry  ///< R-TR-2, R-TR-3, R-TW-7, R-TW-8
    };

    /** The gesture of one FUNCTION hold (R-KEY-2). */
    struct FunctionGesture
    {
        bool active = false; ///< false once cancelled or released
        FunctionKind kind = FunctionKind::none;
        int counter = 0;     ///< K9 presses (R-PW-3)
        bool k9Pressed = false;
        bool k0Pressed = false;
        bool entryMade = false; ///< R-TR-2 entry press since the last apply
        int hundreds = 0;
        int low = 0;
    };

    struct PendingSelection
    {
        bool valid = false;
        Section section = Section::A;
        std::int8_t first = 1;
        std::int8_t last = 1;
        std::uint32_t order = 0; ///< gesture order (R-PP-1: the latest gesture wins)
    };

    struct Candidate
    {
        bool valid = false;
        Section section = Section::A;
        std::int8_t first = 1;
        std::int8_t last = 1;
        std::int8_t shift = 0;
    };

    // ---- Memory access -----------------------------------------------------------------------------

    /** Mutable access to Memory/Panel state; marks the snapshot copy as stale. */
    Memory& editMemory() noexcept
    {
        ++revision;
        return mem;
    }
    PanelState& editPanel() noexcept
    {
        ++revision;
        return panel;
    }

    // ---- Time and edges (Sequencer.cpp) ------------------------------------------------------------

    /** Sample of an edge `offsetMs` after the first Service Tick at or after `causeTime` (samples,
        may be fractional) (R-SEQ-11, R-SEQ-12). */
    std::int64_t edgeSample(double causeTime, double offsetMs) const noexcept;
    void schedule(std::int64_t at, EdgeKind kind, Owner owner, int code = initialDacCode, bool accent = false,
                  bool slide = false) noexcept;
    void discardEdges() noexcept { numEdges = 0; }
    void applyEdges() noexcept;
    /** CPU Gate off on this sample and every scheduled edge discarded (R-SEQ-14 a). */
    void gateOffNow() noexcept;

    /** Starts a Panel sound, tap Note (R-SEQ-12, R-SEQ-14 b): CPU Gate off now if on, earlier edges
        discarded, Latch and CPU Gate on 1.0 ms after the first Service Tick at or after now. */
    void startSound(Owner owner, int startingControl, int code, bool accent) noexcept;
    /** CPU Gate off 2.35 ms after the first Service Tick at or after now (R-SEQ-12). */
    void scheduleSoundOff(Owner owner) noexcept;
    /** Ends the Panel sound (if its starting control is still recorded) per R-SEQ-12. */
    void endPanelSound() noexcept;

    // ---- Clock and run state (Sequencer.cpp) -------------------------------------------------------

    void startRun(bool hostClock) noexcept;
    void stopNow() noexcept;
    void setupHostBlock(const TransportInfo& transport, int numSamples, bool firstBlockOfRun) noexcept;
    /** Tick on this sample? Returns the Tick time in samples or a negative value. */
    double tickTimeThisSample() noexcept;
    double tickIntervalSamples() const noexcept;

    // ---- Playback (Sequencer.cpp) ------------------------------------------------------------------

    void onTick(double tickTime) noexcept;
    void passEnd() noexcept;
    /** The next Pattern to play after the current pass; with `commit` the pending items it uses take
        effect (R-PP-1, R-PP-4, R-TW-2, R-TW-4, R-TP-1, R-TP-3, R-TP-4). */
    PlayRef nextPattern(bool commit) noexcept;
    void stepStart(double tickTime) noexcept;
    void gateOffTick(double tickTime) noexcept;
    bool nextStepIsNote() noexcept;
    const Pattern& playingPattern() const noexcept
    {
        return mem.pattern(playing.group, playing.section, playing.member);
    }
    PlayRef initialPlayRef() noexcept;

    // ---- Tap writing (Sequencer.cpp) ---------------------------------------------------------------

    void tapStepStart(double tickTime) noexcept;
    void tapClickOff(double tickTime) noexcept;
    void tapWritePress() noexcept;
    void tapWriteRelease(bool cancel) noexcept;
    void sustainKeyReleased(int patternKeyNumber) noexcept;
    void armTapWriting() noexcept;
    bool tapNoteSounding() const noexcept { return soundOn && soundOwner == Owner::tap; }

    // ---- MIDI (7.11, Sequencer.cpp) ----------------------------------------------------------------

    void midiNoteOn(int note, int velocity) noexcept;
    void midiNoteOff(int note) noexcept;
    /** R-MIDI-6: all held MIDI notes released, CPU Gate off on this sample if one was sounding. */
    void midiAllNotesOff() noexcept;
    /** Forgets the held MIDI notes without any edge; the caller handles CPU Gate (R-RUN-3, R-MIDI-5,
        R-STATE-2, E-22). */
    void forgetMidiNotes() noexcept
    {
        midiHeld = 0;
        midiSounding = -1;
    }
    /** Latches the DAC code and Accent bit of held MIDI note `index` (n - 13) on this sample. */
    void latchMidiNote(int index, bool slideLine) noexcept;

    // ---- Panel rules (SequencerPanel.cpp) ----------------------------------------------------------

    void onPress(Control control) noexcept;
    void onRelease(Control control, bool cancel) noexcept;
    void onRunStop() noexcept;
    void pressPatternWrite(Control control) noexcept;
    void pressPatternPlay(Control control) noexcept;
    void pressTrackWrite(Control control) noexcept;
    void pressTrackPlay(Control control) noexcept;
    void pressFunction() noexcept;
    void releaseFunction() noexcept;
    bool measureEntryPress(Control control) noexcept;
    bool applyMeasureEntry() noexcept;
    void deleteMeasure() noexcept;
    void insertMeasure() noexcept;
    void trackWriteTap() noexcept;

    void setEffectiveMode(Mode mode) noexcept;
    void setEffectivePosition(int position) noexcept;
    void setSubmode(Submode s) noexcept;
    void cancelGestures() noexcept;
    /** R-STATE-2, F-9, E-22: Stopped, cancel-releases, CPU Gate off, pending items cleared. */
    void resetForLoad() noexcept;

    bool isHeld(Control control) const noexcept { return (held & bit(control)) != 0; }
    static constexpr std::uint32_t bit(Control control) noexcept { return std::uint32_t { 1 } << index(control); }
    /** Bit n-1 set for each held Pattern Key n. */
    std::uint32_t heldPatternKeys() const noexcept;
    /** R-KEY-3 on the held Pattern Keys. */
    void patternKeySet(int& first, int& last) const noexcept;

    int playingTrackNow() const noexcept { return running && effectiveMode == Mode::trackPlay ? playingTrack : effectivePosition; }
    const Measure& currentStoredMeasure() const noexcept
    {
        return mem.measure(playingTrackNow(), panel.currentMeasure);
    }
    Pattern& selectedPatternForEdit() noexcept
    {
        return editMemory().pattern(groupOfPosition(effectivePosition), panel.selectedSection, panel.selectedPattern);
    }
    const Pattern& selectedPattern() const noexcept
    {
        return mem.pattern(groupOfPosition(effectivePosition), panel.selectedSection, panel.selectedPattern);
    }

    // ---- LEDs (SequencerLeds.cpp) ------------------------------------------------------------------

    bool flashPhaseOn() const noexcept;     ///< R-LED-4
    bool clockFlashOn() const noexcept;     ///< R-LED-7: 250 ms on / off from time zero
    void showNumber(LedArray& leds, int value) const noexcept;
    void showNormalDisplay(LedArray& leds) const noexcept; ///< R-LED-3, R-LED-8
    int shiftShown() const noexcept;                       ///< R-LED-10

    // ---- State -------------------------------------------------------------------------------------

    Memory mem;
    PanelState panel;
    std::uint64_t revision = 1;

    double fs = 48000.0;
    double serviceTickSamples = 86.4; ///< 1.8 ms
    std::int64_t now = 0;
    std::int64_t blockStart = 0;
    SequencerBlockInput block;
    bool haveBlock = false;
    SyncSource lastSync = SyncSource::internal;
    int lastTrackgroupParameter = 1;

    Mode effectiveMode = Mode::patternPlay;
    int effectivePosition = 1;
    Submode submode = Submode::normal;
    bool running = false;

    std::uint32_t held = 0;
    std::array<std::uint32_t, numControls> pressOrder {};
    std::uint32_t pressCounter = 0;

    // Clock (R-CLK-1..4)
    bool hostClock = false;        ///< the current run is driven by the host position
    bool firstTickPending = false; ///< Running, no Tick yet
    std::int64_t ticksInRun = 0;
    double nextTickTime = 0.0;     ///< Internal: time of the next Tick (samples)
    double lastTickTime = 0.0;     ///< time of the last Tick (samples)
    // Host grid of the current block (R-CLK-2)
    bool prevBlockPlaying = false;  ///< survives prepare
    bool havePrevEnd = false;
    double prevEnd = 0.0;           ///< e: end position of the previous processed block (quarter notes)
    double hostP0 = 0.0;
    double hostDp = 0.0;
    bool hostTicksAllowed = false;
    bool driftTickAtZero = false;
    std::int64_t driftTickM = 0;
    bool suppressOld = false;
    std::int64_t lastTickM = INT64_MIN;
    double hostBpm = 120.0;

    // Playback
    PlayRef playing;
    bool hasPlaying = false;
    int step = 0;        ///< 0-based Step index
    int tickInStep = 0;
    int pitchCounter = 0;
    std::int32_t passCount = 0;
    double stepStartTime = 0.0;
    bool noteActive = false; ///< a Note is sounding (from its Note Step through its Ties)
    bool noteSlide = false;  ///< its Pitch Entry has the Slide flag
    bool slideHold = false;  ///< gate held into the next Step by R-SEQ-7

    // Edges and outputs
    static constexpr int maxEdges = 32;
    std::array<Edge, maxEdges> edges {};
    int numEdges = 0;
    ControlFrame out;
    bool tickThisSample = false;

    // Sounds (R-SEQ-12, R-SEQ-14)
    bool soundOn = false;         ///< Panel sound or tap Note on, until its CPU Gate off took effect
    Owner soundOwner = Owner::none;
    int soundControl = -1;        ///< control whose release ends the current Panel sound
    bool soundEnding = false;     ///< its CPU Gate off is scheduled
    bool clickActive = false;     ///< R-TAPW-2: from the click's Tick 0 until its CPU Gate off
    bool clickOffScheduled = false;
    int clickStep = -1;

    // Gestures (R-KEY-2)
    FunctionGesture fn;
    bool tapGesture = false; ///< R-PW-7 TAP hold in Pitch Submode
    int tapSlot = 0;
    int pendingReturnControl = -1; ///< R-PW-11
    int pitchHoldShift = -1;       ///< R-LED-10: Shift set during this PITCH MODE hold

    // Pattern Write (7.4)
    int pitchPointer = 0;
    int stepPointer = 0;
    int pitchDisplay = -1; ///< slot shown by R-LED-5, -1 = all off
    int timeDisplay = -1;  ///< Step shown by R-LED-6, -1 = all off

    // Pattern Play (7.6)
    PendingSelection pendingSelection;
    int pendingShift = -1;
    std::uint32_t gestureOrder = 0;
    std::uint32_t lastShiftOrder = 0;
    int lastShiftValue = 0;

    // Tap writing (7.5)
    bool tapArmed = false;
    int tapCounter = 0;
    std::int32_t recordingPass = -1;
    std::uint32_t tappedSteps = 0;
    bool tapHeld = false;          ///< TAP held since the last tap
    std::uint32_t sustainKeys = 0; ///< Pattern Keys held since before TAP was released

    // Tracks (7.7 to 7.9)
    int playingTrack = 1;
    Candidate candidate;
    bool candidateEffective = false;
    bool candidateShiftPending = false;
    bool dcArmed = false;
    bool measureReloadPending = false;
    bool pendingDs = false;

    // MIDI (7.11)
    static constexpr int lowestMidiNote = 13;
    static constexpr int highestMidiNote = 76;
    static constexpr int numMidiNotes = highestMidiNote - lowestMidiNote + 1;
    std::uint64_t midiHeld = 0;                     ///< bit (n - 13) per held MIDI note
    std::array<std::uint32_t, numMidiNotes> midiPressOrder {};
    std::array<std::uint8_t, numMidiNotes> midiVelocity {};
    std::uint32_t midiPressCounter = 0;
    int midiSounding = -1;                          ///< index (n - 13) of the note whose code is Latched
    bool emittedGate = false;                       ///< CPU Gate of the last processed sample
    std::int64_t gateFellAt = INT64_MIN / 2;        ///< first sample of the last CPU Gate off (R-MIDI-1)

    // LEDs
    std::int64_t flashReference = 0; ///< sample the sequencer last became Stopped (R-LED-4)
};

} // namespace vtb3
