#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace AudioDsp
{
constexpr int SampleRate = 48000;
constexpr std::size_t WindowSize = 576;
constexpr std::size_t WaveformGroup = 4;
static_assert(WindowSize % WaveformGroup == 0);
constexpr std::size_t WindowHop = WindowSize / 2;
constexpr std::size_t CaptureCapacity = 4096;
constexpr std::size_t analysisFrames(std::size_t pending)
{
    const auto hops = (pending + WindowHop - 1) / WindowHop;
    return hops > 1 ? (hops + 1) * WindowHop : WindowSize;
}
// The widget treats a level above this RMS value as sound.
constexpr double SilenceThreshold = 0.004;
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

    bool operator==(const Result &) const = default;
};

// Reads the frame at byte position `at` of a ring of `size` bytes. The frame can continue at the start.
// `size` must be at least the size of one frame.
StereoFrame readFrame(const std::byte *ring, std::size_t size, std::size_t at);

double applyGain(float sample, double gain);
std::array<double, 2> applyGain(StereoFrame frame, double gain);

class LevelMeter
{
public:
    void add(std::array<double, 2> frame);
    double rms() const;

private:
    double m_sumSquares = 0;
    std::size_t m_frames = 0;
};

// The meter keeps its RMS window across capture buffers.
class CaptureLevelMeter
{
public:
    void add(std::array<double, 2> frame);
    void addSilence(std::size_t frames);
    double takePeak();

private:
    std::array<double, WindowSize> m_energy{};
    std::size_t m_next = 0;
    double m_sum = 0;
    double m_peak = 0;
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
    // The span contains one full window and zero or more half-window steps.
    // The result keeps the peak bands and the newest waveform and spectrum.
    Result analyze(std::span<const StereoFrame> frames, double gain, double elapsedSeconds);
    void decaySilence(double elapsedSeconds);

private:
    struct Step {
        double gain;
        double elapsedSeconds;
    };

    Result analyzeWindow(std::span<const StereoFrame, WindowSize> samples, const Step &step);
    void updateBands(const std::array<double, 3> &instant, const Step &step, Result &result);

    std::array<double, 3> m_average{};
    std::array<double, 3> m_longAverage{};
    int m_frame = 0;
};
}
