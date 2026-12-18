#include "Sequencer.h"

#include <algorithm>
#include <cmath>

// Time, Clock (7.2), playback (7.3), scheduled edges (R-SEQ-11, R-SEQ-12, R-SEQ-14) and tap writing
// (7.5). Times are kept in samples since time zero as doubles (continuous time x fs), so rounding
// never accumulates (7.2 time model); an instant takes effect on the first sample at or after it.

namespace vtb3
{

namespace
{
constexpr double serviceTickSeconds = 0.0018;
constexpr double latchOffsetMs = 1.0;
constexpr double gateOffOffsetMs = 2.35;
constexpr double runStartDelaySeconds = 0.010;
/** Tolerance when converting a continuous time (samples) into the first sample at or after it. */
constexpr double sampleEpsilon = 1e-6;

std::int64_t firstSampleAtOrAfter(double timeInSamples) noexcept
{
    return static_cast<std::int64_t>(std::ceil(timeInSamples - sampleEpsilon));
}

int clampCode(int code) noexcept { return std::clamp(code, 0, 63); }
} // namespace

Sequencer::Sequencer() noexcept : mem(makeDemoMemory()) {}

// ==== Lifecycle and images ============================================================================

void Sequencer::prepare(double sampleRate, bool firstPrepare) noexcept
{
    if (!firstPrepare)
        resetForLoad(); // E-22: as on a state load, Memory and Panel state stay

    fs = sampleRate;
    serviceTickSamples = serviceTickSeconds * fs;
    now = 0;
    blockStart = 0;
    discardEdges();
    out = ControlFrame {}; // the Voice restarts from the DC operating point (A.13)
    emittedGate = false;
    gateFellAt = INT64_MIN / 2; // time zero restarts: no earlier CPU Gate off (R-MIDI-1)
    flashReference = 0;
    havePrevEnd = false;
    // prevBlockPlaying survives re-prepares (R-CLK-2).
}

void Sequencer::resetForLoad() noexcept
{
    if (running)
        stopNow();

    // Cancel-releases of every held control: they end Panel sounds and do nothing else (R-KEY-2);
    // here CPU Gate goes off on this sample (R-STATE-2, F-9, E-22, R-SEQ-14 a).
    held = 0;
    gateOffNow();
    forgetMidiNotes(); // R-STATE-2, E-22: held MIDI notes released, CPU Gate off above
    soundOn = false;
    soundOwner = Owner::none;
    soundControl = -1;
    soundEnding = false;
    clickActive = false;

    setSubmode(Submode::normal);
    cancelGestures();
    fn = FunctionGesture {};
    pitchPointer = 0;
    stepPointer = 0;
    pitchDisplay = -1;
    timeDisplay = -1;
    pitchHoldShift = -1;
    pendingSelection = PendingSelection {};
    pendingShift = -1;
    candidate = Candidate {};
    candidateEffective = false;
    candidateShiftPending = false;
    dcArmed = false;
    measureReloadPending = false;
    pendingDs = false;
    tapArmed = false;
    tapHeld = false;
    sustainKeys = 0;
}

void Sequencer::applyImage(const MemoryImage& image) noexcept
{
    const bool reset = image.kind != ImageKind::memoryAccess;
    if (reset)
        resetForLoad();

    editMemory() = image.memory;
    if (reset || image.replacePanel)
        editPanel() = image.panel;

    // R-STATE-2: R-TR-8 applies to the loaded current Measure. A test Memory access gets the same
    // rule for the Track whose Measures are read now, so the current Measure always indexes inside
    // that Track's Run-on range (N-13: Memory access has no other effect).
    const int track = reset ? effectivePosition : playingTrack;
    if (panel.currentMeasure < 1 || panel.currentMeasure > runOnLimit(track))
        editPanel().currentMeasure = 1;
}

// ==== Block start: parameters and transport (R-GEN-1, R-MODE-1, R-MODE-3, R-CLK-2..4) ==================

void Sequencer::beginBlock(const SequencerBlockInput& input) noexcept
{
    blockStart = now;
    const bool syncChanged = haveBlock && input.sync != lastSync;
    block = input;
    haveBlock = true;
    lastSync = input.sync;

    const auto& transport = input.transport;
    const bool playingNow = transport.hasPosition && transport.playing;
    const bool transportStart = playingNow && !prevBlockPlaying;
    prevBlockPlaying = playingNow;
    const bool hostDriven = input.sync == SyncSource::host && transport.hasPosition;

    // R-CLK-4: a change of `sync` while Running stops. R-CLK-3: so does a change of the availability
    // of the transport position under Sync Host.
    if (running && (syncChanged || (input.sync == SyncSource::host && hostDriven != hostClock)))
        stopNow();

    if (hostDriven && running && !transport.playing)
        stopNow();

    // Stopped: the effective Mode and Track/Group position follow the Rotaries (R-MODE-1, R-MODE-3).
    if (!running)
    {
        setEffectiveMode(input.mode);
        setEffectivePosition(input.trackgroup);
    }

    bool runStartedHere = false;
    if (hostDriven && !running && transportStart)
    {
        startRun(true); // R-CLK-2: Running on sample 0 of a transport-start block
        runStartedHere = true;
    }
    else if (running && effectiveMode == Mode::trackPlay && input.trackgroup != lastTrackgroupParameter
             && input.trackgroup != playingTrack)
    {
        pendingDs = false; // R-TP-4: a Track change made while a D.S. is pending cancels it
    }
    lastTrackgroupParameter = input.trackgroup;

    if (transport.hasPosition)
        setupHostBlock(transport, input.numSamples, runStartedHere);
    else
        havePrevEnd = false;
}

void Sequencer::setupHostBlock(const TransportInfo& transport, int numSamples, bool firstBlockOfRun) noexcept
{
    hostBpm = transport.bpm;
    hostDp = transport.bpm / (60.0 * fs);
    hostTicksAllowed = transport.bpm >= 1.0 && transport.bpm <= 999.0; // E-20
    driftTickAtZero = false;
    suppressOld = false;

    if (!transport.playing)
    {
        // Not playing: the position does not advance; nothing ticks.
        hostP0 = transport.ppqStart;
        prevEnd = transport.ppqStart;
        havePrevEnd = false;
        return;
    }

    const double ppq = transport.ppqStart;
    if (havePrevEnd && !firstBlockOfRun)
    {
        const double d = ppq - prevEnd;
        if (std::abs(d) <= 1e-6)
        {
            hostP0 = prevEnd; // continuous play
        }
        else
        {
            hostP0 = ppq;
            if (std::abs(d) < 1.0 / 48.0)
            {
                // Drift, not a jump: the Tick grid continues seamlessly.
                if (d > 0.0)
                {
                    const double m = std::ceil(24.0 * prevEnd - 1e-7);
                    if (m < 24.0 * ppq - 1e-7)
                    {
                        driftTickAtZero = true;
                        driftTickM = static_cast<std::int64_t>(m);
                    }
                }
                else
                {
                    suppressOld = true;
                }
            }
        }
    }
    else
    {
        hostP0 = ppq; // a jump or the first block of a run
    }

    prevEnd = hostP0 + static_cast<double>(numSamples) * hostDp;
    havePrevEnd = true;
}

double Sequencer::tickIntervalSamples() const noexcept
{
    const double bpm = hostClock ? hostBpm : block.tempo;
    return 60.0 / (24.0 * std::max(bpm, 1e-3)) * fs;
}

double Sequencer::tickTimeThisSample() noexcept
{
    if (!running)
        return -1.0;

    if (!hostClock)
    {
        if (now < firstSampleAtOrAfter(nextTickTime))
            return -1.0;
        const double t = nextTickTime;
        nextTickTime = t + 60.0 / (24.0 * block.tempo) * fs; // tempo read at the Tick that starts the interval
        return t;
    }

    if (!hostTicksAllowed)
        return -1.0;

    const auto i = static_cast<double>(now - blockStart);
    const double a = 24.0 * (hostP0 + i * hostDp) - 1e-7;
    const double b = 24.0 * (hostP0 + (i + 1.0) * hostDp) - 1e-7;
    const double m = std::ceil(a);
    bool tick = m < b;
    auto mInt = static_cast<std::int64_t>(m);
    if (tick && suppressOld && mInt <= lastTickM)
        tick = false;
    if (!tick && i == 0.0 && driftTickAtZero)
    {
        tick = true;
        mInt = driftTickM;
    }
    if (!tick)
        return -1.0;
    lastTickM = mInt;
    return static_cast<double>(now);
}

// ==== Run and stop (R-RUN-1..3, R-CLK) ==================================================================

Sequencer::PlayRef Sequencer::initialPlayRef() noexcept
{
    PlayRef ref;
    switch (effectiveMode)
    {
        case Mode::patternWrite:
            ref.group = static_cast<std::int8_t>(groupOfPosition(effectivePosition));
            ref.section = panel.selectedSection;
            ref.first = ref.last = ref.member = static_cast<std::int8_t>(panel.selectedPattern);
            ref.shift = 0; // R-PW-14
            break;
        case Mode::patternPlay:
            ref.group = static_cast<std::int8_t>(groupOfPosition(effectivePosition));
            ref.section = panel.selectedSection;
            ref.first = ref.member = static_cast<std::int8_t>(panel.selectedPattern);
            ref.last = static_cast<std::int8_t>(panel.chainEnd > panel.selectedPattern ? panel.chainEnd : panel.selectedPattern);
            ref.shift = static_cast<std::int8_t>(panel.patternPlayShift);
            break;
        case Mode::trackWrite:
        case Mode::trackPlay:
        {
            const Measure& m = mem.measure(playingTrack, panel.currentMeasure);
            ref.group = static_cast<std::int8_t>(groupOfPosition(playingTrack));
            ref.section = m.section;
            ref.first = ref.last = ref.member = static_cast<std::int8_t>(m.number);
            ref.shift = static_cast<std::int8_t>(m.shift);
            break;
        }
    }
    return ref;
}

void Sequencer::startRun(bool driveFromHost) noexcept
{
    // R-RUN-3: any Panel sound (and any MIDI note) ends with CPU Gate off on this sample; becoming
    // Running releases all held MIDI notes (R-MIDI-4).
    gateOffNow();
    forgetMidiNotes();
    soundOn = false;
    soundOwner = Owner::none;
    soundControl = -1;
    soundEnding = false;
    clickActive = false;
    if (effectiveMode == Mode::patternWrite && submode != Submode::normal)
        setSubmode(Submode::normal);

    running = true;
    cancelGestures();
    hostClock = driveFromHost;
    firstTickPending = true;
    ticksInRun = 0;
    lastTickM = INT64_MIN;
    if (!driveFromHost)
        nextTickTime = static_cast<double>(now) + runStartDelaySeconds * fs;

    playingTrack = effectivePosition;
    if (effectiveMode == Mode::trackPlay && panel.currentMeasure > mem.track(playingTrack).dcMeasure)
        editPanel().currentMeasure = 1; // R-TP-1

    pendingSelection = PendingSelection {};
    pendingShift = -1;
    gestureOrder = 0;
    lastShiftOrder = 0;
    candidate = Candidate {};
    candidateEffective = false;
    candidateShiftPending = false;
    dcArmed = false;
    measureReloadPending = false;
    pendingDs = false;
    tapArmed = false;

    playing = initialPlayRef();
    hasPlaying = true;
    step = 0;
    tickInStep = 0;
    pitchCounter = 0;
    passCount = 0;
    noteActive = false;
    noteSlide = false;
    slideHold = false;
}

void Sequencer::stopNow() noexcept
{
    // R-RUN-2: on this sample.
    running = false;
    gateOffNow();
    out.slideLine = false;
    soundOn = false;
    soundOwner = Owner::none;
    soundControl = -1;
    soundEnding = false;
    clickActive = false;
    noteActive = false;
    slideHold = false;
    hasPlaying = false;
    step = 0;
    tickInStep = 0;
    firstTickPending = false;

    tapArmed = false;
    tapHeld = false;
    sustainKeys = 0;
    candidate = Candidate {};
    candidateEffective = false;
    candidateShiftPending = false;
    dcArmed = false;
    measureReloadPending = false;
    pendingDs = false;

    // Pending Pattern Play items become the selection.
    if (pendingSelection.valid)
    {
        auto& p = editPanel();
        p.selectedSection = pendingSelection.section;
        p.selectedPattern = static_cast<std::uint8_t>(pendingSelection.first);
        p.chainEnd = static_cast<std::uint8_t>(pendingSelection.last > pendingSelection.first ? pendingSelection.last : 0);
        p.patternPlayShift = static_cast<std::uint8_t>(lastShiftOrder > pendingSelection.order ? lastShiftValue : 0);
    }
    else if (pendingShift >= 0)
    {
        editPanel().patternPlayShift = static_cast<std::uint8_t>(pendingShift);
    }
    pendingSelection = PendingSelection {};
    pendingShift = -1;

    // A pending Track change takes effect with current Measure 1 (R-RUN-2, R-TP-3).
    if (effectiveMode == Mode::trackPlay && block.trackgroup != playingTrack)
    {
        effectivePosition = block.trackgroup;
        playingTrack = block.trackgroup;
        editPanel().currentMeasure = 1;
    }

    cancelGestures();
    flashReference = now;

    // Deferred `mode` and `trackgroup` changes take effect (R-MODE-1, R-MODE-3).
    setEffectiveMode(block.mode);
    setEffectivePosition(block.trackgroup);
}

// ==== Per sample ========================================================================================

ControlFrame Sequencer::processSample(SequencerSampleProbes* probes) noexcept
{
    tickThisSample = false;
    const double tickTime = tickTimeThisSample();
    if (tickTime >= 0.0)
        onTick(tickTime);

    applyEdges();

    // The sample on which CPU Gate last went off, for the 2.0 ms rule of R-MIDI-1.
    if (emittedGate && !out.cpuGate)
        gateFellAt = now;
    emittedGate = out.cpuGate;

    const ControlFrame frame = out;
    out.latchEvent = false;

    if (probes != nullptr)
    {
        probes->control = frame;
        probes->tickEvent = tickThisSample;
        probes->tickInStep = static_cast<std::int8_t>(tickThisSample ? tickInStep : -1);
        probes->running = running;
        if (running && hasPlaying)
        {
            probes->playingGroup = playing.group;
            probes->playingSection = playing.section;
            probes->playingNumber = playing.member;
            probes->stepNumber = static_cast<std::int8_t>(firstTickPending ? 0 : step + 1);
        }
        else
        {
            probes->playingGroup = -1;
            probes->playingSection = Section::A;
            probes->playingNumber = 0;
            probes->stepNumber = 0;
        }
        probes->currentMeasure = static_cast<std::int16_t>(panel.currentMeasure);
        fillLeds(probes->leds);
    }

    ++now;
    return frame;
}

// ==== Edges =============================================================================================

std::int64_t Sequencer::edgeSample(double causeTime, double offsetMs) const noexcept
{
    const double k = std::ceil(causeTime / serviceTickSamples - 1e-7);
    return firstSampleAtOrAfter(k * serviceTickSamples + offsetMs * 1e-3 * fs);
}

void Sequencer::schedule(std::int64_t at, EdgeKind kind, Owner owner, int code, bool accent, bool slide) noexcept
{
    if (numEdges >= maxEdges)
        return;
    Edge e;
    e.at = at;
    e.kind = kind;
    e.owner = owner;
    e.code = static_cast<std::uint8_t>(clampCode(code));
    e.accent = accent;
    e.slide = slide;

    // Keep the list sorted by time; equal times keep their scheduling order (Latch before gate on).
    int pos = numEdges;
    while (pos > 0 && edges[static_cast<std::size_t>(pos - 1)].at > at)
    {
        edges[static_cast<std::size_t>(pos)] = edges[static_cast<std::size_t>(pos - 1)];
        --pos;
    }
    edges[static_cast<std::size_t>(pos)] = e;
    ++numEdges;
}

void Sequencer::applyEdges() noexcept
{
    int done = 0;
    while (done < numEdges && edges[static_cast<std::size_t>(done)].at <= now)
    {
        const Edge& e = edges[static_cast<std::size_t>(done++)];
        switch (e.kind)
        {
            case EdgeKind::latch:
                out.dacCode = e.code;
                out.accent = e.accent;
                out.slideLine = e.slide;
                out.latchEvent = true;
                break;
            case EdgeKind::latchKeepSlide:
                out.dacCode = e.code;
                out.accent = e.accent;
                out.latchEvent = true;
                break;
            case EdgeKind::gateOn: out.cpuGate = true; break;
            case EdgeKind::gateOff:
                out.cpuGate = false;
                if (e.owner == soundOwner && (e.owner == Owner::panel || e.owner == Owner::tap))
                {
                    soundOn = false;
                    soundOwner = Owner::none;
                    soundEnding = false;
                }
                if (e.owner == Owner::click)
                {
                    clickActive = false;
                    clickOffScheduled = false;
                }
                break;
        }
    }
    if (done > 0)
    {
        for (int i = done; i < numEdges; ++i)
            edges[static_cast<std::size_t>(i - done)] = edges[static_cast<std::size_t>(i)];
        numEdges -= done;
    }
}

void Sequencer::gateOffNow() noexcept
{
    out.cpuGate = false;
    discardEdges();
    clickActive = false;
    clickOffScheduled = false;
}

void Sequencer::startSound(Owner owner, int startingControl, int code, bool accent) noexcept
{
    // R-SEQ-12 retrigger and R-SEQ-14 b: the new sound takes over CPU Gate. R-MIDI-5: a Panel sound
    // start releases all held MIDI notes (a tap Note only starts while Running, when none are held).
    if (out.cpuGate)
        out.cpuGate = false;
    discardEdges();
    forgetMidiNotes();
    clickActive = false;
    clickOffScheduled = false;

    const auto at = edgeSample(static_cast<double>(now), latchOffsetMs);
    schedule(at, EdgeKind::latch, owner, code, accent, false);
    schedule(at, EdgeKind::gateOn, owner);
    soundOn = true;
    soundOwner = owner;
    soundControl = startingControl;
    soundEnding = false;
}

void Sequencer::scheduleSoundOff(Owner owner) noexcept
{
    schedule(edgeSample(static_cast<double>(now), gateOffOffsetMs), EdgeKind::gateOff, owner);
    soundEnding = true;
}

void Sequencer::endPanelSound() noexcept
{
    if (soundControl >= 0 && soundOn && soundOwner == Owner::panel && !soundEnding)
        scheduleSoundOff(Owner::panel);
    soundControl = -1;
}

// ==== Playback (7.3) ====================================================================================

void Sequencer::onTick(double tickTime) noexcept
{
    tickThisSample = true;
    lastTickTime = tickTime;

    if (firstTickPending)
    {
        firstTickPending = false;
        step = 0;
        tickInStep = 0;
    }
    else
    {
        ++tickInStep;
        if (tickInStep >= Pattern::ticksPerStep(playingPattern().stepMode))
        {
            tickInStep = 0;
            ++step;
            if (step >= playingPattern().stepCount)
            {
                passEnd(); // R-SEQ-10: the next Pattern starts on this Tick
                step = 0;
            }
        }
    }
    ++ticksInRun;

    if (tickInStep == 0)
    {
        stepStartTime = tickTime;
        stepStart(tickTime);
    }
    if (tickInStep == 1)
        tapClickOff(tickTime);
    const int offTick = playingPattern().stepMode == StepMode::triplet ? 5 : 3; // R-SEQ-6
    if (tickInStep == offTick)
        gateOffTick(tickTime);
}

void Sequencer::passEnd() noexcept
{
    ++passCount;

    // R-TAPW-6: the recording pass ended.
    if (tapArmed && recordingPass >= 0 && passCount > recordingPass)
    {
        if (tapNoteSounding())
        {
            gateOffNow();
            soundOn = false;
            soundOwner = Owner::none;
            soundControl = -1;
            soundEnding = false;
        }
        tapArmed = false;
        tapHeld = false;
        sustainKeys = 0;
        clickActive = false;
    }

    playing = nextPattern(true);
    pitchCounter = 0;
    noteActive = false; // Ties never extend a Note across a Pattern boundary (E-5)
}

Sequencer::PlayRef Sequencer::nextPattern(bool commit) noexcept
{
    PlayRef next = playing;
    switch (effectiveMode)
    {
        case Mode::patternWrite:
            next = initialPlayRef();
            break;

        case Mode::patternPlay:
        {
            next.group = static_cast<std::int8_t>(groupOfPosition(effectivePosition));
            if (playing.member < playing.last)
            {
                // Next member of a playing Chain; a pending Shift applies (R-PP-4).
                next.member = static_cast<std::int8_t>(playing.member + 1);
                if (pendingShift >= 0)
                {
                    next.shift = static_cast<std::int8_t>(pendingShift);
                    if (commit)
                    {
                        pendingShift = -1;
                        editPanel().patternPlayShift = static_cast<std::uint8_t>(next.shift);
                    }
                }
            }
            else if (pendingSelection.valid)
            {
                // R-PP-1: the pending selection takes effect at the end of the pass or Chain.
                next.section = pendingSelection.section;
                next.first = next.member = pendingSelection.first;
                next.last = pendingSelection.last;
                next.shift = static_cast<std::int8_t>(lastShiftOrder > pendingSelection.order ? lastShiftValue : 0);
                if (commit)
                {
                    auto& p = editPanel();
                    p.selectedSection = next.section;
                    p.selectedPattern = static_cast<std::uint8_t>(next.first);
                    p.chainEnd = static_cast<std::uint8_t>(next.last > next.first ? next.last : 0);
                    p.patternPlayShift = static_cast<std::uint8_t>(next.shift);
                    pendingSelection = PendingSelection {};
                    pendingShift = -1;
                }
            }
            else
            {
                next.member = playing.first;
                if (pendingShift >= 0)
                {
                    next.shift = static_cast<std::int8_t>(pendingShift);
                    if (commit)
                    {
                        pendingShift = -1;
                        editPanel().patternPlayShift = static_cast<std::uint8_t>(next.shift);
                    }
                }
            }
            break;
        }

        case Mode::trackWrite:
        {
            next.group = static_cast<std::int8_t>(groupOfPosition(playingTrack));
            if (candidate.valid && !candidateEffective)
            {
                // R-TW-2: the candidate starts looping.
                next.section = candidate.section;
                next.first = next.member = candidate.first;
                next.last = candidate.last;
                next.shift = candidate.shift;
                if (commit)
                {
                    candidateEffective = true;
                    candidateShiftPending = false;
                    measureReloadPending = false;
                }
            }
            else if (measureReloadPending)
            {
                // R-TW-4: the new current Measure's stored Pattern starts looping.
                const Measure& m = mem.measure(playingTrack, panel.currentMeasure);
                next.section = m.section;
                next.first = next.last = next.member = static_cast<std::int8_t>(m.number);
                next.shift = static_cast<std::int8_t>(m.shift);
                if (commit)
                    measureReloadPending = false;
            }
            else
            {
                next.member = static_cast<std::int8_t>(playing.member < playing.last ? playing.member + 1 : playing.first);
                if (candidate.valid && candidateShiftPending)
                {
                    next.shift = candidate.shift; // R-TW-3: audible from the next Pattern start
                    if (commit)
                        candidateShiftPending = false;
                }
            }
            break;
        }

        case Mode::trackPlay:
        {
            int track = playingTrack;
            const int current = panel.currentMeasure;
            const int dc = mem.track(track).dcMeasure;
            int measureNumber = current + 1;
            if (pendingDs)
            {
                // R-TP-4: continue at the Segno Measure (one beyond the D.C. Measure counts as 1).
                const int segno = mem.track(track).segnoMeasure;
                measureNumber = segno > dc ? 1 : segno;
                if (commit)
                    pendingDs = false;
            }
            else if (current >= dc)
            {
                measureNumber = 1;
                if (block.trackgroup != playingTrack)
                {
                    // R-TP-3: the Track change takes effect after the D.C. Measure.
                    track = block.trackgroup;
                    if (commit)
                    {
                        playingTrack = track;
                        effectivePosition = track;
                    }
                }
            }
            if (commit)
                editPanel().currentMeasure = static_cast<std::uint16_t>(measureNumber);
            const Measure& m = mem.measure(track, measureNumber);
            next.group = static_cast<std::int8_t>(groupOfPosition(track));
            next.section = m.section;
            next.first = next.last = next.member = static_cast<std::int8_t>(m.number);
            next.shift = static_cast<std::int8_t>(m.shift);
            break;
        }
    }
    return next;
}

void Sequencer::stepStart(double tickTime) noexcept
{
    if (tapArmed)
    {
        tapStepStart(tickTime);
        return;
    }

    const Pattern& p = playingPattern();
    const TimeEntry entry = p.time[static_cast<std::size_t>(step)];
    if (entry == TimeEntry::note)
    {
        // R-SEQ-2..4: Note start.
        const PitchEntry& pitch = p.pitch[static_cast<std::size_t>(pitchCounter % pitchSlotsPerPattern)];
        ++pitchCounter;
        const int code = clampCode(initialDacCode + pitch.semitone() + playing.shift);
        const auto at = edgeSample(tickTime, latchOffsetMs);
        if (slideHold)
        {
            schedule(at, EdgeKind::latch, Owner::playback, code, pitch.accent, true); // slide start
        }
        else
        {
            schedule(at, EdgeKind::latch, Owner::playback, code, pitch.accent, false);
            schedule(at, EdgeKind::gateOn, Owner::playback);
        }
        slideHold = false;
        noteActive = true;
        noteSlide = pitch.slide;
    }
    else if (entry == TimeEntry::tie && noteActive && step > 0)
    {
        // R-SEQ-5: the sounding Note continues.
    }
    else
    {
        noteActive = false; // a Rest, or a Tie with no Note sounding (A-6)
        if (slideHold)
        {
            // R-SEQ-7: the slid-into Step is not a Note Step after all.
            schedule(edgeSample(tickTime, gateOffOffsetMs), EdgeKind::gateOff, Owner::playback);
            slideHold = false;
        }
    }
}

void Sequencer::gateOffTick(double tickTime) noexcept
{
    if (tapArmed || !noteActive)
        return;
    const Pattern& p = playingPattern();
    const bool lastStepOfNote = step + 1 >= p.stepCount || p.time[static_cast<std::size_t>(step + 1)] != TimeEntry::tie;
    if (!lastStepOfNote)
        return;
    if (noteSlide && nextStepIsNote())
        slideHold = true; // R-SEQ-7: the gate is held into the next Note
    else
        schedule(edgeSample(tickTime, gateOffOffsetMs), EdgeKind::gateOff, Owner::playback);
}

bool Sequencer::nextStepIsNote() noexcept
{
    const Pattern& p = playingPattern();
    if (step + 1 < p.stepCount)
        return p.time[static_cast<std::size_t>(step + 1)] == TimeEntry::note;
    const PlayRef next = nextPattern(false);
    return mem.pattern(next.group, next.section, next.member).time[0] == TimeEntry::note;
}

// ==== Tap writing (7.5) =================================================================================

void Sequencer::armTapWriting() noexcept
{
    // R-TAPW-1
    auto& p = selectedPatternForEdit();
    p.time.fill(TimeEntry::rest);
    gateOffNow();
    soundOn = false;
    soundOwner = Owner::none;
    soundControl = -1;
    soundEnding = false;
    noteActive = false;
    slideHold = false;
    tapArmed = true;
    tapCounter = 0;
    recordingPass = -1;
    tappedSteps = 0;
    tapHeld = false;
    sustainKeys = 0;
}

void Sequencer::tapStepStart(double tickTime) noexcept
{
    // R-TAPW-4: a later Step of the recording pass is stored as Tie while the tap Note is held.
    if (recordingPass == passCount && (tappedSteps & (1u << step)) == 0 && tapNoteSounding() && !soundEnding)
    {
        if (tapHeld || (sustainKeys & heldPatternKeys()) != 0)
            selectedPatternForEdit().time[static_cast<std::size_t>(step)] = TimeEntry::tie;
    }

    // R-TAPW-2: metronome.
    const int spacing = playingPattern().stepMode == StepMode::triplet ? 3 : 2;
    if (step % spacing == 0 && !tapNoteSounding())
    {
        const int code = step == 0 ? 35 : 47;
        const auto at = edgeSample(tickTime, latchOffsetMs);
        schedule(at, EdgeKind::latch, Owner::click, code, false, false);
        schedule(at, EdgeKind::gateOn, Owner::click);
        clickActive = true;
        clickOffScheduled = false;
        clickStep = step;
    }
}

void Sequencer::tapClickOff(double tickTime) noexcept
{
    if (tapArmed && clickActive && !clickOffScheduled && clickStep == step)
    {
        schedule(edgeSample(tickTime, gateOffOffsetMs), EdgeKind::gateOff, Owner::click);
        clickOffScheduled = true;
    }
}

void Sequencer::tapWritePress() noexcept
{
    // R-TAPW-3: the target Step is the one whose Tick 0 is nearest to the press (the later on a tie).
    const Pattern& p = playingPattern();
    int targetStep = 0;
    std::int32_t targetPass = passCount;
    if (!firstTickPending)
    {
        const double t = static_cast<double>(now);
        const double interval = tickIntervalSamples();
        const double nextStepTime =
            lastTickTime + static_cast<double>(Pattern::ticksPerStep(p.stepMode) - tickInStep) * interval;
        if (nextStepTime - t <= t - stepStartTime)
        {
            targetStep = step + 1;
            if (targetStep >= p.stepCount)
            {
                targetStep = 0;
                ++targetPass;
            }
        }
        else
        {
            targetStep = step;
        }
    }

    if (recordingPass < 0)
        recordingPass = targetPass; // R-TAPW-5
    if (targetPass != recordingPass || (tappedSteps & (1u << targetStep)) != 0)
        return;

    tappedSteps |= 1u << targetStep;
    selectedPatternForEdit().time[static_cast<std::size_t>(targetStep)] = TimeEntry::note;
    const PitchEntry pitch = p.pitch[static_cast<std::size_t>(tapCounter % pitchSlotsPerPattern)];
    ++tapCounter;
    startSound(Owner::tap, index(Control::tap), initialDacCode + pitch.semitone(), pitch.accent);
    tapHeld = true;
    sustainKeys = 0;
}

void Sequencer::tapWriteRelease() noexcept
{
    if (!tapHeld)
        return;
    tapHeld = false;
    // R-TAPW-4: the Note ends at the later of the TAP release and the release of the last held
    // Pattern Key. A cancel-release (R-KEY-2) is a release here too; it does nothing more.
    sustainKeys = heldPatternKeys();
    if (sustainKeys == 0 && tapNoteSounding() && !soundEnding)
        scheduleSoundOff(Owner::tap);
}

void Sequencer::sustainKeyReleased(int patternKeyNumber) noexcept
{
    const std::uint32_t keyBit = 1u << (patternKeyNumber - 1);
    if ((sustainKeys & keyBit) == 0)
        return;
    sustainKeys &= ~keyBit;
    if (!tapHeld && (sustainKeys & heldPatternKeys()) == 0 && tapNoteSounding() && !soundEnding)
        scheduleSoundOff(Owner::tap);
}

// ==== MIDI (7.11) =======================================================================================
//
// MIDI acts only while Stopped and only on the logic outputs (DAC code, Accent bit, Slide Line, CPU
// Gate), on the sample of the event and without Service Tick delay. Channels are ignored throughout.

void Sequencer::handleMidi(const std::uint8_t* data, int size) noexcept
{
    if (data == nullptr || size < 1)
        return;

    const int status = data[0] & 0xf0;
    if (size < 3 || (data[0] & 0x80) == 0)
        return; // every message VTB3 reacts to has 3 bytes; other messages are ignored (E-25)

    const int data1 = data[1] & 0x7f;
    const int data2 = data[2] & 0x7f;
    switch (status)
    {
        case 0x90:
            if (data2 == 0)
                midiNoteOff(data1); // R-MIDI-1: velocity 0 is a note-off
            else
                midiNoteOn(data1, data2);
            break;
        case 0x80: midiNoteOff(data1); break;
        case 0xb0:
            if (data1 == 120 || data1 == 123) // All Sound Off, All Notes Off (R-MIDI-6)
                midiAllNotesOff();
            break;
        default: break; // E-25
    }
}

void Sequencer::latchMidiNote(int noteIndex, bool slideLine) noexcept
{
    const auto i = static_cast<std::size_t>(noteIndex);
    out.dacCode = static_cast<std::uint8_t>(noteIndex); // DAC code n - 13 (R-MIDI-1)
    out.accent = midiVelocity[i] >= 100;
    out.slideLine = slideLine;
    out.latchEvent = true;
    midiSounding = noteIndex;
}

void Sequencer::midiNoteOn(int note, int velocity) noexcept
{
    if (note < lowestMidiNote || note > highestMidiNote)
        return; // E-25
    if (running || soundOn)
        return; // R-MIDI-4; R-MIDI-5: ignored while a Panel sound is on (until its CPU Gate off took effect)

    const int noteIndex = note - lowestMidiNote;
    const std::uint64_t noteBit = std::uint64_t { 1 } << noteIndex;
    if ((midiHeld & noteBit) != 0)
        return; // already held: ignored (R-MIDI-1)

    const bool slideStart = midiHeld != 0;
    midiHeld |= noteBit;
    midiPressOrder[static_cast<std::size_t>(noteIndex)] = ++midiPressCounter;
    midiVelocity[static_cast<std::size_t>(noteIndex)] = static_cast<std::uint8_t>(velocity);

    if (slideStart)
    {
        // R-MIDI-2: no gate edge (a CPU Gate on still pending from the first note stays), Slide Line on.
        latchMidiNote(noteIndex, true);
        return;
    }

    // R-SEQ-14 b: the MIDI note start takes over CPU Gate. CPU Gate is off here (no MIDI note held, no
    // Panel sound on, Stopped); should it be on, it goes off on this sample like a retrigger.
    out.cpuGate = false;
    discardEdges();
    const std::int64_t fell = emittedGate ? now : gateFellAt;

    latchMidiNote(noteIndex, false);

    // R-MIDI-1: CPU Gate on at once, but not less than 2.0 ms after the last CPU Gate off (A-41).
    const std::int64_t gateOnAt = std::max(now, firstSampleAtOrAfter(static_cast<double>(fell) + 0.002 * fs));
    if (gateOnAt <= now)
        out.cpuGate = true;
    else
        schedule(gateOnAt, EdgeKind::gateOn, Owner::midi);
}

void Sequencer::midiNoteOff(int note) noexcept
{
    if (note < lowestMidiNote || note > highestMidiNote)
        return; // E-25

    const int noteIndex = note - lowestMidiNote;
    const std::uint64_t noteBit = std::uint64_t { 1 } << noteIndex;
    if ((midiHeld & noteBit) == 0)
        return;
    midiHeld &= ~noteBit;

    if (noteIndex != midiSounding)
        return; // R-MIDI-3: a held note that is not sounding is only removed

    if (midiHeld == 0)
    {
        // R-MIDI-3: the last held note: CPU Gate off on this sample (a pending CPU Gate on is
        // discarded, R-SEQ-14 a); the Slide Line stays as it is (R-SEQ-8).
        gateOffNow();
        midiSounding = -1;
        return;
    }

    // R-MIDI-3: the most recently pressed held note becomes the target as a slide start.
    int target = -1;
    std::uint32_t latest = 0;
    for (int i = 0; i < numMidiNotes; ++i)
    {
        const auto order = midiPressOrder[static_cast<std::size_t>(i)];
        if ((midiHeld & (std::uint64_t { 1 } << i)) != 0 && (target < 0 || order > latest))
        {
            target = i;
            latest = order;
        }
    }
    latchMidiNote(target, true);
}

void Sequencer::midiAllNotesOff() noexcept
{
    if (midiHeld == 0)
        return;
    gateOffNow(); // a MIDI note was sounding: CPU Gate off on this sample (R-MIDI-6, R-SEQ-14 a)
    forgetMidiNotes();
}

} // namespace vtb3
