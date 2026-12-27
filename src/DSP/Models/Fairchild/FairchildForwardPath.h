#pragma once

#include "../Transformer/TransformerSecondOrder.h"
#include "analog/circuit/elements/Capacitor.h"
#include "analog/nonlinear/NR.h"

#include <array>
#include <optional>

namespace Models {

/// One channel of the T101 -> 6386 -> T102 reference path. No detector or
/// timing network; a caller supplies the common-mode CV at the grid tap.
// implements: REQ-AUDIOPATH-1, REQ-AUDIOPATH-2, REQ-AUDIOPATH-3, REQ-AUDIOPATH-4, REQ-AUDIOPATH-5, D-FAIRKID-1
// implements: REQ-AUDIOPATH-6, REQ-AUDIOPATH-7, D-FAIRKID-2
class FairchildForwardPath {
public:
    // Input trim is attenuation (dB <= 0). Balance is in [-1, 1].
    [[nodiscard]] bool prepare(double sampleRate, double inputTrimDb = 0.0,
                               double balance = 0.0) noexcept;

    // Both audio ports use +/-10 V per full-scale sample. Positive CV lowers
    // both grid voltages. No sample is returned on invalid input or solver failure.
    [[nodiscard]] std::optional<float> processSample(float sample, double cvVolts) noexcept;

private:
    [[nodiscard]] bool solve(double gridSignal, double cv, double cathodeConductance,
                             double cathodeHistory) noexcept;

    TransformerSecondOrder inputTransformer_;
    TransformerSecondOrder outputTransformer_;
    Analog::Circuit::CapacitorCompanion cathodeCap_;
    Analog::Nonlinear::NRPolicy<3> solver_{{20, 1e-8, 1.0, 0.0}};
    std::array<double, 3> nodes_{};
    double inputGain_ = 1.0;
    double balance_ = 0.0;
    double idleSecondaryVolts_ = 0.0;
    bool prepared_ = false;
};

} // namespace Models
