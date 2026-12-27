#include "FairchildFeedbackPath.h"

#include <array>
#include <cmath>
#include <numbers>

namespace Models {
namespace {

constexpr std::array<double, 4> attackSeconds{0.0002, 0.0002, 0.0004, 0.0004};
constexpr std::array<double, 4> releaseSeconds{0.3, 0.8, 2.0, 5.0};

bool normalized(double position) noexcept
{
    return position >= 0.0 && position <= 1.0;
}

} // namespace

bool FairchildFeedbackPath::prepare(double sampleRate, ThresholdPositions thresholds,
                                   const FeedbackParameters& params,
                                   Sidechain::TimingPosition position, double inputTrimDb) noexcept
{
    prepared_ = false;
    if (!std::isfinite(sampleRate) || sampleRate < 44100.0 ||
        !normalized(thresholds.ac) || !normalized(thresholds.dc) ||
        !(params.highpassHz > 0.0 && params.lowpassHz > params.highpassHz &&
          params.lowpassHz < sampleRate / 2.0 && params.maxCvVolts > 0.0 &&
          std::isfinite(params.maxCvVolts) && params.kneeExponent > 0.0 &&
          std::isfinite(params.kneeExponent) && params.releaseCvScale > 0.0 &&
          std::isfinite(params.releaseCvScale)))
        return false;

    const double acBackoff = 1.0 - thresholds.ac;
    const double dc = thresholds.dc;
    const double asymptoteDbm = params.asymptoteDbm - params.dcShiftDb * dc +
                                params.acShiftDb * acBackoff +
                                params.dcCurvatureDb * dc * (1.0 - dc);
    const double widthDb = 0.5 + params.kneeWidthDb * std::pow(dc, params.kneeExponent) *
                                     std::exp(params.acKneeInteraction * acBackoff);
    inverseAsymptote_ = std::pow(10.0, (19.2 - asymptoteDbm) / 20.0);
    onset_ = std::pow(10.0, -widthDb / 20.0);
    drive_ = params.driveVolts * std::exp(params.acDriveInteraction * acBackoff);
    if (!(std::isfinite(inverseAsymptote_) && inverseAsymptote_ > 0.0 &&
          std::isfinite(drive_) && drive_ > 0.0 && onset_ > 0.0 && onset_ < 1.0))
        return false;

    sampleRate_ = sampleRate;
    releaseCvScale_ = params.releaseCvScale;
    if (!setTimingPosition(position) || !audio_.prepare(sampleRate, inputTrimDb))
        return false;
    const double radiansPerHz = 2.0 * std::numbers::pi / sampleRate;
    hpStep_ = -std::expm1(-radiansPerHz * params.highpassHz);
    lpStep_ = -std::expm1(-radiansPerHz * params.lowpassHz);
    hpState_ = lpState_ = cv_ = 0.0;
    delayedOutput_ = 0.0f;
    maxCv_ = params.maxCvVolts;
    bypass_ = thresholds.ac == 0.0;
    prepared_ = true;
    return true;
}

bool FairchildFeedbackPath::setTimingPosition(Sidechain::TimingPosition position) noexcept
{
    const auto index = static_cast<std::size_t>(position);
    if (sampleRate_ <= 0.0 || index >= attackSeconds.size())
        return false;
    const auto cvRelease = releaseSeconds[index] * releaseCvScale_;
    if (!std::isfinite(cvRelease))
        return false;
    attack_ = 1.0 - Sidechain::computeAlpha(attackSeconds[index], sampleRate_);
    release_ = 1.0 - Sidechain::computeAlpha(cvRelease, sampleRate_);
    return true;
}

std::optional<float> FairchildFeedbackPath::processSample(float input, FeedbackSampleTrace* trace) noexcept
{
    if (!prepared_ || !std::isfinite(input))
        return std::nullopt;
    if (bypass_) {
        if (trace)
            *trace = {};
        return audio_.processSample(input, 0.0);
    }

    // T102's preceding sample drives the band-limited full-wave detector.
    hpState_ += hpStep_ * (delayedOutput_ - hpState_);
    lpState_ += lpStep_ * (delayedOutput_ - hpState_ - lpState_);
    const double rectified = std::abs(lpState_);
    const double magnitude = rectified * inverseAsymptote_;
    const double over = magnitude - onset_;
    double target = 0.0;
    if (over > 0.0) {
        const double headroom = 1.0 - magnitude;
        const double rise = drive_ * over;
        target = rise >= maxCv_ * headroom ? maxCv_ : rise / headroom;
    }
    cv_ += (target > cv_ ? attack_ : release_) * (target - cv_);
    if (trace)
        *trace = {delayedOutput_, rectified, target, cv_};

    const auto output = audio_.processSample(input, cv_);
    if (output)
        delayedOutput_ = *output;
    return output;
}

} // namespace Models
