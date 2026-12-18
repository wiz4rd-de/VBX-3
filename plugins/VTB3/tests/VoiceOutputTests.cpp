// Voice: output, smoothing, determinism, sample rates, aliasing (R-V-17..20, R-PAR-1, N-1, N-4, N-10)
// Owner and planned tests: see PLAN.md. Every TEST_CASE name starts with its AC ID.
//
// The sequencer is not used: "the demo Pattern Running" is the demo Pattern's ControlFrame stream
// synthesised by PatternScript (VoiceRig.h) with the Tick and edge timing of R-CLK-1 and R-SEQ-11 at
// the default tempo of 120 BPM, Running from sample 0.

#include "VoiceChecks.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
#include <random>

using namespace vtb3;
using namespace vtb3::test;
using namespace vtb3::test::voice;

namespace
{
constexpr double demoTempo = 120.0;

std::vector<float> renderDemo(double fs, double seconds, std::vector<int> blockSizes, const VoiceParameters& p = {})
{
    const auto length = samplesOf(fs, seconds);
    const PatternScript script(demoPattern(), demoTempo, fs, 0, length);
    VoiceRig rig(fs, p, std::move(blockSizes));
    rig.render(length, [&](std::int64_t n) { return script(n); }, false);
    return rig.record.main;
}

double maxDifference(const std::vector<float>& a, const std::vector<float>& b)
{
    REQUIRE(a.size() == b.size());
    double d = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
        d = std::max(d, std::abs(static_cast<double>(a[i]) - static_cast<double>(b[i])));
    return d;
}

double maxStep(const std::vector<double>& s, std::size_t start, std::size_t end)
{
    double d = 0.0;
    for (std::size_t i = std::max<std::size_t>(start, 1); i < end && i < s.size(); ++i)
        d = std::max(d, std::abs(s[i] - s[i - 1]));
    return d;
}
} // namespace

// ---- R-PAR-1 -----------------------------------------------------------------------------------------

TEST_CASE("AC-R-PAR-1.1 Given a held C Note with Hook H4 applied 100 ms after the trigger, when volume jumps "
          "from 0.2 to 1 at a block boundary, then the smoothed volume Probe is 0.7057 within 0.005 at 5 ms and "
          "no output step exceeds 3 x the settled step",
          "[voice]")
{
    const double fs = 48000.0;
    VoiceParameters p;
    p.volume = 0.2f;
    VoiceRig rig(fs, p);
    const auto freezeAt = samplesOf(fs, 0.1);
    rig.hooks = [=](std::int64_t n, VoiceHooks& h) { h.freezeEnvelopes = n >= freezeAt; };
    const std::int64_t boundary = 24000; // a multiple of the 64-sample block
    auto q = p;
    q.volume = 1.0f;
    rig.setParameterAt(boundary, q);
    rig.render(boundary + samplesOf(fs, 1.0), heldNote(23, 0));

    const auto volume = rig.record.smoothed(6);
    const auto b = static_cast<std::size_t>(boundary);
    CHECK(std::abs(volume[b - 1] - 0.2) < 1e-6);
    const double at5ms = volume[b + indexOf(fs, 0.005)];
    report("R-PAR-1 smoothed volume 5 ms after the jump", fs, at5ms, "");
    CHECK(std::abs(at5ms - 0.7057) <= 0.005);

    const auto out = rig.record.output();
    const double transient = maxStep(out, b, b + indexOf(fs, 0.1));
    const double settled = maxStep(out, b + indexOf(fs, 0.6), b + indexOf(fs, 1.0));
    INFO("largest step after the jump " << transient << ", settled " << settled);
    report("R-PAR-1 step ratio after the volume jump", fs, transient / settled, "x");
    REQUIRE(settled > 0.0);
    CHECK(transient <= 3.0 * settled);
}

TEST_CASE("AC-R-PAR-1.3 Given a held C Note, when waveform changes from Saw to Square at a block boundary, then "
          "VCFIN equals (1 - g) x SAW + g x SQR within 1 mV with g rising linearly over 5 ms",
          "[voice]")
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        VoiceParameters p;
        p.waveform = Waveform::saw;
        VoiceRig rig(fs, p);
        const std::int64_t boundary = 64 * 300;
        auto q = p;
        q.waveform = Waveform::square;
        rig.setParameterAt(boundary, q);
        rig.render(boundary + samplesOf(fs, 0.05), heldNote(23, 0));

        const auto saw = rig.record.signal(&VoiceProbes::saw);
        const auto sqr = rig.record.signal(&VoiceProbes::sqr);
        const auto vcfin = rig.record.signal(&VoiceProbes::vcfin);
        const double ramp = 0.005 * fs; // samples
        double worstVcfin = 0.0, worstG = 0.0;
        for (auto n = static_cast<std::size_t>(boundary) - 100; n < vcfin.size(); ++n)
        {
            const double k = static_cast<double>(static_cast<std::int64_t>(n) - boundary);
            const double g = std::clamp(k / ramp, 0.0, 1.0);
            worstVcfin = std::max(worstVcfin, std::abs(vcfin[n] - ((1.0 - g) * saw[n] + g * sqr[n])));
            if (std::abs(sqr[n] - saw[n]) > 0.5)
            {
                // g recovered from the Probes, compared with the linear ramp in samples
                const double measured = (vcfin[n] - saw[n]) / (sqr[n] - saw[n]);
                worstG = std::max(worstG, std::abs(measured - g) * ramp);
            }
        }
        INFO("fs " << fs << " VCFIN error " << worstVcfin << " V, g error " << worstG << " samples");
        report("R-PAR-1 crossfade VCFIN error", fs, worstVcfin * 1000.0, "mV");
        CHECK(worstVcfin <= 0.001);
        CHECK(worstG <= 1.0);
        const auto mix = rig.record.signal(&VoiceProbes::waveformMix);
        CHECK(mix[static_cast<std::size_t>(boundary) - 1] == 0.0);
        CHECK(mix.back() == 1.0);
    }
}

// ---- R-V-17 to R-V-20 --------------------------------------------------------------------------------

TEST_CASE("AC-R-V-17.1 Given an Accented C Note at accent 1, volume 1, cutoff 1, then MIXOUT reaches 0.2 V and "
          "never goes below, every output sample is within 1.8; volume 0 from prepare gives silence",
          "[voice]")
{
    const double fs = 48000.0;
    {
        VoiceParameters p;
        p.accent = 1.0f;
        p.volume = 1.0f;
        p.cutoff = 1.0f;
        VoiceRig rig(fs, p);
        rig.render(samplesOf(fs, 1.0), heldNote(23, 0, -1, true));
        const auto mixout = rig.record.signal(&VoiceProbes::mixout);
        const double low = m::trough(mixout);
        const double peakOut = m::peakAbs(rig.record.output());
        report("R-V-17 MIXOUT minimum (Accented C, accent 1, volume 1, cutoff 1)", fs, low, "V");
        report("R-V-17 output peak", fs, peakOut, "");
        CHECK(std::abs(low - 0.2) <= 0.05);
        CHECK(low >= 0.2 - 1e-6);
        CHECK(peakOut <= 1.8);
    }
    {
        VoiceParameters p;
        p.volume = 0.0f;
        const auto out = renderDemo(fs, 4.0, { 64 }, p);
        double peakOut = 0.0;
        for (float x : out)
            peakOut = std::max(peakOut, std::abs(static_cast<double>(x)));
        report("R-V-17 output peak at volume 0 (demo 4 s)", fs, peakOut, "");
        CHECK(peakOut <= 1e-6);
    }
}

TEST_CASE("AC-R-V-18.1 Given the demo Pattern Running and rendered for 4 s twice, then the outputs are "
          "bit-identical; odd block sizes versus 8192-sample blocks differ by at most 1e-6",
          "[voice]")
{
    const double fs = 48000.0;
    const auto first = renderDemo(fs, 4.0, { 64 });
    const auto second = renderDemo(fs, 4.0, { 64 });
    REQUIRE(first.size() == second.size());
    CHECK(std::memcmp(first.data(), second.data(), first.size() * sizeof(float)) == 0);

    const auto odd = renderDemo(fs, 4.0, { 1, 17, 333, 64, 7, 512, 129 });
    const auto large = renderDemo(fs, 4.0, { 8192 });
    const double d = maxDifference(odd, large);
    report("R-V-18 block partition difference", fs, d, "");
    CHECK(d <= 1e-6);
    CHECK(m::peakAbs(std::vector<double>(first.begin(), first.end())) > 0.05); // the demo is audible
}

#define VTB3_VOICE_RATE_CASE(check, rate, label)                                                             \
    TEST_CASE("AC-R-V-19.1 " #check " at " label " kHz (AC-R-V-1.1 to AC-R-V-16.1 at 44.1, 48 and 96 kHz)",  \
              "[voice]")                                                                                       \
    {                                                                                                          \
        check(rate);                                                                                           \
    }

// 48 kHz is covered by the AC-R-V-1.1 .. 16.1 tests themselves; the envmod part of R-V-6 runs at all
// three rates in AC-R-V-6.2.
VTB3_VOICE_RATE_CASE(checkRV1, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV1, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV2, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV2, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV3, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV3, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV4, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV4, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV5, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV5, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV6, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV6, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV7, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV7, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV8, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV8, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV9, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV9, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV10, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV10, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV11, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV11, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV12, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV12, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV13, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV13, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV14, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV14, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV15, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV15, 96000.0, "96")
VTB3_VOICE_RATE_CASE(checkRV16, 44100.0, "44.1")
VTB3_VOICE_RATE_CASE(checkRV16, 96000.0, "96")

#undef VTB3_VOICE_RATE_CASE

TEST_CASE("AC-R-V-20.1 Given a Note sounding, when the plugin is re-prepared at 96 kHz, then the output is within "
          "1e-6 of zero for the first 100 ms after the re-prepare",
          "[voice]")
{
    // Voice level: E-22 turns CPU Gate off on re-prepare, so the Voice sees no Note afterwards.
    VoiceParameters p;
    p.volume = 1.0f;
    p.accent = 1.0f;
    VoiceRig rig(48000.0, p);
    rig.render(samplesOf(48000.0, 0.3), heldNote(23, 0, -1, true), false);
    REQUIRE(m::peakAbs(rig.record.output(), indexOf(48000.0, 0.2)) > 0.05);

    Voice& voice = rig.voice;
    voice.prepare(96000.0, p);
    double peakOut = 0.0;
    for (std::int64_t n = 0; n < samplesOf(96000.0, 0.1); ++n)
    {
        if (n % 64 == 0)
            voice.setParameters(p);
        const auto out = voice.process(ControlFrame {}, nullptr, nullptr);
        peakOut = std::max(peakOut, std::abs(static_cast<double>(out.main)));
    }
    report("R-V-20 output peak 100 ms after re-prepare", 96000.0, peakOut, "");
    CHECK(peakOut <= 1e-6);
}

TEST_CASE("AC-R-V-20.1 (plugin) Given a Note sounding, when the plugin is re-prepared at 96 kHz, then the output is "
          "within 1e-6 of zero for the first 100 ms",
          "[voice]")
{
    // Through the processor: a MIDI C (note 36, R-MIDI-1) held across the re-prepare (E-22 releases it).
    TestController c;
    c.setParameter(params::volume, 1.0f);
    c.noteOn(36, 100, 0);
    const auto before = c.render(static_cast<int>(c.samples(0.3)));
    double peakBefore = 0.0;
    for (int i = before.getNumSamples() / 2; i < before.getNumSamples(); ++i)
        peakBefore = std::max(peakBefore, std::abs(static_cast<double>(before.getSample(0, i))));
    REQUIRE(peakBefore > 0.05); // the Note is sounding
    REQUIRE(c.state().heldMidiNotes != 0);
    c.reprepare(96000.0, { 64 });
    const auto out = c.render(9600);
    double peakOut = 0.0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < out.getNumSamples(); ++i)
            peakOut = std::max(peakOut, std::abs(static_cast<double>(out.getSample(ch, i))));
    report("R-V-20 plugin output peak 100 ms after re-prepare", 96000.0, peakOut, "");
    CHECK(peakOut <= 1e-6);
    CHECK(c.state().heldMidiNotes == 0);
}

// ---- N-1, N-4, N-10 ----------------------------------------------------------------------------------

TEST_CASE("AC-N-1.1 Given 192 kHz, the demo Pattern Running 2 s with seeded random block sizes 1 to 8192 versus "
          "constant 8192-sample blocks, then the outputs differ by at most 1e-6",
          "[voice]")
{
    std::mt19937 random(1234);
    std::uniform_int_distribution<int> size(1, 8192);
    std::vector<int> sizes;
    for (int i = 0; i < 4096; ++i)
        sizes.push_back(size(random));
    const auto a = renderDemo(192000.0, 2.0, sizes);
    const auto b = renderDemo(192000.0, 2.0, { 8192 });
    const double d = maxDifference(a, b);
    report("N-1 block partition difference at 192 kHz", 192000.0, d, "");
    CHECK(d <= 1e-6);
}

TEST_CASE("AC-N-4.1 Given Square, cutoff 1, envmod 1, resonance 0 at 44.1 kHz and a Note at CV 5.000 V, then every "
          "component between 20 Hz and 20 kHz not within 3 Hz of a harmonic is 60 dB below the strongest harmonic",
          "[voice]")
{
    const double fs = 44100.0;
    VoiceParameters p;
    p.waveform = Waveform::square;
    p.cutoff = 1.0f;
    p.envmod = 1.0f;
    p.resonance = 0.0f;
    VoiceRig rig(fs, p);
    const auto freezeAt = samplesOf(fs, 0.05);
    rig.hooks = [=](std::int64_t n, VoiceHooks& h) { h.freezeEnvelopes = n >= freezeAt; };
    const std::size_t n = 65536, start = indexOf(fs, 1.0);
    rig.render(static_cast<std::int64_t>(start + n), heldNote(codeForCv(5.0), 0));

    // The harmonics are those of the fundamental the VCO produces (N-4); R-V-1 holds it at 523.25 Hz
    // within 2 cents, which is up to 23 Hz at the 38th harmonic, so the measured fundamental is used.
    const auto saw = rig.record.signal(&VoiceProbes::saw);
    const double f0 = m::frequencyFromCrossings(saw, fs, 8.225, start, start + n);
    INFO("fundamental " << f0 << " Hz");
    report("N-4 fundamental at CV 5 V", fs, f0, "Hz");
    CHECK(std::abs(m::cents(f0, 523.25)) <= 2.0);

    const auto spec = m::spectrum(rig.record.output(), fs, start, n);
    double strongest = 0.0;
    for (std::size_t i = 0; i < spec.magnitude.size(); ++i)
        strongest = std::max(strongest, spec.magnitude[i]);
    double worst = 0.0, worstHz = 0.0;
    for (std::size_t i = spec.bin(20.0); i <= spec.bin(20000.0); ++i)
    {
        const double f = spec.frequency(i);
        const double k = std::round(f / f0);
        if (k >= 1.0 && std::abs(f - k * f0) <= 3.0)
            continue;
        if (spec.magnitude[i] > worst)
        {
            worst = spec.magnitude[i];
            worstHz = f;
        }
    }
    const double db = m::toDb(worst / strongest);
    INFO("worst non-harmonic component " << db << " dB at " << worstHz << " Hz");
    report("N-4 worst non-harmonic component", fs, db, "dB");
    CHECK(db <= -60.0);
}

TEST_CASE("AC-N-10.1 Given 1 s at block size 1 with random parameter values every block, then 9 s of random block "
          "sizes with random values per block and random control events, then every output sample is finite and "
          "within 2.0",
          "[voice]")
{
    // Voice level: random ControlFrames (Latch, CPU Gate, Accent, Slide Line, DAC code) stand in for
    // the Panel presses; the plugin-level test below adds real presses.
    const double fs = 48000.0;
    std::mt19937 random(98765);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    std::uniform_int_distribution<int> code(0, 63);
    std::uniform_int_distribution<int> size(1, 8192);
    std::uniform_int_distribution<int> gap(1, 9600);

    const auto total = samplesOf(fs, 10.0);
    std::vector<ControlFrame> frames(static_cast<std::size_t>(total));
    ControlFrame state;
    std::int64_t nextEvent = gap(random);
    for (std::int64_t n = 0; n < total; ++n)
    {
        state.latchEvent = false;
        if (n == nextEvent)
        {
            state.cpuGate = unit(random) < 0.6f;
            if (state.cpuGate || unit(random) < 0.3f)
            {
                state.latchEvent = true;
                state.dacCode = static_cast<std::uint8_t>(code(random));
                state.accent = unit(random) < 0.4f;
                state.slideLine = unit(random) < 0.4f;
            }
            nextEvent = n + gap(random);
        }
        frames[static_cast<std::size_t>(n)] = state;
    }

    VoiceRig rig(fs, VoiceParameters {}, { 1 });
    rig.onBlock = [&](std::int64_t, VoiceParameters& p) {
        p.tuning = 2.0f * unit(random) - 1.0f;
        p.cutoff = unit(random);
        p.resonance = unit(random);
        p.envmod = unit(random);
        p.decay = unit(random);
        p.accent = unit(random);
        p.volume = unit(random);
        p.waveform = unit(random) < 0.5f ? Waveform::saw : Waveform::square;
    };
    const ControlScript script = [&](std::int64_t n) { return frames[static_cast<std::size_t>(n)]; };
    rig.render(samplesOf(fs, 1.0), script, false);
    std::vector<int> sizes;
    for (int i = 0; i < 1024; ++i)
        sizes.push_back(size(random));
    rig.setBlockSizes(sizes);
    rig.render(total - rig.now, script, false);

    bool finite = true;
    double peakOut = 0.0;
    for (float x : rig.record.main)
    {
        finite = finite && std::isfinite(x);
        peakOut = std::max(peakOut, std::abs(static_cast<double>(x)));
    }
    report("N-10 output peak (random parameters and events)", fs, peakOut, "");
    CHECK(finite);
    CHECK(peakOut <= 2.0);
}

TEST_CASE("AC-N-10.1 (plugin) Given 1 s at block size 1 and 9 s of random block sizes with random parameter values "
          "every block and random Panel presses, then every output sample is finite and within 2.0",
          "[voice]")
{
    const double fs = 48000.0;
    std::mt19937 random(4242);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    std::uniform_int_distribution<int> size(1, 8192);
    std::uniform_int_distribution<int> control(0, numControls - 1);
    std::uniform_int_distribution<int> gap(1, 4800);
    std::uniform_int_distribution<int> holdLength(1, 9600);

    const auto oneSecond = static_cast<std::int64_t>(fs);
    const auto total = 10 * oneSecond;
    std::vector<int> sizes(static_cast<std::size_t>(oneSecond), 1);
    std::int64_t covered = oneSecond;
    while (covered < total)
    {
        const int s = static_cast<int>(std::min<std::int64_t>(size(random), total - covered));
        sizes.push_back(s);
        covered += s;
    }

    ControllerOptions options;
    options.sampleRate = fs;
    options.blockSizes = sizes;
    TestController c(options);
    for (std::int64_t at = gap(random); at < total; at += gap(random))
    {
        c.press(static_cast<Control>(control(random)), at, holdLength(random));
    }

    auto& parameters = c.processor().getParameters();
    bool finite = true;
    double peakOut = 0.0;
    for (const int s : sizes)
    {
        for (auto* parameter : parameters)
            parameter->setValueNotifyingHost(unit(random));
        const auto out = c.render(s);
        for (int ch = 0; ch < std::min(2, out.getNumChannels()); ++ch)
            for (int i = 0; i < out.getNumSamples(); ++i)
            {
                const auto x = out.getSample(ch, i);
                finite = finite && std::isfinite(x);
                peakOut = std::max(peakOut, std::abs(static_cast<double>(x)));
            }
    }
    report("N-10 plugin output peak (random parameters and presses)", fs, peakOut, "");
    CHECK(finite);
    CHECK(peakOut <= 2.0);
}

TEST_CASE("VTB3 Voice: N-10 guard: a non-finite state restarts the Voice from the DC operating point and never "
          "reaches the output",
          "[voice]")
{
    // Hook H1 forces v_in to NaN or infinity for a few samples of a held Note; the filter states become
    // non-finite, the guard restarts the Voice (A.13) and the Note sounds again from there.
    const double fs = 48000.0;
    for (const double poison : { std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity() })
    {
        CAPTURE(poison);
        VoiceParameters p;
        p.volume = 1.0f;
        VoiceRig rig(fs, p);
        const auto from = samplesOf(fs, 0.2), to = from + 10;
        rig.hooks = [=](std::int64_t n, VoiceHooks& h)
        {
            if (n >= from && n < to)
            {
                h.replaceVin = true;
                h.vin = poison;
            }
        };
        rig.render(samplesOf(fs, 0.6), heldNote(23, 0));
        const auto out = rig.record.output();
        bool finite = true;
        for (const double x : out)
            finite = finite && std::isfinite(x);
        CHECK(finite);
        CHECK(m::peakAbs(out) <= 2.0);
        const auto ladder = rig.record.signal(&VoiceProbes::ladder);
        bool statesFinite = true;
        for (std::size_t i = static_cast<std::size_t>(to); i < ladder.size(); ++i)
            statesFinite = statesFinite && std::isfinite(ladder[i]);
        CHECK(statesFinite);
        CHECK(m::peakAbs(out, indexOf(fs, 0.4)) > 0.01); // the held Note sounds again after the restart
    }
}

// ---- N-2 at Voice level ------------------------------------------------------------------------------

TEST_CASE("AC-N-2.1 (voice) the Voice renders 10 s of the synthesised demo Pattern and 200 ms of a C Note then "
          "10 s Stopped at 48 kHz in 64-sample blocks within 2.0 s each",
          "[.perf]")
{
    // The Voice share of N-2 with the demo Pattern's Notes synthesised (PatternScript), so the cost of
    // the Voice alone is measured (the plugin-level AC-N-2.1 test times sequencer and Voice together).
    using clock = std::chrono::steady_clock;
    const double fs = 48000.0;
    {
        const auto length = samplesOf(fs, 10.0);
        const PatternScript script(demoPattern(), demoTempo, fs, 0, length);
        VoiceRig rig(fs, VoiceParameters {}, { 64 });
        rig.record.main.reserve(static_cast<std::size_t>(length));
        const auto start = clock::now();
        rig.render(length, [&](std::int64_t n) { return script(n); }, false);
        const std::chrono::duration<double> elapsed = clock::now() - start;
        report("N-2 Voice render of 10 s demo Pattern", fs, elapsed.count(), "s");
        CAPTURE(elapsed.count());
        CHECK(elapsed.count() <= 2.0);
    }
    {
        const auto length = samplesOf(fs, 10.2);
        VoiceRig rig(fs, VoiceParameters {}, { 64 });
        rig.record.main.reserve(static_cast<std::size_t>(length));
        const auto start = clock::now();
        rig.render(length, heldNote(codeForCv(2.0), 0, samplesOf(fs, 0.2)), false);
        const std::chrono::duration<double> elapsed = clock::now() - start;
        report("N-2 Voice render of 200 ms C Note then 10 s Stopped", fs, elapsed.count(), "s");
        CAPTURE(elapsed.count());
        CHECK(elapsed.count() <= 2.0);
    }
}
