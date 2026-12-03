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

    AudioDsp::Analyzer silentAnalyzer;
    const auto silence = silentAnalyzer.analyze({}, 1, 1.0 / 60);
    const auto neutral = [](double value) { return value == 1; };
    if (!std::ranges::all_of(silence.bands, neutral) || !std::ranges::all_of(silence.attenuated, neutral) || silence.level != 0) {
        std::cerr << "Silence must give neutral bands and zero RMS.\n";
        return 1;
    }

    if (!waveformCoversWindow()) {
        std::cerr << "The RMS level and the waveform must use the full stereo window.\n";
        return 1;
    }

    if (!ringWraps()) {
        std::cerr << "A frame at the end of the ring must continue at the start.\n";
        return 1;
    }

    std::cout << "60 Hz gives high bass, 8 kHz gives high treble, silence gives neutral bands and zero RMS, "
                 "and a frame at the end of the ring continues at the start.\n";
}
