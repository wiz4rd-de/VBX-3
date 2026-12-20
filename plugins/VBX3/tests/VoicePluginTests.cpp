// Voice criteria through the processor with the real sequencer (plugin-level variants).
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.
//
// The Voice-only tests (VoiceEnvelopeTests.cpp, VoiceOutputTests.cpp) drive vbx3::Voice with
// synthesised ControlFrames (DECISIONS.md D-V-5). The tests here play the same material through
// TestController: Patterns written with the test Memory access, RUN/STOP pressed through PanelInput,
// the Probes read from the Instrumentation (N-8). Host blocks larger than 8192 samples run as
// sub-blocks (N-1, DECISIONS.md D-9).

#include "VoiceChecks.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstring>
#include <random>

using namespace vbx3;
using namespace vbx3::test;
using namespace vbx3::test::voice;

namespace
{
constexpr std::int64_t runAt = 480; ///< RUN/STOP press of the plugin-level renders

/** One plugin-level render: main output channel 0, and the Probes if recorded. */
struct PluginRender
{
    std::vector<float> main;
    std::vector<ProbeFrame> frames;
};

struct PluginSetup
{
    double sampleRate = 48000.0;
    std::vector<int> blockSizes { 64 };
    std::vector<std::pair<juce::String, float>> initialParameters;
    const Pattern* pattern = nullptr; ///< written into I-A-1 (the Fresh selection); null = demo Pattern
    bool hostSync = false;            ///< Sync Host with the transport playing from sample 0 at 120 BPM
    bool recordProbes = false;
};

/** Fresh instance, the Pattern Running from `runAt` (sync Internal) or from the transport start (Host). */
PluginRender renderPlugin(const PluginSetup& setup, double seconds)
{
    ControllerOptions options;
    options.sampleRate = setup.sampleRate;
    options.blockSizes = setup.blockSizes;
    options.initialParameters = setup.initialParameters;
    TestController c(options);
    if (setup.pattern != nullptr)
        c.writePattern(0, Section::A, 1, *setup.pattern);
    if (setup.hostSync)
    {
        c.setParameter(params::sync, 1.0f);
        c.playHead().play(0, 120.0, 0.0);
    }
    else
    {
        c.press(Control::runStop, runAt);
    }

    const auto total = static_cast<int>(std::llround(seconds * setup.sampleRate));
    std::unique_ptr<ProbeRecorder> probes;
    if (setup.recordProbes)
    {
        probes = std::make_unique<ProbeRecorder>(static_cast<std::size_t>(total));
        c.setInstrumentation(probes.get());
    }
    const auto out = c.render(total);
    c.setInstrumentation(nullptr);

    PluginRender result;
    result.main.assign(out.getReadPointer(0), out.getReadPointer(0) + out.getNumSamples());
    if (probes != nullptr)
        result.frames = probes->all();
    return result;
}

double maxDifference(const std::vector<float>& a, const std::vector<float>& b)
{
    REQUIRE(a.size() == b.size());
    double d = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
        d = std::max(d, std::abs(static_cast<double>(a[i]) - static_cast<double>(b[i])));
    return d;
}

double peakOf(const std::vector<float>& s)
{
    double p = 0.0;
    for (const float x : s)
        p = std::max(p, std::abs(static_cast<double>(x)));
    return p;
}

std::vector<double> probe(const std::vector<ProbeFrame>& frames, float VoiceProbes::*member)
{
    std::vector<double> out;
    out.reserve(frames.size());
    for (const auto& f : frames)
        out.push_back(static_cast<double>(f.voice.*member));
    return out;
}

/** Samples on which CPU Gate rises (the Voice's triggers). */
std::vector<std::size_t> gateRises(const std::vector<ProbeFrame>& frames)
{
    std::vector<std::size_t> rises;
    for (std::size_t i = 1; i < frames.size(); ++i)
        if (frames[i].seq.control.cpuGate && !frames[i - 1].seq.control.cpuGate)
            rises.push_back(i);
    return rises;
}

/** Seeded random block sizes in [lo, hi] covering at least `total` samples. */
std::vector<int> randomSizes(unsigned seed, int lo, int hi, std::int64_t total)
{
    std::mt19937 random(seed);
    std::uniform_int_distribution<int> size(lo, hi);
    std::vector<int> sizes;
    for (std::int64_t covered = 0; covered < total;)
    {
        sizes.push_back(size(random));
        covered += sizes.back();
    }
    return sizes;
}
} // namespace

// ---- R-V-13 ------------------------------------------------------------------------------------------

TEST_CASE("AC-R-V-13.1 (plugin) Given Cs G / N N played by the sequencer at tempo 120, then from 20 ms after Step "
          "1's trigger until Step 2's CPU Gate falling edge ENV never rises by more than 1 mV and I_ctl never "
          "rises by more than 1 %",
          "[voice][plugin]")
{
    const double fs = 48000.0;
    const Pattern pattern = parsePattern("Cs G / N N");
    PluginSetup setup;
    setup.pattern = &pattern;
    setup.recordProbes = true;
    const auto r = renderPlugin(setup, 0.6);

    const auto rises = gateRises(r.frames);
    REQUIRE(!rises.empty());
    const auto trigger = rises.front();
    std::size_t fall = trigger;
    while (fall < r.frames.size() && r.frames[fall].seq.control.cpuGate)
        ++fall;
    bool slid = false;
    for (std::size_t n = trigger + 1; n < fall; ++n)
        slid = slid || (r.frames[n].seq.control.latchEvent && r.frames[n].seq.control.slideLine);
    REQUIRE(slid); // Step 2 is reached by a slide, the gate stays on (R-SEQ-7)
    REQUIRE(fall > trigger + indexOf(fs, 0.125));
    REQUIRE(fall < r.frames.size());

    const auto env = probe(r.frames, &VoiceProbes::env);
    const auto ictl = probe(r.frames, &VoiceProbes::iCtl);
    const auto from = trigger + indexOf(fs, 0.020);
    const double reference = ictl[from];
    double envRise = -1e9, ictlRise = -1e9;
    for (std::size_t n = from + 1; n < fall; ++n)
    {
        envRise = std::max(envRise, env[n] - env[n - 1]);
        ictlRise = std::max(ictlRise, ictl[n] - ictl[n - 1]);
    }
    report("R-V-13 (plugin) largest ENV rise per sample during the slide", fs, envRise * 1000.0, "mV");
    report("R-V-13 (plugin) largest I_ctl rise per sample during the slide", fs, ictlRise / reference * 100.0,
           "% of I_ctl");
    CHECK(envRise <= 0.001);
    CHECK(ictlRise <= 0.01 * reference);
}

// ---- R-V-15 (130 BPM part) ----------------------------------------------------------------------------

TEST_CASE("AC-R-V-15.1 (plugin) Given three Accented C Notes on consecutive Sixteenth Steps played by the sequencer "
          "at tempo 130, resonance 1, envmod 0, then the third I_f peak is at least 0.3 octave above the first at "
          "accent 1, and the three are equal within 0.02 octave at accent 0",
          "[voice][plugin]")
{
    const double fs = 48000.0;
    const Pattern pattern = parsePattern("Ca Ca Ca / N N N");
    for (const float accent : { 1.0f, 0.0f })
    {
        CAPTURE(accent);
        PluginSetup setup;
        setup.pattern = &pattern;
        setup.recordProbes = true;
        setup.initialParameters = { { "tempo", 130.0f }, { "resonance", 1.0f }, { "envmod", 0.0f },
                                    { "accent", accent } };
        const auto r = renderPlugin(setup, 1.0);

        const auto rises = gateRises(r.frames);
        REQUIRE(rises.size() >= 3);
        // Steps 115 ms apart: each peak up to the next trigger, the last over 300 ms (DECISIONS.md D-Q-4).
        CHECK(std::abs(static_cast<double>(rises[1] - rises[0]) - fs * 60.0 / 130.0 / 4.0) <= fs * 0.002);
        const auto iF = probe(r.frames, &VoiceProbes::iF);
        double peaks[3];
        for (std::size_t k = 0; k < 3; ++k)
        {
            const auto a = rises[k];
            const auto b = k < 2 ? rises[k + 1] : std::min(a + indexOf(fs, 0.3), iF.size());
            peaks[k] = iF[m::argMax(iF, a, b)];
        }
        const double l0 = std::log2(peaks[0]), l1 = std::log2(peaks[1]), l2 = std::log2(peaks[2]);
        if (accent == 1.0f)
        {
            report("R-V-15 (plugin) third accented I_f peak above the first", fs, l2 - l0, "oct");
            CHECK(l2 - l0 >= 0.3);
        }
        else
        {
            const double spread = std::max({ l0, l1, l2 }) - std::min({ l0, l1, l2 });
            report("R-V-15 (plugin) spread of the three I_f peaks at accent 0", fs, spread, "oct");
            CHECK(spread <= 0.02);
        }
    }
}

// ---- R-V-17 (volume 0 part) ------------------------------------------------------------------------------

TEST_CASE("AC-R-V-17.1 (plugin) Given a new instance with volume 0 set before prepare and the demo Pattern Running "
          "for 4 s, then every output sample is within 1e-6 of zero",
          "[voice][plugin]")
{
    PluginSetup setup;
    setup.initialParameters = { { "volume", 0.0f } };
    setup.recordProbes = true;
    const auto r = renderPlugin(setup, 4.0);
    const double peakOut = peakOf(r.main);
    report("R-V-17 (plugin) output peak at volume 0 (demo 4 s)", 48000.0, peakOut, "");
    CHECK(gateRises(r.frames).size() >= 8); // the demo Pattern is playing
    CHECK(peakOut <= 1e-6);
}

// ---- R-V-18 ------------------------------------------------------------------------------------------

TEST_CASE("AC-R-V-18.1 (plugin) Given the demo Pattern Running through the processor and rendered for 4 s twice, "
          "then the outputs are bit-identical; the harness's block sizes cycling versus constant 8192-sample "
          "blocks, and host blocks larger than 8192 samples, differ by at most 1e-6",
          "[voice][plugin]")
{
    const double fs = 48000.0;
    PluginSetup setup;
    setup.blockSizes = { 64 };
    const auto first = renderPlugin(setup, 4.0).main;
    const auto second = renderPlugin(setup, 4.0).main;
    REQUIRE(first.size() == second.size());
    CHECK(std::memcmp(first.data(), second.data(), first.size() * sizeof(float)) == 0);
    CHECK(peakOf(first) > 0.05); // the demo is audible

    setup.blockSizes = { 1, 17, 333, 64, 7, 512, 129 };
    const auto odd = renderPlugin(setup, 4.0).main;
    setup.blockSizes = { 8192 };
    const auto large = renderPlugin(setup, 4.0).main;
    const double d = maxDifference(odd, large);
    report("R-V-18 (plugin) block partition difference", fs, d, "");
    CHECK(d <= 1e-6);

    setup.blockSizes = { 20000, 1, 50000, 333, 12289 };
    const auto huge = renderPlugin(setup, 4.0).main;
    const double dHuge = maxDifference(huge, large);
    report("R-V-18 (plugin) host blocks above 8192 versus 8192", fs, dHuge, "");
    CHECK(dHuge <= 1e-6);
}

// ---- N-1 -------------------------------------------------------------------------------------------

TEST_CASE("AC-N-1.1 (plugin) Given 192 kHz, the demo Pattern Running 2 s through the processor with seeded random "
          "block sizes 1 to 8192 versus constant 8192-sample blocks, then the outputs differ by at most 1e-6; also "
          "with host blocks larger than 8192 samples (sub-blocks, N-1) and with Sync Host",
          "[voice][plugin]")
{
    const double fs = 192000.0;
    const auto total = static_cast<std::int64_t>(2.0 * fs);
    PluginSetup setup;
    setup.sampleRate = fs;

    setup.blockSizes = { 8192 };
    const auto reference = renderPlugin(setup, 2.0).main;
    CHECK(peakOf(reference) > 0.05);

    setup.blockSizes = randomSizes(1234, 1, 8192, total);
    const auto random = renderPlugin(setup, 2.0).main;
    const double d = maxDifference(random, reference);
    report("N-1 (plugin) block partition difference at 192 kHz", fs, d, "");
    CHECK(d <= 1e-6);

    setup.blockSizes = randomSizes(99, 1, 60000, total);
    const auto larger = renderPlugin(setup, 2.0).main;
    const double dLarger = maxDifference(larger, reference);
    report("N-1 (plugin) random host blocks up to 60000 at 192 kHz", fs, dLarger, "");
    CHECK(dLarger <= 1e-6);

    // Sync Host: a sub-block's position continues from the previous one (continuous play, R-CLK-2).
    setup.hostSync = true;
    setup.blockSizes = { 8192 };
    const auto hostReference = renderPlugin(setup, 2.0).main;
    CHECK(peakOf(hostReference) > 0.05);
    setup.blockSizes = { 40000, 7, 100000, 8193 };
    const auto hostLarger = renderPlugin(setup, 2.0).main;
    const double dHost = maxDifference(hostLarger, hostReference);
    report("N-1 (plugin) Sync Host, host blocks above 8192", fs, dHost, "");
    CHECK(dHost <= 1e-6);
}
