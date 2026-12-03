#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace AudioDsp
{
constexpr int SampleRate = 48000;
constexpr std::size_t WindowSize = 576;
constexpr std::size_t WaveformGroup = 4;
static_assert(WindowSize % WaveformGroup == 0);
using Waveform = std::array<double, WindowSize / WaveformGroup>;
using StereoFrame = std::array<float, 2>;
using Samples = std::array<StereoFrame, WindowSize>;

struct Result {
    std::array<double, 3> bands{1, 1, 1};
    std::array<double, 3> attenuated{1, 1, 1};
    Waveform waveformLeft{};
    Waveform waveformRight{};
    std::array<double, 64> spectrum{};
    double level = 0;
};

// Reads the frame at byte position `at` of a ring of `size` bytes. The frame can continue at the start.
// `size` must be at least the size of one frame.
StereoFrame readFrame(const std::byte *ring, std::size_t size, std::size_t at);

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
