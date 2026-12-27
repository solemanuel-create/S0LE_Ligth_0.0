#pragma once
#include <array>
#include <span>

namespace sole {
struct BandLevels { float low = 0, mid = 0, high = 0; };
class AudioBands {
public:
    BandLevels process(std::span<const float> samples, unsigned sampleRate);
    void reset() noexcept;
private:
    static constexpr std::size_t size = 1024;
    std::array<float, size> buffer_{};
    std::size_t count_ = 0;
    BandLevels levels_{};
};
}
