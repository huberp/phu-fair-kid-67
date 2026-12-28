#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "DSP/Models/Fairchild/FeedbackCalibration.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

using Catch::Matchers::WithinAbs;
using Models::FairchildFeedbackPath;
using Models::FairchildForwardPath;
using Models::feedbackCalibration;
using Models::feedbackPresets;
using Models::Sidechain::TimingPosition;

constexpr int rate = 96000;
constexpr int period = rate / 1000;

float sine(int sample, double levelDbm)
{
    const double phase = 2.0 * std::numbers::pi * (sample % period) / period;
    return static_cast<float>(std::pow(10.0, (levelDbm - 19.2) / 20.0) * std::sin(phase));
}

double settledGainReduction(double inputDbm, Models::ThresholdPositions positions)
{
    FairchildFeedbackPath wet;
    FairchildForwardPath dry;
    REQUIRE(wet.prepare(rate, positions, feedbackCalibration));
    REQUIRE(dry.prepare(rate, -7.0));
    double wetPower = 0.0, dryPower = 0.0;
    for (int i = 0; i < rate + rate / 20; ++i) {
        const float x = sine(i, inputDbm);
        const auto withCv = wet.processSample(x);
        const auto withoutCv = dry.processSample(x, 0.0);
        if (!withCv || !withoutCv)
            FAIL("solve failed at " << inputDbm << " dBm, sample " << i);
        if (i >= rate) {
            wetPower += static_cast<double>(*withCv) * *withCv;
            dryPower += static_cast<double>(*withoutCv) * *withoutCv;
        }
    }
    return 10.0 * std::log10(dryPower / wetPower);
}

double findGrPoint(Models::ThresholdPositions positions, double targetGr)
{
    double low = -12.0, high = 25.0;
    REQUIRE(settledGainReduction(low, positions) < targetGr);
    REQUIRE(settledGainReduction(high, positions) > targetGr);
    for (int i = 0; i < 12; ++i) {
        const double mid = (low + high) / 2.0;
        if (settledGainReduction(mid, positions) < targetGr)
            low = mid;
        else
            high = mid;
    }
    return (low + high) / 2.0;
}

// Worst ratio over 32 step phases of the first-50 ms peak to the final-10 ms peak.
double worstPhaseOvershootDb(double endDbm, TimingPosition position)
{
    const double startPeak = std::pow(10.0, (endDbm - 10.0 - 19.2) / 20.0);
    const double endPeak = std::pow(10.0, (endDbm - 19.2) / 20.0);
    double worst = -1.0e9;
    for (int p = 0; p < 32; ++p) {
        FairchildFeedbackPath path;
        REQUIRE(path.prepare(rate, feedbackPresets[2], feedbackCalibration, position));
        const auto tone = [p](int n) {
            return std::sin(2.0 * std::numbers::pi * (p / 32.0 + static_cast<double>(n) / period));
        };
        for (int n = 0; n < rate / 10; ++n) {
            if (!path.processSample(static_cast<float>(startPeak * tone(n))))
                FAIL("solve failed before the step, phase " << p << ", sample " << n);
        }
        double stepPeak = 0.0, steadyPeak = 0.0;
        for (int n = 0; n < rate / 20; ++n) {
            const auto out = path.processSample(static_cast<float>(endPeak * tone(n)));
            if (!out)
                FAIL("solve failed after the step, phase " << p << ", sample " << n);
            stepPeak = std::max(stepPeak, std::abs(static_cast<double>(*out)));
            if (n >= rate / 20 - rate / 100)
                steadyPeak = std::max(steadyPeak, std::abs(static_cast<double>(*out)));
        }
        worst = std::max(worst, 20.0 * std::log10(stepPeak / steadyPeak));
    }
    return worst;
}

} // namespace

// tests: REQ-SIDECHAIN-1, D-FAIRKID-3, D-FAIRKID-4
TEST_CASE("SidechainFeedbackTapTest: T102 drives detection one sample later", "[feedback]")
{
    FairchildFeedbackPath attenuated, unattenuated;
    const auto factory = feedbackPresets[2];
    REQUIRE(attenuated.prepare(rate, factory, feedbackCalibration, TimingPosition::P1, -60.0));
    REQUIRE(unattenuated.prepare(rate, factory, feedbackCalibration, TimingPosition::P1, 0.0));

    Models::FeedbackSampleTrace trace{};
    const auto first = unattenuated.processSample(2.0f, &trace);
    REQUIRE(first.has_value());
    REQUIRE(trace.t102Tap == 0.0f);
    REQUIRE(trace.rectified == 0.0);
    REQUIRE(trace.targetCv == 0.0);
    REQUIRE(unattenuated.cvVolts() == 0.0);
    REQUIRE(unattenuated.processSample(0.0f, &trace).has_value());
    REQUIRE(trace.t102Tap == *first);
    REQUIRE(trace.rectified > 0.0);
    REQUIRE(trace.appliedCv == unattenuated.cvVolts());
    REQUIRE(trace.appliedCv > 0.0);
    REQUIRE(trace.appliedCv < trace.targetCv);

    for (int i = 0; i < 2 * period; ++i) {
        REQUIRE(attenuated.processSample(sine(i, 16.0)).has_value());
        REQUIRE(attenuated.cvVolts() == 0.0);
    }
}

// tests: REQ-SIDECHAIN-2, D-FAIRKID-3
TEST_CASE("FullWaveDetectorTest: opposite polarities drive equal CV", "[feedback]")
{
    FairchildFeedbackPath positive, negative;
    REQUIRE(positive.prepare(rate, feedbackPresets[2], feedbackCalibration));
    REQUIRE(negative.prepare(rate, feedbackPresets[2], feedbackCalibration));
    double maxCv = 0.0;
    for (int i = 0; i < 10 * period; ++i) {
        const auto x = sine(i, 16.0);
        const auto p = positive.processSample(x);
        const auto n = negative.processSample(-x);
        if (!p || !n)
            FAIL("feedback did not converge");
        REQUIRE_THAT(positive.cvVolts(), WithinAbs(negative.cvVolts(), 1e-4));
        maxCv = std::max(maxCv, positive.cvVolts());
    }
    REQUIRE(maxCv > 10.0);
}

// tests: REQ-SIDECHAIN-3, D-FAIRKID-3
TEST_CASE("AcThresholdPointTest: the AC knob moves the observed 10 dB point", "[feedback]")
{
    const auto factory = feedbackPresets[2];
    const auto fullAc = findGrPoint(factory, 10.0);
    const auto backedOff = findGrPoint({0.8, factory.dc}, 10.0);
    CAPTURE(fullAc, backedOff);
    REQUIRE(backedOff > fullAc + 1.0);
    REQUIRE_THAT(settledGainReduction(fullAc, factory), WithinAbs(10.0, 0.02));
}

// tests: REQ-SIDECHAIN-4, D-FAIRKID-16
TEST_CASE("DcThresholdPointTest: the DC knob moves the observed 3 dB point", "[feedback]")
{
    const auto factory = feedbackPresets[2];
    const auto knee = findGrPoint(factory, 3.0);
    const auto earlier = findGrPoint(feedbackPresets[3], 3.0);
    CAPTURE(knee, earlier);
    REQUIRE(earlier < knee - 1.0);
    REQUIRE_THAT(settledGainReduction(knee, factory), WithinAbs(3.0, 0.02));
}

// tests: REQ-SIDECHAIN-5, D-FAIRKID-3
TEST_CASE("BelowThresholdGainTest: limiting presets pass tones 10 dB below the DC point", "[feedback]")
{
    for (std::size_t i = 1; i < feedbackPresets.size(); ++i) {
        const auto positions = feedbackPresets[i];
        const auto threshold = findGrPoint(positions, 3.0);
        CAPTURE(i, threshold);
        REQUIRE(settledGainReduction(threshold - 10.0, positions) < 0.5);
    }
}

// tests: REQ-SIDECHAIN-6, D-FAIRKID-4, D-FAIRKID-17
// Characterization, not conformance: the 1 dB bound is provisional. Update the
// recorded values deliberately, with docs/feedback-calibration.md.
TEST_CASE("FeedbackOvershootCharacterizationTest: worst-phase step overshoot stays at its recorded value", "[feedback]")
{
    const auto endDbm = findGrPoint(feedbackPresets[2], 10.0);
    const auto fast = worstPhaseOvershootDb(endDbm, TimingPosition::P1);
    const auto slow = worstPhaseOvershootDb(endDbm, TimingPosition::P3);
    CAPTURE(endDbm, fast, slow);
    REQUIRE_THAT(fast, WithinAbs(7.55, 0.3));
    REQUIRE_THAT(slow, WithinAbs(8.27, 0.3));
}

// tests: D-FAIRKID-3
TEST_CASE("Feedback with AC off ignores DC bias and follows the forward path", "[feedback]")
{
    FairchildForwardPath forward;
    FairchildFeedbackPath feedback;
    REQUIRE(forward.prepare(rate, -7.0));
    REQUIRE(feedback.prepare(rate, {0.0, 1.0}, feedbackCalibration));
    for (int i = 0; i < 3 * period; ++i) {
        const auto input = sine(i, 18.0);
        const auto ref = forward.processSample(input, 0.0);
        REQUIRE(ref.has_value());
        REQUIRE(feedback.processSample(input) == ref);
        REQUIRE(feedback.cvVolts() == 0.0);
    }
}

// tests: D-FAIRKID-5
TEST_CASE("Fixed timing change preserves a charged envelope", "[feedback]")
{
    FairchildFeedbackPath path;
    REQUIRE(path.prepare(rate, feedbackPresets[2], feedbackCalibration, TimingPosition::P1));
    for (int i = 0; i < 10 * period; ++i)
        REQUIRE(path.processSample(sine(i, 16.0)).has_value());
    const auto charged = path.cvVolts();
    REQUIRE(charged > 10.0);
    REQUIRE(path.setTimingPosition(TimingPosition::P4));
    REQUIRE(path.cvVolts() == charged);
    REQUIRE_FALSE(path.setTimingPosition(TimingPosition::P5));
    REQUIRE(path.cvVolts() == charged);
}
