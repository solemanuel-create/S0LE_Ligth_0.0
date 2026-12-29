#include "sole/audio-bands.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

namespace sole {
int audioBandDmxValue(AudioBandSource source, const BandLevels& levels) noexcept {
    float value = 0.0f;
    switch (source) {
    case AudioBandSource::Low: value = levels.low; break;
    case AudioBandSource::Mid: value = levels.mid; break;
    case AudioBandSource::High: value = levels.high; break;
    case AudioBandSource::Mix: value = (levels.low + levels.mid + levels.high) / 3.0f; break;
    case AudioBandSource::Effect: return 0;
    }
    if (!std::isfinite(value)) return 0;
    return int(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
}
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
        auto smooth = [&](double e, float old, float gain) {
            float target = std::clamp(float(std::sqrt(e) * 8.0 / size), 0.0f, 1.0f);
            if (config_.frequencyScale == AudioFrequencyScale::SquareRoot)
                target = std::sqrt(target);
            target = std::clamp(target * gain * config_.gain, 0.0f, 1.0f);

            float amount = config_.smoothing / 100.0f;
            float rise = 0.20f + (1.0f - amount) * 0.55f;
            float fall = 0.06f + (1.0f - amount) * 0.24f;
            if (config_.intensity == AudioIntensity::Calm) { rise *= 0.75f; fall *= 1.10f; }
            if (config_.intensity == AudioIntensity::Intense) { rise *= 1.25f; fall *= 0.80f; }
            return old + (target - old) * (target > old ? rise : fall);
        };
        float agcScale = 1.0f;
        if (config_.agc) {
            float peak = std::max({levels_.low, levels_.mid, levels_.high, 0.05f});
            agcScale = std::clamp(0.75f / peak, 0.5f, 2.0f);
        }
        levels_ = {smooth(energy[0], levels_.low, config_.gainLow * agcScale),
                   smooth(energy[1], levels_.mid, config_.gainMid * agcScale),
                   smooth(energy[2], levels_.high, config_.gainHigh * agcScale)};
    }
    return levels_;
}
}
