// Voice: band-limiting behind the filter's input pair (DECISIONS.md D-ALIAS-2, source/dsp/Oscillator.h).
// These are not spec ACs: they check the oscillator's continuous-time description of SAW and SQR,
// which Oscillator::bandLimitedTanh() integrates. The audible result is checked in AliasingTests.cpp.

#include "../source/dsp/Circuit.h"
#include "../source/dsp/Oscillator.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

using vbx3::dsp::Oscillator;

namespace
{
constexpr double internalRate = 192000.0;

/** Small enough that tanh is linear over the swing of SAW or SQR (error below 1e-7 V). */
constexpr double linearScale = 1e-4;

/** Triangle-kernel average of SAW (weight 0) or SQR (weight 1) through the linear range of the tanh. */
double kernelAverage(const Oscillator& oscillator, double sqrWeight, double centre)
{
    return oscillator.bandLimitedTanh(linearScale * (1.0 - sqrWeight), linearScale * sqrWeight, -linearScale * centre)
               / linearScale
           + centre;
}
} // namespace

TEST_CASE("VBX3 Voice: D-ALIAS-2: the kernel average of a function linear in SAW is the polyBLEP'd saw", "[voice]")
{
    // The triangle kernel of +-1 sample is the kernel of the 2-point polyBLEP, so for a linear
    // function the average over the recorded pieces must reproduce saw() at every sample: with a
    // reset inside the kernel, on the shaper's edge and away from both.
    const double centre = Oscillator::sawTop - 0.5 * Oscillator::sawSpan;
    for (double frequency : { 55.0, 174.614, 659.255, 2093.0 })
    {
        Oscillator oscillator;
        oscillator.prepare(internalRate);
        oscillator.preRoll(frequency, 0.02);
        double worst = 0.0;
        int withReset = 0;
        for (int n = 0; n < 20000; ++n)
        {
            oscillator.process(frequency);
            worst = std::max(worst, std::abs(kernelAverage(oscillator, 0.0, centre) - oscillator.saw()));
            withReset += oscillator.needsBandLimit(false) ? 1 : 0;
        }
        INFO("frequency " << frequency << " Hz, worst difference " << worst << " V");
        CHECK(worst < 1e-6);
        // Two samples around every reset need the band-limiting, and no others (Saw only).
        const int resets = static_cast<int>(frequency * 20000.0 / internalRate);
        CHECK(withReset >= 2 * resets);
        CHECK(withReset <= 2 * (resets + 1));
    }
}

TEST_CASE("VBX3 Voice: D-ALIAS-2: the kernel average of SQR matches the shaper run at 64 times the rate", "[voice]")
{
    // Reference: the same shaper at 64 x 192 kHz, its SQR averaged with the same triangle kernel.
    // What is left between the two is the integration error of the shaper at 192 kHz (it grows
    // with the frequency). The plain polyBLEP'd sqr() is ten times further away at the top note,
    // because it leaves the turn-on edge as it is; a wrongly placed piece would be further still.
    struct Case
    {
        double frequency, limit, sqrAtLeast;
    };
    for (const auto c : { Case { 174.614, 0.035, 0.0 }, Case { 659.255, 0.05, 0.2 } })
    {
        constexpr int ratio = 64, numSamples = 6000;
        Oscillator oscillator, reference;
        oscillator.prepare(internalRate);
        oscillator.preRoll(c.frequency, 0.02);
        reference.prepare(internalRate * ratio);
        reference.preRoll(c.frequency, 0.02);

        const double centre = vbx3::dsp::VREF + 2.6;
        std::vector<double> average(numSamples), blep(numSamples), fine;
        fine.reserve(static_cast<std::size_t>(numSamples) * ratio);
        int onEdge = 0;
        for (int n = 0; n < numSamples; ++n)
        {
            oscillator.process(c.frequency);
            average[static_cast<std::size_t>(n)] = kernelAverage(oscillator, 1.0, centre);
            blep[static_cast<std::size_t>(n)] = oscillator.sqr();
            onEdge += oscillator.needsBandLimit(true) && ! oscillator.needsBandLimit(false) ? 1 : 0;
            for (int r = 0; r < ratio; ++r)
            {
                reference.process(c.frequency);
                fine.push_back(reference.naiveSqr());
            }
        }

        double worstAverage = 0.0, worstBlep = 0.0;
        for (int n = 2; n < numSamples - 2; ++n)
        {
            // Both outputs are delayed by one of their own samples: sample n is at fine index n * ratio.
            double sum = 0.0;
            for (int k = -ratio; k <= ratio; ++k)
                sum += (1.0 - std::abs(k) / static_cast<double>(ratio))
                       * fine[static_cast<std::size_t>(n * ratio + k)];
            const double expected = sum / ratio;
            worstAverage = std::max(worstAverage, std::abs(average[static_cast<std::size_t>(n)] - expected));
            worstBlep = std::max(worstBlep, std::abs(blep[static_cast<std::size_t>(n)] - expected));
        }
        INFO("frequency " << c.frequency << " Hz: kernel average " << worstAverage << " V, polyBLEP'd sqr "
                          << worstBlep << " V from the reference");
        CHECK(worstAverage < c.limit);
        CHECK(worstBlep >= c.sqrAtLeast);
        CHECK(onEdge > 0); // the turn-on edge is found without a reset nearby
    }
}
