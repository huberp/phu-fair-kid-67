#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "src/DSP/Models/Fairchild/FairchildForwardPath.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace {

using Catch::Matchers::WithinAbs;
using Models::FairchildForwardPath;

constexpr int rate = 96000;
constexpr int captureSize = rate / 10;
constexpr double dbmAtFullScale = 19.2;
constexpr double tau = 2.0 * std::numbers::pi;

double binPower(const std::vector<float>& samples, int frequency)
{
    const double coefficient = 2.0 * std::cos(tau * frequency / rate);
    double last = 0.0;
    double previous = 0.0;
    for (const auto x : samples) {
        const double next = x + coefficient * last - previous;
        previous = last;
        last = next;
    }
    return last * last + previous * previous - coefficient * last * previous;
}

std::vector<float> capture(double inputDbm, int frequency = 1000, double cv = 0.0,
                           double trimDb = 0.0, int settle = rate)
{
    FairchildForwardPath path;
    REQUIRE(path.prepare(rate, trimDb));
    const auto peak = std::pow(10.0, (inputDbm - dbmAtFullScale) / 20.0);
    std::vector<float> output;
    output.reserve(captureSize);
    for (int i = 0; i < settle + captureSize; ++i) {
        const auto in = static_cast<float>(peak * std::sin(tau * frequency * i / rate));
        const auto out = path.processSample(in, cv);
        if (!out || !std::isfinite(*out))
            FAIL("Forward solve failed at sample " << i << ", input " << inputDbm
                 << " dBm, CV " << cv << " V");
        if (i >= settle)
            output.push_back(*out);
    }
    return output;
}

double fundamentalDbm(const std::vector<float>& samples, int frequency = 1000)
{
    const double peak = 2.0 * std::sqrt(binPower(samples, frequency)) / samples.size();
    return dbmAtFullScale + 20.0 * std::log10(peak);
}

double thdPlusNoisePercent(const std::vector<float>& samples)
{
    double residualPower = 0.0;
    for (int frequency = 20; frequency <= 20000; frequency += rate / captureSize) {
        if (frequency != 1000)
            residualPower += binPower(samples, frequency);
    }
    return 100.0 * std::sqrt(residualPower / binPower(samples, 1000));
}

// Find the stimulus that meets the requested level. Final measurements below
// always use a fresh path and the full 1 s settling time.
template <typename Measure>
double findLevel(double low, double high, double target, Measure measure)
{
    REQUIRE(measure(low) <= target);
    REQUIRE(measure(high) >= target);
    for (int i = 0; i < 12; ++i) {
        const auto mid = (low + high) / 2.0;
        if (measure(mid) < target)
            low = mid;
        else
            high = mid;
    }
    return (low + high) / 2.0;
}

} // namespace

// tests: REQ-AUDIOPATH-2, D-FAIRKID-1
TEST_CASE("AudioAmplifierGainTest: 7 dB without input attenuation", "[forward-path]")
{
    REQUIRE_THAT(fundamentalDbm(capture(-20.0)) + 20.0, WithinAbs(7.0, 0.1));
}

// tests: REQ-AUDIOPATH-1, D-FAIRKID-1
TEST_CASE("AudioUnityTransferTest: unity trim holds across program levels", "[forward-path]")
{
    for (int level = -10; level <= 18; level += 2) {
        CAPTURE(level);
        REQUIRE_THAT(fundamentalDbm(capture(level, 1000, 0.0, -7.0)), WithinAbs(level, 0.5));
    }
}

// tests: REQ-AUDIOPATH-3, D-FAIRKID-1
TEST_CASE("AudioFrequencyResponseTest: flat response from 40 Hz to 15 kHz", "[forward-path]")
{
    const auto reference = fundamentalDbm(capture(-20.0, 1000, 0.0, -7.0));
    for (const int frequency : {40, 80, 200, 5000, 10000, 15000}) {
        CAPTURE(frequency);
        REQUIRE_THAT(fundamentalDbm(capture(-20.0, frequency, 0.0, -7.0), frequency),
                     WithinAbs(reference, 1.0));
    }
}

// tests: REQ-AUDIOPATH-4, D-FAIRKID-1
TEST_CASE("AudioUncompressedDistortionTest: less than 1% at +18 dBm", "[forward-path]")
{
    const auto inputDbm = findLevel(9.0, 13.0, 18.0, [](double input) {
        return fundamentalDbm(capture(input, 1000, 0.0, 0.0, rate / 10));
    });
    const auto output = capture(inputDbm);
    CAPTURE(inputDbm);
    REQUIRE_THAT(fundamentalDbm(output), WithinAbs(18.0, 0.02));
    REQUIRE(thdPlusNoisePercent(output) < 1.0);
}

// tests: REQ-AUDIOPATH-5, D-FAIRKID-1
TEST_CASE("AudioLimitedDistortionTest: less than 1% at +12 dBm and 10 dB GR", "[forward-path]")
{
    const auto inputDbm = findLevel(13.0, 17.0, 22.0, [](double input) {
        return fundamentalDbm(capture(input, 1000, 0.0, 0.0, rate / 10));
    });
    const auto cv = findLevel(0.0, 60.0, -12.0, [=](double voltage) {
        return -fundamentalDbm(capture(inputDbm, 1000, voltage, 0.0, rate / 10));
    });
    const auto limited = capture(inputDbm, 1000, cv);
    const auto limitedDbm = fundamentalDbm(limited);
    CAPTURE(inputDbm, cv);
    REQUIRE_THAT(limitedDbm, WithinAbs(12.0, 0.02));
    REQUIRE_THAT(fundamentalDbm(capture(inputDbm)) - limitedDbm, WithinAbs(10.0, 0.03));
    REQUIRE(thdPlusNoisePercent(limited) < 1.0);
}

// tests: D-FAIRKID-1
TEST_CASE("AudioHeadroomTest: can produce +27 dBm without limiting", "[forward-path]")
{
    const auto inputDbm = findLevel(18.0, 22.0, 27.0, [](double input) {
        return fundamentalDbm(capture(input, 1000, 0.0, 0.0, rate / 10));
    });
    const auto output = capture(inputDbm);
    CAPTURE(inputDbm, thdPlusNoisePercent(output));
    REQUIRE_THAT(fundamentalDbm(output), WithinAbs(27.0, 0.02));
}

// tests: REQ-AUDIOPATH-6, REQ-AUDIOPATH-7, D-FAIRKID-2
TEST_CASE("BalanceFeedthroughNullTest: only mismatched arms pass common-mode CV", "[forward-path]")
{
    const auto peak = [](double balance) {
        FairchildForwardPath path;
        REQUIRE(path.prepare(rate, 0.0, balance));
        float feedthrough = 0.0f;
        for (int i = 0; i < rate / 10; ++i) {
            const auto out = path.processSample(0.0f, i < 100 ? 0.0 : 38.0);
            REQUIRE(out.has_value());
            if (i < 100)
                REQUIRE(std::abs(*out) < 1e-7f);
            feedthrough = std::max(feedthrough, std::abs(*out));
        }
        return feedthrough;
    };
    const auto balanced = peak(0.0);
    REQUIRE(balanced < 1e-7f);
    REQUIRE(peak(-1.0) > 1e-4f);
    REQUIRE(peak(1.0) > 1e-4f);
}

TEST_CASE("Forward audio path rejects invalid operating conditions", "[forward-path]")
{
    FairchildForwardPath path;
    REQUIRE_FALSE(path.processSample(0.0f, 0.0));
    REQUIRE_FALSE(path.prepare(0.0));
    REQUIRE_FALSE(path.prepare(rate, 0.0, 1.01));
    REQUIRE(path.prepare(rate));
    REQUIRE_FALSE(path.processSample(0.0f, -1.0));
    REQUIRE(path.processSample(0.0f, 0.0) == 0.0f);
}
