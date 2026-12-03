#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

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

double applyGain(float sample, double gain);

class LevelMeter
{
public:
    void add(double left, double right);
    void addSilence(std::size_t frames) { m_frames += frames; }
    bool hasSignal() const { return m_sumSquares > 0; }
    double rms() const;

private:
    double m_sumSquares = 0;
    std::size_t m_frames = 0;
};

class AnalysisPacing
{
public:
    bool needsAnalysis(bool available, double level, std::chrono::steady_clock::time_point now);

private:
    std::optional<std::chrono::steady_clock::time_point> m_silenceStart;
};

class Analyzer
{
public:
    Result analyze(const Samples &samples, double gain, double elapsedSeconds);
    void decaySilence(double elapsedSeconds);

private:
    std::array<double, 3> m_average{};
    std::array<double, 3> m_longAverage{};
    int m_frame = 0;
};
}
