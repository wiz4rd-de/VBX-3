// Template-level tests every plugin keeps (docs/ADDING_A_PLUGIN.md section 4), parameters (4.5),
// bus layouts (R-OUT-2) and latency (R-OUT-3).

#include "../source/PluginProcessor.h"
#include "support/TestController.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <tmpl_test/OfflineRenderer.h>

using Processor = VBX3AudioProcessor;
using namespace tmpl_test;
using Catch::Generators::from_range;

namespace
{
const auto stereo = juce::AudioChannelSet::stereo();
const auto mono = juce::AudioChannelSet::mono();
const auto disabled = juce::AudioChannelSet::disabled();

const auto stereoMain = makeLayout({}, { stereo, disabled });
const auto withCvGate = makeLayout({}, { stereo, stereo });

juce::RangedAudioParameter& parameter(juce::AudioProcessor& processor, const juce::String& id)
{
    for (auto* p : processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p); ranged != nullptr && ranged->getParameterID() == id)
            return *ranged;
    throw std::invalid_argument("unknown parameter " + id.toStdString());
}
} // namespace

// ---- State ---------------------------------------------------------------------------------------

TEST_CASE("VBX3: state save -> load restores identical parameters", "[state]")
{
    Processor original;
    setParameter(original, "cutoff", 0.25f);
    setParameter(original, "tuning", -0.5f);
    setParameter(original, "tempo", 133.0f);
    setParameter(original, "mode", 3.0f);
    setParameter(original, "trackgroup", 5.0f);
    const auto saved = saveState(original);

    Processor restored;
    loadState(restored, saved);

    CHECK(parameterValues(restored) == parameterValues(original));
    CHECK(saveState(restored) == saved);
}

TEST_CASE("VBX3: unversioned state (version 0) loads its parameters", "[state]")
{
    Processor processor;
    setParameter(processor, "decay", 0.9f);
    loadState(processor, stateFromXml(R"(<VBX3>
                                             <PARAM id="cutoff" value="0.25"/>
                                             <PARAM id="tempo" value="90.0"/>
                                           </VBX3>)"));

    auto& apvts = processor.getValueTreeState();
    CHECK(apvts.getRawParameterValue("cutoff")->load() == Catch::Approx(0.25f).margin(1.0e-4));
    CHECK(apvts.getRawParameterValue("tempo")->load() == Catch::Approx(90.0f).margin(1.0e-3));
    CHECK(apvts.getRawParameterValue("decay")->load() == Catch::Approx(0.5f).margin(1.0e-4)); // default
}

TEST_CASE("VBX3: invalid, foreign and newer state data is ignored", "[state]")
{
    Processor processor;
    setParameter(processor, "cutoff", 0.7f);
    const auto before = parameterValues(processor);

    const char garbage[] = "definitely not a plugin state";
    processor.setStateInformation(garbage, sizeof(garbage));
    loadState(processor, stateFromXml(R"(<SomeOtherPlugin><PARAM id="cutoff" value="0.0"/></SomeOtherPlugin>)"));
    loadState(processor, stateFromXml(R"(<VBX3 stateVersion="2"><PARAM id="cutoff" value="0.0"/></VBX3>)"));

    CHECK(parameterValues(processor) == before);
}

// ---- Bus layouts (R-OUT-2) -------------------------------------------------------------------------

TEST_CASE("VBX3: bus layouts", "[buses]")
{
    Processor processor;

    CHECK(processor.getBusCount(true) == 0);
    REQUIRE(processor.getBusCount(false) == 2);
    CHECK(processor.getBus(false, 0)->isEnabledByDefault());
    CHECK_FALSE(processor.getBus(false, 1)->isEnabledByDefault());
    CHECK(processor.getBus(false, 1)->getName() == "CV/Gate");

    CHECK(processor.checkBusesLayoutSupported(makeLayout({}, { mono, disabled })));
    CHECK(processor.checkBusesLayoutSupported(makeLayout({}, { stereo, disabled })));
    CHECK(processor.checkBusesLayoutSupported(makeLayout({}, { mono, stereo })));
    CHECK(processor.checkBusesLayoutSupported(makeLayout({}, { stereo, stereo })));

    CHECK_FALSE(processor.checkBusesLayoutSupported(makeLayout({ stereo }, { stereo, disabled })));
    CHECK_FALSE(processor.checkBusesLayoutSupported(makeLayout({ mono }, { mono, stereo })));
    CHECK_FALSE(processor.checkBusesLayoutSupported(makeLayout({}, { stereo, mono })));
    CHECK_FALSE(processor.checkBusesLayoutSupported(makeLayout({}, { juce::AudioChannelSet::create5point1(), disabled })));
    CHECK_FALSE(processor.checkBusesLayoutSupported(makeLayout({}, { disabled, stereo })));
}

// ---- Rendering -------------------------------------------------------------------------------------

TEST_CASE("VBX3: silence without notes at 44.1/48/96 kHz with odd block sizes", "[render]")
{
    const auto sampleRate = GENERATE(from_range(sampleRates));
    Processor processor;
    OfflineRenderer renderer(processor, withCvGate, sampleRate, oddBlockSizes);

    const auto output = renderer.render({}, {}, 4096);

    // Main bus: silent, and host garbage is overwritten.
    CHECK(isSilent(output, 0));
    CHECK(isSilent(output, 1));
    // CV/Gate bus: CV 2.000 V (DC operating point, A.13) and GATE 0 V.
    for (int i = 0; i < output.getNumSamples(); ++i)
    {
        REQUIRE(output.getSample(2, i) == Catch::Approx(0.2f).margin(1e-6));
        REQUIRE(output.getSample(3, i) == 0.0f);
    }
}

TEST_CASE("VBX3: mono main bus renders at every sample rate", "[render]")
{
    const auto sampleRate = GENERATE(from_range(sampleRates));
    Processor processor;
    OfflineRenderer renderer(processor, makeLayout({}, { mono, disabled }), sampleRate, oddBlockSizes);
    const auto output = renderer.render({}, {}, 2048);
    REQUIRE(output.getNumChannels() == 1);
    CHECK(isSilent(output, 0));
}

TEST_CASE("AC-R-OUT-3.1 reported latency is 0 at 44.1, 48 and 96 kHz", "[outputs]")
{
    const auto sampleRate = GENERATE(from_range(sampleRates));
    Processor processor;
    OfflineRenderer renderer(processor, stereoMain, sampleRate, { 64 });
    renderer.render({}, {}, 256);
    CHECK(processor.getLatencySamples() == 0);
}

// ---- Parameters (4.5) -------------------------------------------------------------------------------

TEST_CASE("AC-R-PAR-1.2 parameter list, ranges, defaults, version hints and value texts", "[parameters]")
{
    Processor processor;
    const auto& parameters = processor.getParameters();

    struct Expected
    {
        const char* id;
        const char* name;
        float minimum;
        float maximum;
        float defaultValue;
    };
    const Expected expected[] = {
        { "tuning", "Tuning", -1.0f, 1.0f, 0.0f },      { "cutoff", "Cutoff Freq", 0.0f, 1.0f, 0.5f },
        { "resonance", "Resonance", 0.0f, 1.0f, 0.5f }, { "envmod", "Env Mod", 0.0f, 1.0f, 0.5f },
        { "decay", "Decay", 0.0f, 1.0f, 0.5f },         { "accent", "Accent", 0.0f, 1.0f, 0.5f },
        { "volume", "Volume", 0.0f, 1.0f, 0.8f },       { "waveform", "Waveform", 0.0f, 1.0f, 0.0f },
        { "tempo", "Tempo", 40.0f, 300.0f, 120.0f },    { "sync", "Sync", 0.0f, 1.0f, 0.0f },
        { "mode", "Mode", 0.0f, 3.0f, 1.0f },           { "trackgroup", "Track/Group", 1.0f, 7.0f, 1.0f },
    };

    REQUIRE(parameters.size() == 12);
    for (int i = 0; i < 12; ++i)
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*>(parameters[i]);
        REQUIRE(p != nullptr);
        const auto& e = expected[i];
        CAPTURE(e.id);
        CHECK(p->getParameterID() == e.id);
        CHECK(p->getName(100) == e.name);
        CHECK(p->getVersionHint() == 1);
        CHECK(p->getNormalisableRange().start == e.minimum);
        CHECK(p->getNormalisableRange().end == e.maximum);
        CHECK(p->convertFrom0to1(p->getDefaultValue()) == Catch::Approx(e.defaultValue).margin(1e-5));
        CHECK(p->convertFrom0to1(p->getValue()) == Catch::Approx(e.defaultValue).margin(1e-5));
    }

    // Types.
    CHECK(dynamic_cast<juce::AudioParameterChoice*>(parameters[7]) != nullptr);
    CHECK(dynamic_cast<juce::AudioParameterChoice*>(parameters[9]) != nullptr);
    CHECK(dynamic_cast<juce::AudioParameterChoice*>(parameters[10]) != nullptr);
    CHECK(dynamic_cast<juce::AudioParameterInt*>(parameters[11]) != nullptr);
    CHECK(dynamic_cast<juce::AudioParameterChoice&>(*parameters[7]).choices == juce::StringArray { "Saw", "Square" });
    CHECK(dynamic_cast<juce::AudioParameterChoice&>(*parameters[9]).choices == juce::StringArray { "Internal", "Host" });
    CHECK(dynamic_cast<juce::AudioParameterChoice&>(*parameters[10]).choices
          == juce::StringArray { "Pattern Write", "Pattern Play", "Track Play", "Track Write" });

    // tempo: skewed range with 120 BPM at the centre, continuous.
    auto& tempo = parameter(processor, "tempo");
    CHECK(tempo.convertFrom0to1(0.5f) == Catch::Approx(120.0f).margin(0.01));
    CHECK(tempo.getNormalisableRange().interval == 0.0f);

    // Value texts.
    CHECK(parameter(processor, "cutoff").getCurrentValueAsText() == "50 %");
    CHECK(parameter(processor, "volume").getCurrentValueAsText() == "80 %");
    CHECK(parameter(processor, "tuning").getCurrentValueAsText() == "+0 ct");
    CHECK(tempo.getCurrentValueAsText() == "120.0 BPM");
    CHECK(parameter(processor, "waveform").getCurrentValueAsText() == "Saw");
    CHECK(parameter(processor, "sync").getCurrentValueAsText() == "Internal");
    CHECK(parameter(processor, "mode").getCurrentValueAsText() == "Pattern Play");
    CHECK(parameter(processor, "trackgroup").getCurrentValueAsText() == "1");

    auto& tuning = parameter(processor, "tuning");
    CHECK(tuning.getText(tuning.convertTo0to1(-1.0f), 0) == "-700 ct");
    CHECK(tuning.getText(tuning.convertTo0to1(1.0f), 0) == "+700 ct");
}

TEST_CASE("VBX3: parameter text input is parsed with or without unit; bad text changes nothing", "[parameters]")
{
    Processor processor;
    auto& cutoff = parameter(processor, "cutoff");
    auto& tuning = parameter(processor, "tuning");
    auto& tempo = parameter(processor, "tempo");
    auto& mode = parameter(processor, "mode");
    auto& waveform = parameter(processor, "waveform");
    auto& trackgroup = parameter(processor, "trackgroup");

    CHECK(cutoff.convertFrom0to1(cutoff.getValueForText("50")) == Catch::Approx(0.5f));
    CHECK(cutoff.convertFrom0to1(cutoff.getValueForText("25 %")) == Catch::Approx(0.25f));
    CHECK(cutoff.convertFrom0to1(cutoff.getValueForText(" 75% ")) == Catch::Approx(0.75f));
    CHECK(tuning.convertFrom0to1(tuning.getValueForText("-350")) == Catch::Approx(-0.5f));
    CHECK(tuning.convertFrom0to1(tuning.getValueForText("+700 ct")) == Catch::Approx(1.0f));
    CHECK(tempo.convertFrom0to1(tempo.getValueForText("120")) == Catch::Approx(120.0f).margin(0.01));
    CHECK(tempo.convertFrom0to1(tempo.getValueForText("90.5 BPM")) == Catch::Approx(90.5f).margin(0.01));
    CHECK(tempo.convertFrom0to1(tempo.getValueForText("90.5 bpm")) == Catch::Approx(90.5f).margin(0.01));
    CHECK(mode.convertFrom0to1(mode.getValueForText("track write")) == 3.0f);
    CHECK(waveform.convertFrom0to1(waveform.getValueForText("SQUARE")) == 1.0f);
    CHECK(trackgroup.convertFrom0to1(trackgroup.getValueForText("6")) == 6.0f);

    // Text that does not parse leaves the value unchanged.
    setParameter(processor, "cutoff", 0.3f);
    setParameter(processor, "mode", 2.0f);
    CHECK(cutoff.getValueForText("loud") == cutoff.getValue());
    CHECK(cutoff.getValueForText("") == cutoff.getValue());
    CHECK(cutoff.getValueForText("50 ct") == cutoff.getValue());
    CHECK(mode.getValueForText("Pattern") == mode.getValue());
    CHECK(tempo.getValueForText("fast") == tempo.getValue());
    CHECK(trackgroup.getValueForText("seven") == trackgroup.getValue());
}
