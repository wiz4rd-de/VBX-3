#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <tmpl_test/OfflineRenderer.h>

#include <vector>

namespace
{
/** Records what the play-head reports at the start of every block. */
class PlayHeadProbe final : public juce::AudioProcessor
{
public:
    PlayHeadProbe() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)) {}

    struct Block
    {
        int numSamples = 0;
        bool hasPlayHead = false;
        bool hasPosition = false;
        bool playing = false;
        bool hasPpq = false;
        bool hasBpm = false;
        double ppq = 0.0;
        double bpm = 0.0;
        juce::int64 timeInSamples = -1;
    };
    std::vector<Block> blocks;

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        buffer.clear();
        Block b;
        b.numSamples = buffer.getNumSamples();
        if (auto* ph = getPlayHead())
        {
            b.hasPlayHead = true;
            if (const auto pos = ph->getPosition())
            {
                b.hasPosition = true;
                b.playing = pos->getIsPlaying();
                b.hasPpq = pos->getPpqPosition().hasValue();
                b.hasBpm = pos->getBpm().hasValue();
                b.ppq = pos->getPpqPosition().orFallback(0.0);
                b.bpm = pos->getBpm().orFallback(0.0);
                b.timeInSamples = pos->getTimeInSamples().orFallback(-1);
            }
        }
        blocks.push_back(b);
    }
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "PlayHeadProbe"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}
};

const auto stereoOut = tmpl_test::makeLayout({}, { juce::AudioChannelSet::stereo() });
} // namespace

TEST_CASE("OfflineRenderer: without a scripted play-head the processor has none", "[harness]")
{
    PlayHeadProbe probe;
    tmpl_test::OfflineRenderer renderer(probe, stereoOut, 48000.0, { 64 });
    renderer.render({}, {}, 128);
    REQUIRE(probe.blocks.size() == 2);
    CHECK_FALSE(probe.blocks[0].hasPlayHead);
    CHECK(renderer.getSamplesRendered() == 128);
}

TEST_CASE("OfflineRenderer: scripted play-head plays, changes tempo, jumps and stops", "[harness]")
{
    PlayHeadProbe probe;
    tmpl_test::OfflineRenderer renderer(probe, stereoOut, 48000.0, { 480 });
    tmpl_test::ScriptedPlayHead playHead;
    playHead.play(960, 120.0, 0.0);  // starts at block 2
    playHead.setTempo(1920, 60.0);   // block 4
    playHead.jump(2880, 8.0);        // block 6
    playHead.stop(3840);             // block 8
    renderer.setPlayHead(&playHead);
    renderer.render({}, {}, 4800);

    const auto& b = probe.blocks;
    REQUIRE(b.size() == 10);
    CHECK_FALSE(b[0].playing);
    CHECK(b[0].hasPpq);
    CHECK(b[0].ppq == 0.0);
    CHECK(b[2].playing);
    CHECK(b[2].ppq == Catch::Approx(0.0));
    CHECK(b[3].ppq == Catch::Approx(480.0 * 2.0 / 48000.0)); // 120 BPM = 2 quarter notes per second
    CHECK(b[4].bpm == 60.0);
    CHECK(b[4].ppq == Catch::Approx(2.0 * 960.0 / 48000.0));
    CHECK(b[5].ppq == Catch::Approx(b[4].ppq + 480.0 / 48000.0));
    CHECK(b[6].ppq == Catch::Approx(8.0));
    CHECK(b[7].ppq == Catch::Approx(8.0 + 480.0 / 48000.0));
    CHECK_FALSE(b[8].playing);
    CHECK(b[9].ppq == Catch::Approx(b[8].ppq));
    CHECK(b[3].timeInSamples == 480);
}

TEST_CASE("OfflineRenderer: play-head can report time only (Standalone) or nothing", "[harness]")
{
    PlayHeadProbe probe;
    tmpl_test::OfflineRenderer renderer(probe, stereoOut, 48000.0, { 100 });
    tmpl_test::ScriptedPlayHead playHead;
    playHead.setReport(0, tmpl_test::ScriptedPlayHead::Report::timeOnly);
    playHead.setReport(200, tmpl_test::ScriptedPlayHead::Report::nothing);
    playHead.setReport(300, tmpl_test::ScriptedPlayHead::Report::full);
    renderer.setPlayHead(&playHead);
    renderer.render({}, {}, 400);

    const auto& b = probe.blocks;
    REQUIRE(b.size() == 4);
    CHECK(b[0].hasPosition);
    CHECK_FALSE(b[0].hasPpq);
    CHECK_FALSE(b[0].hasBpm);
    CHECK(b[0].timeInSamples >= 0);
    CHECK(b[2].hasPlayHead);
    CHECK_FALSE(b[2].hasPosition);
    CHECK(b[3].hasPpq);
    CHECK(b[3].hasBpm);
}

TEST_CASE("OfflineRenderer: a position function overrides the script and the block callback sees each block",
          "[harness]")
{
    PlayHeadProbe probe;
    tmpl_test::OfflineRenderer renderer(probe, stereoOut, 48000.0, { 512 });
    tmpl_test::ScriptedPlayHead playHead;
    playHead.setPositionFunction(
        [](juce::int64 blockStart, int)
        {
            juce::AudioPlayHead::PositionInfo info;
            info.setIsPlaying(true);
            info.setBpm(120.0 + static_cast<double>(blockStart) / 48000.0);
            info.setPpqPosition(static_cast<double>(blockStart) / 1000.0);
            return juce::Optional<juce::AudioPlayHead::PositionInfo>(info);
        });
    renderer.setPlayHead(&playHead);
    std::vector<juce::int64> starts;
    renderer.setBeforeBlockCallback([&](juce::int64 start, int) { starts.push_back(start); });
    renderer.render({}, {}, 1024);
    renderer.render({}, {}, 700);

    CHECK(starts == std::vector<juce::int64> { 0, 512, 1024, 1536 });
    REQUIRE(probe.blocks.size() == 4);
    CHECK(probe.blocks[1].ppq == Catch::Approx(0.512));
    CHECK(probe.blocks[3].numSamples == 188);
}
