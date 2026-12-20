// R-STATE-1, R-STATE-2, N-9, N-14: plugin state format, validation and threading.

#include "SeqTestSupport.h"
#include "support/Fixtures.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>

using namespace vbx3;
using namespace vbx3::test;
using namespace tmpl_test;

namespace
{
/** Edits of AC-R-STATE-1.1: Patterns in two Groups, a Track, D.C. and Segno, Section B, Chain 5 to 7,
    Shift 4, current Measure 9. */
void applyEdits(Memory& m, PanelState& p)
{
    m.pattern(0, Section::A, 2) = fixtures::d2();
    m.pattern(2, Section::B, 7) = fixtures::d8();
    m.measure(3, 1) = Measure { Section::B, 4, 3 };
    m.measure(3, 2) = Measure { Section::A, 8, 12 };
    m.track(3).dcMeasure = 2;
    m.track(3).segnoMeasure = 2;
    m.track(1).dcMeasure = 17;
    m.track(1).segnoMeasure = 9;
    p.selectedSection = Section::B;
    p.selectedPattern = 5;
    p.chainEnd = 7;
    p.patternPlayShift = 4;
    p.currentMeasure = 9;
}

void setNonDefaultParameters(juce::AudioProcessor& processor)
{
    setParameter(processor, "tuning", 0.25f);
    setParameter(processor, "cutoff", 0.1f);
    setParameter(processor, "resonance", 0.9f);
    setParameter(processor, "envmod", 0.2f);
    setParameter(processor, "decay", 0.3f);
    setParameter(processor, "accent", 0.7f);
    setParameter(processor, "volume", 0.6f);
    setParameter(processor, "waveform", 1.0f);
    setParameter(processor, "tempo", 98.5f);
    setParameter(processor, "sync", 1.0f);
    setParameter(processor, "mode", 3.0f);
    setParameter(processor, "trackgroup", 4.0f);
}

std::unique_ptr<juce::XmlElement> stateXml(const juce::MemoryBlock& block)
{
    return juce::AudioProcessor::getXmlFromBinary(block.getData(), static_cast<int>(block.getSize()));
}

juce::MemoryBlock withoutMemoryElement(const juce::MemoryBlock& block)
{
    auto xml = stateXml(block);
    REQUIRE(xml != nullptr);
    xml->deleteAllChildElementsWithTagName("VBX3Memory");
    juce::MemoryBlock result;
    juce::AudioProcessor::copyXmlToBinary(*xml, result);
    return result;
}

juce::MemoryBlock editedState(const std::function<void(juce::XmlElement& memoryElement)>& edit)
{
    TestController c;
    c.editMemory(applyEdits);
    auto xml = stateXml(saveState(c.processor()));
    auto* memory = xml->getChildByName("VBX3Memory");
    REQUIRE(memory != nullptr);
    edit(*memory);
    juce::MemoryBlock result;
    juce::AudioProcessor::copyXmlToBinary(*xml, result);
    return result;
}

Memory expectedEditedMemory()
{
    Memory m = makeDemoMemory();
    PanelState p;
    applyEdits(m, p);
    return m;
}

PanelState expectedEditedPanel()
{
    Memory m = makeDemoMemory();
    PanelState p;
    applyEdits(m, p);
    return p;
}
} // namespace

TEST_CASE("AC-R-STATE-1.1 parameters, Memory, Panel state and editor scale survive save and load", "[state]")
{
    TestController original;
    original.editMemory(applyEdits);
    setNonDefaultParameters(original.processor());
    original.setEditorScale(150.0);
    original.render(256); // the image is applied on the audio thread and acknowledged

    const auto saved = saveState(original.processor());

    // Type and version.
    const auto xml = stateXml(saved);
    REQUIRE(xml != nullptr);
    CHECK(xml->getTagName() == "VBX3");
    CHECK(xml->getIntAttribute("stateVersion") == 1);
    CHECK(xml->getChildByName("VBX3Memory") != nullptr);

    SECTION("into a new, prepared instance")
    {
        TestController restored;
        loadState(restored.processor(), saved);
        restored.render(64);
        CHECK(parameterValues(restored.processor()) == parameterValues(original.processor()));
        CHECK(restored.memory() == expectedEditedMemory());
        CHECK(restored.panel() == expectedEditedPanel());
        CHECK(restored.processor().getEditorScale() == 150.0);
        CHECK(saveState(restored.processor()) == saved);
        CHECK(saveState(restored.processor()) == saveState(restored.processor()));
    }

    SECTION("into a new instance that was never prepared")
    {
        VBX3AudioProcessor restored;
        loadState(restored, saved);
        CHECK(parameterValues(restored) == parameterValues(original.processor()));
        CHECK(restored.getEditorScale() == 150.0);
        CHECK(saveState(restored) == saved);
    }

    SECTION("before the audio thread has applied the image (pending image, N-14)")
    {
        TestController restored;
        loadState(restored.processor(), saved);
        CHECK(saveState(restored.processor()) == saved);
        CHECK(restored.memory() == expectedEditedMemory());
    }
}

TEST_CASE("AC-R-STATE-2.1 random bytes, a foreign state and a newer version change nothing", "[state]")
{
    TestController c;
    c.editMemory(applyEdits);
    setNonDefaultParameters(c.processor());
    c.render(64);
    const auto before = saveState(c.processor());

    juce::Random random(42);
    juce::MemoryBlock noise(1024);
    for (size_t i = 0; i < noise.getSize(); ++i)
        noise[i] = static_cast<char>(random.nextInt(256));
    loadState(c.processor(), noise);

    // The template's ExampleSynth state.
    loadState(c.processor(), stateFromXml(R"(<ExampleSynth stateVersion="1"><PARAM id="gain" value="-3.0"/>
                                                <PARAM id="attack" value="10.0"/></ExampleSynth>)"));

    // A VBX3 state with version 2 (otherwise valid).
    auto newer = stateXml(saveState(TestController().processor()));
    newer->setAttribute("stateVersion", 2);
    juce::MemoryBlock newerBlock;
    juce::AudioProcessor::copyXmlToBinary(*newer, newerBlock);
    loadState(c.processor(), newerBlock);

    c.render(64);
    CHECK(saveState(c.processor()) == before);
}

TEST_CASE("AC-R-STATE-2.1 a state without the Memory element loads the parameters only", "[state]")
{
    TestController fresh;
    setParameter(fresh.processor(), "cutoff", 0.15f);
    setParameter(fresh.processor(), "tempo", 77.0f);
    const auto parametersOnly = withoutMemoryElement(saveState(fresh.processor()));

    TestController c;
    c.editMemory(applyEdits);
    c.setEditorScale(175.0);
    c.render(64);
    loadState(c.processor(), parametersOnly);
    c.render(64);

    CHECK(parameterValues(c.processor()) == parameterValues(fresh.processor()));
    CHECK(c.memory() == expectedEditedMemory());
    CHECK(c.panel() == expectedEditedPanel());
    CHECK(c.processor().getEditorScale() == 175.0);
}

TEST_CASE("AC-R-STATE-2.2 a VBX3Memory element with invalid content is rejected as a whole", "[state]")
{
    const auto truncated = editedState(
        [](juce::XmlElement& memory)
        {
            const auto value = memory.getStringAttribute("p05");
            memory.setAttribute("p05", value.dropLastCharacters(4));
        });
    const auto dcOutOfRange = editedState(
        [](juce::XmlElement& memory)
        {
            // Track 1 bytes: 64 Measures x 3, then D.C. (2 bytes LE), then Segno.
            juce::MemoryOutputStream stream;
            REQUIRE(juce::Base64::convertFromBase64(stream, memory.getStringAttribute("t1")));
            juce::MemoryBlock bytes(stream.getData(), stream.getDataSize());
            bytes[192] = static_cast<char>(300 & 0xff);
            bytes[193] = static_cast<char>(300 >> 8);
            memory.setAttribute("t1", juce::Base64::toBase64(bytes.getData(), bytes.getSize()));
        });
    const auto scaleOutOfRange = editedState([](juce::XmlElement& memory) { memory.setAttribute("editorScale", "250"); });
    const auto missingTrack = editedState([](juce::XmlElement& memory) { memory.removeAttribute("t7"); });

    for (const auto* bad : { &truncated, &dcOutOfRange, &scaleOutOfRange, &missingTrack })
    {
        TestController c;
        Memory edited = makeDemoMemory();
        edited.pattern(3, Section::B, 8) = fixtures::d5();
        c.writePattern(3, Section::B, 8, fixtures::d5());
        setParameter(c.processor(), "cutoff", 0.33f);
        c.render(64);
        const auto before = saveState(c.processor());

        loadState(c.processor(), *bad);
        c.render(64);

        CHECK(saveState(c.processor()) == before);
        CHECK(c.memory() == edited);
    }
}

TEST_CASE("AC-N-9.1 a state with every Pattern and Measure edited is at most 64 KiB and loads fast", "[state]")
{
    TestController c;
    c.editMemory(
        [](Memory& m, PanelState& p)
        {
            for (auto& pattern : m.patterns)
            {
                pattern = fixtures::d4();
                pattern.stepMode = StepMode::triplet;
                pattern.stepCount = 15;
                for (auto& entry : pattern.pitch)
                    entry = PitchEntry { 12, true, true, true, true };
            }
            for (auto& measure : m.measures)
                measure = Measure { Section::B, 8, 12 };
            for (int track = 1; track <= numTracks; ++track)
                m.track(track) = TrackMarkers { static_cast<std::uint16_t>(runOnLimit(track)),
                                                static_cast<std::uint16_t>(runOnLimit(track)) };
            p = PanelState { Section::B, 5, 8, 256, 12 };
        });
    setNonDefaultParameters(c.processor());
    c.setEditorScale(200.0);
    c.render(64);

    const auto saved = saveState(c.processor());
    CHECK(saved.getSize() <= 65536);

    TestController target;
    const auto start = std::chrono::steady_clock::now();
    loadState(target.processor(), saved);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    if (wallClockLimitsApply())
        CHECK(elapsed <= std::chrono::milliseconds(50));

    target.render(64);
    CHECK(target.memory() == c.memory());
    CHECK(saveState(target.processor()) == saved);
}

TEST_CASE("AC-N-14.1 set and get state on a never-prepared instance without processBlock", "[state][threading]")
{
    TestController source;
    source.editMemory(applyEdits);
    setNonDefaultParameters(source.processor());
    source.render(64);
    const auto edited = saveState(source.processor());

    VBX3AudioProcessor processor; // never prepared
    REQUIRE_FALSE(processor.isPreparedForTesting());

    const auto start = std::chrono::steady_clock::now();
    loadState(processor, edited);
    const auto setDone = std::chrono::steady_clock::now();
    const auto returned = saveState(processor);
    const auto getDone = std::chrono::steady_clock::now();

    CHECK(returned == edited);
    if (wallClockLimitsApply())
    {
        CHECK(setDone - start <= std::chrono::milliseconds(50));
        CHECK(getDone - setDone <= std::chrono::milliseconds(50));
    }
}

namespace
{
/** Loads `state` at the next block start and checks R-STATE-2 for a sounding sequencer: Stopped, Normal,
    nothing held or latched, CPU Gate off on the load sample, output below 1e-3 from 500 ms later on. */
void checkLoadStopsAndSilences(TestController& c, SeqRecorder& r, const juce::MemoryBlock& state)
{
    const auto loadSample = c.now();
    REQUIRE(r.at(loadSample - 1).gate);
    loadState(c.processor(), state);
    c.render(64);
    CHECK_FALSE(r.at(loadSample).gate);
    c.renderUntil(loadSample + c.samples(0.5));
    const auto tail = c.render(48000);
    c.setInstrumentation(nullptr);

    const auto s = c.state();
    CHECK_FALSE(s.running);
    CHECK(s.submode == Submode::normal);
    CHECK(s.heldControls == 0);
    for (int i = 0; i < numControls; ++i)
    {
        CAPTURE(i);
        CHECK_FALSE(c.processor().getPanelInput().isLatched(controlFromIndex(i)));
        CHECK_FALSE(c.processor().getPanelInput().isHeld(controlFromIndex(i)));
    }
    for (std::int64_t t = loadSample; t < c.now(); ++t)
        if (r.at(t).gate)
        {
            FAIL_CHECK("CPU Gate on after the load at sample " << t);
            break;
        }
    float peak = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < tail.getNumSamples(); ++i)
            peak = std::max(peak, std::abs(tail.getSample(ch, i)));
    CHECK(peak < 1e-3f);
}
} // namespace

TEST_CASE("AC-R-STATE-2.1 a load while Running with RUN/STOP latched stops and releases", "[state][seq]")
{
    const auto freshState = saveState(TestController().processor());
    TestController c;
    SeqRecorder r(48000 * 3);
    c.setInstrumentation(&r);
    c.latch(Control::runStop, 1024);
    // Demo Step 1 is a Note: CPU Gate is on during the first Step after its on-window.
    c.renderUntil(1024 + 480 + 1024);
    REQUIRE(c.state().running);
    REQUIRE(c.processor().getPanelInput().isLatched(Control::runStop));
    checkLoadStopsAndSilences(c, r, freshState);
}

TEST_CASE("AC-R-STATE-2.1 a load in Pitch Submode with a latched sounding Note Key stops the sound", "[state][seq]")
{
    const auto freshState = saveState(TestController().processor());
    TestController c;
    setMode(c, Mode::patternWrite);
    SeqRecorder r(48000 * 3);
    c.setInstrumentation(&r);
    c.press(Control::pitchMode, 500);
    c.latch(Control::noteA, 1000);
    c.renderUntil(4096);
    REQUIRE(c.state().submode == Submode::pitch);
    REQUIRE(c.processor().getPanelInput().isLatched(Control::noteA));
    checkLoadStopsAndSilences(c, r, freshState);
    CHECK(c.state().effectiveMode == Mode::patternPlay); // the Fresh state's `mode`
}

TEST_CASE("AC-F-11.1 a host session saves and restores through get/setStateInformation", "[state][seq][flow]")
{
    TestController a;
    a.editMemory(applyEdits);
    setNonDefaultParameters(a.processor());
    a.setEditorScale(150.0);
    a.render(64);
    const auto saved = saveState(a.processor());

    TestController b;
    b.press(Control::runStop, 1024);
    b.renderUntil(4800);
    REQUIRE(b.state().running);
    loadState(b.processor(), saved);
    b.render(640);
    CHECK(b.memory() == expectedEditedMemory());
    CHECK(b.panel() == expectedEditedPanel());
    CHECK(b.processor().getEditorScale() == 150.0);
    CHECK(saveState(b.processor()) == saved);
    CHECK_FALSE(b.state().running);
    CHECK(b.state().submode == Submode::normal);
}
