#include "DSP/Models/Fairchild/Fairchild670Core.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <locale>
#include <numbers>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
constexpr int hostRate = 48000;
constexpr int rate = hostRate * 2;
constexpr int tonePeriod = rate / 1000;
constexpr double dbmOffset = 19.2;
constexpr double tau = 2.0 * std::numbers::pi;
constexpr std::array<std::array<float, 2>, 5> legacySettings{{
    {10.0f, 0.0f}, {8.5f, 10.0f}, {0.0f, 5.0f}, {0.0f, 8.5f}, {0.0f, 1.5f}
}};
using Frame = std::array<float, 2>;

Models::Fairchild670Core makeCore(float ac, float dc, int position = 1)
{
    Models::Fairchild670CoreConfig config;
    config.timingPreset = static_cast<Models::Sidechain::TimingPosition>(position - 1);
    Models::Fairchild670Core core(config);
    core.prepare(rate);
    core.setAcThresholdLeft(ac);
    core.setAcThresholdRight(ac);
    core.setDcBiasLeft(dc);
    core.setDcBiasRight(dc);
    return core;
}

float tone(int i, double dbm)
{
    return static_cast<float>(std::pow(10.0, (dbm - dbmOffset) / 20.0)
                              * std::sin(tau * (i % tonePeriod) / tonePeriod));
}

void measureTransfer()
{
    constexpr int capture = rate / 10;
    std::cout << "curve,input_dbm,output_dbm,thd_percent\n";
    for (std::size_t setting = 0; setting < legacySettings.size(); ++setting) {
        for (int level : {-20, -10, 0, 10, 18, 24, 27}) {
            auto core = makeCore(legacySettings[setting][0], legacySettings[setting][1]);
            std::array<double, 20> sine{}, cosine{};
            double sumSquares = 0;
            for (int i = 0; i < rate + capture; ++i) {
                const auto in = tone(i, level);
                Frame out;
                core.processStereo(in, in, out[0], out[1]);
                if (i < rate)
                    continue;
                const double sample = out[0];
                sumSquares += sample * sample;
                for (std::size_t h = 0; h < sine.size(); ++h) {
                    const double phase = tau * static_cast<double>((h + 1) * (i % tonePeriod)) / tonePeriod;
                    sine[h] += sample * std::sin(phase);
                    cosine[h] += sample * std::cos(phase);
                }
            }
            const auto power = [&](std::size_t h) { return sine[h] * sine[h] + cosine[h] * cosine[h]; };
            double harmonics = 0;
            for (std::size_t h = 1; h < sine.size(); ++h)
                harmonics += power(h);

            const auto outputDbm = dbmOffset + 10.0 * std::log10(2.0 * sumSquares / capture);
            const auto thd = 100.0 * std::sqrt(harmonics / power(0));
            if (!std::isfinite(outputDbm) || !std::isfinite(thd))
                throw std::runtime_error("invalid transfer measurement");
            std::cout << setting + 1 << ',' << level << ',' << outputDbm << ',' << thd << '\n';
        }
    }
}

void measureTiming()
{
    std::cout << "position,steady_applied_cv_v,cv_attack_ms,cv_release_ms\n";
    for (int position = 1; position <= 4; ++position) {
        auto core = makeCore(0, 0, position);
        std::vector<float> attack(rate);
        const auto process = [&](float input) {
            Frame out;
            core.processStereo(input, input, out[0], out[1]);
            return core.meters().appliedCvL;
        };
        for (int i = 0; i < rate; ++i)
            attack[i] = process(tone(i, 10));
        const double steady = std::accumulate(attack.end() - tonePeriod, attack.end(), 0.0) / tonePeriod;
        if (!std::isfinite(steady) || steady <= 0.0)
            throw std::runtime_error("timing stimulus did not produce measurable CV");
        const auto rise = std::find_if(attack.begin(), attack.end(),
                                      [&](float cv) { return cv >= 0.63 * steady; });
        const auto printMs = [](int samples) {
            if (samples > 0)
                std::cout << 1000.0 * samples / rate;
            else
                std::cout << "NA";
        };
        int fall = 0;
        for (int i = 1; i <= 10 * rate; ++i) {
            if (process(0) <= 0.37 * steady) {
                fall = i;
                break;
            }
        }
        std::cout << position << ',' << steady << ',';
        printMs(rise == attack.end() ? 0 : static_cast<int>(rise - attack.begin()) + 1);
        std::cout << ',';
        printMs(fall);
        std::cout << '\n';
    }
}

#ifdef CLOCK_THREAD_CPUTIME_ID
double threadSeconds()
{
    timespec ts{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) != 0)
        throw std::runtime_error("could not read thread CPU clock");
    return static_cast<double>(ts.tv_sec) + 1e-9 * static_cast<double>(ts.tv_nsec);
}

// Octave-rate sample-and-hold noise sources plus a white component.
void fillPink(std::vector<Frame>& input, int channel, std::uint32_t seed)
{
    std::mt19937 rng(seed);
    const auto white = [&] { return static_cast<double>(rng()) / 2147483648.0 - 1.0; };
    std::array<double, 16> bands;
    std::generate(bands.begin(), bands.end(), white);
    for (std::size_t i = 0; i < input.size(); ++i) {
        const auto band = static_cast<std::size_t>(std::countr_zero(i + 1));
        if (band < bands.size())
            bands[band] = white();
        input[i][channel] = static_cast<float>(std::accumulate(bands.begin(), bands.end(), white()));
    }
    const double mean = std::accumulate(input.begin(), input.end(), 0.0,
        [&](double sum, const Frame& sample) { return sum + sample[channel]; }) / input.size();
    double squares = 0;
    for (auto& frame : input) {
        frame[channel] = static_cast<float>(frame[channel] - mean);
        squares += static_cast<double>(frame[channel]) * frame[channel];
    }
    const auto gain = std::sqrt(0.1 * input.size() / squares);
    for (auto& frame : input)
        frame[channel] = static_cast<float>(gain * frame[channel]);
}
#endif

void measureCpu()
{
#ifdef CLOCK_THREAD_CPUTIME_ID
    constexpr int seconds = 10;
    std::vector<Frame> input(seconds * rate), output(input.size());
    fillPink(input, 0, 670);
    fillPink(input, 1, 671);
    std::array<double, 5> percentages{};
    std::cout << "capture,thread_cpu_seconds,percent_one_core,output_rms\n";
    for (std::size_t run = 0; run < percentages.size(); ++run) {
        auto core = makeCore(legacySettings[2][0], legacySettings[2][1]);
        for (int i = 0; i < rate; ++i)
            core.processStereo(input[i][0], input[i][1], output[i][0], output[i][1]);
        const auto start = threadSeconds();
        for (std::size_t i = 0; i < input.size(); ++i)
            core.processStereo(input[i][0], input[i][1], output[i][0], output[i][1]);
        const auto elapsed = threadSeconds() - start;
        const auto sum = std::accumulate(output.begin(), output.end(), 0.0,
            [](double acc, const Frame& frame) {
                return acc + static_cast<double>(frame[0]) * frame[0] + static_cast<double>(frame[1]) * frame[1];
            });
        if (!std::isfinite(sum) || sum <= 0.0 || elapsed <= 0.0)
            throw std::runtime_error("invalid CPU capture");
        percentages[run] = 100.0 * elapsed / seconds;
        std::cout << run + 1 << ',' << elapsed << ',' << percentages[run] << ','
                  << std::sqrt(sum / (2.0 * output.size())) << '\n';
    }
    std::sort(percentages.begin(), percentages.end());
    std::cout << "median,," << percentages[percentages.size() / 2] << ",\n";
#else
    throw std::runtime_error("CPU capture requires a platform with a thread CPU clock");
#endif
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cerr << "Usage: phu_measure_baseline transfer|timing|cpu\n";
        return 1;
    }
    std::cout.imbue(std::locale::classic());
    std::cout << std::fixed << std::setprecision(6);
    const std::string_view mode(argv[1]);
    try {
        if (mode == "transfer")
            measureTransfer();
        else if (mode == "timing")
            measureTiming();
        else if (mode == "cpu")
            measureCpu();
        else
            throw std::invalid_argument("expected transfer, timing or cpu");
        if (!std::cout.flush())
            throw std::runtime_error("could not write measurement output");
    } catch (const std::exception& error) {
        std::cerr << "phu_measure_baseline: " << error.what() << '\n';
        return 1;
    }
}
