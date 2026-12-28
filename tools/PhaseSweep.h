#pragma once

#include <cmath>
#include <numbers>
#include <optional>
#include <span>

namespace Measurements {

inline std::optional<double> phaseSynchronousFundamental(std::span<const double> samples,
                                                         std::span<const double> phaseOffsets,
                                                         double phaseAdvance) noexcept
{
    if (samples.size() < 4 || samples.size() != phaseOffsets.size() || !std::isfinite(phaseAdvance))
        return std::nullopt;

    double inPhase = 0.0;
    double quadrature = 0.0;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        if (!std::isfinite(samples[i]) || !std::isfinite(phaseOffsets[i]))
            return std::nullopt;
        const double phase = phaseOffsets[i] + phaseAdvance;
        inPhase += samples[i] * std::cos(phase);
        quadrature += samples[i] * std::sin(phase);
    }

    const double scale = 2.0 / samples.size();
    return scale * std::hypot(inPhase, quadrature);
}

inline std::optional<double> firstCrossingTime(std::span<const double> values,
                                               double initial,
                                               double final,
                                               double fraction,
                                               double sampleRate) noexcept
{
    if (values.size() < 2 || !std::isfinite(initial) || !std::isfinite(final) ||
        !std::isfinite(fraction) || fraction <= 0.0 || fraction >= 1.0 ||
        !std::isfinite(sampleRate) || sampleRate <= 0.0 || final <= initial)
        return std::nullopt;

    const double target = initial + fraction * (final - initial);
    for (std::size_t i = 1; i < values.size(); ++i) {
        if (!std::isfinite(values[i - 1]) || !std::isfinite(values[i]))
            return std::nullopt;
        if (values[i - 1] < target && values[i] >= target) {
            const double span = values[i] - values[i - 1];
            if (span <= 0.0)
                return std::nullopt;
            const double sample = static_cast<double>(i - 1) + (target - values[i - 1]) / span;
            return sample / sampleRate;
        }
    }
    return std::nullopt;
}

} // namespace Measurements
