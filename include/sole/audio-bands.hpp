#pragma once
#include <array>
#include <span>

namespace sole {
struct BandLevels { float low = 0, mid = 0, high = 0; };
enum class AudioBandSource : int { Effect = 0, Low = 1, Mid = 2, High = 3, Mix = 4 };
int audioBandDmxValue(AudioBandSource source, const BandLevels& levels) noexcept;
enum class AudioFrequencyScale : int { Linear = 0, SquareRoot = 1 };
enum class AudioIntensity : int { Calm = 0, Normal = 1, Intense = 2 };
struct AudioBandsConfig {
    float gainLow = 1.0f;
    float gainMid = 1.0f;
    float gainHigh = 1.0f;
    float gain = 4.0f;
    int smoothing = 50;
    int strobeThreshold = 70;
    bool agc = false;
    AudioFrequencyScale frequencyScale = AudioFrequencyScale::Linear;
    AudioIntensity intensity = AudioIntensity::Normal;
};
class AudioBands {
public:
    BandLevels process(std::span<const float> samples, unsigned sampleRate);
    void reset() noexcept;
    void setConfig(const AudioBandsConfig& config) noexcept { config_ = config; }
    [[nodiscard]] AudioBandsConfig config() const noexcept { return config_; }
private:
    static constexpr std::size_t size = 1024;
    std::array<float, size> buffer_{};
    std::size_t count_ = 0;
    BandLevels levels_{};
    AudioBandsConfig config_{};
};
}
