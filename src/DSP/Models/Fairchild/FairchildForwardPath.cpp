#include "FairchildForwardPath.h"

#include "analog/dsp/UnitScaling.h"
#include "analog/nonlinear/TriodeKoren.h"

#include <cmath>

namespace Models {
namespace {

constexpr double supplyVolts = 240.0;
constexpr double cathodeResistance = (680.0 + 50.0) / 2.0;
constexpr double cathodeCapacitance = 8e-6;
constexpr double sectionsPerArm = 4.0;
// Effective values fitted to the forward-path targets, not measured parts.
constexpr double windingResistance = 300.0;
constexpr double t101HalfRatio = 1.50;
constexpr double t102Ratio = 10.0;
constexpr double t102Load = 600.0 * t102Ratio * t102Ratio;
constexpr double differentialResistance = t102Load / 4.0;
constexpr double plateResistance = windingResistance + differentialResistance;
constexpr Analog::Nonlinear::TubeParams tube{70.0, 21.3, 300.0, 1000.0, 1.0};

TransformerSecondOrderConfig transformerResponse() noexcept
{
    TransformerSecondOrderConfig config;
    config.hpfCutoffHz = 18.0;
    config.lpfCutoffHz = 30000.0;
    config.saturationEnabled = false;
    return config;
}

struct PlateCurrent {
    double value;
    double plateSlope;
    double cathodeSlope;
};

PlateCurrent current(double plate, double cathode, double grid, double scale) noexcept
{
    double ip, gds, gm;
    Analog::Nonlinear::triodeIpAndPartials(plate - cathode, grid - cathode, tube, ip, gds, gm);
    return {scale * ip, scale * gds, -scale * (gds + gm)};
}

} // namespace

bool FairchildForwardPath::prepare(double sampleRate, double inputTrimDb, double balance) noexcept
{
    prepared_ = false;
    if (!std::isfinite(sampleRate) || sampleRate < 44100.0 ||
        !std::isfinite(inputTrimDb) || inputTrimDb > 0.0 ||
        !std::isfinite(balance) || std::abs(balance) > 1.0)
        return false;

    inputGain_ = std::pow(10.0, inputTrimDb / 20.0) * t101HalfRatio;
    balance_ = 0.05 * balance;
    nodes_ = {supplyVolts, supplyVolts, 0.0};
    if (!solve(0.0, 0.0, 0.0, 0.0))
        return false;

    cathodeCap_.farads = cathodeCapacitance;
    cathodeCap_.prepare(1.0 / sampleRate);
    cathodeCap_.Ieq = cathodeCap_.Geq * nodes_[2];
    inputTransformer_.setConfig(transformerResponse());
    outputTransformer_.setConfig(transformerResponse());
    inputTransformer_.prepare(sampleRate);
    outputTransformer_.prepare(sampleRate);

    idleSecondaryVolts_ = (nodes_[1] - nodes_[0]) / t102Ratio;
    prepared_ = true;
    return true;
}

std::optional<float> FairchildForwardPath::processSample(float sample, double cvVolts) noexcept
{
    if (!prepared_ || !std::isfinite(sample) || !std::isfinite(cvVolts) || cvVolts < 0.0)
        return std::nullopt;

    const double grid = Analog::sampleToVolts(inputTransformer_.processSample(sample)) * inputGain_;
    if (!solve(grid, cvVolts, cathodeCap_.Geq, cathodeCap_.Ieq))
        return std::nullopt;
    cathodeCap_.update(nodes_[2]);
    const auto secondaryVolts = static_cast<float>((nodes_[1] - nodes_[0]) / t102Ratio - idleSecondaryVolts_);
    const auto output = Analog::voltsToSample(outputTransformer_.processSample(secondaryVolts));
    if (!std::isfinite(output))
        return std::nullopt;
    return output;
}

bool FairchildForwardPath::solve(double gridSignal, double cv, double cathodeConductance,
                                double cathodeHistory) noexcept
{
    const double rk = 1.0 / (1.0 / cathodeResistance + cathodeConductance);
    return solver_.solve(nodes_, [&](std::array<double, 3>& v) {
        const auto a = current(v[0], v[2], gridSignal - cv, sectionsPerArm * (1.0 + balance_));
        const auto b = current(v[1], v[2], -gridSignal - cv, sectionsPerArm * (1.0 - balance_));

        // The reflected T102 load opposes differential current; the winding
        // resistance also carries the common-mode quiescent current.
        const double fa = v[0] - supplyVolts + plateResistance * a.value - differentialResistance * b.value;
        const double fb = v[1] - supplyVolts + plateResistance * b.value - differentialResistance * a.value;
        const double fk = v[2] - rk * (a.value + b.value + cathodeHistory);

        const double aa = 1.0 + plateResistance * a.plateSlope;
        const double ab = -differentialResistance * b.plateSlope;
        const double ba = -differentialResistance * a.plateSlope;
        const double bb = 1.0 + plateResistance * b.plateSlope;
        const double ak = plateResistance * a.cathodeSlope - differentialResistance * b.cathodeSlope;
        const double bk = plateResistance * b.cathodeSlope - differentialResistance * a.cathodeSlope;

        // Eliminate the two plate deltas, leaving one shared cathode delta.
        const double determinant = aa * bb - ab * ba;
        if (std::abs(determinant) < 1e-12)
            return false;
        const double da = (-fa * bb + ab * fb) / determinant;
        const double db = (-aa * fb + ba * fa) / determinant;
        const double ma = (-ak * bb + ab * bk) / determinant;
        const double mb = (-aa * bk + ba * ak) / determinant;
        const double coupling = 1.0 - rk * (a.cathodeSlope + b.cathodeSlope
                                             + a.plateSlope * ma + b.plateSlope * mb);
        if (std::abs(coupling) < 1e-12)
            return false;
        const double dk = (-fk + rk * (a.plateSlope * da + b.plateSlope * db)) / coupling;
        v[0] += da + ma * dk;
        v[1] += db + mb * dk;
        v[2] += dk;
        return true;
    }).converged;
}

} // namespace Models
