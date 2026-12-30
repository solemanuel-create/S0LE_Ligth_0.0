#include "sole/timeline-math.hpp"
#include <array>
#include <cstdint>
#include <limits>
#include <vector>

int main() {
	const std::array<std::uint32_t, 4> steadyTaps{500, 510, 490, 505};
	if (sole::bpmFromTapIntervals(steadyTaps) != 120)
		return 1;

	const std::array<std::uint32_t, 4> outliers{20, 500, 500, 5000};
	if (sole::bpmFromTapIntervals(outliers) != 120)
		return 2;

	const std::array<std::uint32_t, 2> invalidTaps{249, 2001};
	if (sole::bpmFromTapIntervals(invalidTaps) != 0)
		return 3;

	if (sole::snapCueTimestampMs(249, 120) != 0 ||
		sole::snapCueTimestampMs(251, 120) != 500 ||
		sole::snapCueTimestampMs(749, 120) != 500 ||
		sole::snapCueTimestampMs(751, 120) != 1000)
		return 4;

	if (sole::snapCueTimestampMs(700, 60) != 1000 ||
		sole::snapCueTimestampMs(1234, 0) != 1234 ||
		sole::snapCueTimestampMs(std::numeric_limits<std::uint32_t>::max(), 120) != 3600000)
		return 5;

	const std::array<int, 3> fadeFrom{0, 255, 100};
	const std::array<int, 3> fadeTo{255, 0, 200};
	if (sole::interpolateCueValues(fadeFrom, fadeTo, 0, 100) != std::vector<int>{0, 255, 100}
		|| sole::interpolateCueValues(fadeFrom, fadeTo, 50, 100) != std::vector<int>{128, 128, 150}
		|| sole::interpolateCueValues(fadeFrom, fadeTo, 100, 100) != std::vector<int>{255, 0, 200})
		return 6;

	const std::array<int, 1> shortFrom{10};
	const std::array<int, 2> longerTo{100, 200};
	if (sole::interpolateCueValues(shortFrom, longerTo, 50, 100) != std::vector<int>{55, 100}
		|| sole::interpolateCueValues(fadeFrom, fadeTo, -10, 100) != std::vector<int>{0, 255, 100}
		|| sole::interpolateCueValues(fadeFrom, fadeTo, 0, 0) != std::vector<int>{255, 0, 200}
		|| sole::interpolateCueValues(fadeFrom, fadeTo, 150, 100) != std::vector<int>{255, 0, 200})
		return 7;

	return 0;
}
