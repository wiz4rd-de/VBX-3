// Aliasing regression test of the template (AudioPluginsCore tmpl_test/Aliasing.h), run through the
// processor: a held MIDI note, the filter wide open, the whole output spectrum checked for energy
// that is neither the fundamental nor one of its harmonics below Nyquist.
//
// The envelopes are frozen 50 ms after the note starts (Hook H4, as in AC-N-4.1): a decaying tone
// spreads energy around every harmonic, which the measurement would count as aliasing.
//
// This complements AC-N-4.1 (VoiceOutputTests.cpp), which checks the spec's own N-4 criterion
// (strongest single spur, -60 dB). The template check sums all non-harmonic power instead.

#include "../source/PluginProcessor.h"
#include "../source/Parameters.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <tmpl_test/Aliasing.h>
#include <tmpl_test/OfflineRenderer.h>

using namespace tmpl_test;

namespace
{
/** VBX-3's own limit instead of the template default (-90 dB): measured -67.2 to -82.6 dB (square,
    note 76, 44.1 kHz is the worst case), which meets the spec's N-4 (-60 dB, strongest spur). The
    limit sits just below that, so it catches a regression in the anti-aliasing (a naive oscillator
    reaches about -10 dB) without asking for more than the spec. DECISIONS.md D-ALIAS-1. */
constexpr double vbx3AliasingLimitDb = -65.0;

void setParameter(juce::AudioProcessor& processor, const juce::ParameterID& id, float normalised)
{
    for (auto* p : processor.getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*>(p); withId != nullptr
            && withId->getParameterID() == id.getParamID())
        {
            withId->setValueNotifyingHost(normalised);
            return;
        }
    FAIL("no parameter " << id.getParamID());
}

/** Hook H4: freeze the envelopes once the note has settled into a steady tone. */
struct FreezeEnvelopes final : vbx3::Instrumentation
{
    std::int64_t fromSample = 0;
    void hooksForSample(std::int64_t sampleTime, vbx3::VoiceHooks& hooks) noexcept override
    {
        hooks.freezeEnvelopes = sampleTime >= fromSample;
    }
};

juce::AudioProcessor::BusesLayout mainStereo()
{
    juce::AudioProcessor::BusesLayout layout;
    layout.outputBuses.add(juce::AudioChannelSet::stereo());
    layout.outputBuses.add(juce::AudioChannelSet::disabled());
    return layout;
}
} // namespace

TEST_CASE("Template aliasing check: high MIDI notes do not alias", "[render][aliasing]")
{
    const auto sampleRate = GENERATE(44100.0, 48000.0);
    const int note = GENERATE(52, 64, 76); // E3, E4 and the highest note VBX-3 plays (R-MIDI-1)
    const float waveform = GENERATE(0.0f, 1.0f); // saw, square

    VBX3AudioProcessor processor;
    setParameter(processor, vbx3::params::waveform, waveform);
    setParameter(processor, vbx3::params::cutoff, 1.0f);
    setParameter(processor, vbx3::params::envmod, 0.0f);
    setParameter(processor, vbx3::params::resonance, 0.0f);
    setParameter(processor, vbx3::params::decay, 1.0f);

    FreezeEnvelopes freeze;
    freeze.fromSample = static_cast<std::int64_t>(0.05 * sampleRate);
    processor.setInstrumentation(&freeze);

    const auto result = measureInstrumentAliasing(processor, mainStereo(), sampleRate, note, 0.5f);

    processor.setInstrumentation(nullptr);

    CAPTURE(sampleRate, note, waveform, result.describe());
    CHECK(result.aliasingDb < vbx3AliasingLimitDb);
}
