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
    const std::array<int, 5> addresses{1, 17, 33, 49, 65};
    const std::array<int, 5> footprints{9, 9, 7, 7, 7};
    const std::array<std::string_view, 5> colors{"RGBW", "RGBW", "RGB", "RGBW", "RGB"};
    for (std::size_t i = 0; i < addresses.size(); ++i)
        if (sole::parPlan[i].address != addresses[i]
            || sole::parPlan[i].footprint != footprints[i]
            || sole::parPlan[i].color != colors[i]) return 2;
}
