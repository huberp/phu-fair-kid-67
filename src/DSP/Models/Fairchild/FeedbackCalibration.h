#pragma once

// Generated from calibration/feedback.json by calibrate_feedback.py.
// Bundle v1 (provisional); phu-audio-lib 7ac4ae0f4acb7ba84c516f66d5ea5508d5fd1e91.

#include "FairchildFeedbackPath.h"

#include <array>

namespace Models {

inline constexpr std::array<ThresholdPositions, 5> feedbackPresets{{
    {0, 0},
    {0.15, 1},
    {1, 0.5},
    {1, 0.85},
    {1, 0.15},
}};

inline constexpr FeedbackParameters feedbackCalibration{
    .asymptoteDbm = 11.804488,
    .dcShiftDb = 10.000216,
    .acShiftDb = 12.631306,
    .dcCurvatureDb = 2.963228,
    .kneeWidthDb = 23.14509,
    .kneeExponent = 2.263006,
    .acKneeInteraction = -0.39302,
    .driveVolts = 49.615459,
    .acDriveInteraction = -1.051919,
    .maxCvVolts = 78,
    .highpassHz = 30,
    .lowpassHz = 18000,
    .releaseCvScale = 1.32,
};

} // namespace Models
