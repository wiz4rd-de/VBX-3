// The measurement helpers against signals with known properties.

#include "support/Measure.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <numbers>

using namespace vtb3::test::measure;
using Catch::Approx;

namespace
{
constexpr double fs = 48000.0;
constexpr double pi = std::numbers::pi;

Signal sine(double f, double amplitude, std::size_t n, double offset = 0.0)
{
    Signal s(n);
    for (std::size_t i = 0; i < n; ++i)
        s[i] = offset + amplitude * std::sin(2.0 * pi * f * static_cast<double>(i) / fs);
    return s;
}

/** Falling saw like the SAW node: 10.85 V to 5.60 V. */
Signal saw(double f, std::size_t n)
{
    Signal s(n);
    double phase = 0.0;
    for (std::size_t i = 0; i < n; ++i)
    {
        s[i] = 10.85 - 5.25 * phase;
        phase += f / fs;
        if (phase >= 1.0)
            phase -= 1.0;
    }
    return s;
}

/** exp(-a t) sin(2 pi f t): decay rate 20 a log10(e) / 1000 dB/ms. */
Signal ring(double f, double dbPerMs, std::size_t n)
{
    const double a = dbPerMs * 1000.0 / (20.0 * std::log10(std::numbers::e));
    Signal s(n);
    for (std::size_t i = 0; i < n; ++i)
    {
        const double t = static_cast<double>(i) / fs;
        s[i] = std::exp(-a * t) * std::sin(2.0 * pi * f * t);
    }
    return s;
}
} // namespace

TEST_CASE("VTB3 measure: levels", "[measure]")
{
    const auto s = sine(1000.0, 0.5, 4800, 1.0);
    CHECK(peak(s) == Approx(1.5).margin(1e-3));
    CHECK(trough(s) == Approx(0.5).margin(1e-3));
    CHECK(mean(s) == Approx(1.0).margin(1e-6));
    CHECK(rms(sine(1000.0, 1.0, 4800)) == Approx(1.0 / std::sqrt(2.0)).margin(1e-6));
    CHECK(peakAbs(sine(1000.0, 0.25, 4800)) == Approx(0.25).margin(1e-3));
    CHECK(toDb(10.0) == Approx(20.0));
    CHECK(cents(220.0 * std::pow(2.0, 3.0 / 1200.0), 220.0) == Approx(3.0));
}

TEST_CASE("VTB3 measure: frequency from crossings and from the SAW Probe", "[measure]")
{
    CHECK(estimateFrequency(sine(65.406, 1.0, 96000), fs) == Approx(65.406).epsilon(1e-6));
    CHECK(estimateFrequency(sine(523.25, 1.0, 96000), fs) == Approx(523.25).epsilon(1e-6));
    const auto s = saw(110.0, static_cast<std::size_t>(1.5 * fs));
    // The saw rises through 8.225 V once per period, at its reset.
    const double f = fundamentalFromSaw(s, fs, 0);
    CHECK(std::abs(cents(f, 110.0)) < 0.5);
}

TEST_CASE("VTB3 measure: ring frequency and decay rate", "[measure]")
{
    const auto s = ring(500.0, 2.45, 4800);
    CHECK(ringFrequency(s, fs, 24) == Approx(500.0).epsilon(1e-3));
    CHECK(ringDecayRateDbPerMs(s, fs, 0) == Approx(2.45).epsilon(0.01));

    const auto fast = ring(2090.0, 4.0, 4800);
    CHECK(ringFrequency(fast, fs, 24) == Approx(2090.0).epsilon(2e-3));
    CHECK(ringDecayRateDbPerMs(fast, fs, 0) == Approx(4.0).epsilon(0.02));

    // An exponential envelope: -2 dB per ms.
    Signal env(4800);
    for (std::size_t i = 0; i < env.size(); ++i)
        env[i] = std::pow(10.0, -2.0 * (static_cast<double>(i) / fs * 1000.0) / 20.0);
    CHECK(levelSlopeDbPerMs(env, fs, 0, env.size()) == Approx(-2.0).epsilon(1e-6));
}

TEST_CASE("VTB3 measure: zero-phase 4th-order Butterworth high-pass", "[measure]")
{
    const double fc = 500.0;
    const std::size_t n = 48000;
    auto level = [&](double f)
    {
        const auto y = butterworthHighpass4ZeroPhase(sine(f, 1.0, n), fs, fc);
        return rms(y, n / 4, 3 * n / 4) * std::sqrt(2.0);
    };
    CHECK(toDb(level(fc)) == Approx(-6.02).margin(0.05));        // -3.01 dB per pass
    CHECK(toDb(level(4.0 * fc)) == Approx(0.0).margin(0.01));     // passband
    CHECK(toDb(level(fc / 2.0)) == Approx(-48.2).margin(0.5));    // 2 x 24 dB/oct, about 1 octave down

    // Zero phase: a passband sine is not shifted.
    const auto x = sine(5000.0, 1.0, n);
    const auto y = butterworthHighpass4ZeroPhase(x, fs, fc);
    double maxError = 0.0;
    for (std::size_t i = n / 4; i < 3 * n / 4; ++i)
        maxError = std::max(maxError, std::abs(x[i] - y[i]));
    CHECK(maxError < 1e-3);
}

TEST_CASE("VTB3 measure: spectrum and single-bin DFT", "[measure]")
{
    const std::size_t n = 65536;
    const double f = 1000.0;
    auto s = sine(f, 1.0, n);
    const auto t = sine(3000.0, 0.001, n); // -60 dB
    for (std::size_t i = 0; i < n; ++i)
        s[i] += t[i];

    const auto spec = spectrum(s, fs, 0, n);
    CHECK(spec.binHz == Approx(fs / static_cast<double>(n)));
    const auto main = argMax(spec.magnitude);
    CHECK(spec.frequency(main) == Approx(f).margin(spec.binHz));
    const double mainLevel = spec.magnitude[main];
    const double side = spec.magnitude[spec.bin(3000.0)];
    CHECK(toDb(side / mainLevel) == Approx(-60.0).margin(1.0));

    // Far from both tones the window's side lobes are below -90 dB.
    CHECK(toDb(spec.magnitude[spec.bin(10000.0)] / mainLevel) < -90.0);

    const double fAdjusted = adjustToIntegerCycles(71.33, fs, 240000); // 356.65 -> 357 cycles
    CHECK(std::abs(fAdjusted / 71.33 - 1.0) < 1e-3);
    CHECK(fAdjusted * 240000.0 / fs == Approx(357.0));
    CHECK(singleBinAmplitude(sine(fAdjusted, 0.01, 240000), fs, fAdjusted, 0, 240000) == Approx(0.01).epsilon(1e-6));

    // The B.2 window: a whole number of cycles in about 0.5 s, the frequency moved by far less than 0.1 %.
    for (const double tone : { 1.0, 20.0, 51.785, 71.51, 155.07, 2000.0, 3313.3 })
    {
        CAPTURE(tone);
        const auto w = integerCycleWindow(tone, fs, 24000);
        CHECK(w.samples >= 24000 - 1);
        CHECK(std::abs(w.frequency / tone - 1.0) < 1e-4);
        CHECK(w.frequency * static_cast<double>(w.samples) / fs == Approx(w.cycles).epsilon(1e-12));
        CHECK(singleBinAmplitude(sine(w.frequency, 0.01, w.samples), fs, w.frequency, 0, w.samples)
              == Approx(0.01).epsilon(1e-6));
    }
}

TEST_CASE("VTB3 measure: edges of logic signals", "[measure]")
{
    const std::vector<bool> gate { false, true, true, false, false, true, false };
    CHECK(risingEdges(gate) == std::vector<std::size_t> { 1, 5 });
    CHECK(fallingEdges(gate) == std::vector<std::size_t> { 3, 6 });
}
