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
	std::uint16_t formatTag = 0;
	std::uint16_t channels = 0;
	std::uint16_t bitsPerSample = 0;
	std::uint16_t blockAlign = 0;
	std::uint64_t dataOffset = 0;
	std::uint64_t dataSize = 0;
};

bool inspectWav(const std::filesystem::path& path, WavWaveform& metadata,
				std::string& error);
bool loadWavWaveform(const std::filesystem::path& path, WavWaveform& waveform,
					 std::string& error);
}
