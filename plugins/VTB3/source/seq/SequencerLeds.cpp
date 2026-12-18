#include "Sequencer.h"

#include <cmath>

// 7.10 LEDs and the per-block state Probes of N-8.

namespace vtb3
{

namespace
{
Led digitLed(int digit) noexcept
{
    if (digit == 9)
        return Led::k9;
    if (digit == 0)
        return Led::k0;
    return noteLed(noteKeyValue(patternKey(digit)));
}

Led patternLed(int number) noexcept { return noteLed(noteKeyValue(patternKey(number))); }

Led sectionLed(Section section) noexcept { return section == Section::A ? Led::k100 : Led::k200; }

void set(LedArray& leds, Led led, LedState state) noexcept { leds[static_cast<std::size_t>(index(led))] = state; }

LedState flashing(bool on) noexcept { return on ? LedState::flashingOn : LedState::flashingOff; }
} // namespace

bool Sequencer::flashPhaseOn() const noexcept
{
    // R-LED-4
    if (running)
    {
        if (ticksInRun == 0)
            return true;
        return ((ticksInRun - 1) / 12) % 2 == 0;
    }
    const auto elapsed = static_cast<double>(now - flashReference);
    return static_cast<std::int64_t>(std::floor(elapsed * 4.0 / fs + 1e-9)) % 2 == 0;
}

bool Sequencer::clockFlashOn() const noexcept
{
    return static_cast<std::int64_t>(std::floor(static_cast<double>(now) * 4.0 / fs + 1e-9)) % 2 == 0;
}

void Sequencer::showNumber(LedArray& leds, int value) const noexcept
{
    // R-LED-7
    const int hundreds = value / 100;
    const int tens = (value / 10) % 10;
    const int units = value % 10;
    const bool flashOn = clockFlashOn();
    if (hundreds == 1)
        set(leds, Led::k100, LedState::steady);
    else if (hundreds == 2)
        set(leds, Led::k200, LedState::steady);

    if (tens != 0 && tens == units)
    {
        // 500 ms steady, 500 ms flashing, from time zero, starting steady.
        const bool steadyHalf =
            static_cast<std::int64_t>(std::floor(static_cast<double>(now) * 2.0 / fs + 1e-9)) % 2 == 0;
        set(leds, digitLed(units), steadyHalf ? LedState::steady : flashing(flashOn));
        return;
    }
    if (tens != 0)
        set(leds, digitLed(tens), LedState::steady);
    set(leds, digitLed(units), flashing(flashOn));
}

void Sequencer::showNormalDisplay(LedArray& leds) const noexcept
{
    // R-LED-3 (Pattern modes) and R-LED-8 (Track modes).
    const bool patternMode = effectiveMode == Mode::patternWrite || effectiveMode == Mode::patternPlay;
    const LedState flash = flashing(flashPhaseOn());
    Section section = Section::A;
    int flashingNumber = 1;
    int chainFirst = 0;
    int chainLast = -1;

    if (running && hasPlaying)
    {
        section = playing.section;
        flashingNumber = playing.member;
        if (effectiveMode != Mode::patternWrite)
        {
            chainFirst = playing.first;
            chainLast = playing.last;
        }
    }
    else if (patternMode)
    {
        section = panel.selectedSection;
        flashingNumber = panel.selectedPattern;
        if (effectiveMode == Mode::patternPlay && panel.chainEnd > panel.selectedPattern)
        {
            chainFirst = panel.selectedPattern;
            chainLast = panel.chainEnd;
        }
    }
    else
    {
        const Measure& m = currentStoredMeasure();
        section = m.section;
        flashingNumber = m.number;
    }

    set(leds, sectionLed(section), LedState::steady);
    for (int n = chainFirst; n <= chainLast; ++n)
        set(leds, patternLed(n), LedState::steady);

    if (running && effectiveMode == Mode::patternPlay && pendingSelection.valid)
        for (int n = pendingSelection.first; n <= pendingSelection.last; ++n)
            set(leds, patternLed(n), LedState::steady);
    if (running && effectiveMode == Mode::trackWrite && candidate.valid && !candidateEffective)
        for (int n = candidate.first; n <= candidate.last; ++n)
            set(leds, patternLed(n), LedState::steady);

    set(leds, patternLed(flashingNumber), flash);
}

int Sequencer::shiftShown() const noexcept
{
    // R-LED-10
    if (pitchHoldShift >= 0)
        return pitchHoldShift;
    switch (effectiveMode)
    {
        case Mode::patternPlay:
            if (pendingShift >= 0)
                return pendingShift;
            return running && hasPlaying ? playing.shift : panel.patternPlayShift;
        case Mode::trackWrite:
            return candidate.valid ? candidate.shift : currentStoredMeasure().shift;
        case Mode::trackPlay:
            return running && hasPlaying ? playing.shift : currentStoredMeasure().shift;
        case Mode::patternWrite: break;
    }
    return 0;
}

void Sequencer::fillLeds(LedArray& leds) const noexcept
{
    leds.fill(LedState::off);

    // R-LED-1, R-LED-2
    const bool trackMode = effectiveMode == Mode::trackWrite || effectiveMode == Mode::trackPlay;
    const bool functionHeld = isHeld(Control::function);
    const bool pitchModeHeld = isHeld(Control::pitchMode);
    if (running)
        set(leds, Led::run, LedState::steady);
    if (submode == Submode::normal)
        set(leds, Led::normalMode, LedState::steady);
    if (submode == Submode::pitch || (pitchModeHeld && effectiveMode != Mode::patternWrite))
        set(leds, Led::pitchMode, LedState::steady);
    if (submode == Submode::time)
        set(leds, Led::timeMode, LedState::steady);

    // R-LED-0: the first matching line decides the Display.
    const bool clearHeld = isHeld(Control::clear);
    const bool backHeld = isHeld(Control::back);
    if (trackMode && !running && functionHeld && (clearHeld || backHeld))
    {
        bool showDc = clearHeld;
        if (clearHeld && backHeld)
            showDc = pressOrder[static_cast<std::size_t>(index(Control::clear))]
                     > pressOrder[static_cast<std::size_t>(index(Control::back))];
        const auto& markers = mem.track(playingTrackNow());
        showNumber(leds, showDc ? markers.dcMeasure : markers.segnoMeasure); // R-TR-6
        return;
    }
    if (trackMode && functionHeld)
    {
        const bool entry = fn.active && fn.kind == FunctionKind::measureEntry && fn.entryMade;
        showNumber(leds, entry ? fn.hundreds * 100 + fn.low : panel.currentMeasure); // R-TR-4
        return;
    }
    if (effectiveMode != Mode::patternWrite && pitchModeHeld)
    {
        set(leds, noteLed(shiftShown()), LedState::steady); // R-LED-10
        return;
    }
    if (effectiveMode == Mode::patternWrite && submode == Submode::pitch)
    {
        // R-LED-5
        if (pitchDisplay >= 0)
        {
            const PitchEntry& e = selectedPattern().pitch[static_cast<std::size_t>(pitchDisplay)];
            set(leds, noteLed(e.key), LedState::steady);
            if (e.down)
                set(leds, Led::k9, LedState::steady);
            if (e.up)
                set(leds, Led::k0, LedState::steady);
            if (e.accent)
                set(leds, Led::k100, LedState::steady);
            if (e.slide)
                set(leds, Led::k200, LedState::steady);
        }
        return;
    }
    if (effectiveMode == Mode::patternWrite && submode == Submode::time)
    {
        // R-LED-6
        if (timeDisplay >= 0)
        {
            const TimeEntry e = selectedPattern().time[static_cast<std::size_t>(timeDisplay)];
            set(leds, e == TimeEntry::note ? Led::k9 : e == TimeEntry::tie ? Led::k0 : Led::k100, LedState::steady);
        }
        return;
    }

    showNormalDisplay(leds);
    if (effectiveMode == Mode::patternWrite && !running && functionHeld && fn.active)
    {
        // R-LED-9
        if (fn.k9Pressed)
            set(leds, Led::k9, LedState::steady);
        if (fn.k0Pressed)
            set(leds, Led::k0, LedState::steady);
    }
}

void Sequencer::fillState(SequencerState& state) const noexcept
{
    state = SequencerState {};
    state.running = running;
    state.effectiveMode = effectiveMode;
    state.submode = submode;
    state.trackgroupPosition = static_cast<std::int8_t>(effectivePosition);
    state.group = static_cast<std::int8_t>(groupOfPosition(effectivePosition));
    state.selectedSection = panel.selectedSection;
    state.selectedPattern = static_cast<std::int8_t>(panel.selectedPattern);
    state.chainEnd = static_cast<std::int8_t>(panel.chainEnd);
    state.patternPlayShift = static_cast<std::int8_t>(panel.patternPlayShift);

    if (pendingSelection.valid)
    {
        state.pendingSelection.section = pendingSelection.section;
        state.pendingSelection.first = pendingSelection.first;
        state.pendingSelection.last = pendingSelection.last;
    }
    state.pendingShift = static_cast<std::int8_t>(pendingShift);
    state.pitchPointer = static_cast<std::int8_t>(pitchPointer);
    state.stepPointer = static_cast<std::int8_t>(stepPointer);
    state.tapArmed = tapArmed;
    state.recordingPass = tapArmed ? recordingPass : -1;
    state.tapCounter = static_cast<std::int16_t>(tapCounter);

    if (running && hasPlaying)
    {
        state.playingGroup = playing.group;
        state.playingSection = playing.section;
        state.playingNumber = playing.member;
        state.stepNumber = static_cast<std::int8_t>(firstTickPending ? 0 : step + 1);
    }

    state.currentMeasure = static_cast<std::int16_t>(panel.currentMeasure);
    state.playingTrack = static_cast<std::int8_t>(playingTrackNow());
    if (candidate.valid)
    {
        state.candidate.section = candidate.section;
        state.candidate.first = candidate.first;
        state.candidate.last = candidate.last;
        state.candidate.shift = candidate.shift;
    }
    state.dcArmed = dcArmed;
    if (running && effectiveMode == Mode::trackPlay && block.trackgroup != playingTrack)
        state.pendingTrack = static_cast<std::int8_t>(block.trackgroup);
    state.pendingDs = pendingDs;
    if (fn.active && fn.kind == FunctionKind::measureEntry && fn.entryMade)
        state.measureEntryValue = static_cast<std::int16_t>(fn.hundreds * 100 + fn.low);

    state.heldControls = held;
    state.heldMidiNotes = midiHeld;
}

} // namespace vtb3
