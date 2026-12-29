#pragma once
#include <cstdint>
#include <span>

namespace sole {

int bpmFromTapIntervals(std::span<const std::uint32_t> intervalsMs);
std::uint32_t snapCueTimestampMs(std::uint32_t timestampMs, int bpm);

}
