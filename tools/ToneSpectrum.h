#pragma once

#include <cmath>
#include <numbers>
#include <span>

namespace Measurements {

inline double binPower(std::span<const float> samples, int rate, double frequency)
{
    const double coefficient = 2.0 * std::cos(2.0 * std::numbers::pi * frequency / rate);
    double last = 0.0;
    double previous = 0.0;
    for (const auto x : samples) {
        const double next = x + coefficient * last - previous;
        previous = last;
        last = next;
    }
    return last * last + previous * previous - coefficient * last * previous;
}

inline double thdPlusNoisePercent(std::span<const float> samples, int rate)
{
    const double binHz = static_cast<double>(rate) / samples.size();
    const int firstBin = static_cast<int>(std::ceil(20.0 / binHz));
    const int lastBin = static_cast<int>(std::floor(20000.0 / binHz));
    const int fundamentalBin = static_cast<int>(std::lround(1000.0 / binHz));
    double residualPower = 0.0;
    for (int bin = firstBin; bin <= lastBin; ++bin) {
        if (bin != fundamentalBin)
            residualPower += binPower(samples, rate, bin * binHz);
    }
    return 100.0 * std::sqrt(residualPower / binPower(samples, rate, 1000));
}

} // namespace Measurements
