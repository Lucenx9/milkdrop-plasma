#pragma once

#include <array>
#include <cstddef>

namespace AudioDsp
{
constexpr int SampleRate = 48000;
constexpr std::size_t WindowSize = 576;
using StereoFrame = std::array<float, 2>;
using Samples = std::array<StereoFrame, WindowSize>;

struct Result {
    std::array<double, 3> bands{1, 1, 1};
    std::array<double, 3> attenuated{1, 1, 1};
    std::array<std::array<double, 128>, 2> waveform{};
    std::array<double, 64> spectrum{};
    double level = 0;
};

class Analyzer
{
public:
    Result analyze(const Samples &samples, double gain, double elapsedSeconds);

private:
    std::array<double, 3> m_average{};
    std::array<double, 3> m_longAverage{};
    int m_frame = 0;
};
}
