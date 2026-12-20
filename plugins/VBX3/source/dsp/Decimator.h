#pragma once

// Linear-phase FIR decimator from the internal (oversampled) rate to the host rate: a Kaiser-windowed
// sinc designed at prepare time with its cut-off at half the host rate, a pass band up to 20 kHz
// (or 45 % of the host rate) and at least 100 dB attenuation from host rate - 20 kHz up, so nothing
// folds into the audio band (N-4).

#include <vector>

namespace vbx3::dsp
{

class Decimator
{
public:
    /** Allocates. `factor` 1 makes the decimator a pass-through. */
    void prepare(int factor, double hostSampleRate);

    void reset() noexcept;

    /** One internal-rate input sample. */
    void push(double x) noexcept
    {
        if (taps.empty())
        {
            last = x;
            return;
        }
        buffer[static_cast<std::size_t>(position)] = x;
        buffer[static_cast<std::size_t>(position + length)] = x;
        if (++position == length)
            position = 0;
    }

    /** Output at the most recent input sample. */
    double output() const noexcept;

    int numTaps() const noexcept { return length; }

private:
    std::vector<double> taps;   // reversed, so the dot product runs over the buffer in order
    std::vector<double> buffer; // two copies of the delay line
    int length = 0;
    int position = 0;
    double last = 0.0;
};

} // namespace vbx3::dsp
