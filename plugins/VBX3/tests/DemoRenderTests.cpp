// Listening reference (KICKOFF "How to work" step 6): renders the demo content offline through the
// harness into docs/vbx3/demo.wav. Hidden test, so the `unit` discovery skips it; run it with
//
//   build/linux-release/plugins/VBX3/VBX3Tests "[.demo]"
//
// A fresh instance (all defaults, sync Internal, tempo 120, CV/Gate bus disabled), RUN/STOP pressed
// on sample 0: the demo Pattern I-A-1 Running in Pattern Play for 8 bars. The first Tick comes 10 ms
// after the run start (R-CLK-1), so 8 bars at 120 BPM are 16 s + 10 ms. 48 kHz, 16-bit stereo, written
// with juce::WavAudioFormat. The main output is already in the R-OUT-1 scale (1.0 = 6.5 V), which is
// the WAV full scale; the test requires it to stay within +-1 so nothing clips.
//
// The output path is docs/vbx3/demo.wav in the source tree; the environment variable VBX3_DEMO_WAV
// overrides it.

#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdlib>

using namespace vbx3;
using namespace vbx3::test;

namespace
{
juce::File demoWavFile()
{
    if (const char* overridePath = std::getenv("VBX3_DEMO_WAV"); overridePath != nullptr && *overridePath != 0)
        return juce::File::getCurrentWorkingDirectory().getChildFile(overridePath);
    return juce::File(VBX3_DEMO_WAV_PATH);
}
} // namespace

TEST_CASE("VBX3: render the demo content to docs/vbx3/demo.wav", "[.demo]")
{
    constexpr double sampleRate = 48000.0;
    constexpr int startDelaySamples = 480;                                      // 10 ms (R-CLK-1)
    constexpr int barSamples = static_cast<int>(sampleRate * 2.0);             // 16 Steps at 120 BPM
    constexpr int totalSamples = startDelaySamples + 8 * barSamples;           // 768480

    ControllerOptions options;
    options.sampleRate = sampleRate;
    options.cvGateBus = false;
    TestController controller(options);

    REQUIRE(controller.processor().getTotalNumOutputChannels() == 2);
    controller.press(Control::runStop, 0);
    const auto output = controller.render(totalSamples);
    REQUIRE(output.getNumChannels() == 2);
    REQUIRE(output.getNumSamples() == totalSamples);

    const auto state = controller.state();
    CHECK(state.running);
    CHECK(state.effectiveMode == Mode::patternPlay);
    CHECK(state.playingGroup == 0); // I-A-1, the demo Pattern
    CHECK(state.playingSection == Section::A);
    CHECK(state.playingNumber == 1);

    // Non-silent, no clipping, both channels identical (R-OUT-1), finite.
    float peak = 0.0f;
    bool identical = true;
    bool finite = true;
    for (int i = 0; i < totalSamples; ++i)
    {
        const float left = output.getSample(0, i);
        const float right = output.getSample(1, i);
        finite = finite && std::isfinite(left);
        identical = identical && (left == right);
        peak = std::max(peak, std::abs(left));
    }
    double sumSquares = 0.0;
    for (int i = 0; i < totalSamples; ++i)
        sumSquares += static_cast<double>(output.getSample(0, i)) * output.getSample(0, i);
    const double rms = std::sqrt(sumSquares / totalSamples);
    CAPTURE(peak, rms);
    CHECK(finite);
    CHECK(identical);
    CHECK(peak > 0.05f);
    CHECK(peak <= 1.0f);
    CHECK(rms > 0.01);

    // Every bar sounds: each 2 s window after the start delay has a clear level.
    for (int bar = 0; bar < 8; ++bar)
    {
        float barPeak = 0.0f;
        for (int i = startDelaySamples + bar * barSamples; i < startDelaySamples + (bar + 1) * barSamples; ++i)
            barPeak = std::max(barPeak, std::abs(output.getSample(0, i)));
        CAPTURE(bar, barPeak);
        CHECK(barPeak > 0.05f);
    }

    const auto file = demoWavFile();
    REQUIRE(file.getParentDirectory().createDirectory().wasOk());
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(file);
    REQUIRE(static_cast<juce::FileOutputStream*>(stream.get())->openedOk());

    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions {}
                                   .withSampleRate(sampleRate)
                                   .withNumChannels(2)
                                   .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, writerOptions);
    REQUIRE(writer != nullptr);
    REQUIRE(writer->writeFromAudioSampleBuffer(output, 0, totalSamples));
    writer.reset();

    // Read it back: same length, format and (within 16-bit quantisation) the same signal.
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    REQUIRE(reader != nullptr);
    CHECK(reader->sampleRate == sampleRate);
    CHECK(reader->numChannels == 2);
    CHECK(reader->bitsPerSample == 16);
    CHECK(reader->lengthInSamples == totalSamples);
    juce::AudioBuffer<float> readBack(2, totalSamples);
    REQUIRE(reader->read(&readBack, 0, totalSamples, 0, true, true));
    float maxError = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < totalSamples; ++i)
            maxError = std::max(maxError, std::abs(readBack.getSample(ch, i) - output.getSample(ch, i)));
    CAPTURE(maxError);
    CHECK(maxError <= 1.0f / 32768.0f + 1e-6f);
    INFO("wrote " << file.getFullPathName());
    SUCCEED();
}
