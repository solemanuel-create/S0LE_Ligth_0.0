#pragma once
#include <cstdint>
#include <span>
#include <vector>

namespace sole {

int bpmFromTapIntervals(std::span<const std::uint32_t> intervalsMs);
std::uint32_t snapCueTimestampMs(std::uint32_t timestampMs, int bpm);
std::vector<int> interpolateCueValues(std::span<const int> from, std::span<const int> to,
									 std::int64_t elapsedMs, std::int64_t durationMs);

}
