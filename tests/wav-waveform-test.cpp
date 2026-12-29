#include "sole/wav-waveform.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
void put16(std::vector<std::uint8_t>& out, std::uint16_t value) {
	out.push_back(std::uint8_t(value)); out.push_back(std::uint8_t(value >> 8));
}
void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
	for (int i = 0; i < 4; ++i) out.push_back(std::uint8_t(value >> (i * 8)));
}
void tag(std::vector<std::uint8_t>& out, const char* text) {
	out.insert(out.end(), text, text + 4);
}
std::vector<std::uint8_t> pcmWav(std::uint16_t bits, const std::vector<std::uint8_t>& samples) {
	std::vector<std::uint8_t> bytes;
	tag(bytes, "RIFF"); put32(bytes, std::uint32_t(36 + samples.size())); tag(bytes, "WAVE");
	tag(bytes, "fmt "); put32(bytes, 16); put16(bytes, 1); put16(bytes, 1);
	put32(bytes, 8000); put32(bytes, 8000 * bits / 8); put16(bytes, bits / 8); put16(bytes, bits);
	tag(bytes, "data"); put32(bytes, std::uint32_t(samples.size()));
	bytes.insert(bytes.end(), samples.begin(), samples.end());
	return bytes;
}
std::vector<std::uint8_t> floatWav() {
	std::vector<std::uint8_t> bytes;
	tag(bytes, "RIFF"); put32(bytes, 44); tag(bytes, "WAVE");
	tag(bytes, "fmt "); put32(bytes, 16); put16(bytes, 3); put16(bytes, 1);
	put32(bytes, 8000); put32(bytes, 32000); put16(bytes, 4); put16(bytes, 32);
	tag(bytes, "data"); put32(bytes, 8);
	bytes.insert(bytes.end(), {0, 0, 0, 0, 0, 0, 0, 0x3F});
	return bytes;
}
bool writeTemp(const std::vector<std::uint8_t>& bytes, std::filesystem::path& path) {
	path = std::filesystem::temp_directory_path() / "sole-waveform-test.wav";
	std::ofstream out(path, std::ios::binary | std::ios::trunc);
	out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
	return bool(out);
}
}

int main() {
	sole::WavWaveform waveform;
	std::string error;
	std::filesystem::path path;

	if (!writeTemp(pcmWav(16, {0, 0, 0, 64, 0, 128, 0, 192}), path)) return 1;
	sole::WavWaveform metadata;
	if (!sole::inspectWav(path, metadata, error) || metadata.channels != 1
		|| metadata.bitsPerSample != 16 || metadata.formatTag != 1
		|| metadata.dataOffset != 44 || metadata.dataSize != 8 || !metadata.peaks.empty()) return 2;
	if (!sole::loadWavWaveform(path, waveform, error)) return 3;
	if (waveform.peaks.size() != 512 || waveform.sampleRate != 8000
		|| waveform.durationMs != 0 || waveform.peaks[256] < 0.99f) return 4;

	if (!writeTemp(pcmWav(8, {0, 128, 255, 128}), path)) return 5;
	if (!sole::loadWavWaveform(path, waveform, error) || waveform.peaks[0] < 0.99f) return 6;

	if (!writeTemp(pcmWav(24, {0, 0, 0, 255, 255, 127}), path)) return 7;
	if (!sole::loadWavWaveform(path, waveform, error) || waveform.peaks[256] < 0.99f) return 8;

	if (!writeTemp(pcmWav(32, {0, 0, 0, 0, 0, 0, 0, 64}), path)) return 9;
	if (!sole::loadWavWaveform(path, waveform, error) || waveform.peaks[256] < 0.49f) return 10;

	if (!writeTemp(floatWav(), path)) return 11;
	if (!sole::loadWavWaveform(path, waveform, error) || waveform.peaks[256] < 0.49f) return 12;

	if (!writeTemp({0x52, 0x49, 0x46, 0x46}, path)) return 13;
	if (sole::loadWavWaveform(path, waveform, error) || error.empty()) return 14;
	std::filesystem::remove(path);
	return 0;
}
