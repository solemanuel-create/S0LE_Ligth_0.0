#include "sole/audio-bands.hpp"
#include "sole/fixture-plan.hpp"
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string_view>

int main() {
    constexpr unsigned rate = 48000;
    for (int band = 0; band < 3; ++band) {
        const double hz = std::array<double, 3>{90, 1000, 6000}[band];
        std::array<float, 1024> wave{};
        for (std::size_t i = 0; i < wave.size(); ++i)
            wave[i] = float(0.5 * std::sin(2 * std::numbers::pi * hz * i / rate));
        sole::AudioBands analyzer;
        sole::BandLevels levels;
        for (int i = 0; i < 8; ++i) levels = analyzer.process(wave, rate);
        float values[]{levels.low, levels.mid, levels.high};
        if (values[band] <= values[(band+1)%3] || values[band] <= values[(band+2)%3]) return 1;
    }

    std::array<float, 1024> stress{};
    for (std::size_t i = 0; i < stress.size(); ++i)
        stress[i] = float(0.25 * std::sin(2 * std::numbers::pi * 1000 * i / rate));
    sole::AudioBands configured;
    sole::AudioBandsConfig config;
    config.gainLow = 8.0f; config.gainMid = 8.0f; config.gainHigh = 8.0f;
    config.gain = 4.0f; config.smoothing = 100; config.strobeThreshold = 30;
    config.agc = true; config.frequencyScale = sole::AudioFrequencyScale::SquareRoot;
    config.intensity = sole::AudioIntensity::Intense;
    configured.setConfig(config);
    sole::BandLevels configuredLevels;
    for (int i = 0; i < 12; ++i) configuredLevels = configured.process(stress, rate);
    if (configured.config().gainLow != 8.0f || configured.config().smoothing != 100
        || configured.config().strobeThreshold != 30 || !configured.config().agc)
        return 3;
    if (configuredLevels.low < 0 || configuredLevels.low > 1
        || configuredLevels.mid < 0 || configuredLevels.mid > 1
        || configuredLevels.high < 0 || configuredLevels.high > 1)
        return 4;
    const sole::BandLevels testBands{0.25f, 0.5f, 0.75f};
    if (sole::audioBandDmxValue(sole::AudioBandSource::Effect, testBands) != 0
        || sole::audioBandDmxValue(sole::AudioBandSource::Low, testBands) != 64
        || sole::audioBandDmxValue(sole::AudioBandSource::Mid, testBands) != 128
        || sole::audioBandDmxValue(sole::AudioBandSource::High, testBands) != 191
        || sole::audioBandDmxValue(sole::AudioBandSource::Mix, testBands) != 128
        || sole::audioBandDmxValue(sole::AudioBandSource::Low, {2.0f, 0.0f, 0.0f}) != 255
        || sole::audioBandDmxValue(sole::AudioBandSource::High, {-1.0f, 0.0f, 0.0f}) != 0)
        return 5;

    const std::array<int, 5> addresses{1, 17, 33, 49, 65};
    const std::array<int, 5> footprints{9, 9, 7, 7, 7};
    const std::array<std::string_view, 5> colors{"RGBW", "RGBW", "RGB", "RGBW", "RGB"};
    for (std::size_t i = 0; i < addresses.size(); ++i)
        if (sole::parPlan[i].address != addresses[i]
            || sole::parPlan[i].footprint != footprints[i]
            || sole::parPlan[i].color != colors[i]) return 2;
}
