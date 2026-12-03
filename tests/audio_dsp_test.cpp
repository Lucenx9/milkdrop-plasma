#include "audiodsp.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <numbers>
#include <random>
#include <span>

namespace
{
AudioDsp::Samples tone(double hz, double amplitude = 0.5)
{
    AudioDsp::Samples samples;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const auto value = static_cast<float>(amplitude * std::sin(2 * std::numbers::pi * hz * i / AudioDsp::SampleRate));
        samples[i] = {value, -value};
    }
    return samples;
}

AudioDsp::Samples mix(const AudioDsp::Samples &first, const AudioDsp::Samples &second)
{
    AudioDsp::Samples samples;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        samples[i] = {first[i][0] + second[i][0], first[i][1] + second[i][1]};
    }
    return samples;
}

// Analyzes `next` after 100 frames of `warmUp` at 30 fps, so that the long averages are stable.
AudioDsp::Result afterWarmUp(AudioDsp::Analyzer &analyzer, const AudioDsp::Samples &warmUp, std::span<const AudioDsp::StereoFrame> next)
{
    for (int i = 0; i < 100; ++i) {
        analyzer.analyze(warmUp, 1, 1.0 / 30);
    }
    return analyzer.analyze(next, 1, 1.0 / 30);
}

// After music with bass and treble, a bass tone gives a high bass value and a low treble value.
bool bandsSeparate()
{
    const auto bass = tone(60);
    const auto treble = tone(8000);
    AudioDsp::Analyzer lowAnalyzer;
    AudioDsp::Analyzer highAnalyzer;
    const auto low = afterWarmUp(lowAnalyzer, mix(bass, treble), bass);
    const auto high = afterWarmUp(highAnalyzer, mix(bass, treble), treble);
    return low.bands[0] > 0.5 && low.bands[2] < 0.1 && high.bands[2] > 0.5 && high.bands[0] < 0.1;
}

// Two tones with the same amplitude in the bass band. MilkDrop weights bin i by -ln((512 - i) / 512).
bool equalizationWeightsBins()
{
    constexpr double binHz = AudioDsp::SampleRate / 1024.0;
    const auto weight = [](double bin) { return -std::log((512 - bin) / 512); };
    const double ratio = weight(80) / weight(10);
    // One frame at 30 fps moves the long average by 0.008 of the difference.
    const double expected = ratio / (0.992 + 0.008 * ratio);
    AudioDsp::Analyzer analyzer;
    const auto result = afterWarmUp(analyzer, tone(10 * binHz), tone(80 * binHz));
    return std::abs(result.bands[0] / expected - 1) < 0.1;
}

// Quiet bass music at RMS 0.01 must pass the 0.001 gate. Then silence gives 0, not the neutral 1.
bool quietBassPassesGate()
{
    AudioDsp::Analyzer analyzer;
    return afterWarmUp(analyzer, tone(60, 0.01 * std::numbers::sqrt2), AudioDsp::Samples{}).bands[0] == 0;
}

// Dither at RMS 0.003 lets the analysis sleep. A short pulse in one 1024-frame buffer wakes it immediately.
bool ditherSleepsAndPulseWakes()
{
    using namespace std::chrono_literals;
    std::mt19937 random(1);
    std::normal_distribution<double> dither(0, 0.003);
    AudioDsp::CaptureLevelMeter meter;
    const auto bufferLevel = [&](std::size_t pulseFrames) {
        for (std::size_t i = 0; i < 1024; ++i) {
            const double value = dither(random) + (i < pulseFrames ? 0.1 * std::sin(i * 0.13) : 0);
            meter.add({value, value});
        }
        return meter.takePeak();
    };
    const std::chrono::steady_clock::time_point start{};
    AudioDsp::AnalysisPacing pacing;
    bool quiet = true;
    bool awake = true;
    for (auto time = 0ms; time < 3s; time += 21ms) {
        const double level = bufferLevel(0);
        quiet = quiet && level <= AudioDsp::SilenceThreshold;
        awake = pacing.needsAnalysis(true, level, start + time);
    }
    return quiet && !awake && pacing.needsAnalysis(true, bufferLevel(64), start + 3s);
}

// A beat in the first 448 frames of a 1024-frame buffer is before the newest window.
bool shortBeatInLongBufferIsKept()
{
    const auto quiet = [](std::size_t i) { return 0.05 * std::sin(2 * std::numbers::pi * 100 * i / AudioDsp::SampleRate); };
    AudioDsp::Samples warmUp;
    std::array<AudioDsp::StereoFrame, 2 * AudioDsp::WindowSize> frames;
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const double beat = i >= 128 && i < AudioDsp::WindowSize ? 10 : 1;
        const auto value = static_cast<float>(beat * quiet(i));
        frames[i] = {value, value};
        warmUp[i % warmUp.size()] = {static_cast<float>(quiet(i)), static_cast<float>(quiet(i))};
    }
    AudioDsp::Analyzer newestAnalyzer;
    AudioDsp::Analyzer spanAnalyzer;
    const auto newest = afterWarmUp(newestAnalyzer, warmUp, std::span(frames).last<AudioDsp::WindowSize>());
    const auto span = afterWarmUp(spanAnalyzer, warmUp, frames);
    return newest.bands[0] < 1.5 && span.bands[0] > 3
        && span.waveformLeft == newest.waveformLeft && span.spectrum == newest.spectrum;
}

bool beatAtWindowBoundaryIsKept()
{
    const auto quiet = tone(1000, 0.02);
    std::array<AudioDsp::StereoFrame, 2 * AudioDsp::WindowSize> frames;
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const float gain = i >= quiet.size() - 48 && i < quiet.size() + 48 ? 25 : 1;
        const float sample = gain * quiet[i % quiet.size()][0];
        frames[i] = {sample, -sample};
    }
    AudioDsp::Analyzer analyzer;
    return afterWarmUp(analyzer, quiet, frames).bands[0] > 4;
}

bool quietPulseWakesAcrossBuffers()
{
    AudioDsp::CaptureLevelMeter meter;
    meter.addSilence(928);
    for (int i = 0; i < 96; ++i) {
        meter.add({0.009, -0.009});
    }
    const double first = meter.takePeak();
    for (int i = 0; i < 96; ++i) {
        meter.add({0.009, -0.009});
    }
    meter.addSilence(928);
    const double second = meter.takePeak();
    return first < AudioDsp::SilenceThreshold && second > AudioDsp::SilenceThreshold && meter.takePeak() == 0;
}

bool silenceIsNeutral()
{
    const auto silence = AudioDsp::Analyzer{}.analyze(AudioDsp::Samples{}, 1, 1.0 / 60);
    const auto neutral = [](double value) { return value == 1; };
    return std::ranges::all_of(silence.bands, neutral)
        && std::ranges::all_of(silence.attenuated, neutral) && silence.level == 0;
}

bool waveformCoversWindow()
{
    AudioDsp::Samples samples{};
    samples.front()[0] = 1;
    samples.back()[1] = -1;
    const auto result = AudioDsp::Analyzer{}.analyze(samples, 1, 1.0 / 60);
    // The first sample starts the filter. The last sample enters the filter with a weight of 0.25.
    const double first = (1 + 0.75 + 0.5625 + 0.421875) / 4;
    return result.level == std::sqrt(1.0 / samples.size())
        && result.waveformLeft.size() == 144
        && result.waveformLeft.front() == first
        && result.waveformRight.front() == 0
        && result.waveformRight.back() == -0.25 / 4;
}

bool levelIncludesEarlyAudio()
{
    std::array<AudioDsp::StereoFrame, 1024> buffer{};
    std::fill_n(buffer.begin(), 256, AudioDsp::StereoFrame{0.5f, -0.5f});

    AudioDsp::LevelMeter meter;
    for (const auto &frame : buffer) {
        meter.add(AudioDsp::applyGain(frame, 4));
    }

    AudioDsp::Samples window;
    std::copy(buffer.end() - window.size(), buffer.end(), window.begin());
    return meter.rms() == 0.5 && AudioDsp::Analyzer{}.analyze(window, 4, 1.0 / 60).level == 0;
}

bool silenceChangesAnalysisRate()
{
    using namespace std::chrono_literals;
    const std::chrono::steady_clock::time_point start{};
    AudioDsp::AnalysisPacing pacing;
    constexpr double threshold = AudioDsp::SilenceThreshold;
    return pacing.needsAnalysis(true, 0, start)
        && pacing.needsAnalysis(true, threshold, start + 2499ms)
        && !pacing.needsAnalysis(true, threshold, start + 2500ms)
        && !pacing.needsAnalysis(true, 0, start + 10s)
        && pacing.needsAnalysis(true, 0.005, start + 11s)
        && pacing.needsAnalysis(true, 0, start + 12s);
}

bool captureGapRestartsSilencePeriod()
{
    using namespace std::chrono_literals;
    const std::chrono::steady_clock::time_point start{};
    AudioDsp::AnalysisPacing pacing;
    return pacing.needsAnalysis(true, 0, start)
        && !pacing.needsAnalysis(false, 0, start + 1s)
        && pacing.needsAnalysis(true, 0, start + 4s)
        && !pacing.needsAnalysis(true, 0, start + 7s);
}

// A ring of 4 frames. The frame at byte 28 continues at the start of the ring.
bool ringWraps()
{
    std::array<float, 8> ring{0, 1, 2, 3, 4, 5, 6, 7};
    std::array<std::byte, sizeof(ring)> bytes;
    std::memcpy(bytes.data(), ring.data(), sizeof(ring));
    const auto wrapped = AudioDsp::readFrame(bytes.data(), bytes.size(), 28);
    const auto shifted = AudioDsp::readFrame(bytes.data(), bytes.size(), 32 + 8);
    return wrapped == AudioDsp::StereoFrame{7, 0} && shifted == AudioDsp::StereoFrame{2, 3};
}

bool skippedSilenceDecaysBandAverages()
{
    const auto signal = tone(60);
    AudioDsp::Analyzer stepped;
    AudioDsp::Analyzer skipped;
    for (int i = 0; i < 60; ++i) {
        stepped.analyze(signal, 1, 1.0 / 60);
        skipped.analyze(signal, 1, 1.0 / 60);
    }
    for (int i = 0; i < 600; ++i) {
        stepped.analyze(AudioDsp::Samples{}, 1, 1.0 / 60);
    }
    skipped.decaySilence(10.0);
    const auto afterStepped = stepped.analyze(signal, 1, 1.0 / 60);
    const auto afterSkipped = skipped.analyze(signal, 1, 1.0 / 60);
    return std::abs(afterStepped.bands[0] - afterSkipped.bands[0]) < 1e-6
        && std::abs(afterStepped.attenuated[0] - afterSkipped.attenuated[0]) < 1e-6;
}
}

int main()
{
    const struct {
        bool (*run)();
        const char *failure;
    } checks[] = {
        {bandsSeparate, "A 60 Hz tone must give bass, and an 8 kHz tone must give treble."},
        {equalizationWeightsBins, "The band sums must use the MilkDrop equalization weights."},
        {quietBassPassesGate, "Quiet bass must not give the neutral value of silence."},
        {ditherSleepsAndPulseWakes, "Dither must let the analysis sleep, and a short pulse must wake it."},
        {shortBeatInLongBufferIsKept, "A beat before the newest window must show in the bands."},
        {beatAtWindowBoundaryIsKept, "A 2 ms beat between FFT windows must raise the bass level."},
        {quietPulseWakesAcrossBuffers, "A 4 ms pulse across two buffers must wake the analyzer."},
        {silenceIsNeutral, "Silence must give neutral bands and zero RMS."},
        {waveformCoversWindow, "The RMS level and the waveform must use the full stereo window."},
        {levelIncludesEarlyAudio, "The capture level must include sound before the waveform window."},
        {silenceChangesAnalysisRate, "Sustained silence must stop analysis until sound returns."},
        {captureGapRestartsSilencePeriod, "A new stream must have its own silence period."},
        {ringWraps, "A frame at the end of the ring must continue at the start."},
        {skippedSilenceDecaysBandAverages, "Skipped silence must decay the band averages."},
    };
    for (const auto &check : checks) {
        if (!check.run()) {
            std::cerr << check.failure << '\n';
            return 1;
        }
    }

    std::cout << "All audio DSP checks pass.\n";
}
