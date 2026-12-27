#pragma once

#include "FairchildForwardPath.h"
#include "../Sidechain/TimingNetwork.h"

#include <optional>

namespace Models {

struct ThresholdPositions {
    double ac;
    double dc;
};

struct FeedbackParameters {
    double asymptoteDbm;
    double dcShiftDb;
    double acShiftDb;
    double dcCurvatureDb;
    double kneeWidthDb;
    double kneeExponent;
    double acKneeInteraction;
    double driveVolts;
    double acDriveInteraction;
    double maxCvVolts;
    double highpassHz;
    double lowpassHz;
    double releaseCvScale;
};

struct FeedbackSampleTrace {
    float t102Tap;
    double rectified;
    double targetCv;
    double appliedCv;
};

/// Offline one-channel reference. Thresholds act on programme level; the
/// normalized AC zero position disables limiting regardless of DC position.
// implements: REQ-SIDECHAIN-1, REQ-SIDECHAIN-2, D-FAIRKID-3, D-FAIRKID-4, D-FAIRKID-16
// implements: D-FAIRKID-5
class FairchildFeedbackPath {
public:
    [[nodiscard]] bool prepare(double sampleRate, ThresholdPositions thresholds,
                               const FeedbackParameters& parameters,
                               Sidechain::TimingPosition position = Sidechain::TimingPosition::P1,
                               double inputTrimDb = -7.0) noexcept;
    [[nodiscard]] bool setTimingPosition(Sidechain::TimingPosition position) noexcept;
    [[nodiscard]] std::optional<float> processSample(float input, FeedbackSampleTrace* trace = nullptr) noexcept;
    [[nodiscard]] double cvVolts() const noexcept { return cv_; }

private:
    FairchildForwardPath audio_;
    double sampleRate_ = 0.0;
    double releaseCvScale_ = 0.0;
    double attack_ = 0.0, release_ = 0.0;
    double hpStep_ = 0.0, lpStep_ = 0.0;
    double hpState_ = 0.0, lpState_ = 0.0;
    double inverseAsymptote_ = 0.0;
    double onset_ = 1.0, drive_ = 0.0, maxCv_ = 0.0;
    double cv_ = 0.0;
    float delayedOutput_ = 0.0f;
    bool bypass_ = true;
    bool prepared_ = false;
};

} // namespace Models
