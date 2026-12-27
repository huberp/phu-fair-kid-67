#include "DSP/Models/Fairchild/FeedbackCalibration.h"
#include "PhaseSweep.h"
#include "ToneSpectrum.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

constexpr int rate = 96000;
constexpr int period = rate / 1000;
constexpr double dbmAtFullScale = 19.2;
constexpr std::size_t phaseCount = 32;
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
    const auto acPoint = findLevel(-10.0, 25.0, 10.0, [=](double x) { return gainReduction(x, factory); });
    const double startInput = acPoint - 10.0;
    const double stepInput = acPoint;
    const double initialGr = gainReduction(startInput, factory);
    const double finalGr = gainReduction(stepInput, factory);
    constexpr int preconditionSamples = rate / 10;
    constexpr int captureSamples = rate / 20;
    constexpr int steadySamples = rate / 100;
    const double releaseRatio = std::pow(10.0, -3.7 / 20.0);
    std::array<double, period> sine{}, cosine{};
    std::array<double, phaseCount> phaseOffsets{};
    for (int i = 0; i < period; ++i) {
        sine[i] = std::sin(2.0 * std::numbers::pi * i / period);
        cosine[i] = std::cos(2.0 * std::numbers::pi * i / period);
    }
    for (std::size_t i = 0; i < phaseCount; ++i)
        phaseOffsets[i] = 2.0 * std::numbers::pi * i / phaseCount;

    std::cout << "position,start_dbm,end_dbm,initial_gr_db,final_gr_db,attack_ms,"
                 "peak_overshoot_db,worst_phase_deg,release_start_gr_db,release_ms\n";
    for (int i = 0; i < 4; ++i) {
        const auto position = static_cast<Models::Sidechain::TimingPosition>(i);
        std::vector<std::vector<double>> wet(phaseCount, std::vector<double>(captureSamples));
        std::vector<std::vector<double>> dry(phaseCount, std::vector<double>(captureSamples));
        std::vector<std::vector<double>> initialWet(phaseCount, std::vector<double>(period));
        std::vector<std::vector<double>> initialDry(phaseCount, std::vector<double>(period));
        double peakOvershootDb = -std::numeric_limits<double>::infinity();
        double worstPhase = 0.0;
        for (std::size_t p = 0; p < phaseCount; ++p) {
            auto path = prepareFeedback(factory, position);
            Models::FairchildForwardPath dryPath;
            if (!dryPath.prepare(rate, -7.0))
                throw std::runtime_error("could not prepare dynamics reference");
            for (int n = 0; n < preconditionSamples; ++n) {
                const double angle = phaseOffsets[p] + 2.0 * std::numbers::pi * n / period;
                const auto x = static_cast<float>(peakAt(startInput) * std::sin(angle));
                const auto wetOut = sampleOrThrow(path.processSample(x), startInput);
                const auto dryOut = sampleOrThrow(dryPath.processSample(x, 0.0), startInput);
                if (n >= preconditionSamples - period) {
                    const int at = n - (preconditionSamples - period);
                    initialWet[p][at] = wetOut;
                    initialDry[p][at] = dryOut;
                }
            }

            double stepPeak = 0.0;
            double steadyPeak = 0.0;
            for (int n = 0; n < captureSamples; ++n) {
                const double angle = phaseOffsets[p] + 2.0 * std::numbers::pi * n / period;
                const auto x = static_cast<float>(peakAt(stepInput) * std::sin(angle));
                wet[p][n] = sampleOrThrow(path.processSample(x), stepInput);
                dry[p][n] = sampleOrThrow(dryPath.processSample(x, 0.0), stepInput);
                stepPeak = std::max(stepPeak, std::abs(wet[p][n]));
                if (n >= captureSamples - steadySamples)
                    steadyPeak = std::max(steadyPeak, std::abs(wet[p][n]));
            }
            if (stepPeak <= 0.0 || steadyPeak <= 0.0)
                throw std::runtime_error("invalid output peak during phase sweep");
            const double phaseOvershoot = 20.0 * std::log10(stepPeak / steadyPeak);
            if (phaseOvershoot > peakOvershootDb) {
                peakOvershootDb = phaseOvershoot;
                worstPhase = 360.0 * p / phaseCount;
            }
        }

        std::array<double, phaseCount> wetSamples{}, drySamples{};
        double measuredInitialGr = 0.0;
        for (int n = 0; n < period; ++n) {
            for (std::size_t p = 0; p < phaseCount; ++p) {
                wetSamples[p] = initialWet[p][n];
                drySamples[p] = initialDry[p][n];
            }
            const double phaseAdvance = 2.0 * std::numbers::pi * n / period;
            const auto wetFundamental = Measurements::phaseSynchronousFundamental(
                wetSamples, phaseOffsets, phaseAdvance);
            const auto dryFundamental = Measurements::phaseSynchronousFundamental(
                drySamples, phaseOffsets, phaseAdvance);
            if (!wetFundamental || !dryFundamental || *wetFundamental <= 0.0 || *dryFundamental <= 0.0)
                throw std::runtime_error("could not measure pre-step gain reduction");
            measuredInitialGr += 20.0 * std::log10(*dryFundamental / *wetFundamental) / period;
        }
        if (std::abs(measuredInitialGr - initialGr) > 0.25)
            throw std::runtime_error("pre-step phase sweep did not reach the measured initial GR");

        std::vector<double> gr(captureSamples);
        for (int n = 0; n < captureSamples; ++n) {
            for (std::size_t p = 0; p < phaseCount; ++p) {
                wetSamples[p] = wet[p][n];
                drySamples[p] = dry[p][n];
            }
            const double phaseAdvance = 2.0 * std::numbers::pi * n / period;
            const auto wetFundamental = Measurements::phaseSynchronousFundamental(
                wetSamples, phaseOffsets, phaseAdvance);
            const auto dryFundamental = Measurements::phaseSynchronousFundamental(
                drySamples, phaseOffsets, phaseAdvance);
            if (!wetFundamental || !dryFundamental || *wetFundamental <= 0.0 || *dryFundamental <= 0.0)
                throw std::runtime_error("could not estimate phase-swept fundamental");
            gr[n] = 20.0 * std::log10(*dryFundamental / *wetFundamental);
        }
        double measuredFinalGr = 0.0;
        for (int n = captureSamples - steadySamples; n < captureSamples; ++n)
            measuredFinalGr += gr[n] / steadySamples;
        if (std::abs(measuredFinalGr - finalGr) > 0.25)
            throw std::runtime_error("post-step phase sweep did not reach the measured final GR");
        const auto attackSeconds = Measurements::firstCrossingTime(
            gr, measuredInitialGr, measuredFinalGr, 1.0 - std::exp(-1.0), rate);

        const double probeInput = acPoint - 20.0;
        auto path = prepareFeedback(factory, position);
        Models::FairchildForwardPath dryPath;
        if (!dryPath.prepare(rate, -7.0))
            throw std::runtime_error("could not reset dynamics reference");
        const auto startGr = measure(acPoint, 2 * rate, [&](float x) { return dryPath.processSample(x, 0.0); }) -
                             measure(acPoint, 2 * rate, [&](float x) { return path.processSample(x); });
        int releaseMs = 0;
        for (int ms = 1; ms <= 10000; ++ms) {
            double wr = 0.0, wi = 0.0, dr = 0.0, di = 0.0;
            for (int n = 0; n < period; ++n) {
                const auto x = static_cast<float>(peakAt(probeInput) * sine[n]);
                const auto y = sampleOrThrow(path.processSample(x), probeInput);
                const auto ref = sampleOrThrow(dryPath.processSample(x, 0.0), probeInput);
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
        std::cout << i + 1 << ',' << startInput << ',' << stepInput << ','
                  << measuredInitialGr << ',' << measuredFinalGr << ',';
        if (attackSeconds)
            std::cout << 1000.0 * *attackSeconds;
        else
            std::cout << "NA";
        std::cout << ',' << peakOvershootDb << ',' << worstPhase << ',' << startGr << ',';
        if (releaseMs > 0)
            std::cout << releaseMs;
        else
            std::cout << "NA";
        std::cout << '\n';
    }
}

struct OvershootSample {
    float input;
    float output;
    float frozenOutput;
    Models::FeedbackSampleTrace feedback;
};

struct OvershootRun {
    double phaseDegrees;
    double initialCv;
    double steadyPeak = 0.0;
    int peakSample = 0;
    OvershootSample peak{};
    std::vector<OvershootSample> firstMillisecond;

    double overshootDb() const
    {
        return 20.0 * std::log10(std::abs(peak.output) / steadyPeak);
    }
};

// tests: REQ-SIDECHAIN-6, D-FAIRKID-4 (offline diagnostic, not host conformance)
OvershootRun traceOvershoot(int sampleRate, Models::Sidechain::TimingPosition position,
                            double endDbm, std::size_t phaseIndex)
{
    Models::FairchildFeedbackPath path;
    Models::FairchildForwardPath frozen;
    if (!path.prepare(sampleRate, Models::feedbackPresets[2], Models::feedbackCalibration, position) ||
        !frozen.prepare(sampleRate, -7.0))
        throw std::runtime_error("could not prepare overshoot diagnostic");

    const int samplesPerCycle = sampleRate / 1000;
    const double phase = 2.0 * std::numbers::pi * phaseIndex / phaseCount;
    const auto sine = [&](int n) { return std::sin(phase + 2.0 * std::numbers::pi * n / samplesPerCycle); };

    const double startDbm = endDbm - 10.0;
    const double startPeak = peakAt(startDbm);
    const double endPeak = peakAt(endDbm);
    for (int n = 0; n < sampleRate / 10; ++n) {
        const auto x = static_cast<float>(startPeak * sine(n));
        (void)sampleOrThrow(path.processSample(x), startDbm);
        (void)sampleOrThrow(frozen.processSample(x, path.cvVolts()), startDbm);
    }

    OvershootRun run{360.0 * phaseIndex / phaseCount, path.cvVolts(), 0.0, 0, {}, {}};
    run.firstMillisecond.reserve(samplesPerCycle);
    const int captureSamples = sampleRate / 20;
    for (int n = 0; n < captureSamples; ++n) {
        OvershootSample sample{};
        sample.input = static_cast<float>(endPeak * sine(n));
        sample.output = static_cast<float>(sampleOrThrow(path.processSample(sample.input, &sample.feedback), endDbm));
        if (n < samplesPerCycle)
            run.firstMillisecond.push_back(sample);
        if (std::abs(sample.output) > std::abs(run.peak.output)) {
            run.peak = sample;
            run.peakSample = n;
        }
        if (n >= captureSamples - sampleRate / 100)
            run.steadyPeak = std::max(run.steadyPeak, std::abs(static_cast<double>(sample.output)));
    }
    // Replay the same input and audio-path history, but hold the CV at its pre-step value.
    for (int n = 0; n <= std::max(samplesPerCycle - 1, run.peakSample); ++n) {
        const auto x = static_cast<float>(endPeak * sine(n));
        const auto out = static_cast<float>(sampleOrThrow(frozen.processSample(x, run.initialCv), endDbm));
        if (n < samplesPerCycle)
            run.firstMillisecond[n].frozenOutput = out;
        if (n == run.peakSample)
            run.peak.frozenOutput = out;
    }
    if (!(run.steadyPeak > 0.0))
        throw std::runtime_error("invalid settled output peak in overshoot diagnostic");
    return run;
}

void diagnoseOvershoot(bool trace)
{
    const double endDbm = findLevel(-10.0, 25.0, 10.0, [](double x) {
        return gainReduction(x, Models::feedbackPresets[2]);
    });
    if (trace)
        std::cout << "rate_hz,position,phase_deg,time_us,input,t102_out,t102_delayed,"
                     "rectified,target_cv_v,applied_cv_v,frozen_cv_out\n";
    else
        std::cout << "rate_hz,position,phase_deg,overshoot_db,peak_time_us,initial_cv_v,"
                     "peak_target_cv_v,peak_applied_cv_v,peak_out,frozen_cv_out,steady_peak\n";
    for (int sampleRate : {rate, 2 * rate, 4 * rate, 8 * rate}) {
        for (int i = 0; i < 4; ++i) {
            const auto position = static_cast<Models::Sidechain::TimingPosition>(i);
            auto zero = traceOvershoot(sampleRate, position, endDbm, 0);
            auto worst = zero;
            for (std::size_t p = 1; p < phaseCount; ++p) {
                auto run = traceOvershoot(sampleRate, position, endDbm, p);
                if (run.overshootDb() > worst.overshootDb())
                    worst = std::move(run);
            }
            for (const auto* run : {&zero, &worst}) {
                if (run == &worst && worst.phaseDegrees == 0.0)
                    continue;
                const auto prefix = [&] { std::cout << sampleRate << ',' << i + 1 << ',' << run->phaseDegrees << ','; };
                if (trace) {
                    for (std::size_t n = 0; n < run->firstMillisecond.size(); ++n) {
                        const auto& s = run->firstMillisecond[n];
                        prefix();
                        std::cout << 1e6 * n / sampleRate << ',' << s.input << ',' << s.output << ','
                                  << s.feedback.t102Tap << ',' << s.feedback.rectified << ','
                                  << s.feedback.targetCv << ',' << s.feedback.appliedCv << ',' << s.frozenOutput << '\n';
                    }
                } else {
                    const auto& peak = run->peak;
                    prefix();
                    std::cout << run->overshootDb() << ',' << 1e6 * run->peakSample / sampleRate << ','
                              << run->initialCv << ',' << peak.feedback.targetCv << ',' << peak.feedback.appliedCv << ','
                              << peak.output << ',' << peak.frozenOutput << ',' << run->steadyPeak << '\n';
                }
            }
        }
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
        else if (mode == "overshoot-diagnostic" || mode == "overshoot-trace")
            diagnoseOvershoot(mode == "overshoot-trace");
        else
            throw std::invalid_argument("usage: phu_calibrate_feedback curves|gain-grid|operating-points|"
                                        "distortion|dynamics|overshoot-diagnostic|overshoot-trace");
        if (!std::cout.flush())
            throw std::runtime_error("could not write measurement output");
    } catch (const std::exception& error) {
        std::cerr << "phu_calibrate_feedback: " << error.what() << '\n';
        return 1;
    }
}
