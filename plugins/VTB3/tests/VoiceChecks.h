#pragma once

// The Voice acceptance criteria (spec 13, "Voice") as check functions of the host sample rate, so
// that each AC-R-V test runs them at 48 kHz (Fresh) and AC-R-V-19.1 runs them at 44.1 and 96 kHz.
// Measurements follow Appendix B.2 (support/Measure.h). With the environment variable
// VTB3_VOICE_REPORT set, every measured value is printed (docs/vtb3/voice-measurements.md).

#include "VoiceRig.h"
#include "support/Fixtures.h"
#include "support/Measure.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <string>
#include <vector>

namespace vtb3::test::voice
{

namespace m = vtb3::test::measure;
using Signal = std::vector<double>;

inline void report(const char* what, double fs, double value, const char* unit)
{
    if (std::getenv("VTB3_VOICE_REPORT") != nullptr)
        std::printf("VOICE-REPORT | %s | %.1f kHz | %.6g %s\n", what, fs / 1000.0, value, unit);
}

inline std::int64_t samplesOf(double fs, double seconds) { return static_cast<std::int64_t>(std::llround(seconds * fs)); }
inline std::size_t indexOf(double fs, double seconds) { return static_cast<std::size_t>(std::llround(seconds * fs)); }

/** A Note: start sample, length in samples, DAC code, Accent bit; slide = the Latch is a slide. */
struct NoteSpec
{
    std::int64_t start = 0;
    std::int64_t length = -1;
    int code = 23;
    bool accent = false;
};

/** Notes that do not overlap, as held MIDI notes would play them (Latch and gate on together). */
inline ControlScript notes(std::vector<NoteSpec> list)
{
    return [list](std::int64_t n) {
        ControlFrame f;
        for (const auto& note : list)
        {
            if (n < note.start)
                break;
            f.dacCode = static_cast<std::uint8_t>(note.code);
            f.accent = note.accent;
            f.cpuGate = note.length < 0 || n < note.start + note.length;
            f.latchEvent = n == note.start;
        }
        return f;
    };
}

inline Pattern demoPattern() { return makeDemoMemory().patterns[static_cast<std::size_t>(patternIndex(0, Section::A, 1))]; }

// ---- B.2 ring excitation -------------------------------------------------------------------------

struct RingResult
{
    double frequency = 0.0;
    double decayDbPerMs = 0.0;
    double iF = 0.0; ///< I_f Probe at the reset sample
};

/** B.2: C Note held 1 s, then at the next saw reset H2 holds VCFIN at 8.225 V; VCFOUT high-passed
    (4th-order Butterworth at 0.4 x nominal, min 60 Hz, zero phase). With `freezeAtEnvPeak`, H4 is
    applied on the sample where ENV peaks after the trigger (AC-R-V-6.2).
    With `trimmers` {TM3, G_RES} the Voice uses them instead of the stored B.1 constants. */
inline RingResult ringMeasurement(double fs, const VoiceParameters& p, double nominalHz, bool freezeAtEnvPeak,
                                  const std::pair<double, double>* trimmers = nullptr)
{
    const auto run = [&](std::int64_t freezeAt, std::int64_t holdAt, std::int64_t total) {
        VoiceRig rig(fs, p);
        if (trimmers != nullptr)
            rig.useTrimmers(trimmers->first, trimmers->second);
        rig.hooks = [=](std::int64_t n, VoiceHooks& h) {
            if (freezeAt >= 0 && n >= freezeAt)
                h.freezeEnvelopes = true;
            if (holdAt >= 0 && n >= holdAt)
            {
                h.holdVcfin = true;
                h.vcfin = 8.225;
            }
        };
        rig.render(total, heldNote(23, 0));
        return rig.record;
    };
    std::int64_t freezeAt = -1;
    if (freezeAtEnvPeak)
    {
        const auto env = run(-1, -1, samplesOf(fs, 0.3)).signal(&VoiceProbes::env);
        freezeAt = static_cast<std::int64_t>(m::argMax(env, 0, indexOf(fs, 0.3)));
    }
    const auto first = run(freezeAt, -1, samplesOf(fs, 1.1));
    const auto saw = first.signal(&VoiceProbes::saw);
    std::int64_t reset = -1;
    for (std::size_t n = indexOf(fs, 1.0); n < saw.size(); ++n)
        if (saw[n] - saw[n - 1] > 2.0)
        {
            reset = static_cast<std::int64_t>(n);
            break;
        }
    REQUIRE(reset > 0);
    const auto record = run(freezeAt, reset, reset + samplesOf(fs, 0.1));
    const auto s = m::butterworthHighpass4ZeroPhase(record.signal(&VoiceProbes::vcfout), fs, std::max(60.0, 0.4 * nominalHz));
    RingResult r;
    const auto r0 = static_cast<std::size_t>(reset);
    r.frequency = m::ringFrequency(s, fs, r0 + static_cast<std::size_t>(std::ceil(0.0005 * fs)));
    r.decayDbPerMs = m::ringDecayRateDbPerMs(s, fs, r0);
    r.iF = static_cast<double>(record.probes[r0].iF);
    return r;
}

/** B.2 stability test: resonance 1, decay 0.5, Accented C Note held 200 ms, H2 from 200 ms. */
inline void checkStability(double fs, float cutoff, float envmod, float accent)
{
    VoiceParameters p;
    p.resonance = 1.0f;
    p.decay = 0.5f;
    p.cutoff = cutoff;
    p.envmod = envmod;
    p.accent = accent;
    VoiceRig rig(fs, p);
    const auto hold = samplesOf(fs, 0.2);
    rig.hooks = [=](std::int64_t n, VoiceHooks& h) {
        if (n >= hold)
        {
            h.holdVcfin = true;
            h.vcfin = 8.225;
        }
    };
    rig.render(samplesOf(fs, 1.7), notes({ { 0, hold, 23, true } }));
    const auto v = rig.record.signal(&VoiceProbes::vcfout);
    const auto a = indexOf(fs, 1.5), b = indexOf(fs, 1.6), c = indexOf(fs, 1.7);
    const double mean = m::mean(v, a, c);
    double worst = 0.0;
    for (std::size_t i = a; i < c; ++i)
        worst = std::max(worst, std::abs(v[i] - mean));
    const double p2pFirst = m::peak(v, a, b) - m::trough(v, a, b);
    const double p2pSecond = m::peak(v, b, c) - m::trough(v, b, c);
    INFO("cutoff " << cutoff << " envmod " << envmod << " accent " << accent << " fs " << fs);
    CHECK(worst < 1e-3);
    CHECK(p2pSecond <= p2pFirst);
}

// ---- Levels of sines through Hooks (B.2 "Level of a sine") ------------------------------------------

/** Amplitude of `probe` for a sine of `amplitude` at `frequency` driven through H1 (v_in) or H3
    (VCFOUT), single-bin DFT after 0.5 s settling (B.2 "Level of a sine"): the window holds a whole
    number of cycles (at least 0.5 s and 4 cycles) of a frequency adjusted by less than 0.1 %.
    Returns the adjusted frequency too. */
inline std::pair<double, double> sineLevel(double fs, const VoiceParameters& p, bool viaH3, double amplitude, double frequency,
                                           float VoiceProbes::*probe, const VoiceParameters* other = nullptr)
{
    const auto settle = samplesOf(fs, 0.5);
    const auto window = m::integerCycleWindow(frequency, fs, static_cast<std::size_t>(std::max(0.5 * fs, 4.0 * fs / frequency)));
    const std::size_t n = window.samples;
    const double f = window.frequency;
    REQUIRE(std::abs(f / frequency - 1.0) < 1e-3);
    const auto render = [&](const VoiceParameters& params) {
        VoiceRig rig(fs, params);
        rig.hooks = [=](std::int64_t i, VoiceHooks& h) {
            const double x = amplitude * std::sin(2.0 * std::numbers::pi * f * static_cast<double>(i) / fs);
            if (viaH3)
            {
                h.replaceVcfout = true;
                h.vcfout = x;
            }
            else
            {
                h.replaceVin = true;
                h.vin = x;
            }
        };
        rig.render(settle + static_cast<std::int64_t>(n), idleFrame);
        return rig.record.signal(probe);
    };
    auto s = render(p);
    if (other != nullptr)
    {
        const auto t = render(*other);
        for (std::size_t i = 0; i < s.size(); ++i)
            s[i] = t[i] - s[i];
    }
    return { m::singleBinAmplitude(s, fs, f, static_cast<std::size_t>(settle), n), f };
}

/** Frequency in [lo, hi] at which level(f) crosses `target` (level falling towards lo), by bisection
    in the log domain. */
template <typename LevelFn>
double findCorner(LevelFn level, double target, double lo, double hi, int iterations = 16)
{
    for (int i = 0; i < iterations; ++i)
    {
        const double mid = std::sqrt(lo * hi);
        if (level(mid) < target)
            lo = mid;
        else
            hi = mid;
    }
    return std::sqrt(lo * hi);
}

// ---- R-V-1 -------------------------------------------------------------------------------------------

inline double fundamentalOf(double fs, const VoiceParameters& p, int code)
{
    VoiceRig rig(fs, p);
    rig.render(samplesOf(fs, 1.25), heldNote(code, 0));
    return m::fundamentalFromSaw(rig.record.signal(&VoiceProbes::saw), fs, 0);
}

inline void checkRV1(double fs)
{
    const double cvs[] = { 1.0, 2.0, 2.75, 4.0, 5.0 };
    const double expected[] = { 32.70, 65.41, 110.00, 261.63, 523.25 };
    for (int i = 0; i < 5; ++i)
    {
        const double f = fundamentalOf(fs, VoiceParameters {}, codeForCv(cvs[i]));
        INFO("CV " << cvs[i] << " f " << f << " fs " << fs);
        report(("R-V-1 fundamental at CV " + std::to_string(cvs[i]).substr(0, 4) + " V").c_str(), fs, f, "Hz");
        CHECK(std::abs(m::cents(f, expected[i])) <= 2.0);
    }
    for (const auto& [tuning, target] : { std::pair { 1.0f, 164.81 }, std::pair { -1.0f, 73.42 } })
    {
        VoiceParameters p;
        p.tuning = tuning;
        const double f = fundamentalOf(fs, p, codeForCv(2.75));
        INFO("tuning " << tuning << " f " << f);
        report(tuning > 0 ? "R-V-1 tuning +1 at 2.75 V" : "R-V-1 tuning -1 at 2.75 V", fs, f, "Hz");
        CHECK(std::abs(m::cents(f, target)) <= 5.0);
    }
    // cutoff swept 0 -> 1 over 1 s during a Note: the fundamental does not move (no key tracking).
    {
        VoiceParameters p;
        p.cutoff = 0.0f;
        VoiceRig rig(fs, p);
        const auto start = samplesOf(fs, 0.2), span = samplesOf(fs, 1.0);
        for (std::int64_t n = start; n <= start + span; n += 32)
        {
            auto q = p;
            q.cutoff = static_cast<float>(static_cast<double>(n - start) / static_cast<double>(span));
            rig.setParameterAt(n, q);
        }
        rig.render(samplesOf(fs, 1.3), heldNote(codeForCv(2.75), 0));
        const auto saw = rig.record.signal(&VoiceProbes::saw);
        const double fAll = m::fundamentalFromSaw(saw, fs, 0);
        double worst = std::abs(m::cents(fAll, 110.0));
        for (int w = 0; w < 4; ++w)
        {
            const auto a = static_cast<std::size_t>(start) + static_cast<std::size_t>(w) * indexOf(fs, 0.25);
            const double f = m::frequencyFromCrossings(saw, fs, 8.225, a, a + indexOf(fs, 0.25));
            worst = std::max(worst, std::abs(m::cents(f, 110.0)));
        }
        report("R-V-1 pitch deviation during cutoff sweep", fs, worst, "cent");
        CHECK(worst <= 1.0);
    }
}

// ---- R-V-2 -------------------------------------------------------------------------------------------

inline void checkRV2(double fs)
{
    const auto latch = samplesOf(fs, 0.3);
    const auto slideTo = [&](int code, bool slide) {
        VoiceRig rig(fs, VoiceParameters {});
        rig.render(latch + samplesOf(fs, 0.2), [=](std::int64_t n) {
            ControlFrame f;
            f.cpuGate = true;
            f.dacCode = static_cast<std::uint8_t>(n < latch ? 23 : code);
            f.slideLine = slide && n >= latch;
            f.latchEvent = n == 0 || n == latch;
            return f;
        });
        return rig.record.signal(&VoiceProbes::cv);
    };
    const auto cv = slideTo(35, true);
    const double at22 = cv[static_cast<std::size_t>(latch) + indexOf(fs, 0.022)];
    const double at66 = cv[static_cast<std::size_t>(latch) + indexOf(fs, 0.066)];
    report("R-V-2 CV 22.0 ms into a 2->3 V slide", fs, at22, "V");
    report("R-V-2 CV 66 ms into a 2->3 V slide", fs, at66, "V");
    CHECK(std::abs(at22 - 2.631) <= 0.015);
    CHECK(std::abs(at66 - 2.950) <= 0.01);

    const auto small = slideTo(25, true);
    const double from = 2.0, to = dacVolts(25);
    const double level = from + (1.0 - std::exp(-1.0)) * (to - from);
    const auto crossings = m::risingCrossings(small, level, static_cast<std::size_t>(latch));
    REQUIRE(!crossings.empty());
    const double tau = (crossings.front() - static_cast<double>(latch)) / fs;
    report("R-V-2 63.2 % time of a 2.000->2.167 V slide", fs, tau * 1000.0, "ms");
    CHECK(std::abs(tau - 0.02207) <= 0.0005);

    const auto jump = slideTo(35, false);
    const double after = jump[static_cast<std::size_t>(latch) + static_cast<std::size_t>(std::ceil(0.0002 * fs))];
    report("R-V-2 CV error 0.2 ms after a non-slide Latch", fs, std::abs(after - 3.0) * 1000.0, "mV");
    CHECK(std::abs(after - 3.0) <= 0.001);
}

// ---- R-V-3 -------------------------------------------------------------------------------------------

inline void checkRV3(double fs)
{
    VoiceRig rig(fs, VoiceParameters {});
    rig.render(samplesOf(fs, 1.5), heldNote(codeForCv(2.75), 0));
    const auto saw = rig.record.signal(&VoiceProbes::saw);
    const auto a = indexOf(fs, 0.5), b = saw.size();
    const double hi = m::peak(saw, a, b), lo = m::trough(saw, a, b);
    report("R-V-3 SAW maximum", fs, hi, "V");
    report("R-V-3 SAW minimum", fs, lo, "V");
    CHECK(std::abs(hi - 10.85) <= 0.3);
    CHECK(std::abs(lo - 5.60) <= 0.3);

    // Resets: runs of rising samples. Check each rise and each falling segment between them.
    std::vector<std::pair<std::size_t, std::size_t>> rises; // [first rising sample, last rising sample]
    for (std::size_t n = a + 1; n < b; ++n)
    {
        if (saw[n] > saw[n - 1] + 1e-4)
        {
            if (!rises.empty() && rises.back().second + 1 == n)
                rises.back().second = n;
            else
                rises.push_back({ n, n });
        }
    }
    REQUIRE(rises.size() > 50);
    int worstRiseSamples = 0;
    double worstLinearity = 0.0;
    bool monotonic = true;
    for (std::size_t k = 0; k + 1 < rises.size(); ++k)
    {
        // rise: from the sample before the run (below 6.0 V) to above 10.5 V
        const std::size_t before = rises[k].first - 1;
        CHECK(saw[before] < 6.0);
        std::size_t above = before;
        while (above < b && saw[above] <= 10.5)
            ++above;
        worstRiseSamples = std::max(worstRiseSamples, static_cast<int>(above - before));

        const std::size_t segA = rises[k].second + 1, segB = rises[k + 1].first - 1; // [segA, segB)
        for (std::size_t n = segA + 1; n < segB; ++n)
            if (saw[n] > saw[n - 1] + 1e-5)
                monotonic = false;
        // straight-line fit excluding 3 samples after the reset
        const std::size_t fitA = rises[k].first + 3;
        double st = 0, sv = 0, stt = 0, stv = 0, cnt = 0;
        for (std::size_t n = fitA; n < segB; ++n)
        {
            const double t = static_cast<double>(n);
            st += t;
            sv += saw[n];
            stt += t * t;
            stv += t * saw[n];
            cnt += 1;
        }
        const double slope = (cnt * stv - st * sv) / (cnt * stt - st * st);
        const double icpt = (sv - slope * st) / cnt;
        for (std::size_t n = fitA; n < segB; ++n)
            worstLinearity = std::max(worstLinearity, std::abs(saw[n] - (icpt + slope * static_cast<double>(n))));
    }
    report("R-V-3 samples for a reset rise (host rate)", fs, worstRiseSamples, "samples");
    report("R-V-3 linearity error", fs, worstLinearity / 5.25 * 100.0, "% of 5.25 V");
    CHECK(monotonic);
    CHECK(worstRiseSamples <= 3);
    CHECK(worstLinearity < 0.01 * 5.25);

    // The internal (oversampled) reset is shorter than 20 us.
    dsp::Oscillator osc;
    const double fsInternal = rig.voice.internalSampleRate();
    osc.prepare(fsInternal);
    osc.preRoll(110.0, 0.1);
    double previous = osc.saw();
    int longest = 0;
    int inRise = -1;
    for (int n = 0; n < static_cast<int>(fsInternal * 0.2); ++n)
    {
        osc.process(110.0);
        const double v = osc.saw();
        if (inRise < 0 && v > previous && previous < 6.0)
            inRise = 1;
        else if (inRise >= 0)
            ++inRise;
        if (inRise >= 0 && v > 10.5)
        {
            longest = std::max(longest, inRise);
            inRise = -1;
        }
        previous = v;
    }
    report("R-V-3 internal reset duration", fs, longest / fsInternal * 1e6, "us");
    CHECK(longest / fsInternal < 20e-6);
}

// ---- R-V-4 -------------------------------------------------------------------------------------------

inline void checkRV4(double fs)
{
    const double expected[] = { 60.0, 52.0, 48.0, 43.0, 37.0 };
    for (int v = 1; v <= 5; ++v)
    {
        VoiceParameters p;
        p.waveform = Waveform::square;
        VoiceRig rig(fs, p);
        rig.render(samplesOf(fs, 1.5), heldNote(codeForCv(v), 0));
        const auto sqr = rig.record.signal(&VoiceProbes::sqr);
        const auto saw = rig.record.signal(&VoiceProbes::saw);
        const auto a = indexOf(fs, 0.5), b = indexOf(fs, 1.5);
        std::vector<std::size_t> resets;
        for (std::size_t n = a + 1; n < b; ++n)
            if (saw[n] - saw[n - 1] > 2.0)
                resets.push_back(n);
        REQUIRE(resets.size() >= 3);
        std::size_t high = 0;
        for (std::size_t n = resets.front(); n < resets.back(); ++n)
            if (sqr[n] > 6.9)
                ++high;
        const double fraction = 100.0 * static_cast<double>(high) / static_cast<double>(resets.back() - resets.front());
        const double lo = m::trough(sqr, a, b), hi = m::peak(sqr, a, b);
        INFO("CV " << v << " fraction " << fraction << " min " << lo << " max " << hi << " fs " << fs);
        report(("R-V-4 SQR high fraction at CV " + std::to_string(v) + " V").c_str(), fs, fraction, "%");
        report(("R-V-4 SQR minimum at CV " + std::to_string(v) + " V").c_str(), fs, lo, "V");
        report(("R-V-4 SQR maximum at CV " + std::to_string(v) + " V").c_str(), fs, hi, "V");
        CHECK(std::abs(fraction - expected[v - 1]) <= 5.0);
        CHECK(std::abs(lo - 5.33) <= 0.05);
        CHECK(hi >= 8.0);
        CHECK(hi <= 9.0);

        if (v == 1)
        {
            // droop: SQR at 10 % of the high interval exceeds SQR at 90 % by at least 0.3 V
            double smallest = 1e9;
            for (std::size_t k = 0; k + 1 < resets.size(); ++k)
            {
                std::size_t s = resets[k];
                while (s < resets[k + 1] && sqr[s] <= 6.9)
                    ++s;
                std::size_t e = s;
                while (e < resets[k + 1] && sqr[e] > 6.9)
                    ++e;
                if (e - s < 10)
                    continue;
                const double len = static_cast<double>(e - s);
                const double v10 = sqr[s + static_cast<std::size_t>(0.1 * len)];
                const double v90 = sqr[s + static_cast<std::size_t>(0.9 * len)];
                smallest = std::min(smallest, v10 - v90);
            }
            report("R-V-4 droop 10 % -> 90 % of the high interval at CV 1 V", fs, smallest, "V");
            CHECK(smallest >= 0.3);
        }
    }
}

// ---- R-V-5, R-V-6, R-V-7 -------------------------------------------------------------------------

inline void checkRV5(double fs)
{
    const auto r = ringMeasurement(fs, calibrationSettings(), 500.0, false);
    report("R-V-5 ring period at Calibration settings", fs, 1000.0 / r.frequency, "ms");
    CHECK(std::abs(1.0 / r.frequency - 0.002) <= 0.03 * 0.002);
}

inline void checkRV6(double fs)
{
    auto p = calibrationSettings();
    p.cutoff = 0.0f;
    const auto low = ringMeasurement(fs, p, 220.0, false);
    p.cutoff = 1.0f;
    const auto high = ringMeasurement(fs, p, 2090.0, false);
    report("R-V-6 ring frequency at cutoff 0", fs, low.frequency, "Hz");
    report("R-V-6 ring frequency at cutoff 1", fs, high.frequency, "Hz");
    CHECK(std::abs(low.frequency / 220.0 - 1.0) <= 0.10);
    CHECK(std::abs(high.frequency / 2090.0 - 1.0) <= 0.10);
}

inline void checkRV6Envmod(double fs)
{
    auto p = calibrationSettings();
    p.envmod = 1.0f;
    const auto r = ringMeasurement(fs, p, 7500.0, true);
    const double ratio = r.frequency / (r.iF * 1e6);
    INFO("fs " << fs << " ring " << r.frequency << " I_f " << r.iF);
    report("R-V-6 ring frequency at envmod 1 (H4 at ENV peak)", fs, r.frequency, "Hz");
    report("R-V-6 I_f at envmod 1 (H4 at ENV peak)", fs, r.iF * 1e6, "uA");
    report("R-V-6 ring frequency / I_f", fs, ratio, "Hz/uA");
    CHECK(std::abs(ratio / 63.0 - 1.0) <= 0.05);
}

inline void checkRV7(double fs)
{
    auto p = calibrationSettings();
    const auto cal = ringMeasurement(fs, p, 500.0, false);
    p.cutoff = 1.0f;
    const auto high = ringMeasurement(fs, p, 2090.0, false);
    p.cutoff = 0.0f;
    const auto low = ringMeasurement(fs, p, 220.0, false);
    report("R-V-7 ring decay at Calibration settings", fs, cal.decayDbPerMs, "dB/ms");
    report("R-V-7 ring decay at cutoff 1", fs, high.decayDbPerMs, "dB/ms");
    report("R-V-7 ring decay at cutoff 0", fs, low.decayDbPerMs, "dB/ms");
    CHECK(std::abs(cal.decayDbPerMs - 2.45) <= 0.5);
    CHECK(high.decayDbPerMs >= 3.0);
    CHECK(high.decayDbPerMs <= 5.0);
    CHECK(low.decayDbPerMs >= 1.6);
    CHECK(low.decayDbPerMs <= 2.6);

    for (float c : { 0.0f, 0.5f, 1.0f })
        for (float e : { 0.0f, 0.5f, 1.0f })
            for (float a : { 0.0f, 0.5f, 1.0f })
                checkStability(fs, c, e, a);

    // resonance 0: a 10 mV step through H1 overshoots LADDER by less than 1 dB.
    VoiceParameters q;
    q.resonance = 0.0f;
    q.envmod = 0.0f;
    VoiceRig rig(fs, q);
    const auto step = samplesOf(fs, 0.1);
    rig.hooks = [=](std::int64_t n, VoiceHooks& h) {
        h.replaceVin = true;
        h.vin = n >= step ? 0.010 : 0.0;
    };
    rig.render(samplesOf(fs, 0.6), idleFrame);
    const auto ladder = rig.record.signal(&VoiceProbes::ladder);
    const double final = ladder.back();
    const double overshoot = m::toDb(m::peak(ladder, static_cast<std::size_t>(step)) / final);
    report("R-V-7 LADDER step overshoot at resonance 0", fs, overshoot, "dB");
    CHECK(final > 0.009);
    CHECK(overshoot < 1.0);
}

// ---- R-V-8 -------------------------------------------------------------------------------------------

inline void checkRV8(double fs)
{
    VoiceParameters p;
    p.resonance = 0.0f;
    p.envmod = 0.0f;
    p.cutoff = 0.5f;
    const auto gain = [&](double f) { return sineLevel(fs, p, false, 0.001, f, &VoiceProbes::ladder).first / 0.001; };
    const double g1 = gain(1.0);
    const double target = g1 * std::pow(10.0, -3.01 / 20.0);
    const double f3 = findCorner([&](double f) { return -gain(f); }, -target, 20.0, 150.0, 14);

    VoiceRig rig(fs, p);
    rig.render(64, idleFrame);
    const double iF = static_cast<double>(rig.record.probes.back().iF);
    const double ratio = f3 / (iF * 1e6);
    const double att64 = m::toDb(gain(64.0 * f3) / gain(128.0 * f3));
    const double att16 = m::toDb(gain(16.0 * f3) / gain(32.0 * f3));
    INFO("fs " << fs << " f3 " << f3 << " iF " << iF);
    report("R-V-8 f3 at cutoff 0.5", fs, f3, "Hz");
    report("R-V-8 f3 / I_f", fs, ratio, "Hz/uA");
    report("R-V-8 attenuation 64 f3 -> 128 f3", fs, att64, "dB");
    report("R-V-8 attenuation 16 f3 -> 32 f3", fs, att16, "dB");
    CHECK(std::abs(ratio / 6.81 - 1.0) <= 0.03);
    CHECK(std::abs(att64 - 23.3) <= 1.0);
    CHECK(std::abs(att16 - 17.5) <= 1.0);
}

// ---- R-V-9 -------------------------------------------------------------------------------------------

inline void checkRV9(double fs)
{
    const auto run = [&](float envmod) {
        VoiceParameters p;
        p.cutoff = 0.5f;
        p.decay = 1.0f;
        p.envmod = envmod;
        VoiceRig rig(fs, p);
        rig.render(samplesOf(fs, 10.4), heldNote(23, 0), true);
        const auto env = rig.record.signal(&VoiceProbes::env);
        const auto iF = rig.record.signal(&VoiceProbes::iF);
        const auto peakAt = m::argMax(env, 0, indexOf(fs, 0.3));
        return std::pair { iF[peakAt], iF[peakAt + indexOf(fs, 10.0)] };
    };
    const auto [peak0, rest0] = run(0.0f);
    const auto [peak1, rest1] = run(1.0f);
    const double span0 = std::log2(peak0 / rest0), span1 = std::log2(peak1 / rest1), shift = std::log2(rest0 / rest1);
    report("R-V-9 I_f span at envmod 0", fs, span0, "oct");
    report("R-V-9 I_f span at envmod 1", fs, span1, "oct");
    report("R-V-9 resting I_f drop envmod 0 -> 1", fs, shift, "oct");
    CHECK(std::abs(span0 / 0.89 - 1.0) <= 0.10);
    CHECK(std::abs(span1 / 5.3 - 1.0) <= 0.10);
    CHECK(std::abs(shift / 1.48 - 1.0) <= 0.15);
}

// ---- R-V-10, R-V-11, R-V-12 ------------------------------------------------------------------------

struct EnvTimes
{
    double riseTo95 = 0.0; ///< s from trigger to ENV > 9.5 V
    double peak = 0.0;
    double peakTo1V = 0.0; ///< s
};

inline EnvTimes envelopeTimes(double fs, float decay, bool accent, double seconds)
{
    VoiceParameters p;
    p.decay = decay;
    VoiceRig rig(fs, p);
    const auto start = samplesOf(fs, 0.05);
    rig.render(samplesOf(fs, seconds), notes({ { start, -1, 23, accent } }));
    const auto env = rig.record.signal(&VoiceProbes::env);
    EnvTimes t;
    const auto s0 = static_cast<std::size_t>(start);
    const auto above = m::firstIndexWhere(env, 9.5, false, s0);
    REQUIRE(above.has_value());
    t.riseTo95 = static_cast<double>(*above - s0) / fs;
    const auto pk = m::argMax(env, s0, s0 + indexOf(fs, 0.3));
    t.peak = env[pk];
    const auto below = m::firstIndexWhere(env, 1.0, true, pk);
    REQUIRE(below.has_value());
    t.peakTo1V = static_cast<double>(*below - pk) / fs;
    return t;
}

inline void checkRV10(double fs)
{
    const auto d0 = envelopeTimes(fs, 0.0f, false, 1.0);
    const auto d1 = envelopeTimes(fs, 1.0f, false, 4.0);
    const auto acc = envelopeTimes(fs, 1.0f, true, 1.0);
    report("R-V-10 ENV above 9.5 V after trigger", fs, d0.riseTo95 * 1000.0, "ms");
    report("R-V-10 ENV peak", fs, d0.peak, "V");
    report("R-V-10 ENV peak to 1.0 V at decay 0", fs, d0.peakTo1V, "s");
    report("R-V-10 ENV peak to 1.0 V at decay 1", fs, d1.peakTo1V, "s");
    report("R-V-10 ENV peak to 1.0 V with Accent at decay 1", fs, acc.peakTo1V, "s");
    for (const auto& t : { d0, d1, acc })
    {
        CHECK(t.riseTo95 <= 0.0012);
        CHECK(t.peak >= 9.6);
        CHECK(t.peak <= 10.2);
    }
    CHECK(std::abs(d0.peakTo1V / 0.18 - 1.0) <= 0.15);
    CHECK(std::abs(d1.peakTo1V / 2.5 - 1.0) <= 0.15);
    CHECK(std::abs(acc.peakTo1V / 0.18 - 1.0) <= 0.15);

    // 6 s after a Note at decay 1, ENV is 0 V.
    VoiceParameters p;
    p.decay = 1.0f;
    VoiceRig rig(fs, p);
    rig.render(samplesOf(fs, 6.0) + 1, heldNote(23, 0));
    const double env6 = static_cast<double>(rig.record.probes.back().env);
    report("R-V-10 ENV 6 s after a Note at decay 1", fs, env6, "V");
    CHECK(env6 == 0.0);
}

inline void checkRV11(double fs)
{
    VoiceRig rig(fs, VoiceParameters {});
    rig.render(samplesOf(fs, 6.0), heldNote(23, 0));
    const auto ictl = rig.record.signal(&VoiceProbes::iCtl);
    const auto pk = m::argMax(ictl);
    const double peak = ictl[pk];
    const auto below = m::firstIndexWhere(ictl, 0.01 * peak, true, pk);
    REQUIRE(below.has_value());
    const double t = static_cast<double>(*below) / fs;
    report("R-V-11 I_ctl peak", fs, peak * 1e6, "uA");
    report("R-V-11 I_ctl below 1 % of its peak after trigger", fs, t, "s");
    CHECK(std::abs(peak / 48e-6 - 1.0) <= 0.15);
    CHECK(t >= 4.2);
    CHECK(t <= 5.0);
}

inline void checkRV12(double fs)
{
    VoiceRig rig(fs, VoiceParameters {});
    const auto start = samplesOf(fs, 0.1), length = samplesOf(fs, 0.5);
    rig.render(start + length + samplesOf(fs, 0.1), notes({ { start, length, 23, false } }));
    const auto out = rig.record.output();
    const auto s0 = static_cast<std::size_t>(start), off = static_cast<std::size_t>(start + length);
    const double peak = m::peakAbs(out, s0, off);
    std::size_t first = s0;
    while (first < off && std::abs(out[first]) <= 0.01 * peak)
        ++first;
    const double onset = static_cast<double>(first - s0) / fs;
    report("R-V-12 output above 1 % of its peak after CPU Gate on", fs, onset * 1000.0, "ms");
    CHECK(onset >= 0.003);
    CHECK(onset <= 0.007);

    const auto ictl = rig.record.signal(&VoiceProbes::iCtl);
    const double atOff = ictl[off];
    const auto below90 = m::firstIndexWhere(ictl, 0.9 * atOff, true, off);
    const auto below10 = m::firstIndexWhere(ictl, 0.1 * atOff, true, off);
    REQUIRE(below90.has_value());
    REQUIRE(below10.has_value());
    const double t90 = static_cast<double>(*below90 - off) / fs, t10 = static_cast<double>(*below10 - off) / fs;
    report("R-V-12 I_ctl below 90 % after gate off", fs, t90 * 1000.0, "ms");
    report("R-V-12 I_ctl below 10 % after gate off", fs, t10 * 1000.0, "ms");
    CHECK(t90 >= 0.003);
    CHECK(t10 >= 0.007);
    CHECK(t10 <= 0.014);
}

// ---- R-V-13 ------------------------------------------------------------------------------------------

inline void checkRV13(double fs)
{
    const auto runStart = samplesOf(fs, 0.1);
    const auto length = samplesOf(fs, 0.6);
    const PatternScript script(parsePattern("Cs G / N N"), 120.0, fs, runStart, length);
    VoiceRig rig(fs, VoiceParameters {});
    rig.render(runStart + length, [&](std::int64_t n) { return script(n); });
    REQUIRE(!script.triggers.empty());
    const auto trigger = static_cast<std::size_t>(script.triggers.front());
    std::size_t fall = trigger;
    while (fall < rig.record.control.size() && rig.record.control[fall].cpuGate)
        ++fall;
    // The slide: Step 2's Latch has the Slide Line on and the gate never fell in between.
    bool slid = false;
    for (std::size_t n = trigger + 1; n < fall; ++n)
        slid = slid || (rig.record.control[n].latchEvent && rig.record.control[n].slideLine);
    REQUIRE(slid);
    REQUIRE(fall > trigger + indexOf(fs, 0.125));

    const auto env = rig.record.signal(&VoiceProbes::env);
    const auto ictl = rig.record.signal(&VoiceProbes::iCtl);
    const auto from = trigger + indexOf(fs, 0.020);
    const double reference = ictl[from];
    double envRise = -1e9, ictlRise = -1e9;
    for (std::size_t n = from + 1; n < fall; ++n)
    {
        envRise = std::max(envRise, env[n] - env[n - 1]);
        ictlRise = std::max(ictlRise, ictl[n] - ictl[n - 1]);
    }
    report("R-V-13 largest ENV rise per sample during the slide", fs, envRise * 1000.0, "mV");
    report("R-V-13 largest I_ctl rise per sample during the slide", fs, ictlRise / reference * 100.0, "% of I_ctl");
    CHECK(envRise <= 0.001);
    CHECK(ictlRise <= 0.01 * reference);
}

// ---- R-V-14 ------------------------------------------------------------------------------------------

inline double accentBoostDb(double fs, float accent)
{
    VoiceParameters p;
    p.resonance = 0.0f;
    p.envmod = 0.0f;
    p.cutoff = 1.0f;
    p.decay = 0.5f;
    p.volume = 0.3f;
    p.accent = accent;
    VoiceRig rig(fs, p);
    const auto a = samplesOf(fs, 0.1), b = samplesOf(fs, 1.1), len = samplesOf(fs, 0.3);
    rig.render(b + len + samplesOf(fs, 0.05), notes({ { a, len, 23, false }, { b, len, 23, true } }));
    const auto out = rig.record.output();
    const double first = m::peakAbs(out, static_cast<std::size_t>(a), static_cast<std::size_t>(a + len));
    const double second = m::peakAbs(out, static_cast<std::size_t>(b), static_cast<std::size_t>(b + len));
    return m::toDb(second / first);
}

inline void checkRV14(double fs)
{
    const double at0 = accentBoostDb(fs, 0.0f), atHalf = accentBoostDb(fs, 0.5f), atFull = accentBoostDb(fs, 1.0f);
    report("R-V-14 accent boost at accent 0", fs, at0, "dB");
    report("R-V-14 accent boost at accent 0.5", fs, atHalf, "dB");
    report("R-V-14 accent boost at accent 1", fs, atFull, "dB");
    CHECK(std::abs(at0) < 0.5);
    CHECK(std::abs(atHalf - 4.1) <= 1.5);
    CHECK(atFull >= 9.0);
    CHECK(atFull <= 14.0);
}

// ---- R-V-15 ------------------------------------------------------------------------------------------

inline void checkRV15(double fs)
{
    for (float resonance : { 0.0f, 1.0f })
    {
        VoiceParameters p;
        p.accent = 1.0f;
        p.envmod = 0.0f;
        p.decay = 1.0f;
        p.resonance = resonance;
        VoiceRig rig(fs, p);
        const auto start = samplesOf(fs, 0.05);
        rig.render(start + samplesOf(fs, 0.35), notes({ { start, -1, 23, true } }));
        const auto iF = rig.record.signal(&VoiceProbes::iF);
        const auto env = rig.record.signal(&VoiceProbes::env);
        const auto s0 = static_cast<std::size_t>(start), s1 = s0 + indexOf(fs, 0.3);
        const auto iPk = m::argMax(iF, s0, s1), ePk = m::argMax(env, s0, s1);
        if (resonance == 0.0f)
        {
            const double gap = std::abs(static_cast<double>(iPk) - static_cast<double>(ePk)) / fs;
            report("R-V-15 I_f peak to ENV peak at resonance 0", fs, gap * 1000.0, "ms");
            CHECK(gap <= 0.005);
        }
        else
        {
            const double at = static_cast<double>(iPk - s0) / fs;
            report("R-V-15 I_f peak after trigger at resonance 1", fs, at * 1000.0, "ms");
            CHECK(at >= 0.025);
            CHECK(at <= 0.080);
        }
    }
    // Three Accented C Notes on consecutive Sixteenth Steps at tempo 130 (synthesised playback).
    // Each Note's peak is taken up to the next trigger (the last one over 300 ms): the B.2 default of
    // 300 ms would span the later Notes (Steps are 115 ms apart), see DECISIONS.md D-Q-4.
    for (float accent : { 1.0f, 0.0f })
    {
        VoiceParameters p;
        p.resonance = 1.0f;
        p.accent = accent;
        p.envmod = 0.0f;
        const auto runStart = samplesOf(fs, 0.05), length = samplesOf(fs, 0.8);
        const PatternScript script(parsePattern("Ca Ca Ca / N N N"), 130.0, fs, runStart, length);
        VoiceRig rig(fs, p);
        rig.render(runStart + length, [&](std::int64_t n) { return script(n); });
        REQUIRE(script.triggers.size() >= 3);
        const auto iF = rig.record.signal(&VoiceProbes::iF);
        double peaks[3];
        for (std::size_t k = 0; k < 3; ++k)
        {
            const auto a = static_cast<std::size_t>(script.triggers[k]);
            const auto b = k < 2 ? static_cast<std::size_t>(script.triggers[k + 1]) : a + indexOf(fs, 0.3);
            peaks[k] = iF[m::argMax(iF, a, b)];
        }
        const double rise = std::log2(peaks[2] / peaks[0]);
        if (accent == 1.0f)
        {
            report("R-V-15 third accented I_f peak above the first (accent 1)", fs, rise, "oct");
            CHECK(rise >= 0.3);
        }
        else
        {
            const double l0 = std::log2(peaks[0]), l1 = std::log2(peaks[1]), l2 = std::log2(peaks[2]);
            const double spread = std::max({ l0, l1, l2 }) - std::min({ l0, l1, l2 });
            report("R-V-15 spread of the three I_f peaks at accent 0", fs, spread, "oct");
            CHECK(spread <= 0.02);
        }
    }
}

// ---- R-V-16 ------------------------------------------------------------------------------------------

inline void checkRV16(double fs)
{
    VoiceParameters r0;
    r0.resonance = 0.0f;
    VoiceParameters r1;
    r1.resonance = 1.0f;
    const auto levelR0 = [&](double f) { return sineLevel(fs, r0, true, 0.010, f, &VoiceProbes::v3).first; };
    const auto levelDiff = [&](double f) { return sineLevel(fs, r0, true, 0.010, f, &VoiceProbes::v3, &r1).first; };
    const double ref0 = levelR0(2000.0);
    const double corner0 = findCorner(levelR0, ref0 * std::pow(10.0, -3.01 / 20.0), 20.0, 400.0, 16);
    const double refDiff = levelDiff(2000.0);
    const double corner1 = findCorner(levelDiff, refDiff * std::pow(10.0, -3.01 / 20.0), 20.0, 600.0, 16);
    report("R-V-16 v3 corner (filter output branch)", fs, corner0, "Hz");
    report("R-V-16 v3 corner (resonance branch)", fs, corner1, "Hz");
    report("R-V-16 resonance branch / filter branch at 2 kHz", fs, refDiff / ref0, "x");
    CHECK(std::abs(corner0 / 71.6 - 1.0) <= 0.03);
    CHECK(std::abs(corner1 / 156.0 - 1.0) <= 0.03);
    CHECK(std::abs(refDiff / ref0 / 2.17 - 1.0) <= 0.10);
}

} // namespace vtb3::test::voice
