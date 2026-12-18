#pragma once

#include "Parameters.h"
#include "core/Instrumentation.h"
#include "engine/Engine.h"
#include "engine/PanelEventQueue.h"
#include "engine/PanelInput.h"
#include "engine/Snapshot.h"
#include "engine/TripleBuffer.h"
#include "seq/MemoryImage.h"
#include "state/StateCodec.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>

/** VTB3: bass line synthesizer with step sequencer (docs/vtb3/SPEC.md).

    Threading (N-14): the audio thread owns the live Memory and Panel state inside the Engine's
    sequencer. Panel events arrive through a lock-free queue, Memory images (state load, Memory
    Reset, test Memory access) through a lock-free mailbox; both carry one shared sequence number.
    After each block the audio thread publishes a Snapshot through a lock-free triple buffer. All
    non-audio entry points are serialised by `nonAudioMutex`, which the audio thread never takes.
    While not prepared (E-28) they act on the Engine directly. */
class VTB3AudioProcessor : public juce::AudioProcessor, private vtb3::PanelEventSink
{
public:
    static constexpr int stateVersion = vtb3::state::currentVersion;

    VTB3AudioProcessor();
    ~VTB3AudioProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return apvts; }

    // ---- Panel (message thread) ---------------------------------------------------------------------

    /** Hold logic of spec 5.2. The editor and the test controller drive the Panel through it. */
    vtb3::PanelInput& getPanelInput() noexcept
    {
        if (panelInputResetPending.exchange(false))
            panelInput.resetWithoutEvents();
        return panelInput;
    }

    /** Memory Reset confirmed (F-9 step 3). */
    void resetMemory();

    /** Editor scale in percent, 50..200 (4.4). Saved with the state; not changed by Memory Reset. */
    double getEditorScale() const noexcept { return editorScale.load(); }
    void setEditorScale(double percent) noexcept;

    /** The latest published snapshot (LEDs, state Probes, Memory). While a Memory image is pending,
        its Memory and Panel state replace the snapshot's (N-14). */
    void copySnapshot(vtb3::Snapshot& destination);

    // ---- Test interface (N-8, N-13) -----------------------------------------------------------------

    /** Probes and Hooks. Set while no block is being processed; null to remove. */
    void setInstrumentation(vtb3::Instrumentation* instrumentation) noexcept;

    /** Memory access (N-13 item 3): replaces Memory and Panel state at the next block start without
        any other effect (R-TR-8 still keeps the current Measure inside the Run-on Limit). */
    void writeMemoryForTesting(const vtb3::Memory& memory, const vtb3::PanelState& panel);
    /** Memory access that replaces Memory only; the sequencer's Panel state is kept. */
    void writeMemoryForTesting(const vtb3::Memory& memory);

    bool isPreparedForTesting();

private:
    static BusesProperties createBusesProperties();

    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, bool bypassed) noexcept;
    vtb3::BlockParameters readParameters() const noexcept;
    vtb3::TransportInfo readTransport() noexcept;

    void pushPanelEvent(const vtb3::PanelEvent& event) override;

    // Callers hold nonAudioMutex.
    void pushImageLocked(vtb3::ImageKind kind, const vtb3::Memory& memory, const vtb3::PanelState& panel,
                         bool replacePanel = true);
    void publishSnapshotLocked();
    const vtb3::Snapshot& latestSnapshotLocked();
    bool pendingImageActiveLocked();
    void applyQueuedItemsDirectlyLocked();
    void resetPanelInputAfterLoad();

    juce::AudioProcessorValueTreeState apvts;
    juce::AudioParameterFloat& tuningParam;
    juce::AudioParameterFloat& cutoffParam;
    juce::AudioParameterFloat& resonanceParam;
    juce::AudioParameterFloat& envmodParam;
    juce::AudioParameterFloat& decayParam;
    juce::AudioParameterFloat& accentParam;
    juce::AudioParameterFloat& volumeParam;
    juce::AudioParameterChoice& waveformParam;
    juce::AudioParameterFloat& tempoParam;
    juce::AudioParameterChoice& syncParam;
    juce::AudioParameterChoice& modeParam;
    juce::AudioParameterInt& trackgroupParam;

    // Audio-thread side (and message thread while not prepared).
    vtb3::Engine engine;
    std::array<vtb3::PanelEvent, static_cast<std::size_t>(vtb3::Engine::maxEventsPerBlock)> blockEvents {};

    // Cross-thread.
    vtb3::PanelEventQueue eventQueue;
    std::unique_ptr<vtb3::TripleBuffer<vtb3::MemoryImage>> imageMailbox;
    std::unique_ptr<vtb3::TripleBuffer<vtb3::Snapshot>> snapshots;
    std::atomic<double> editorScale { vtb3::state::defaultEditorScale };
    std::atomic<bool> panelInputResetPending { false };

    // Non-audio side, guarded by nonAudioMutex.
    std::recursive_mutex nonAudioMutex;
    bool prepared = false;
    std::uint64_t sequence = 0;
    std::unique_ptr<vtb3::MemoryImage> pendingImage;
    bool hasPendingImage = false;

    vtb3::PanelInput panelInput { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VTB3AudioProcessor)
};
