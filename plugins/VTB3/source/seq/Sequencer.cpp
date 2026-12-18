#include "Sequencer.h"

namespace vtb3
{

Sequencer::Sequencer() noexcept : mem(makeDemoMemory()) {}

void Sequencer::prepare(double sampleRate, bool firstPrepare) noexcept
{
    (void) firstPrepare;
    fs = sampleRate;
    now = 0;
    held = 0;
    output = ControlFrame {};
}

void Sequencer::applyImage(const MemoryImage& image) noexcept
{
    editMemory() = image.memory;
    editPanel() = image.panel;

    if (image.kind != ImageKind::memoryAccess)
    {
        // R-STATE-2 / F-9: Stopped, controls released as cancel-releases, CPU Gate off.
        held = 0;
        output.cpuGate = false;
        output.slideLine = false;
    }
}

void Sequencer::beginBlock(const SequencerBlockInput& input) noexcept
{
    block = input;
    // Stopped: the effective Mode and Track/Group position follow the Rotaries (R-MODE-1, R-MODE-3).
    effectiveMode = input.mode;
    effectiveTrackgroup = input.trackgroup;
}

void Sequencer::handlePanelEvent(const PanelEvent& event) noexcept
{
    const auto bit = std::uint32_t { 1 } << index(event.control);
    if (event.type == PanelEventType::press)
        held |= bit;
    else
        held &= ~bit;
}

void Sequencer::handleMidi(const std::uint8_t* data, int size) noexcept
{
    (void) data;
    (void) size;
}

ControlFrame Sequencer::processSample(SequencerSampleProbes* probes) noexcept
{
    const ControlFrame frame = output;
    output.latchEvent = false;

    if (probes != nullptr)
    {
        probes->control = frame;
        probes->tickEvent = false;
        probes->tickInStep = -1;
        probes->running = false;
        probes->currentMeasure = static_cast<std::int16_t>(panel.currentMeasure);
        fillLeds(probes->leds);
    }

    ++now;
    return frame;
}

void Sequencer::fillState(SequencerState& state) const noexcept
{
    state = SequencerState {};
    state.running = false;
    state.effectiveMode = effectiveMode;
    state.submode = Submode::normal;
    state.trackgroupPosition = static_cast<std::int8_t>(effectiveTrackgroup);
    state.group = static_cast<std::int8_t>(groupOfPosition(effectiveTrackgroup));
    state.selectedSection = panel.selectedSection;
    state.selectedPattern = static_cast<std::int8_t>(panel.selectedPattern);
    state.chainEnd = static_cast<std::int8_t>(panel.chainEnd);
    state.patternPlayShift = static_cast<std::int8_t>(panel.patternPlayShift);
    state.currentMeasure = static_cast<std::int16_t>(panel.currentMeasure);
    state.playingTrack = static_cast<std::int8_t>(effectiveTrackgroup);
    state.heldControls = held;
}

void Sequencer::fillLeds(LedArray& leds) const noexcept { leds.fill(LedState::off); }

} // namespace vtb3
