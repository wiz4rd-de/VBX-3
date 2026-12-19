#pragma once

// Measurement helpers for audio and Probe signals (spec Appendix B.2). Test-only, header-only,
// no dependencies beyond the standard library. Signals are std::vector<double> sampled at `fs`.
// Indices are sample indices into the vector; times are in seconds unless the name says otherwise.

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <vector>

namespace vtb3::test::measure
{

using Signal = std::vector<double>;

// ---- Level -----------------------------------------------------------------------------------------

inline double peak(const Signal& s, std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    double m = -INFINITY;
    for (std::size_t i = start; i < end; ++i)
        m = std::max(m, s[i]);
    return m;
}

inline double trough(const Signal& s, std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    double m = INFINITY;
    for (std::size_t i = start; i < end; ++i)
        m = std::min(m, s[i]);
    return m;
}

inline double peakAbs(const Signal& s, std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    double m = 0.0;
    for (std::size_t i = start; i < end; ++i)
        m = std::max(m, std::abs(s[i]));
    return m;
}

inline std::size_t argMax(const Signal& s, std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    std::size_t best = start;
    for (std::size_t i = start; i < end; ++i)
        if (s[i] > s[best])
            best = i;
    return best;
}

inline double mean(const Signal& s, std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    if (end <= start)
        return 0.0;
    double sum = 0.0;
    for (std::size_t i = start; i < end; ++i)
        sum += s[i];
    return sum / static_cast<double>(end - start);
}

inline double rms(const Signal& s, std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    if (end <= start)
        return 0.0;
    double sum = 0.0;
    for (std::size_t i = start; i < end; ++i)
        sum += s[i] * s[i];
    return std::sqrt(sum / static_cast<double>(end - start));
}

inline double toDb(double amplitudeRatio) { return 20.0 * std::log10(amplitudeRatio); }
inline double cents(double f, double reference) { return 1200.0 * std::log2(f / reference); }

/** First index in [start, end) whose value is above (or, with `below`, under) `threshold`. */
inline std::optional<std::size_t> firstIndexWhere(const Signal& s, double threshold, bool below = false,
                                                  std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    for (std::size_t i = start; i < end; ++i)
        if (below ? s[i] < threshold : s[i] > threshold)
            return i;
    return std::nullopt;
}

// ---- Crossings and frequency ---------------------------------------------------------------------

/** Times (in samples, fractional) at which s rises through `level`, linearly interpolated. */
inline std::vector<double> risingCrossings(const Signal& s, double level, std::size_t start = 0,
                                           std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    std::vector<double> crossings;
    for (std::size_t i = std::max<std::size_t>(start, 1); i < end; ++i)
    {
        const double a = s[i - 1] - level;
        const double b = s[i] - level;
        if (a < 0.0 && b >= 0.0)
            crossings.push_back(static_cast<double>(i - 1) + a / (a - b));
    }
    return crossings;
}

/** f = (N - 1) / (t_N - t_1) over the rising crossings of `level` in [start, end) (B.2). */
inline double frequencyFromCrossings(const Signal& s, double fs, double level, std::size_t start = 0,
                                     std::size_t end = SIZE_MAX)
{
    const auto c = risingCrossings(s, level, start, end);
    if (c.size() < 2)
        return 0.0;
    return static_cast<double>(c.size() - 1) * fs / (c.back() - c.front());
}

/** B.2 fundamental: SAW rising through 8.225 V over 1.0 s starting 0.2 s after the Note start. */
inline double fundamentalFromSaw(const Signal& saw, double fs, std::size_t noteStart)
{
    const auto start = noteStart + static_cast<std::size_t>(0.2 * fs);
    const auto end = start + static_cast<std::size_t>(1.0 * fs);
    return frequencyFromCrossings(saw, fs, 8.225, start, end);
}

/** Frequency of a periodic signal from its rising crossings of its mean level. */
inline double estimateFrequency(const Signal& s, double fs, std::size_t start = 0, std::size_t end = SIZE_MAX)
{
    return frequencyFromCrossings(s, fs, mean(s, start, end), start, end);
}

// ---- Filters -----------------------------------------------------------------------------------------

/** Biquad, direct form I, double precision. */
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

    Signal apply(const Signal& x) const
    {
        Signal y(x.size());
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        for (std::size_t i = 0; i < x.size(); ++i)
        {
            const double v = b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1;
            x1 = x[i];
            y2 = y1;
            y1 = v;
            y[i] = v;
        }
        return y;
    }
};

/** Bilinear-transform second-order high-pass with quality factor q. */
inline Biquad highpassBiquad(double fs, double fc, double q)
{
    const double w = 2.0 * std::numbers::pi * fc / fs;
    const double cosw = std::cos(w);
    const double alpha = std::sin(w) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    Biquad b;
    b.b0 = (1.0 + cosw) / 2.0 / a0;
    b.b1 = -(1.0 + cosw) / a0;
    b.b2 = (1.0 + cosw) / 2.0 / a0;
    b.a1 = -2.0 * cosw / a0;
    b.a2 = (1.0 - alpha) / a0;
    return b;
}

/** 4th-order Butterworth high-pass at fc applied forward and backward (zero phase), as B.2 asks for
    the ring measurement. The magnitude at fc is -6.02 dB (two passes of -3.01 dB). */
inline Signal butterworthHighpass4ZeroPhase(const Signal& x, double fs, double fc)
{
    // Butterworth 4th order = two biquads with Q = 1/(2 cos(pi/8)) and 1/(2 cos(3 pi/8)).
    const auto s1 = highpassBiquad(fs, fc, 1.0 / (2.0 * std::cos(std::numbers::pi / 8.0)));
    const auto s2 = highpassBiquad(fs, fc, 1.0 / (2.0 * std::cos(3.0 * std::numbers::pi / 8.0)));
    auto y = s2.apply(s1.apply(x));
    std::reverse(y.begin(), y.end());
    y = s2.apply(s1.apply(y));
    std::reverse(y.begin(), y.end());
    return y;
}

// ---- Ring measurements (B.2) ---------------------------------------------------------------------------

/** Mean interval between rising zero crossings of s from `start`, over the first `maxPeriods`
    periods or `maxSeconds`, whichever ends first; returns 1 / interval in Hz. */
inline double ringFrequency(const Signal& s, double fs, std::size_t start, int maxPeriods = 12,
                            double maxSeconds = 0.030)
{
    const auto end = std::min(s.size(), start + static_cast<std::size_t>(maxSeconds * fs) + 1);
    auto c = risingCrossings(s, 0.0, start, end);
    if (c.size() > static_cast<std::size_t>(maxPeriods) + 1)
        c.resize(static_cast<std::size_t>(maxPeriods) + 1);
    if (c.size() < 2)
        return 0.0;
    return static_cast<double>(c.size() - 1) * fs / (c.back() - c.front());
}

/** Local extrema of |s| from `start`: indices i with |s[i]| >= both neighbours, where s changes
    direction (one per half period of a ringing signal). */
inline std::vector<std::size_t> localExtremaOfAbs(const Signal& s, std::size_t start, std::size_t end = SIZE_MAX)
{
    end = std::min(end, s.size());
    std::vector<std::size_t> extrema;
    for (std::size_t i = std::max<std::size_t>(start, 1); i + 1 < end; ++i)
    {
        const bool isMax = s[i] > s[i - 1] && s[i] >= s[i + 1];
        const bool isMin = s[i] < s[i - 1] && s[i] <= s[i + 1];
        if (isMax || isMin)
            extrema.push_back(i);
    }
    return extrema;
}

/** B.2 ring decay rate in dB/ms (positive for a decaying ring): least-squares slope of 20 log10 |s|
    at successive local extrema, from the 2nd extremum until the first extremum 40 dB below the
    first one. */
inline double ringDecayRateDbPerMs(const Signal& s, double fs, std::size_t start)
{
    const auto extrema = localExtremaOfAbs(s, start);
    if (extrema.size() < 3)
        return 0.0;
    const double firstDb = toDb(std::abs(s[extrema[0]]));
    std::vector<double> t, db;
    for (std::size_t k = 1; k < extrema.size(); ++k)
    {
        const double level = toDb(std::abs(s[extrema[k]]));
        t.push_back(static_cast<double>(extrema[k]) / fs * 1000.0);
        db.push_back(level);
        if (level <= firstDb - 40.0)
            break;
    }
    if (t.size() < 2)
        return 0.0;
    const double mt = std::accumulate(t.begin(), t.end(), 0.0) / static_cast<double>(t.size());
    const double md = std::accumulate(db.begin(), db.end(), 0.0) / static_cast<double>(db.size());
    double num = 0.0, den = 0.0;
    for (std::size_t k = 0; k < t.size(); ++k)
    {
        num += (t[k] - mt) * (db[k] - md);
        den += (t[k] - mt) * (t[k] - mt);
    }
    return -num / den;
}

/** Least-squares slope in dB per ms of 20 log10 |s| over [start, end) (for envelope-like signals;
    samples at or below 0 are skipped). Negative for a falling signal. */
inline double levelSlopeDbPerMs(const Signal& s, double fs, std::size_t start, std::size_t end)
{
    end = std::min(end, s.size());
    double st = 0, sd = 0, stt = 0, std2 = 0;
    double n = 0;
    for (std::size_t i = start; i < end; ++i)
    {
        if (std::abs(s[i]) <= 0.0)
            continue;
        const double t = static_cast<double>(i) / fs * 1000.0;
        const double d = toDb(std::abs(s[i]));
        st += t;
        sd += d;
        stt += t * t;
        std2 += t * d;
        n += 1;
    }
    if (n < 2)
        return 0.0;
    return (n * std2 - st * sd) / (n * stt - st * st);
}

// ---- Spectrum ------------------------------------------------------------------------------------------

/** In-place radix-2 FFT; size must be a power of two. */
inline void fft(std::vector<std::complex<double>>& a)
{
    const std::size_t n = a.size();
    if (n == 0 || (n & (n - 1)) != 0)
        throw std::invalid_argument("fft size must be a power of two");
    for (std::size_t i = 1, j = 0; i < n; ++i)
    {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(a[i], a[j]);
    }
    for (std::size_t len = 2; len <= n; len <<= 1)
    {
        const double angle = -2.0 * std::numbers::pi / static_cast<double>(len);
        const std::complex<double> wlen(std::cos(angle), std::sin(angle));
        for (std::size_t i = 0; i < n; i += len)
        {
            std::complex<double> w(1.0);
            for (std::size_t j = 0; j < len / 2; ++j)
            {
                const auto u = a[i + j];
                const auto v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}

/** 4-term Blackman-Harris window of length n. */
inline std::vector<double> blackmanHarris(std::size_t n)
{
    std::vector<double> w(n);
    const double a0 = 0.35875, a1 = 0.48829, a2 = 0.14128, a3 = 0.01168;
    for (std::size_t i = 0; i < n; ++i)
    {
        const double x = 2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(n - 1);
        w[i] = a0 - a1 * std::cos(x) + a2 * std::cos(2 * x) - a3 * std::cos(3 * x);
    }
    return w;
}

struct Spectrum
{
    double binHz = 0.0;
    std::vector<double> magnitude; ///< linear, bins 0..n/2

    double frequency(std::size_t bin) const { return static_cast<double>(bin) * binHz; }
    std::size_t bin(double hz) const { return static_cast<std::size_t>(std::lround(hz / binHz)); }
};

/** Blackman-Harris windowed magnitude spectrum of s[start, start + n), n a power of two. */
inline Spectrum spectrum(const Signal& s, double fs, std::size_t start, std::size_t n)
{
    if (start + n > s.size())
        throw std::invalid_argument("spectrum range exceeds the signal");
    const auto w = blackmanHarris(n);
    std::vector<std::complex<double>> a(n);
    for (std::size_t i = 0; i < n; ++i)
        a[i] = s[start + i] * w[i];
    fft(a);
    Spectrum result;
    result.binHz = fs / static_cast<double>(n);
    result.magnitude.resize(n / 2 + 1);
    for (std::size_t i = 0; i <= n / 2; ++i)
        result.magnitude[i] = std::abs(a[i]);
    return result;
}

/** Amplitude of a sine of frequency f by single-bin DFT over n samples from `start` (B.2). The
    frequency should make n f / fs an integer (see integerCycleWindow). */
inline double singleBinAmplitude(const Signal& s, double fs, double f, std::size_t start, std::size_t n)
{
    double re = 0.0, im = 0.0;
    for (std::size_t i = 0; i < n; ++i)
    {
        const double phase = 2.0 * std::numbers::pi * f * static_cast<double>(i) / fs;
        re += s[start + i] * std::cos(phase);
        im -= s[start + i] * std::sin(phase);
    }
    return 2.0 * std::hypot(re, im) / static_cast<double>(n);
}

/** f adjusted (by less than 0.1 % for reasonable n) so that n f / fs is an integer. */
inline double adjustToIntegerCycles(double f, double fs, std::size_t n)
{
    const double cycles = std::max(1.0, std::round(f * static_cast<double>(n) / fs));
    return cycles * fs / static_cast<double>(n);
}

/** B.2 "Level of a sine": a window of N samples holding a whole number of cycles of a frequency
    adjusted from f by much less than 0.1 %. The cycle count c is the smallest that fills at least
    `minSamples`; N = round(c fs / f) and the adjusted frequency is c fs / N, so the relative
    adjustment is at most 0.5 / N. */
struct IntegerCycleWindow
{
    double frequency = 0.0;  ///< adjusted frequency
    std::size_t samples = 0; ///< N
    double cycles = 0.0;     ///< c
};

inline IntegerCycleWindow integerCycleWindow(double f, double fs, std::size_t minSamples)
{
    const double c = std::max(1.0, std::ceil(static_cast<double>(minSamples) * f / fs));
    const double n = std::max(1.0, std::round(c * fs / f));
    return { c * fs / n, static_cast<std::size_t>(n), c };
}

// ---- Edges of logic signals ------------------------------------------------------------------------

inline std::vector<std::size_t> risingEdges(const std::vector<bool>& s)
{
    std::vector<std::size_t> edges;
    for (std::size_t i = 1; i < s.size(); ++i)
        if (s[i] && !s[i - 1])
            edges.push_back(i);
    return edges;
}

inline std::vector<std::size_t> fallingEdges(const std::vector<bool>& s)
{
    std::vector<std::size_t> edges;
    for (std::size_t i = 1; i < s.size(); ++i)
        if (!s[i] && s[i - 1])
            edges.push_back(i);
    return edges;
}

} // namespace vtb3::test::measure
