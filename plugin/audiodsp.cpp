#include "audiodsp.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <complex>
#include <cstring>
#include <numeric>
#include <numbers>
#include <utility>

namespace AudioDsp
{
namespace
{
constexpr std::size_t FftSize = 1024;
constexpr std::size_t PositiveBins = FftSize / 2;
using FrequencyBins = std::array<std::complex<double>, FftSize>;
using Magnitudes = std::array<double, PositiveBins>;
constexpr double BinHz = static_cast<double>(SampleRate) / FftSize;
constexpr double Tau = 2 * std::numbers::pi;

void bitReverse(FrequencyBins &bins)
{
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
}

void fft(FrequencyBins &bins)
{
    static const auto twiddles = [] {
        std::array<std::complex<double>, PositiveBins> values;
        for (std::size_t i = 0; i < values.size(); ++i) {
            values[i] = std::polar(1.0, -Tau * i / FftSize);
        }
        return values;
    }();

    bitReverse(bins);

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

void readWindow(std::span<const StereoFrame, WindowSize> samples, double gain, FrequencyBins &bins, Result &result)
{
    static const auto window = [] {
        std::array<double, WindowSize> weights;
        for (std::size_t i = 0; i < WindowSize; ++i) {
            weights[i] = 0.5 - 0.5 * std::cos(Tau * i / WindowSize);
        }
        return weights;
    }();

    LevelMeter meter;
    auto filtered = applyGain(samples.front(), gain);
    for (std::size_t i = 0; i < WindowSize; ++i) {
        const auto frame = applyGain(samples[i], gain);
        meter.add(frame);
        bins[i] = frame[0] * window[i];
        filtered[0] = std::lerp(frame[0], filtered[0], 0.75);
        filtered[1] = std::lerp(frame[1], filtered[1], 0.75);
        result.waveformLeft[i / WaveformGroup] += filtered[0] / WaveformGroup;
        result.waveformRight[i / WaveformGroup] += filtered[1] / WaveformGroup;
    }
    result.level = meter.rms();
}

Magnitudes magnitudesOf(FrequencyBins &bins)
{
    Magnitudes magnitudes;
    fft(bins);
    std::transform(bins.begin(), bins.begin() + PositiveBins, magnitudes.begin(),
                   [](const auto &bin) { return std::abs(bin); });
    return magnitudes;
}

// MilkDrop equalizes the band input by -0.02 ln((512 - i) / 512) for bin i, with samples from -128 to 127.
// The samples here are from -1 to 1. Thus, these weights are 128 times larger, and the same 0.001 gate applies.
const Magnitudes &equalization()
{
    static const auto weights = [] {
        Magnitudes values;
        for (std::size_t i = 0; i < PositiveBins; ++i) {
            values[i] = -0.02 * 128 * std::log(static_cast<double>(PositiveBins - i) / PositiveBins);
        }
        return values;
    }();
    return weights;
}

std::array<double, 3> bandSums(const Magnitudes &magnitudes)
{
    std::array<double, 3> sums;
    for (std::size_t band = 0; band < sums.size(); ++band) {
        // MilkDrop divides the lower half of the positive-frequency bins into three equal parts.
        const std::size_t first = PositiveBins * band / 6;
        const std::size_t end = PositiveBins * (band + 1) / 6;
        sums[band] = std::inner_product(magnitudes.begin() + first, magnitudes.begin() + end,
                                        equalization().begin() + first, 0.0);
    }
    return sums;
}

// The spectrum bars use the magnitudes without the equalization.
void fillSpectrum(const Magnitudes &magnitudes, Result &result)
{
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
}

void keepPeak(const Result &earlier, Result &newest)
{
    for (std::size_t band = 0; band < newest.bands.size(); ++band) {
        newest.bands[band] = std::max(newest.bands[band], earlier.bands[band]);
        newest.attenuated[band] = std::max(newest.attenuated[band], earlier.attenuated[band]);
    }
    newest.level = std::max(newest.level, earlier.level);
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

std::array<double, 2> applyGain(StereoFrame frame, double gain)
{
    return {applyGain(frame[0], gain), applyGain(frame[1], gain)};
}

void LevelMeter::add(std::array<double, 2> frame)
{
    m_sumSquares += frame[0] * frame[0] + frame[1] * frame[1];
    ++m_frames;
}

double LevelMeter::rms() const
{
    return m_frames == 0 ? 0 : std::sqrt(m_sumSquares / (2 * m_frames));
}

void CaptureLevelMeter::add(std::array<double, 2> frame)
{
    const double energy = frame[0] * frame[0] + frame[1] * frame[1];
    m_sum += energy - std::exchange(m_energy[m_next], energy);
    m_next = (m_next + 1) % WindowSize;
    m_peak = std::max(m_peak, m_sum);
}

void CaptureLevelMeter::addSilence(std::size_t frames)
{
    if (frames >= WindowSize) {
        m_energy.fill(0);
        m_sum = 0;
        return;
    }
    for (std::size_t i = 0; i < frames; ++i) {
        add({});
    }
}

double CaptureLevelMeter::takePeak()
{
    return std::sqrt(std::exchange(m_peak, 0.0) / (2 * WindowSize));
}

bool AnalysisPacing::needsAnalysis(bool available, double level, std::chrono::steady_clock::time_point now)
{
    if (!available || level > SilenceThreshold) {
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

Result Analyzer::analyze(std::span<const StereoFrame> frames, double gain, double elapsedSeconds)
{
    assert(frames.size() >= WindowSize && (frames.size() - WindowSize) % WindowHop == 0);
    const std::size_t windows = 1 + (frames.size() - WindowSize) / WindowHop;
    const Step step{gain, elapsedSeconds / windows};
    Result result = analyzeWindow(frames.first<WindowSize>(), step);
    for (std::size_t window = 1; window < windows; ++window) {
        const Result earlier = result;
        result = analyzeWindow(frames.subspan(window * WindowHop).first<WindowSize>(), step);
        keepPeak(earlier, result);
    }
    return result;
}

Result Analyzer::analyzeWindow(std::span<const StereoFrame, WindowSize> samples, const Step &step)
{
    Result result;
    FrequencyBins bins{};
    readWindow(samples, step.gain, bins, result);
    const Magnitudes magnitudes = result.level > 0 ? magnitudesOf(bins) : Magnitudes{};
    updateBands(bandSums(magnitudes), step, result);
    fillSpectrum(magnitudes, result);
    return result;
}

void Analyzer::updateBands(const std::array<double, 3> &instant, const Step &step, Result &result)
{
    const double fpsAdjustment = 30.0 * step.elapsedSeconds;
    const double longRate = std::pow(m_frame < 50 ? 0.9 : 0.992, fpsAdjustment);
    const double attackRate = std::pow(0.2, fpsAdjustment);
    const double releaseRate = std::pow(0.5, fpsAdjustment);
    m_frame = std::min(m_frame + 1, 50);
    for (std::size_t band = 0; band < instant.size(); ++band) {
        const double rate = instant[band] > m_average[band] ? attackRate : releaseRate;
        m_average[band] = std::lerp(instant[band], m_average[band], rate);
        m_longAverage[band] = std::lerp(instant[band], m_longAverage[band], longRate);
        if (m_longAverage[band] >= 0.001) {
            result.bands[band] = instant[band] / m_longAverage[band];
            result.attenuated[band] = m_average[band] / m_longAverage[band];
        }
    }
}
}
