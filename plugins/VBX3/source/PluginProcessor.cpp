#include "PluginProcessor.h"

#include "editor/PanelEditor.h"

#include <algorithm>
#include <cmath>

using namespace vbx3;

namespace
{
vbx3::Snapshot makeInitialSnapshot(const Engine& engine)
{
    Snapshot snapshot;
    engine.fillSnapshot(snapshot);
    return snapshot;
}
} // namespace

VBX3AudioProcessor::VBX3AudioProcessor()
    : AudioProcessor(createBusesProperties()),
      // The state type ("VBX3") is written into every saved state: never change it.
      apvts(*this, nullptr, "VBX3", params::createLayout()),
      tuningParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::tuning)),
      cutoffParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::cutoff)),
      resonanceParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::resonance)),
      envmodParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::envmod)),
      decayParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::decay)),
      accentParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::accent)),
      volumeParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::volume)),
      waveformParam(tmpl::getParameter<juce::AudioParameterChoice>(apvts, params::waveform)),
      tempoParam(tmpl::getParameter<juce::AudioParameterFloat>(apvts, params::tempo)),
      syncParam(tmpl::getParameter<juce::AudioParameterChoice>(apvts, params::sync)),
      modeParam(tmpl::getParameter<juce::AudioParameterChoice>(apvts, params::mode)),
      trackgroupParam(tmpl::getParameter<juce::AudioParameterInt>(apvts, params::trackgroup)),
      imageMailbox(std::make_unique<TripleBuffer<MemoryImage>>()),
      pendingImage(std::make_unique<MemoryImage>())
{
    {
        // The sequencer reflects the Rotary parameters from the start (Stopped).
        SequencerBlockInput input;
        const auto parameters = readParameters();
        input.mode = parameters.mode;
        input.trackgroup = parameters.trackgroup;
        input.sync = parameters.sync;
        input.tempo = parameters.tempo;
        engine.sequencer().beginBlock(input);
    }
    snapshots = std::make_unique<TripleBuffer<Snapshot>>(makeInitialSnapshot(engine));
    setLatencySamples(0); // R-OUT-3
}

VBX3AudioProcessor::~VBX3AudioProcessor() = default;

// ---- Buses (R-OUT-1, R-OUT-2) -----------------------------------------------------------------------

juce::AudioProcessor::BusesProperties VBX3AudioProcessor::createBusesProperties()
{
    // Hosts store the bus layout in their projects: bus count and order are fixed after release.
    return BusesProperties()
        .withOutput("Main", juce::AudioChannelSet::stereo(), true)
        .withOutput("CV/Gate", juce::AudioChannelSet::stereo(), false);
}

bool VBX3AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (!layouts.inputBuses.isEmpty() || layouts.outputBuses.size() != 2)
        return false;

    const auto& main = layouts.outputBuses.getReference(0);
    if (main != juce::AudioChannelSet::mono() && main != juce::AudioChannelSet::stereo())
        return false;

    const auto& cvGate = layouts.outputBuses.getReference(1);
    return cvGate.isDisabled() || cvGate == juce::AudioChannelSet::stereo();
}

// ---- Lifecycle ------------------------------------------------------------------------------------

void VBX3AudioProcessor::prepareToPlay(double sampleRate, int)
{
    const std::scoped_lock lock(nonAudioMutex);

    // Images and events that were queued but never processed are applied first, in order.
    applyQueuedItemsDirectlyLocked();

    const bool rePrepare = engine.hasBeenPrepared();
    engine.prepare(sampleRate, readParameters());
    if (rePrepare)
        resetPanelInputAfterLoad(); // E-22: controls released as cancel-releases and unlatched

    prepared = true;
    publishSnapshotLocked();
}

void VBX3AudioProcessor::releaseResources()
{
    const std::scoped_lock lock(nonAudioMutex);
    applyQueuedItemsDirectlyLocked();
    prepared = false;
    publishSnapshotLocked();
}

bool VBX3AudioProcessor::isPreparedForTesting()
{
    const std::scoped_lock lock(nonAudioMutex);
    return prepared;
}

void VBX3AudioProcessor::applyQueuedItemsDirectlyLocked()
{
    // Only called while the audio thread is not processing (prepare, release).
    PanelEvent event;
    int numEvents = 0;
    while (numEvents < Engine::maxEventsPerBlock && eventQueue.pop(event))
        blockEvents[static_cast<std::size_t>(numEvents++)] = event;

    const MemoryImage* image = imageMailbox->acquire() ? &imageMailbox->readBuffer() : nullptr;
    for (int i = 0; i < numEvents; ++i)
    {
        const auto& queued = blockEvents[static_cast<std::size_t>(i)];
        if (image != nullptr && queued.seq > image->seq)
        {
            engine.applyImageNow(*image);
            image = nullptr;
        }
        engine.applyEventNow(queued);
    }
    if (image != nullptr)
        engine.applyImageNow(*image);
}

// ---- Audio ----------------------------------------------------------------------------------------

void VBX3AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    process(buffer, midiMessages, false);
}

void VBX3AudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // R-OUT-4: everything runs as in processBlock, then the outputs are silenced.
    process(buffer, midiMessages, true);
}

BlockParameters VBX3AudioProcessor::readParameters() const noexcept
{
    BlockParameters parameters;
    parameters.voice.tuning = tuningParam.get();
    parameters.voice.cutoff = cutoffParam.get();
    parameters.voice.resonance = resonanceParam.get();
    parameters.voice.envmod = envmodParam.get();
    parameters.voice.decay = decayParam.get();
    parameters.voice.accent = accentParam.get();
    parameters.voice.volume = volumeParam.get();
    parameters.voice.waveform = static_cast<Waveform>(std::clamp(waveformParam.getIndex(), 0, 1));
    parameters.tempo = static_cast<double>(tempoParam.get());
    parameters.sync = static_cast<SyncSource>(std::clamp(syncParam.getIndex(), 0, 1));
    parameters.mode = static_cast<Mode>(std::clamp(modeParam.getIndex(), 0, 3));
    parameters.trackgroup = std::clamp(trackgroupParam.get(), 1, 7);
    return parameters;
}

TransportInfo VBX3AudioProcessor::readTransport() noexcept
{
    // R-CLK-3: no play-head, no position, or no (finite) ppq or bpm means "no transport position".
    TransportInfo transport;
    if (auto* hostPlayHead = getPlayHead())
    {
        if (const auto position = hostPlayHead->getPosition())
        {
            const auto ppq = position->getPpqPosition();
            const auto bpm = position->getBpm();
            if (ppq.hasValue() && bpm.hasValue() && std::isfinite(*ppq) && std::isfinite(*bpm))
            {
                transport.hasPosition = true;
                transport.playing = position->getIsPlaying();
                transport.ppqStart = *ppq;
                transport.bpm = *bpm;
            }
        }
    }
    return transport;
}

void VBX3AudioProcessor::process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, bool bypassed) noexcept
{
    const juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return; // not a processed block (R-CLK-2, N-1)

    // No inputs: every channel is an output and may contain garbage from the host.
    buffer.clear();

    EngineBlock block;
    block.numSamples = numSamples;
    block.parameters = readParameters();
    block.transport = readTransport();
    block.midi = &midi;

    int numEvents = 0;
    PanelEvent event;
    while (numEvents < Engine::maxEventsPerBlock && eventQueue.pop(event))
        blockEvents[static_cast<std::size_t>(numEvents++)] = event;
    block.events = blockEvents.data();
    block.numEvents = numEvents;

    if (imageMailbox->acquire())
        block.image = &imageMailbox->readBuffer();

    std::array<float*, 2> mainChannels {};
    const int numMain = std::min(getChannelCountOfBus(false, 0), 2);
    for (int ch = 0; ch < numMain; ++ch)
        mainChannels[static_cast<std::size_t>(ch)] =
            buffer.getWritePointer(getChannelIndexInProcessBlockBuffer(false, 0, ch));
    block.mainChannels = mainChannels.data();
    block.numMainChannels = numMain;

    if (getBusCount(false) > 1 && getChannelCountOfBus(false, 1) == 2)
    {
        block.cvChannel = buffer.getWritePointer(getChannelIndexInProcessBlockBuffer(false, 1, 0));
        block.gateChannel = buffer.getWritePointer(getChannelIndexInProcessBlockBuffer(false, 1, 1));
    }

    engine.process(block);

    engine.fillSnapshot(snapshots->writeBuffer());
    snapshots->publish();

    if (bypassed)
        buffer.clear();
}

// ---- Events and images ------------------------------------------------------------------------------

void VBX3AudioProcessor::pushPanelEvent(const PanelEvent& event)
{
    const std::scoped_lock lock(nonAudioMutex);
    PanelEvent numbered = event;
    numbered.seq = ++sequence;

    if (prepared)
    {
        eventQueue.push(numbered);
    }
    else
    {
        engine.applyEventNow(numbered);
        publishSnapshotLocked();
    }
}

void VBX3AudioProcessor::pushImageLocked(ImageKind kind, const Memory& memory, const PanelState& panel,
                                         bool replacePanel)
{
    // A test Memory access must not swallow the resets, nor the Panel state, of an earlier image not
    // yet applied: the newer image then carries that image's Panel state.
    PanelState panelToSend = panel;
    if (kind == ImageKind::memoryAccess && pendingImageActiveLocked())
    {
        if (pendingImage->kind != ImageKind::memoryAccess)
            kind = pendingImage->kind;
        if (!replacePanel && (kind != ImageKind::memoryAccess || pendingImage->replacePanel))
        {
            panelToSend = pendingImage->panel;
            replacePanel = true;
        }
    }

    MemoryImage& image = *pendingImage;
    image.seq = ++sequence;
    image.kind = kind;
    image.memory = memory;
    image.panel = panelToSend;
    image.replacePanel = kind != ImageKind::memoryAccess || replacePanel;
    hasPendingImage = true;

    if (prepared)
    {
        imageMailbox->writeBuffer() = image;
        imageMailbox->publish();
    }
    else
    {
        engine.applyImageNow(image);
        publishSnapshotLocked();
        hasPendingImage = false;
    }
}

void VBX3AudioProcessor::publishSnapshotLocked()
{
    // Only while the audio thread is not processing: then this thread is the snapshot writer.
    engine.fillSnapshot(snapshots->writeBuffer());
    snapshots->publish();
}

const Snapshot& VBX3AudioProcessor::latestSnapshotLocked()
{
    snapshots->acquire();
    return snapshots->readBuffer();
}

bool VBX3AudioProcessor::pendingImageActiveLocked()
{
    if (hasPendingImage && latestSnapshotLocked().appliedImageSeq >= pendingImage->seq)
        hasPendingImage = false;
    return hasPendingImage;
}

void VBX3AudioProcessor::copySnapshot(Snapshot& destination)
{
    const std::scoped_lock lock(nonAudioMutex);
    destination = latestSnapshotLocked();
    if (pendingImageActiveLocked())
    {
        destination.memory = pendingImage->memory;
        if (pendingImage->replacePanel)
            destination.panel = pendingImage->panel;
    }
}

void VBX3AudioProcessor::resetPanelInputAfterLoad()
{
    // PanelInput belongs to the message thread. From any other thread, the reset is done the next
    // time the message thread asks for the PanelInput (no callback that could outlive `this`).
    if (juce::MessageManager::existsAndIsCurrentThread())
        panelInput.resetWithoutEvents();
    else
        panelInputResetPending.store(true);
}

void VBX3AudioProcessor::resetMemory()
{
    const std::scoped_lock lock(nonAudioMutex);
    pushImageLocked(ImageKind::memoryReset, makeDemoMemory(), PanelState {});
    resetPanelInputAfterLoad();
}

void VBX3AudioProcessor::writeMemoryForTesting(const Memory& memory, const PanelState& panel)
{
    const std::scoped_lock lock(nonAudioMutex);
    pushImageLocked(ImageKind::memoryAccess, memory, panel);
}

void VBX3AudioProcessor::writeMemoryForTesting(const Memory& memory)
{
    const std::scoped_lock lock(nonAudioMutex);
    pushImageLocked(ImageKind::memoryAccess, memory, PanelState {}, false);
}

void VBX3AudioProcessor::setEditorScale(double percent) noexcept
{
    editorScale.store(std::clamp(percent, state::minEditorScale, state::maxEditorScale));
}

void VBX3AudioProcessor::setInstrumentation(Instrumentation* instrumentation) noexcept
{
    engine.setInstrumentation(instrumentation);
}

// ---- State (R-STATE-1, R-STATE-2) -------------------------------------------------------------------

void VBX3AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto data = std::make_unique<state::MemoryData>();
    {
        const std::scoped_lock lock(nonAudioMutex);
        if (pendingImageActiveLocked())
        {
            data->memory = pendingImage->memory;
            data->panel = pendingImage->replacePanel ? pendingImage->panel : latestSnapshotLocked().panel;
        }
        else
        {
            const auto& snapshot = latestSnapshotLocked();
            data->memory = snapshot.memory;
            data->panel = snapshot.panel;
        }
    }
    data->editorScale = editorScale.load();
    state::writeState(apvts, *data, destData);
}

void VBX3AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto decoded = std::make_unique<state::MemoryData>();
    juce::ValueTree tree;
    const auto result = state::readState(data, sizeInBytes, apvts.state.getType(), tree, *decoded);
    if (result == state::ReadResult::rejected)
        return;

    apvts.replaceState(tree);

    if (result == state::ReadResult::complete)
    {
        editorScale.store(decoded->editorScale);
        const std::scoped_lock lock(nonAudioMutex);
        pushImageLocked(ImageKind::stateLoad, decoded->memory, decoded->panel);
        resetPanelInputAfterLoad();
    }
}

// ---- Editor -------------------------------------------------------------------------------------------

juce::AudioProcessorEditor* VBX3AudioProcessor::createEditor()
{
    return new vbx3::editor::PanelEditor(*this); // spec 5, 11
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VBX3AudioProcessor();
}
