#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace sole {
struct WavWaveform {
	std::vector<float> peaks;
	std::uint64_t durationMs = 0;
	std::uint32_t sampleRate = 0;
};

bool loadWavWaveform(const std::filesystem::path& path, WavWaveform& waveform,
					 std::string& error);
}
