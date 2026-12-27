#include "sole/audio-bands.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

namespace sole {
void AudioBands::reset() noexcept { count_ = 0; levels_ = {}; }
BandLevels AudioBands::process(std::span<const float> samples, unsigned rate) {
    constexpr double pi = std::numbers::pi;
    if (!rate) return levels_;
    for (float sample : samples) {
        buffer_[count_++] = std::clamp(sample, -1.0f, 1.0f);
        if (count_ < size) continue;
        count_ = 0;
        std::array<std::complex<double>, size> fft{};
        for (std::size_t i = 0; i < size; ++i)
            fft[i] = buffer_[i] * (0.5 - 0.5 * std::cos(2 * pi * i / (size - 1)));
        for (std::size_t i = 1, j = 0; i < size; ++i) {
            std::size_t bit = size >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(fft[i], fft[j]);
        }
        for (std::size_t len = 2; len <= size; len <<= 1) {
            auto root = std::polar(1.0, -2 * pi / len);
            for (std::size_t i = 0; i < size; i += len) {
                std::complex<double> w(1, 0);
                for (std::size_t j = 0; j < len / 2; ++j) {
                    auto u = fft[i+j], v = fft[i+j+len/2] * w;
                    fft[i+j] = u+v; fft[i+j+len/2] = u-v; w *= root;
                }
            }
        }
        double energy[3]{};
        for (std::size_t i = 1; i < size / 2; ++i) {
            double hz = double(i) * rate / size;
            if (hz < 20 || hz > 12000) continue;
            int band = hz < 250 ? 0 : hz < 2000 ? 1 : 2;
            energy[band] += std::norm(fft[i]);
        }
        auto smooth = [&](double e, float old) {
            float target = std::clamp(float(std::sqrt(e) * 8.0 / size), 0.0f, 1.0f);
            return old + (target - old) * (target > old ? 0.45f : 0.15f);
        };
        levels_ = {smooth(energy[0], levels_.low), smooth(energy[1], levels_.mid),
                   smooth(energy[2], levels_.high)};
    }
    return levels_;
}
}
