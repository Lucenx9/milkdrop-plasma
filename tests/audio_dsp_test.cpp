#include "audiodsp.h"

#include <algorithm>
#include <cmath>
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
        std::cerr << "Silence should give neutral bands and zero RMS\n";
        return 1;
    }

    if (!(bass.level > 0) || bass.waveform[0].back() == 0 || bass.waveform[0].back() != -bass.waveform[1].back()) {
        std::cerr << "The waveform and RMS should preserve both stereo channels\n";
        return 1;
    }

    std::cout << "60 Hz emphasizes bass, 8 kHz emphasizes treble, silence gives neutral bands and zero RMS\n";
}
