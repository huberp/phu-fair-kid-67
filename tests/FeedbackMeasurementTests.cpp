#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "tools/PhaseSweep.h"

#include <array>
#include <cmath>
#include <numbers>

namespace {

constexpr std::size_t phaseCount = 32;
constexpr double rate = 96000.0;
constexpr double toneHz = 1000.0;

std::array<double, phaseCount> phases()
{
    std::array<double, phaseCount> result{};
    for (std::size_t i = 0; i < phaseCount; ++i)
        result[i] = 2.0 * std::numbers::pi * i / phaseCount;
    return result;
}

} // namespace

// tests: REQ-TIMING-1, D-FAIRKID-5
TEST_CASE("Phase-swept fundamental recovers a known sub-cycle GR envelope", "[feedback-measurement]")
{
    const auto phase = phases();
    constexpr double initialGr = 0.5;
    constexpr double finalGr = 10.0;
    constexpr double tau = 0.0002;
    constexpr int samples = 2 * static_cast<int>(rate / toneHz);
    std::array<double, samples> gr{};

    for (int n = 0; n < samples; ++n) {
        const double time = n / rate;
        const double trueGr = initialGr + (finalGr - initialGr) * (1.0 - std::exp(-time / tau));
        std::array<double, phaseCount> waveform{};
        for (std::size_t p = 0; p < phaseCount; ++p) {
            const double angle = phase[p] + 2.0 * std::numbers::pi * toneHz * time;
            const double fundamental = std::pow(10.0, -trueGr / 20.0) * std::sin(angle);
            const double harmonic = 0.04 * std::sin(3.0 * angle + 0.2);
            waveform[p] = fundamental + harmonic;
        }
        const auto amplitude = Measurements::phaseSynchronousFundamental(waveform, phase,
            2.0 * std::numbers::pi * toneHz * time);
        REQUIRE(amplitude.has_value());
        gr[n] = -20.0 * std::log10(*amplitude);
    }

    const auto measured = Measurements::firstCrossingTime(gr, initialGr, finalGr, 1.0 - std::exp(-1.0), rate);
    REQUIRE(measured.has_value());
    REQUIRE_THAT(*measured, Catch::Matchers::WithinAbs(tau, 0.5 / rate));
}

// tests: REQ-TIMING-1, D-FAIRKID-5
TEST_CASE("Attack crossing time rejects invalid or unbracketed envelopes", "[feedback-measurement]")
{
    const std::array<double, 4> flat{0.0, 0.0, 0.0, 0.0};
    const std::array<double, 4> unbracketed{0.0, 0.2, 0.4, 0.6};
    REQUIRE_FALSE(Measurements::firstCrossingTime(flat, 0.0, 1.0, 0.632, rate));
    REQUIRE_FALSE(Measurements::firstCrossingTime(unbracketed, 0.0, 1.0, 0.632, rate));
    REQUIRE_FALSE(Measurements::firstCrossingTime(flat, 0.0, 0.0, 0.632, rate));
}
