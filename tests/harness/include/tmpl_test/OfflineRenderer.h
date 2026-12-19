#pragma once

// Offline-render harness: runs a processor like a host would, without a host.
//
//   tmpl_test::OfflineRenderer renderer(processor, layout, 48000.0, tmpl_test::oddBlockSizes);
//   auto output = renderer.render(input, midi, numSamples);

#include <juce_audio_processors/juce_audio_processors.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <optional>
#include <stdexcept>
#include <vector>

namespace tmpl_test
{

inline const std::vector<double> sampleRates { 44100.0, 48000.0, 96000.0 };

/** Block sizes that change from block to block and are mostly not powers of two. */
inline const std::vector<int> oddBlockSizes { 1, 17, 333, 64, 7, 512, 129 };

/** Value written into channels that the processor has to overwrite (outputs without an input),
    as real hosts do not clear them either. */
inline constexpr float garbageSample = 0.123f;

/** Host play-head stub for OfflineRenderer, driven by a script of events at absolute sample positions
    (counted from the renderer's construction). The renderer updates it before each processBlock();
    an event applies to every block that starts at or after its sample position.

    Between events the position advances continuously while playing: ppq += bpm / 60 per second.
    Report modes: `full` (playing flag, ppq, bpm, time in samples, time signature), `timeOnly` (only
    the time in samples, as the JUCE Standalone does), `nothing` (getPosition() returns no value). */
class ScriptedPlayHead final : public juce::AudioPlayHead
{
public:
    enum class Report
    {
        full,
        timeOnly,
        nothing
    };

    struct Event
    {
        juce::int64 samplePosition = 0;
        std::optional<bool> playing;
        std::optional<double> bpm;
        std::optional<double> ppq; ///< a jump: the position at samplePosition
        std::optional<juce::AudioPlayHead::TimeSignature> timeSignature;
        std::optional<Report> report;
    };

    /** Custom position source (e.g. a tempo ramp). When set, it replaces the script: it is called
        with the block's start sample and size and its result is reported as is. */
    using PositionFunction = std::function<juce::Optional<PositionInfo>(juce::int64 blockStart, int blockSize)>;

    void addEvent(Event event)
    {
        const auto at = std::upper_bound(events.begin(), events.end(), event.samplePosition,
                                         [](juce::int64 p, const Event& e) { return p < e.samplePosition; });
        events.insert(at, std::move(event));
    }

    /** Convenience: start playing at `samplePosition` from `ppq` with `bpm`. */
    void play(juce::int64 samplePosition, double bpm, double ppq = 0.0)
    {
        addEvent({ samplePosition, true, bpm, ppq, std::nullopt, std::nullopt });
    }

    void stop(juce::int64 samplePosition) { addEvent({ samplePosition, false, {}, {}, {}, {} }); }

    void jump(juce::int64 samplePosition, double ppq) { addEvent({ samplePosition, {}, {}, ppq, {}, {} }); }

    void setTempo(juce::int64 samplePosition, double bpm) { addEvent({ samplePosition, {}, bpm, {}, {}, {} }); }

    void setReport(juce::int64 samplePosition, Report report)
    {
        addEvent({ samplePosition, {}, {}, {}, {}, report });
    }

    void setPositionFunction(PositionFunction function) { positionFunction = std::move(function); }

    /** Called by OfflineRenderer before each block. */
    void prepareBlock(juce::int64 blockStart, int blockSize, double sampleRate)
    {
        currentBlockStart = blockStart;
        currentBlockSize = blockSize;

        // Advance the continuous position to blockStart, applying events in order.
        while (nextEvent < events.size() && events[nextEvent].samplePosition <= blockStart)
        {
            const auto& e = events[nextEvent++];
            advance(e.samplePosition, sampleRate);
            if (e.playing)
                currentPlaying = *e.playing;
            if (e.bpm)
                currentBpm = *e.bpm;
            if (e.ppq)
                currentPpq = *e.ppq;
            if (e.timeSignature)
                currentTimeSignature = *e.timeSignature;
            if (e.report)
                currentReport = *e.report;
        }
        advance(blockStart, sampleRate);
    }

    juce::Optional<PositionInfo> getPosition() const override
    {
        if (positionFunction)
            return positionFunction(currentBlockStart, currentBlockSize);

        if (currentReport == Report::nothing)
            return {};

        PositionInfo info;
        info.setTimeInSamples(timeInSamples);
        if (currentReport == Report::timeOnly)
            return info;

        info.setIsPlaying(currentPlaying);
        info.setBpm(currentBpm);
        info.setPpqPosition(currentPpq);
        info.setTimeSignature(currentTimeSignature);
        return info;
    }

    double getPpq() const noexcept { return currentPpq; }
    bool isPlaying() const noexcept { return currentPlaying; }

private:
    void advance(juce::int64 toSample, double sampleRate)
    {
        const auto delta = toSample - anchorSample;
        if (delta > 0 && currentPlaying)
        {
            currentPpq += static_cast<double>(delta) * currentBpm / (60.0 * sampleRate);
            timeInSamples += delta;
        }
        anchorSample = std::max(anchorSample, toSample);
    }

    std::vector<Event> events;
    size_t nextEvent = 0;
    PositionFunction positionFunction;

    juce::int64 anchorSample = 0;
    juce::int64 currentBlockStart = 0;
    int currentBlockSize = 0;
    bool currentPlaying = false;
    double currentBpm = 120.0;
    double currentPpq = 0.0;
    juce::int64 timeInSamples = 0;
    juce::AudioPlayHead::TimeSignature currentTimeSignature {};
    Report currentReport = Report::full;
};

class OfflineRenderer
{
public:
    /** Applies the layout and prepares the processor. Throws if the layout is not supported. */
    OfflineRenderer(juce::AudioProcessor& processorToUse, const juce::AudioProcessor::BusesLayout& layout,
                    double sampleRateToUse, std::vector<int> blockSizesToUse)
        : processor(processorToUse),
          sampleRate(sampleRateToUse),
          blockSizes(std::move(blockSizesToUse))
    {
        if (blockSizes.empty())
            throw std::invalid_argument("blockSizes must not be empty");
        if (!processor.setBusesLayout(layout))
            throw std::runtime_error("bus layout not supported by the processor");

        maxBlockSize = *std::max_element(blockSizes.begin(), blockSizes.end());
        processor.setRateAndBufferSizeDetails(sampleRate, maxBlockSize);
        processor.prepareToPlay(sampleRate, maxBlockSize);
    }

    ~OfflineRenderer()
    {
        processor.releaseResources();
        if (playHead != nullptr)
            processor.setPlayHead(nullptr);
    }

    OfflineRenderer(const OfflineRenderer&) = delete;
    OfflineRenderer& operator=(const OfflineRenderer&) = delete;

    /** Renders numSamples in blocks of the configured sizes and returns all output channels (all
        buses, in process-buffer order). `input` holds all input channels of all buses in
        process-buffer order (main input first, then sidechain) and may have fewer samples or
        channels than needed: the rest is silence. MIDI timestamps are absolute sample positions
        within this call. With `useBypassedCallback`, processBlockBypassed() is called instead. */
    juce::AudioBuffer<float> render(const juce::AudioBuffer<float>& input, const juce::MidiBuffer& midi,
                                    int numSamples, bool useBypassedCallback = false)
    {
        const int numInputs = processor.getTotalNumInputChannels();
        const int numOutputs = processor.getTotalNumOutputChannels();
        const int numChannels = std::max({ numInputs, numOutputs, 1 });

        juce::AudioBuffer<float> output(numOutputs, numSamples);
        output.clear();
        juce::AudioBuffer<float> block(numChannels, maxBlockSize);
        juce::MidiBuffer blockMidi;

        for (int position = 0; position < numSamples;)
        {
            const int blockSize =
                std::min(blockSizes[nextBlockIndex++ % blockSizes.size()], numSamples - position);
            block.setSize(numChannels, blockSize, false, false, true);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                block.clear(ch, 0, blockSize);
                if (ch >= numInputs)
                    juce::FloatVectorOperations::fill(block.getWritePointer(ch), garbageSample, blockSize);
                else if (ch < input.getNumChannels() && position < input.getNumSamples())
                    block.copyFrom(ch, 0, input, ch, position,
                                   std::min(blockSize, input.getNumSamples() - position));
            }

            blockMidi.clear();
            blockMidi.addEvents(midi, position, blockSize, -position);

            if (beforeBlock)
                beforeBlock(samplesRendered, blockSize);
            if (playHead != nullptr)
                playHead->prepareBlock(samplesRendered, blockSize, sampleRate);

            if (useBypassedCallback)
                processor.processBlockBypassed(block, blockMidi);
            else
                processor.processBlock(block, blockMidi);

            for (int ch = 0; ch < numOutputs; ++ch)
                output.copyFrom(ch, position, block, ch, 0, blockSize);

            position += blockSize;
            samplesRendered += blockSize;
        }

        return output;
    }

    double getSampleRate() const noexcept { return sampleRate; }

    /** Total samples rendered since construction (the absolute position of the next block). */
    juce::int64 getSamplesRendered() const noexcept { return samplesRendered; }

    /** Installs a scripted host play-head (or removes it with nullptr). Without one, the processor's
        getPlayHead() returns null, as with no host transport at all. */
    void setPlayHead(ScriptedPlayHead* playHeadToUse)
    {
        playHead = playHeadToUse;
        processor.setPlayHead(playHead);
    }

    /** Called before each processBlock() with the block's absolute start sample and size, e.g. to
        queue events that take effect inside that block. */
    void setBeforeBlockCallback(std::function<void(juce::int64 blockStart, int blockSize)> callback)
    {
        beforeBlock = std::move(callback);
    }

    /** Re-prepares the processor (as a host does after a sample-rate or block-size change). */
    void reprepare(double newSampleRate, std::vector<int> newBlockSizes)
    {
        if (newBlockSizes.empty())
            throw std::invalid_argument("blockSizes must not be empty");
        sampleRate = newSampleRate;
        blockSizes = std::move(newBlockSizes);
        nextBlockIndex = 0;
        maxBlockSize = *std::max_element(blockSizes.begin(), blockSizes.end());
        processor.setRateAndBufferSizeDetails(sampleRate, maxBlockSize);
        processor.prepareToPlay(sampleRate, maxBlockSize);
    }

private:
    juce::AudioProcessor& processor;
    double sampleRate;
    std::vector<int> blockSizes;
    int maxBlockSize = 0;
    size_t nextBlockIndex = 0;
    juce::int64 samplesRendered = 0;
    ScriptedPlayHead* playHead = nullptr;
    std::function<void(juce::int64, int)> beforeBlock;
};

// ---- Small helpers -------------------------------------------------------------------------------

/** Sets a parameter by ID to a plain (denormalised) value, like a host automation event. */
inline void setParameter(juce::AudioProcessor& processor, const juce::String& id, float plainValue)
{
    for (auto* parameter : processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter);
            ranged != nullptr && ranged->getParameterID() == id)
        {
            ranged->setValueNotifyingHost(ranged->convertTo0to1(plainValue));
            return;
        }
    }
    throw std::invalid_argument("unknown parameter: " + id.toStdString());
}

/** All normalised parameter values, for comparing two processor instances. */
inline std::vector<float> parameterValues(juce::AudioProcessor& processor)
{
    std::vector<float> values;
    for (auto* parameter : processor.getParameters())
        values.push_back(parameter->getValue());
    return values;
}

inline juce::MemoryBlock saveState(juce::AudioProcessor& processor)
{
    juce::MemoryBlock block;
    processor.getStateInformation(block);
    return block;
}

inline void loadState(juce::AudioProcessor& processor, const juce::MemoryBlock& block)
{
    processor.setStateInformation(block.getData(), static_cast<int>(block.getSize()));
}

/** A state blob as a host would have stored it, from hand-written XML (e.g. an old format). */
inline juce::MemoryBlock stateFromXml(const juce::String& xmlText)
{
    const auto xml = juce::parseXML(xmlText);
    if (xml == nullptr)
        throw std::invalid_argument("invalid XML");
    juce::MemoryBlock block;
    juce::AudioProcessor::copyXmlToBinary(*xml, block);
    return block;
}

/** Deterministic white noise in [-0.5, 0.5]. */
inline juce::AudioBuffer<float> makeNoise(int numChannels, int numSamples, juce::int64 seed = 1234)
{
    juce::Random random(seed);
    juce::AudioBuffer<float> buffer(numChannels, numSamples);
    for (int ch = 0; ch < numChannels; ++ch)
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample(ch, i, random.nextFloat() - 0.5f);
    return buffer;
}

/** Index of the first sample whose magnitude exceeds `threshold`, or -1. */
inline int firstSampleAbove(const juce::AudioBuffer<float>& buffer, int channel, float threshold = 0.0f)
{
    const auto* data = buffer.getReadPointer(channel);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        if (std::abs(data[i]) > threshold)
            return i;
    return -1;
}

inline bool isSilent(const juce::AudioBuffer<float>& buffer, int channel, int start = 0, int end = -1)
{
    if (end < 0)
        end = buffer.getNumSamples();
    const auto* data = buffer.getReadPointer(channel);
    return std::all_of(data + start, data + end, [](float s) { return s == 0.0f; });
}

/** Exact, bit-for-bit comparison of one channel range. */
inline bool isIdentical(const juce::AudioBuffer<float>& a, int channelA, int startA,
                        const juce::AudioBuffer<float>& b, int channelB, int startB, int numSamples)
{
    return std::memcmp(a.getReadPointer(channelA, startA), b.getReadPointer(channelB, startB),
                       sizeof(float) * static_cast<size_t>(numSamples)) == 0;
}

inline juce::AudioProcessor::BusesLayout makeLayout(std::initializer_list<juce::AudioChannelSet> inputs,
                                                    std::initializer_list<juce::AudioChannelSet> outputs)
{
    juce::AudioProcessor::BusesLayout layout;
    for (const auto& set : inputs)
        layout.inputBuses.add(set);
    for (const auto& set : outputs)
        layout.outputBuses.add(set);
    return layout;
}

} // namespace tmpl_test
