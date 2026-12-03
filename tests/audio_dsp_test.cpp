#include "audiodsp.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <numbers>

namespace
{
AudioDsp::Samples tone(double hz)
{
    AudioDsp::Samples samples;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const auto value = static_cast<float>(0.5 * std::sin(2 * std::numbers::pi * hz * i / AudioDsp::SampleRate));
        samples[i] = {value, -value};
    }
    return samples;
}

bool silenceIsNeutral()
{
    const auto silence = AudioDsp::Analyzer{}.analyze({}, 1, 1.0 / 60);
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
        meter.add(AudioDsp::applyGain(frame[0], 4), AudioDsp::applyGain(frame[1], 4));
    }

    AudioDsp::Samples window;
    std::copy(buffer.end() - window.size(), buffer.end(), window.begin());
    return meter.rms() == 0.5 && AudioDsp::Analyzer{}.analyze(window, 4, 1.0 / 60).level == 0;
}

bool emptyFramesCountTowardRms()
{
    AudioDsp::LevelMeter meter;
    meter.addSilence(3);
    const bool silent = !meter.hasSignal() && meter.rms() == 0;
    meter.add(1, -1);
    return silent && meter.hasSignal() && meter.rms() == 0.5;
}

bool silenceChangesAnalysisRate()
{
    using namespace std::chrono_literals;
    const std::chrono::steady_clock::time_point start{};
    AudioDsp::AnalysisPacing pacing;
    return pacing.needsAnalysis(true, 0, start)
        && pacing.needsAnalysis(true, 0, start + 2499ms)
        && !pacing.needsAnalysis(true, 0, start + 2500ms)
        && !pacing.needsAnalysis(true, 0, start + 10s)
        && pacing.needsAnalysis(true, 1e-10, start + 11s)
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
        stepped.analyze({}, 1, 1.0 / 60);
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
    AudioDsp::Analyzer bassAnalyzer;
    const auto bass = bassAnalyzer.analyze(tone(60), 1, 1.0 / 60);
    if (!(bass.bands[0] > bass.bands[2])) {
        std::cerr << "60 Hz: bass=" << bass.bands[0] << ", treb=" << bass.bands[2] << '\n';
        return 1;
    }

    AudioDsp::Analyzer trebleAnalyzer;
    const auto treble = trebleAnalyzer.analyze(tone(8000), 1, 1.0 / 60);
    if (!(treble.bands[2] > treble.bands[0])) {
        std::cerr << "8 kHz: bass=" << treble.bands[0] << ", treb=" << treble.bands[2] << '\n';
        return 1;
    }

    const struct {
        bool (*run)();
        const char *failure;
    } checks[] = {
        {silenceIsNeutral, "Silence must give neutral bands and zero RMS."},
        {waveformCoversWindow, "The RMS level and the waveform must use the full stereo window."},
        {levelIncludesEarlyAudio, "The capture level must include sound before the waveform window."},
        {emptyFramesCountTowardRms, "Empty frames must count toward the capture RMS."},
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

    std::cout << "60 Hz gives high bass, 8 kHz gives high treble, silence gives neutral bands and zero RMS, "
                 "and a frame at the end of the ring continues at the start.\n";
}
