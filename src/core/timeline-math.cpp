#include "sole/timeline-math.hpp"
#include <algorithm>
#include <vector>

namespace sole {

int bpmFromTapIntervals(std::span<const std::uint32_t> intervalsMs) {
	std::vector<std::uint32_t> validIntervals;
	for (const auto interval : intervalsMs) {
		if (interval >= 250 && interval <= 2000)
			validIntervals.push_back(interval);
	}
	if (validIntervals.empty())
		return 0;

	std::sort(validIntervals.begin(), validIntervals.end());
	const auto middle = validIntervals.size() / 2;
	const std::uint32_t medianMs = validIntervals.size() % 2 == 0
		? (validIntervals[middle - 1] + validIntervals[middle]) / 2
		: validIntervals[middle];
	return int((60000 + medianMs / 2) / medianMs);
}

std::uint32_t snapCueTimestampMs(std::uint32_t timestampMs, int bpm) {
	constexpr std::uint32_t maximumCueDurationMs = 3600000;
	if (bpm < 1 || bpm > 300)
		return std::min(timestampMs, maximumCueDurationMs);

	const std::uint32_t boundedTimestamp = std::min(timestampMs, maximumCueDurationMs);
	const std::uint32_t beatIndex = (boundedTimestamp * std::uint32_t(bpm) + 30000) / 60000;
	const std::uint32_t snappedMs = (beatIndex * 60000 + std::uint32_t(bpm / 2)) / std::uint32_t(bpm);
	return std::min(snappedMs, maximumCueDurationMs);
}

}
