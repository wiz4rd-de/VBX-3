#include "Engine.h"

#include "EventOrder.h"

#include <algorithm>

namespace vbx3
{

void Engine::prepare(double sampleRate, const BlockParameters& current)
{
    const bool first = !everPrepared;
    everPrepared = true;
    hostRate = sampleRate;
    seq.prepare(sampleRate, first);
    voiceModel.prepare(sampleRate, current.voice);
}

void Engine::applyImageNow(const MemoryImage& image) noexcept
{
    seq.applyImage(image);
    appliedImageSeq = std::max(appliedImageSeq, image.seq);
}

void Engine::applyEventNow(const PanelEvent& event) noexcept
{
    seq.handlePanelEvent(event);
    appliedEventSeq = std::max(appliedEventSeq, event.seq);
}

void Engine::process(const EngineBlock& block) noexcept
{
    const int numSamples = block.numSamples;
    if (numSamples <= 0)
        return; // a block of 0 samples changes nothing (N-1)

    auto* const instrumentation = instrumentationPointer.load(std::memory_order_acquire);

    // ---- Events: those queued before the image go first, all on sample 0 -------------------------
    const int numEvents = std::min(block.numEvents, maxEventsPerBlock);
    int numBeforeImage = 0;
    for (int i = 0; i < numEvents; ++i)
    {
        auto event = block.events[i];
        if (block.image != nullptr && event.seq < block.image->seq)
        {
            // Events arrive in sequence order, so those before the image form a prefix.
            event.sampleOffset = 0;
            ++numBeforeImage;
        }
        else
        {
            event.sampleOffset = std::clamp(event.sampleOffset, 0, numSamples - 1);
        }
        ordered[static_cast<std::size_t>(i)] = event;
    }
    orderPanelEvents(ordered.data(), numBeforeImage);
    orderPanelEvents(ordered.data() + numBeforeImage, numEvents - numBeforeImage);

    // ---- Sample 0: parameters first (R-GEN-1) -----------------------------------------------------
    voiceModel.setParameters(block.parameters.voice);

    SequencerBlockInput input;
    input.numSamples = std::min(numSamples, maxSubBlock);
    input.tempo = block.parameters.tempo;
    input.sync = block.parameters.sync;
    input.mode = block.parameters.mode;
    input.trackgroup = block.parameters.trackgroup;
    input.transport = block.transport;
    seq.beginBlock(input);

    for (int i = 0; i < numBeforeImage; ++i)
        applyEventNow(ordered[static_cast<std::size_t>(i)]);

    if (block.image != nullptr)
        applyImageNow(*block.image);

    // ---- Per sample -------------------------------------------------------------------------------
    int nextEvent = numBeforeImage;
    juce::MidiBufferIterator midiIt {};
    juce::MidiBufferIterator midiEnd {};
    if (block.midi != nullptr)
    {
        midiIt = block.midi->cbegin();
        midiEnd = block.midi->cend();
    }

    ProbeFrame frame;
    VoiceHooks hooks;

    for (int i = 0; i < numSamples; ++i)
    {
        if (i > 0 && i % maxSubBlock == 0)
        {
            // N-1: the next sub-block. Its host position continues from where the previous one
            // ended (continuous play for R-CLK-2); nothing else of the block input changes.
            input.numSamples = std::min(numSamples - i, maxSubBlock);
            if (block.transport.hasPosition && block.transport.playing)
                input.transport.ppqStart =
                    block.transport.ppqStart + static_cast<double>(i) * block.transport.bpm / (60.0 * hostRate);
            seq.beginBlock(input);
        }

        while (nextEvent < numEvents && ordered[static_cast<std::size_t>(nextEvent)].sampleOffset == i)
            applyEventNow(ordered[static_cast<std::size_t>(nextEvent++)]);

        while (midiIt != midiEnd && std::min((*midiIt).samplePosition, numSamples - 1) <= i)
        {
            const auto metadata = *midiIt;
            seq.handleMidi(metadata.data, metadata.numBytes);
            ++midiIt;
        }

        VoiceOutput out;
        if (instrumentation == nullptr)
        {
            const ControlFrame control = seq.processSample(nullptr);
            out = voiceModel.process(control, nullptr, nullptr);
        }
        else
        {
            frame.sampleTime = seq.sampleTime();
            hooks = VoiceHooks {};
            instrumentation->hooksForSample(frame.sampleTime, hooks);
            const ControlFrame control = seq.processSample(&frame.seq);
            out = voiceModel.process(control, &hooks, &frame.voice);
        }

        const float cvValue = out.cvVolts * 0.1f;
        const float gateValue = out.gateVolts / 12.0f;

        for (int ch = 0; ch < block.numMainChannels; ++ch)
            block.mainChannels[ch][i] = out.main;
        if (block.cvChannel != nullptr)
            block.cvChannel[i] = cvValue;
        if (block.gateChannel != nullptr)
            block.gateChannel[i] = gateValue;

        if (instrumentation != nullptr)
        {
            frame.mainOut = out.main;
            frame.cvBus = cvValue;
            frame.gateBus = gateValue;
            instrumentation->recordSample(frame);
        }
    }
}

void Engine::fillSnapshot(Snapshot& snapshot) const noexcept
{
    if (snapshot.memoryRevision != seq.memoryRevision())
    {
        snapshot.memory = seq.memory();
        snapshot.memoryRevision = seq.memoryRevision();
    }
    snapshot.panel = seq.panelState();
    snapshot.appliedImageSeq = appliedImageSeq;
    snapshot.appliedEventSeq = appliedEventSeq;
    snapshot.sampleTime = seq.sampleTime();
    seq.fillLeds(snapshot.leds);
    seq.fillState(snapshot.state);
}

} // namespace vbx3
