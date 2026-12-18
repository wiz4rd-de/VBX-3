#include "Sequencer.h"

#include <algorithm>
#include <bit>

// Panel rules: 7.0 (events, Holds, gestures), 7.1 (Mode, selection, run), 7.4 (Pattern Write),
// 7.5 entry points (tap writing), 7.6 (Pattern Play), 7.7 to 7.9 (Tracks). Every press or release
// arrives here already in R-GEN-2 order; a press that no rule covers is ignored (7 conventions).

namespace vtb3
{

namespace
{
bool isSideKey(Control c) noexcept
{
    return c == Control::k9 || c == Control::k0 || c == Control::k100 || c == Control::k200;
}

/** Note Keys and K9, K0, K100, K200: the keys R-KEY-1 restricts while a Modifier is held. */
bool isKeyLike(Control c) noexcept { return isNoteKey(c) || isSideKey(c); }

Section sectionOfKey(Control c) noexcept { return c == Control::k200 ? Section::B : Section::A; }
} // namespace

// ==== Events ============================================================================================

void Sequencer::handlePanelEvent(const PanelEvent& event) noexcept
{
    const auto control = event.control;
    if (event.type == PanelEventType::press)
    {
        held |= bit(control);
        pressOrder[static_cast<std::size_t>(index(control))] = ++pressCounter;
        onPress(control);
    }
    else
    {
        if (!isHeld(control))
            return;
        held &= ~bit(control);
        onRelease(control, event.type == PanelEventType::cancelRelease);
    }
}

std::uint32_t Sequencer::heldPatternKeys() const noexcept
{
    std::uint32_t keys = 0;
    for (int n = 1; n <= 8; ++n)
        if (isHeld(patternKey(n)))
            keys |= 1u << (n - 1);
    return keys;
}

void Sequencer::patternKeySet(int& first, int& last) const noexcept
{
    // R-KEY-3: S is every Pattern Key held now, including the new one.
    const std::uint32_t keys = heldPatternKeys();
    const int low = std::countr_zero(keys) + 1;
    const int high = 32 - std::countl_zero(keys);
    first = low;
    last = blockOf(low) == blockOf(high) ? high : low;
}

void Sequencer::onPress(Control control) noexcept
{
    if (control == Control::runStop)
    {
        onRunStop();
        return;
    }
    if (control == Control::function)
    {
        pressFunction();
        return;
    }
    if (control == Control::pitchMode)
        pitchHoldShift = -1;

    switch (effectiveMode)
    {
        case Mode::patternWrite: pressPatternWrite(control); break;
        case Mode::patternPlay: pressPatternPlay(control); break;
        case Mode::trackWrite: pressTrackWrite(control); break;
        case Mode::trackPlay: pressTrackPlay(control); break;
    }
}

void Sequencer::onRelease(Control control, bool cancel) noexcept
{
    if (control == Control::function)
    {
        if (!cancel)
            releaseFunction();
        fn = FunctionGesture {};
    }
    else if (control == Control::pitchMode)
    {
        pitchHoldShift = -1;
    }

    if (effectiveMode == Mode::patternWrite)
    {
        if (running)
        {
            if (control == Control::tap)
                tapWriteRelease(cancel);
            else if (const int n = patternKeyNumber(control); n > 0)
                sustainKeyReleased(n);
        }
        else
        {
            if (control == Control::tap && tapGesture)
            {
                // R-PW-7: releasing TAP ends the sound and moves the pointer on.
                tapGesture = false;
                if (!cancel)
                    pitchPointer = (tapSlot + 1) % pitchSlotsPerPattern;
            }
            if (pendingReturnControl == index(control))
            {
                // R-PW-11: back to Normal on the release of the key that reached Step Count.
                pendingReturnControl = -1;
                if (!cancel)
                    setSubmode(Submode::normal);
            }
        }
    }

    // A release of the control that started a Panel sound ends it (R-SEQ-12), also a cancel-release.
    if (soundControl == index(control))
        endPanelSound();
}

void Sequencer::onRunStop() noexcept
{
    // R-RUN-1: ignored with Sync Host and a transport position.
    if (block.sync == SyncSource::host && block.transport.hasPosition)
        return;
    if (running)
        stopNow();
    else
        startRun(false);
}

// ==== Mode, Submode, gestures (R-MODE, R-KEY-2) ========================================================

void Sequencer::setEffectiveMode(Mode mode) noexcept
{
    if (mode == effectiveMode)
        return;
    effectiveMode = mode;

    // R-MODE-2
    setSubmode(Submode::normal);
    endPanelSound();
    cancelGestures();
    candidate = Candidate {};
    candidateEffective = false;
    candidateShiftPending = false;
    dcArmed = false;
    tapArmed = false;
    pitchHoldShift = -1;
    pitchDisplay = -1;
    timeDisplay = -1;
}

void Sequencer::setEffectivePosition(int position) noexcept
{
    if (position == effectivePosition)
        return;
    effectivePosition = position;
    playingTrack = position;
    if (panel.currentMeasure > runOnLimit(position))
        editPanel().currentMeasure = 1; // R-TR-8
}

void Sequencer::setSubmode(Submode s) noexcept
{
    if (s == submode)
        return;
    submode = s;
    cancelGestures();
    pitchDisplay = -1;
    timeDisplay = -1;
}

void Sequencer::cancelGestures() noexcept
{
    fn.active = false;
    tapGesture = false;
    pendingReturnControl = -1;
}

// ==== FUNCTION (R-PW-3, R-PW-4, R-PW-9, R-TR-2..4) =====================================================

void Sequencer::pressFunction() noexcept
{
    FunctionKind kind = FunctionKind::none;
    switch (effectiveMode)
    {
        case Mode::patternWrite:
            if (!running)
            {
                if (submode != Submode::normal)
                    setSubmode(Submode::normal); // R-PW-9; this hold starts no counter (R-PW-3)
                else
                    kind = FunctionKind::stepCount;
            }
            break;
        case Mode::trackWrite:
        case Mode::trackPlay:
            if (!running)
                kind = FunctionKind::measureEntry;
            break;
        case Mode::patternPlay: break; // R-PP-6
    }
    fn = FunctionGesture {};
    fn.active = true;
    fn.kind = kind;
}

void Sequencer::releaseFunction() noexcept
{
    if (!fn.active)
        return;
    if (fn.kind == FunctionKind::stepCount && fn.counter >= 1)
    {
        // R-PW-3
        auto& p = selectedPatternForEdit();
        p.stepCount = static_cast<std::uint8_t>(std::min(fn.counter, Pattern::maxStepCount(p.stepMode)));
        p.time.fill(TimeEntry::rest);
    }
    else if (fn.kind == FunctionKind::measureEntry && fn.entryMade)
    {
        applyMeasureEntry(); // R-TR-3
    }
}

bool Sequencer::measureEntryPress(Control control) noexcept
{
    // R-TR-2
    int digit = -1;
    if (control == Control::k100)
        fn.hundreds = 1;
    else if (control == Control::k200)
        fn.hundreds = 2;
    else if (control == Control::k9)
        digit = 9;
    else if (control == Control::k0)
        digit = 0;
    else if (patternKeyNumber(control) > 0)
        digit = patternKeyNumber(control);
    else
        return false;

    if (digit >= 0)
        fn.low = (fn.low * 10 + digit) % 100;
    fn.entryMade = true;
    return true;
}

bool Sequencer::applyMeasureEntry() noexcept
{
    // R-TR-3
    const int value = fn.hundreds * 100 + fn.low;
    const int track = playingTrackNow();
    const int limit = effectiveMode == Mode::trackWrite ? runOnLimit(track) : mem.track(track).dcMeasure;
    if (value < 1 || value > limit)
        return false;
    editPanel().currentMeasure = static_cast<std::uint16_t>(value);
    fn.entryMade = false;
    fn.hundreds = 0;
    fn.low = 0;
    return true;
}

void Sequencer::deleteMeasure() noexcept
{
    // R-TW-7
    if (fn.entryMade && !applyMeasureEntry())
        return;
    fn.entryMade = false;
    fn.hundreds = 0;
    fn.low = 0;

    const int track = effectivePosition;
    const int current = panel.currentMeasure;
    const int dc = mem.track(track).dcMeasure;
    if (current >= dc)
        return;
    auto& m = editMemory();
    for (int k = current; k < dc; ++k)
        m.measure(track, k) = m.measure(track, k + 1);
    m.track(track).dcMeasure = static_cast<std::uint16_t>(dc - 1);
}

void Sequencer::insertMeasure() noexcept
{
    // R-TW-8
    if (fn.entryMade && !applyMeasureEntry())
        return;
    fn.entryMade = false;
    fn.hundreds = 0;
    fn.low = 0;

    const int track = effectivePosition;
    const int current = panel.currentMeasure;
    const int dc = mem.track(track).dcMeasure;
    if (current > dc || dc >= runOnLimit(track))
        return;
    auto& m = editMemory();
    for (int k = dc; k >= current; --k)
        m.measure(track, k + 1) = m.measure(track, k);
    m.track(track).dcMeasure = static_cast<std::uint16_t>(dc + 1);
}

// ==== Pattern Write (7.4) ===============================================================================

void Sequencer::pressPatternWrite(Control control) noexcept
{
    const bool functionHeld = isHeld(Control::function);
    const bool pitchModeHeld = isHeld(Control::pitchMode);

    if (running)
    {
        // R-PW-13: only RUN/STOP, CLEAR, TAP (armed) and Pattern Keys as sustain keys act.
        if (control == Control::clear)
            armTapWriting();
        else if (control == Control::tap && tapArmed)
            tapWritePress();
        return;
    }

    if (control == Control::pitchMode)
    {
        if (submode == Submode::pitch && tapGesture)
            return; // R-PW-5, R-PW-7
        setSubmode(Submode::pitch);
        pitchPointer = 0;
        pitchDisplay = -1;
        return;
    }
    if (control == Control::timeMode)
    {
        if (submode == Submode::pitch && tapGesture)
            return; // R-PW-7
        setSubmode(Submode::time);
        stepPointer = 0;
        timeDisplay = -1;
        pendingReturnControl = -1;
        return;
    }

    if (isKeyLike(control) && functionHeld)
    {
        // R-KEY-1: only R-PW-3 and R-PW-4.
        if (fn.active && fn.kind == FunctionKind::stepCount)
        {
            if (control == Control::k9)
            {
                ++fn.counter;
                fn.k9Pressed = true;
            }
            else if (control == Control::k0)
            {
                fn.k0Pressed = true;
                auto& p = selectedPatternForEdit();
                p.stepMode = StepMode::triplet;
                p.stepCount = 12;
                p.time.fill(TimeEntry::rest);
            }
        }
        return;
    }
    if (isKeyLike(control) && pitchModeHeld)
        return; // R-KEY-1: PITCH MODE + key has no Pattern Write meaning

    switch (submode)
    {
        case Submode::normal:
        {
            if (const int n = patternKeyNumber(control); n > 0)
            {
                // R-PW-1 with R-SEL-3: the newly pressed key only.
                auto& p = editPanel();
                p.selectedPattern = static_cast<std::uint8_t>(n);
                p.chainEnd = 0;
                p.patternPlayShift = 0;
            }
            else if (control == Control::k100 || control == Control::k200)
            {
                auto& p = editPanel(); // R-SEL-2
                p.selectedSection = sectionOfKey(control);
                p.patternPlayShift = 0;
            }
            else if (control == Control::clear && !functionHeld && !pitchModeHeld)
            {
                // R-PW-2: the most recently pressed held Pattern Key.
                int newest = 0;
                std::uint32_t newestOrder = 0;
                for (int k = 1; k <= 8; ++k)
                {
                    const auto key = patternKey(k);
                    if (isHeld(key) && pressOrder[static_cast<std::size_t>(index(key))] > newestOrder)
                    {
                        newest = k;
                        newestOrder = pressOrder[static_cast<std::size_t>(index(key))];
                    }
                }
                if (newest == 0)
                    return; // CLEAR alone is ignored
                editMemory().pattern(groupOfPosition(effectivePosition), panel.selectedSection, newest).clearTime();
                auto& p = editPanel();
                p.selectedPattern = static_cast<std::uint8_t>(newest);
                p.chainEnd = 0;
                p.patternPlayShift = 0;
            }
            return;
        }

        case Submode::pitch:
        {
            if (tapGesture)
            {
                // R-PW-7: flag edits while TAP is held.
                auto& entry = selectedPatternForEdit().pitch[static_cast<std::size_t>(tapSlot)];
                bool relatch = true;
                if (control == Control::k100)
                    entry.accent = !entry.accent;
                else if (control == Control::k200)
                {
                    entry.slide = !entry.slide;
                    relatch = false;
                }
                else if (control == Control::k9)
                    entry.down = !entry.down;
                else if (control == Control::k0)
                    entry.up = !entry.up;
                else
                    return; // Note Keys, BACK, PITCH MODE, TIME MODE ignored
                if (relatch && soundOn && soundOwner == Owner::panel)
                    schedule(edgeSample(static_cast<double>(now), 1.0), EdgeKind::latchKeepSlide, Owner::panel,
                             initialDacCode + entry.semitone(), entry.accent);
                return;
            }

            if (isNoteKey(control))
            {
                // R-PW-6
                const int key = noteKeyValue(control);
                PitchEntry entry;
                entry.key = static_cast<std::uint8_t>(key);
                entry.down = isHeld(Control::k9);
                entry.up = isHeld(Control::k0);
                selectedPatternForEdit().pitch[static_cast<std::size_t>(pitchPointer)] = entry;
                startSound(Owner::panel, index(control), initialDacCode + entry.semitone(), false);
                pitchDisplay = pitchPointer;
                pitchPointer = (pitchPointer + 1) % pitchSlotsPerPattern;
                editPanel().patternPlayShift = static_cast<std::uint8_t>(key); // A-32
            }
            else if (control == Control::tap)
            {
                // R-PW-7
                tapSlot = pitchPointer;
                tapGesture = true;
                const PitchEntry& entry = selectedPattern().pitch[static_cast<std::size_t>(tapSlot)];
                startSound(Owner::panel, index(control), initialDacCode + entry.semitone(), entry.accent);
                pitchDisplay = tapSlot;
            }
            else if (control == Control::back)
            {
                // R-PW-8
                pitchPointer = std::max(0, pitchPointer - 1);
                pitchDisplay = pitchPointer - 1;
            }
            return;
        }

        case Submode::time:
        {
            const int stepCount = selectedPattern().stepCount;
            if (control == Control::back)
            {
                if (pendingReturnControl >= 0)
                    return;
                stepPointer = std::max(0, stepPointer - 1); // R-PW-8 (A-11)
                timeDisplay = stepPointer - 1;
                return;
            }
            const bool entryKey = control == Control::k9 || control == Control::k0 || control == Control::k100;
            if (!entryKey && control != Control::tap)
                return;
            if (pendingReturnControl >= 0 || stepPointer >= stepCount)
                return; // R-PW-11
            if (entryKey)
            {
                // R-PW-10
                TimeEntry entry = control == Control::k9   ? TimeEntry::note
                                  : control == Control::k0 ? TimeEntry::tie
                                                           : TimeEntry::rest;
                if (entry == TimeEntry::tie && stepPointer == 0)
                    entry = TimeEntry::note;
                selectedPatternForEdit().time[static_cast<std::size_t>(stepPointer)] = entry;
            }
            timeDisplay = stepPointer; // R-LED-6; TAP only shows it (R-PW-12)
            ++stepPointer;
            if (stepPointer >= stepCount)
                pendingReturnControl = index(control);
            return;
        }
    }
}

// ==== Pattern Play (7.6) ================================================================================

void Sequencer::pressPatternPlay(Control control) noexcept
{
    const bool functionHeld = isHeld(Control::function);
    const bool pitchModeHeld = isHeld(Control::pitchMode);

    if (control == Control::tap)
    {
        // R-PP-5 tuning tone; TAP is ignored while Running (R-PP-6).
        if (!running && !functionHeld && !pitchModeHeld)
            startSound(Owner::panel, index(control), 35 + panel.patternPlayShift, false);
        return;
    }
    if (!isKeyLike(control) || functionHeld)
        return; // R-PP-6, R-KEY-1

    if (pitchModeHeld)
    {
        // R-PP-4
        if (!isNoteKey(control))
            return;
        const int value = noteKeyValue(control);
        pitchHoldShift = value;
        if (running)
        {
            pendingShift = value;
            lastShiftOrder = ++gestureOrder;
            lastShiftValue = value;
        }
        else
        {
            editPanel().patternPlayShift = static_cast<std::uint8_t>(value);
        }
        return;
    }

    if (control == Control::k100 || control == Control::k200)
    {
        const Section section = sectionOfKey(control);
        if (!running)
        {
            auto& p = editPanel(); // R-SEL-2
            p.selectedSection = section;
            p.patternPlayShift = 0;
        }
        else
        {
            // R-PP-3
            if (!pendingSelection.valid)
            {
                pendingSelection.valid = true;
                pendingSelection.first = playing.first;
                pendingSelection.last = playing.last;
            }
            pendingSelection.section = section;
            pendingSelection.order = ++gestureOrder;
        }
        return;
    }

    if (patternKeyNumber(control) == 0)
        return;
    int first = 1;
    int last = 1;
    patternKeySet(first, last);
    if (!running)
    {
        auto& p = editPanel(); // R-SEL-3, R-PP-2
        p.selectedPattern = static_cast<std::uint8_t>(first);
        p.chainEnd = static_cast<std::uint8_t>(last > first ? last : 0);
        p.patternPlayShift = 0;
    }
    else
    {
        // R-PP-1
        const Section section = pendingSelection.valid ? pendingSelection.section : playing.section;
        pendingSelection.valid = true;
        pendingSelection.section = section;
        pendingSelection.first = static_cast<std::int8_t>(first);
        pendingSelection.last = static_cast<std::int8_t>(last);
        pendingSelection.order = ++gestureOrder;
    }
}

// ==== Track Write (7.7, 7.8) ============================================================================

void Sequencer::pressTrackWrite(Control control) noexcept
{
    const bool functionHeld = isHeld(Control::function);
    const bool pitchModeHeld = isHeld(Control::pitchMode);

    if (running)
    {
        if (control == Control::tap)
        {
            trackWriteTap(); // R-TW-4
            return;
        }
        if (control == Control::clear)
        {
            dcArmed = true; // R-TW-5
            return;
        }
        if (control == Control::back)
        {
            editMemory().track(playingTrack).segnoMeasure = panel.currentMeasure; // R-TW-6
            return;
        }
        if (!isKeyLike(control) || functionHeld)
            return; // R-KEY-1, R-TR-3 (entry presses are ignored while Running)

        const Measure& stored = currentStoredMeasure();
        if (pitchModeHeld)
        {
            // R-TW-3
            if (!isNoteKey(control))
                return;
            const int value = noteKeyValue(control);
            pitchHoldShift = value;
            if (!candidate.valid)
            {
                candidate.valid = true;
                candidate.section = stored.section;
                candidate.first = candidate.last = static_cast<std::int8_t>(stored.number);
                candidateEffective = false;
            }
            else if (candidateEffective)
            {
                candidateShiftPending = true;
            }
            candidate.shift = static_cast<std::int8_t>(value);
            return;
        }

        if (control == Control::k100 || control == Control::k200)
        {
            // R-TW-2: Section key.
            if (!candidate.valid)
            {
                candidate.valid = true;
                candidate.first = candidate.last = static_cast<std::int8_t>(stored.number);
            }
            candidate.section = sectionOfKey(control);
            candidate.shift = 0;
            candidateEffective = false;
            candidateShiftPending = false;
            return;
        }

        if (patternKeyNumber(control) == 0)
            return;
        int first = 1;
        int last = 1;
        patternKeySet(first, last);
        // R-TW-2: Pattern Keys.
        candidate.section = candidate.valid ? candidate.section : stored.section;
        candidate.valid = true;
        candidate.first = static_cast<std::int8_t>(first);
        candidate.last = static_cast<std::int8_t>(last);
        candidate.shift = 0;
        candidateEffective = false;
        candidateShiftPending = false;
        return;
    }

    // Stopped.
    if (functionHeld)
    {
        if (fn.active && fn.kind == FunctionKind::measureEntry)
        {
            if (control == Control::noteCs)
                deleteMeasure();
            else if (control == Control::noteDs)
                insertMeasure();
            else
                measureEntryPress(control);
        }
        return; // CLEAR and BACK only show R-TR-6
    }
    if (control == Control::clear)
        editPanel().currentMeasure = 1; // R-TR-1
    // Everything else is ignored (R-TR-9).
}

void Sequencer::trackWriteTap() noexcept
{
    // R-TW-4
    const int track = playingTrack;
    const int limit = runOnLimit(track);
    const auto wrap = [limit](int k) { return (k - 1) % limit + 1; };
    const int m = panel.currentMeasure;
    int lastWritten = m;
    if (candidate.valid)
    {
        const int n = candidate.last - candidate.first + 1;
        auto& memory = editMemory();
        for (int j = 0; j < n; ++j)
        {
            Measure written;
            written.section = candidate.section;
            written.number = static_cast<std::uint8_t>(candidate.first + j);
            written.shift = static_cast<std::uint8_t>(candidate.shift);
            memory.measure(track, wrap(m + j)) = written;
        }
        lastWritten = wrap(m + n - 1);
    }
    if (dcArmed)
        editMemory().track(track).dcMeasure = static_cast<std::uint16_t>(lastWritten);

    candidate = Candidate {};
    candidateEffective = false;
    candidateShiftPending = false;
    dcArmed = false;
    editPanel().currentMeasure = static_cast<std::uint16_t>(wrap(lastWritten + 1));
    measureReloadPending = true;
}

// ==== Track Play (7.7, 7.9) =============================================================================

void Sequencer::pressTrackPlay(Control control) noexcept
{
    const bool functionHeld = isHeld(Control::function);

    if (running)
    {
        // R-TP-4; everything else is ignored while Running (R-TP-2, R-TP-5, R-TR-3).
        if (control == Control::tap && block.trackgroup == playingTrack)
            pendingDs = true;
        return;
    }

    if (functionHeld)
    {
        if (fn.active && fn.kind == FunctionKind::measureEntry)
            measureEntryPress(control);
        return;
    }
    if (control == Control::clear)
        editPanel().currentMeasure = 1; // R-TR-1
    // Everything else is ignored (R-TP-2, R-TP-5, R-TR-9).
}

} // namespace vtb3
