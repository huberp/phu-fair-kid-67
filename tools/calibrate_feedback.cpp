#include "DSP/Models/Fairchild/FeedbackCalibration.h"
#include "ToneSpectrum.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <locale>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr int rate = 96000;
constexpr int period = rate / 1000;
constexpr double dbmAtFullScale = 19.2;
constexpr auto p1 = Models::Sidechain::TimingPosition::P1;

double peakAt(double dbm)
{
    return std::pow(10.0, (dbm - dbmAtFullScale) / 20.0);
}

double sampleOrThrow(std::optional<float> sample, double inputDbm)
{
    if (!sample)
        throw std::runtime_error("sample solve failed at input " + std::to_string(inputDbm) + " dBm");
    return *sample;
}

template <typename Process>
double measure(double inputDbm, int settle, Process process, std::vector<float>* trace = nullptr)
{
    const double peak = peakAt(inputDbm);
    std::array<double, period> sine{}, cosine{};
    for (int i = 0; i < period; ++i) {
        const double phase = 2.0 * std::numbers::pi * i / period;
        sine[i] = std::sin(phase);
        cosine[i] = std::cos(phase);
    }
    constexpr int capture = rate / 10;
    double re = 0.0, im = 0.0;
    for (int i = 0; i < settle + capture; ++i) {
        const auto at = i % period;
        const auto out = sampleOrThrow(process(static_cast<float>(peak * sine[at])), inputDbm);
        if (i >= settle) {
            re += out * cosine[at];
            im += out * sine[at];
            if (trace)
                trace->push_back(static_cast<float>(out));
        }
    }
    const auto level = dbmAtFullScale + 20.0 * std::log10(2.0 * std::hypot(re, im) / capture);
    if (!std::isfinite(level))
        throw std::runtime_error("non-finite output measurement");
    return level;
}

Models::FairchildFeedbackPath prepareFeedback(Models::ThresholdPositions positions,
                                              Models::Sidechain::TimingPosition position = p1)
{
    Models::FairchildFeedbackPath path;
    if (!path.prepare(rate, positions, Models::feedbackCalibration, position))
        throw std::runtime_error("could not prepare feedback path");
    return path;
}

double forwardLevel(double input)
{
    Models::FairchildForwardPath path;
    if (!path.prepare(rate, -7.0))
        throw std::runtime_error("could not prepare forward path");
    return measure(input, rate, [&](float x) { return path.processSample(x, 0.0); });
}

double feedbackLevel(double input, Models::ThresholdPositions positions,
                     std::vector<float>* trace = nullptr)
{
    auto path = prepareFeedback(positions);
    return measure(input, rate, [&](float x) { return path.processSample(x); }, trace);
}

template <typename Measure>
double findLevel(double low, double high, double target, Measure evaluate)
{
    if (evaluate(low) > target || evaluate(high) < target)
        throw std::runtime_error("could not bracket target " + std::to_string(target) + " dB");
    for (int i = 0; i < 13; ++i) {
        const double mid = (low + high) / 2.0;
        if (evaluate(mid) < target)
            low = mid;
        else
            high = mid;
    }
    return (low + high) / 2.0;
}

double gainReduction(double input, Models::ThresholdPositions positions)
{
    return forwardLevel(input) - feedbackLevel(input, positions);
}

void measureCurves()
{
    std::cout << "curve,input_dbm,output_dbm,cv_volts\n";
    int curve;
    double input;
    while (std::cin >> curve) {
        if (!(std::cin >> input) || curve < 1 || curve > static_cast<int>(Models::feedbackPresets.size()) ||
            !std::isfinite(input))
            throw std::runtime_error("expected a curve number (1-5) and finite input dBm");
        auto path = prepareFeedback(Models::feedbackPresets[curve - 1]);
        const auto out = measure(input, rate, [&](float x) { return path.processSample(x); });
        std::cout << curve << ',' << input << ',' << out << ',' << path.cvVolts() << '\n';
    }
    if (!std::cin.eof())
        throw std::runtime_error("invalid curve measurement request");
}

void measureGainGrid()
{
    std::cout << "input_dbm,cv_volts,output_dbm\n";
    for (int x = -10; x <= 26; x += 2) {
        for (int v = 0; v <= 80; v += 2) {
            Models::FairchildForwardPath path;
            if (!path.prepare(rate, -7.0))
                throw std::runtime_error("could not prepare fixed-CV path");
            const auto out = measure(x, rate / 20, [&](float sample) { return path.processSample(sample, v); });
            std::cout << x << ',' << v << ',' << out << '\n';
        }
    }
}

void measureOperatingPoints()
{
    std::cout << "curve,dc_3db_input_dbm,ac_10db_input_dbm,gr_10db_below_dc_db,output_delta_20_to_25_db\n";
    for (std::size_t i = 1; i < Models::feedbackPresets.size(); ++i) {
        const auto positions = Models::feedbackPresets[i];
        const auto gain = [=](double x) { return gainReduction(x, positions); };
        const auto dc = findLevel(-15.0, 25.0, 3.0, gain);
        const auto ac = findLevel(-15.0, 25.0, 10.0, gain);
        const auto outputDelta = feedbackLevel(25.0, positions) - feedbackLevel(20.0, positions);
        std::cout << i + 1 << ',' << dc << ',' << ac << ',' << gain(dc - 10.0) << ',' << outputDelta << '\n';
    }
}

void measureLimitedDistortion()
{
    const auto input = findLevel(19.0, 23.0, 22.0, [](double x) { return forwardLevel(x); });
    constexpr double ac = 0.5;
    const auto dc = findLevel(0.0, 1.0, -12.0, [&](double d) { return -feedbackLevel(input, {ac, d}); });
    std::vector<float> trace;
    const auto output = feedbackLevel(input, {ac, dc}, &trace);
    std::cout << "input_dbm,output_dbm,gr_db,thd_plus_noise_percent,ac,dc\n"
              << input << ',' << output << ',' << forwardLevel(input) - output << ','
              << Measurements::thdPlusNoisePercent(trace, rate) << ',' << ac << ',' << dc << '\n';
}

void measureDynamics()
{
    const auto factory = Models::feedbackPresets[2];
    const auto dcPoint = findLevel(-10.0, 25.0, 3.0, [=](double x) { return gainReduction(x, factory); });
    const auto acPoint = findLevel(-10.0, 25.0, 10.0, [=](double x) { return gainReduction(x, factory); });
    const double stepInput = dcPoint + 10.0;
    const double probeInput = dcPoint - 20.0;
    const double releaseRatio = std::pow(10.0, -3.7 / 20.0);
    std::array<double, period> sine{}, cosine{};
    for (int i = 0; i < period; ++i) {
        sine[i] = std::sin(2.0 * std::numbers::pi * i / period);
        cosine[i] = std::cos(2.0 * std::numbers::pi * i / period);
    }

    std::cout << "position,attack_ms,overshoot_db,release_start_gr_db,release_ms\n";
    for (int i = 0; i < 4; ++i) {
        const auto position = static_cast<Models::Sidechain::TimingPosition>(i);
        auto path = prepareFeedback(factory, position);
        Models::FairchildForwardPath dry;
        if (!dry.prepare(rate, -7.0))
            throw std::runtime_error("could not prepare dynamics reference");
        const auto steadyLevel = measure(stepInput, 2 * rate, [&](float x) { return path.processSample(x); });
        const auto attackRatio = std::pow(10.0, -0.63 * (forwardLevel(stepInput) - steadyLevel) / 20.0);
        const auto probePeak = peakAt(probeInput);
        const auto stepInputPeak = peakAt(stepInput);
        path = prepareFeedback(factory, position);
        int attackSamples = 0;
        for (int n = 0; n < rate + rate / 40; ++n) {
            const double level = n < rate ? probeInput : stepInput;
            const auto peak = n < rate ? probePeak : stepInputPeak;
            const auto x = static_cast<float>(peak * sine[n % period]);
            const auto wetOut = sampleOrThrow(path.processSample(x), level);
            const auto dryOut = sampleOrThrow(dry.processSample(x, 0.0), level);
            if (n >= rate && std::abs(dryOut) > 0.35 * stepInputPeak &&
                std::abs(wetOut) <= attackRatio * std::abs(dryOut)) {
                attackSamples = n - rate + 1;
                break;
            }
        }

        double stepPeak = 0.0, steadyPeak = 0.0;
        path = prepareFeedback(factory, position);
        const auto thresholdPeak = peakAt(dcPoint);
        for (int n = 0; n < 4 * rate; ++n) {
            const double level = n < 2 * rate ? dcPoint : stepInput;
            const auto peak = n < 2 * rate ? thresholdPeak : stepInputPeak;
            const auto wetOut = sampleOrThrow(path.processSample(static_cast<float>(peak * sine[n % period])), level);
            if (n >= 2 * rate)
                stepPeak = std::max(stepPeak, std::abs(wetOut));
            if (n >= 4 * rate - rate / 20)
                steadyPeak = std::max(steadyPeak, std::abs(wetOut));
        }

        path = prepareFeedback(factory, position);
        if (!dry.prepare(rate, -7.0))
            throw std::runtime_error("could not reset dynamics reference");
        const auto startGr = measure(acPoint, 2 * rate, [&](float x) { return dry.processSample(x, 0.0); }) -
                             measure(acPoint, 2 * rate, [&](float x) { return path.processSample(x); });
        int releaseMs = 0;
        for (int ms = 1; ms <= 10000; ++ms) {
            double wr = 0.0, wi = 0.0, dr = 0.0, di = 0.0;
            for (int n = 0; n < period; ++n) {
                const auto x = static_cast<float>(probePeak * sine[n]);
                const auto y = sampleOrThrow(path.processSample(x), probeInput);
                const auto ref = sampleOrThrow(dry.processSample(x, 0.0), probeInput);
                wr += y * cosine[n];
                wi += y * sine[n];
                dr += ref * cosine[n];
                di += ref * sine[n];
            }
            if (std::hypot(wr, wi) >= releaseRatio * std::hypot(dr, di)) {
                releaseMs = ms;
                break;
            }
        }
        std::cout << i + 1 << ',';
        if (attackSamples > 0)
            std::cout << 1000.0 * attackSamples / rate;
        else
            std::cout << "NA";
        std::cout << ',' << 20.0 * std::log10(stepPeak / steadyPeak) << ',' << startGr << ',';
        if (releaseMs > 0)
            std::cout << releaseMs;
        else
            std::cout << "NA";
        std::cout << '\n';
    }
}

} // namespace

// implements: REQ-CALIBRATION-2, D-FAIRKID-12
int main(int argc, char** argv)
{
    std::cin.imbue(std::locale::classic());
    std::cout.imbue(std::locale::classic());
    std::cout << std::setprecision(12);
    try {
        const std::string_view mode = argc == 2 ? argv[1] : "";
        if (mode == "curves")
            measureCurves();
        else if (mode == "gain-grid")
            measureGainGrid();
        else if (mode == "operating-points")
            measureOperatingPoints();
        else if (mode == "distortion")
            measureLimitedDistortion();
        else if (mode == "dynamics")
            measureDynamics();
        else
            throw std::invalid_argument("usage: phu_calibrate_feedback curves|gain-grid|operating-points|distortion|dynamics");
        if (!std::cout.flush())
            throw std::runtime_error("could not write measurement output");
    } catch (const std::exception& error) {
        std::cerr << "phu_calibrate_feedback: " << error.what() << '\n';
        return 1;
    }
}
