#include "audiodsp.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <numeric>
#include <numbers>

namespace AudioDsp
{
namespace
{
constexpr std::size_t FftSize = 1024;
constexpr std::size_t PositiveBins = FftSize / 2;
using FrequencyBins = std::array<std::complex<double>, FftSize>;
constexpr double BinHz = static_cast<double>(SampleRate) / FftSize;
constexpr double Tau = 2 * std::numbers::pi;

void fft(FrequencyBins &bins)
{
    static const auto twiddles = [] {
        std::array<std::complex<double>, PositiveBins> values;
        for (std::size_t i = 0; i < values.size(); ++i) {
            values[i] = std::polar(1.0, -Tau * i / FftSize);
        }
        return values;
    }();

    for (std::size_t i = 1, reversed = 0; i < FftSize; ++i) {
        std::size_t bit = FftSize / 2;
        for (; reversed & bit; bit /= 2) {
            reversed ^= bit;
        }
        reversed ^= bit;
        if (i < reversed) {
            std::swap(bins[i], bins[reversed]);
        }
    }

    for (std::size_t size = 2; size <= FftSize; size *= 2) {
        const std::size_t half = size / 2;
        const std::size_t twiddleStep = FftSize / size;
        for (std::size_t start = 0; start < FftSize; start += size) {
            for (std::size_t i = 0; i < half; ++i) {
                const auto even = bins[start + i];
                const auto odd = bins[start + i + half] * twiddles[i * twiddleStep];
                bins[start + i] = even + odd;
                bins[start + i + half] = even - odd;
            }
        }
    }
}

void readWindow(const Samples &samples, double gain, FrequencyBins &bins, Result &result)
{
    static const auto window = [] {
        std::array<double, WindowSize> weights;
        for (std::size_t i = 0; i < WindowSize; ++i) {
            weights[i] = 0.5 - 0.5 * std::cos(Tau * i / WindowSize);
        }
        return weights;
    }();

    LevelMeter meter;
    double filteredLeft = applyGain(samples.front()[0], gain);
    double filteredRight = applyGain(samples.front()[1], gain);
    for (std::size_t i = 0; i < WindowSize; ++i) {
        const double left = applyGain(samples[i][0], gain);
        const double right = applyGain(samples[i][1], gain);
        meter.add(left, right);
        bins[i] = left * window[i];
        filteredLeft = std::lerp(left, filteredLeft, 0.75);
        filteredRight = std::lerp(right, filteredRight, 0.75);
        result.waveformLeft[i / WaveformGroup] += filteredLeft / WaveformGroup;
        result.waveformRight[i / WaveformGroup] += filteredRight / WaveformGroup;
    }
    result.level = meter.rms();
}
}

StereoFrame readFrame(const std::byte *ring, std::size_t size, std::size_t at)
{
    StereoFrame frame{};
    auto *output = reinterpret_cast<std::byte *>(frame.data());
    at %= size;
    const auto head = std::min(sizeof(frame), size - at);
    std::memcpy(output, ring + at, head);
    std::memcpy(output + head, ring, sizeof(frame) - head);
    return frame;
}

double applyGain(float sample, double gain)
{
    return std::isfinite(sample) ? std::clamp(sample * gain, -1.0, 1.0) : 0.0;
}

void LevelMeter::add(double left, double right)
{
    m_sumSquares += left * left + right * right;
    ++m_frames;
}

double LevelMeter::rms() const
{
    return m_frames == 0 ? 0 : std::sqrt(m_sumSquares / (2 * m_frames));
}

bool AnalysisPacing::needsAnalysis(bool available, double level, std::chrono::steady_clock::time_point now)
{
    if (!available || level > 0) {
        m_silenceStart.reset();
        return available;
    }
    if (!m_silenceStart) {
        m_silenceStart = now;
    }
    return now - *m_silenceStart < std::chrono::milliseconds{2500};
}

void Analyzer::decaySilence(double elapsedSeconds)
{
    if (elapsedSeconds <= 0) {
        return;
    }
    const double fpsAdjustment = 30.0 * elapsedSeconds;
    const double longRate = std::pow(m_frame < 50 ? 0.9 : 0.992, fpsAdjustment);
    const double releaseRate = std::pow(0.5, fpsAdjustment);
    for (std::size_t band = 0; band < m_average.size(); ++band) {
        m_average[band] *= releaseRate;
        m_longAverage[band] *= longRate;
    }
}

Result Analyzer::analyze(const Samples &samples, double gain, double elapsedSeconds)
{
    Result result;
    FrequencyBins bins{};
    readWindow(samples, gain, bins, result);

    std::array<double, PositiveBins> magnitudes{};
    if (result.level > 0) {
        fft(bins);
        std::transform(bins.begin(), bins.begin() + PositiveBins, magnitudes.begin(),
                       [](const auto &bin) { return std::abs(bin); });
    }

    const double fpsAdjustment = 30.0 * elapsedSeconds;
    const double longRate = std::pow(m_frame < 50 ? 0.9 : 0.992, fpsAdjustment);
    const double attackRate = std::pow(0.2, fpsAdjustment);
    const double releaseRate = std::pow(0.5, fpsAdjustment);
    m_frame = std::min(m_frame + 1, 50);
    for (std::size_t band = 0; band < result.bands.size(); ++band) {
        // MilkDrop divides the lower half of the positive-frequency bins into three equal parts.
        const auto first = magnitudes.begin() + PositiveBins * band / 6;
        const auto end = magnitudes.begin() + PositiveBins * (band + 1) / 6;
        const double instant = std::accumulate(first, end, 0.0);
        const double rate = instant > m_average[band] ? attackRate : releaseRate;
        m_average[band] = std::lerp(instant, m_average[band], rate);
        m_longAverage[band] = std::lerp(instant, m_longAverage[band], longRate);
        if (m_longAverage[band] >= 0.001) {
            result.bands[band] = instant / m_longAverage[band];
            result.attenuated[band] = m_average[band] / m_longAverage[band];
        }
    }

    const double binRatio = std::pow(16000.0 / 20, 1.0 / result.spectrum.size());
    double lowHz = 20;
    for (auto &value : result.spectrum) {
        const double highHz = lowHz * binRatio;
        const auto first = static_cast<std::size_t>(std::ceil(lowHz / BinHz));
        const auto pastLast = static_cast<std::size_t>(std::ceil(highHz / BinHz));
        // The narrowest low-frequency bands are smaller than one FFT bin.
        const auto end = std::max(first + 1, pastLast);
        const double peak = *std::max_element(magnitudes.begin() + first, magnitudes.begin() + end);
        value = std::min(1.0, peak * (4.0 / WindowSize));
        lowHz = highHz;
    }
    return result;
}
}
