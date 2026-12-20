#include "Decimator.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vbx3::dsp
{

namespace
{
double besselI0(double x) noexcept
{
    double sum = 1.0, term = 1.0;
    const double q = x * x / 4.0;
    for (int k = 1; k < 200; ++k)
    {
        term *= q / (static_cast<double>(k) * static_cast<double>(k));
        sum += term;
        if (term < 1e-17 * sum)
            break;
    }
    return sum;
}
} // namespace

void Decimator::prepare(int factor, double hostSampleRate)
{
    taps.clear();
    buffer.clear();
    length = 0;
    position = 0;
    last = 0.0;
    if (factor <= 1)
        return;

    const double fsInternal = hostSampleRate * factor;
    const double passEdge = std::min(20000.0, 0.45 * hostSampleRate);
    const double stopEdge = hostSampleRate - passEdge;
    const double cutoff = 0.5 * hostSampleRate;
    constexpr double attenuation = 100.0;
    const double beta = 0.1102 * (attenuation - 8.7);
    const double width = (stopEdge - passEdge) / fsInternal;
    int n = static_cast<int>(std::ceil((attenuation - 7.95) / (14.36 * width))) + 1;
    if (n % 2 == 0)
        ++n;
    length = n;

    std::vector<double> h(static_cast<std::size_t>(n));
    const double fc = cutoff / fsInternal; // cycles per internal sample
    const double centre = 0.5 * (n - 1);
    const double i0Beta = besselI0(beta);
    double sum = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i - centre;
        const double sinc = t == 0.0 ? 2.0 * fc : std::sin(2.0 * std::numbers::pi * fc * t) / (std::numbers::pi * t);
        const double r = t / centre;
        const double window = besselI0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / i0Beta;
        h[static_cast<std::size_t>(i)] = sinc * window;
        sum += h[static_cast<std::size_t>(i)];
    }
    // Unity gain at DC; reversed so that taps[k] multiplies the k-th oldest sample.
    taps.resize(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        taps[static_cast<std::size_t>(i)] = h[static_cast<std::size_t>(n - 1 - i)] / sum;
    buffer.assign(static_cast<std::size_t>(2 * n), 0.0);
}

void Decimator::reset() noexcept
{
    std::fill(buffer.begin(), buffer.end(), 0.0);
    position = 0;
    last = 0.0;
}

double Decimator::output() const noexcept
{
    if (taps.empty())
        return last;
    // buffer[position .. position + length) holds the samples oldest first.
    const double* x = buffer.data() + position;
    const double* h = taps.data();
    double acc0 = 0.0, acc1 = 0.0, acc2 = 0.0, acc3 = 0.0;
    int i = 0;
    for (; i + 3 < length; i += 4)
    {
        acc0 += h[i] * x[i];
        acc1 += h[i + 1] * x[i + 1];
        acc2 += h[i + 2] * x[i + 2];
        acc3 += h[i + 3] * x[i + 3];
    }
    for (; i < length; ++i)
        acc0 += h[i] * x[i];
    return (acc0 + acc1) + (acc2 + acc3);
}

} // namespace vbx3::dsp
