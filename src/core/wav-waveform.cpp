#include "sole/wav-waveform.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <vector>

namespace sole {
namespace {
constexpr std::size_t peakCount = 512;
constexpr std::size_t framesPerRead = 4096;

std::uint16_t u16(const std::uint8_t* bytes) {
	return std::uint16_t(bytes[0]) | (std::uint16_t(bytes[1]) << 8);
}
std::uint32_t u32(const std::uint8_t* bytes) {
	return std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8)
		| (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
}
bool readExact(std::istream& stream, char* destination, std::size_t size) {
	stream.read(destination, std::streamsize(size));
	return stream.good() || std::size_t(stream.gcount()) == size;
}
float sampleValue(const std::uint8_t* bytes, std::uint16_t format, std::uint16_t bits) {
	if (format == 3) {
		float value;
		std::uint32_t raw = u32(bytes);
		std::memcpy(&value, &raw, sizeof(value));
		return std::isfinite(value) ? std::clamp(std::abs(value), 0.0f, 1.0f) : 0.0f;
	}
	switch (bits) {
	case 8:
		return std::abs((float(bytes[0]) - 128.0f) / 128.0f);
	case 16: {
		const auto value = static_cast<std::int16_t>(u16(bytes));
		return float(std::abs(std::int32_t(value))) / 32768.0f;
	}
	case 24: {
		std::int32_t value = std::int32_t(bytes[0]) | (std::int32_t(bytes[1]) << 8)
			| (std::int32_t(bytes[2]) << 16);
		if ((value & 0x800000) != 0) value |= ~0xFFFFFF;
		return float(std::abs(std::int64_t(value))) / 8388608.0f;
	}
	case 32: {
		const auto value = static_cast<std::int32_t>(u32(bytes));
		return float(std::abs(double(value)) / 2147483648.0);
	}
	default:
		return 0.0f;
	}
}
}

static bool readWav(const std::filesystem::path& path, WavWaveform& waveform,
					std::string& error, bool buildPeaks) {
	waveform = {};
	error.clear();
	std::ifstream file(path, std::ios::binary);
	if (!file) { error = "Não foi possível abrir o arquivo WAV."; return false; }
	file.seekg(0, std::ios::end);
	const auto fileSize = file.tellg();
	if (fileSize < std::streamoff(12)) { error = "Arquivo WAV incompleto."; return false; }
	file.seekg(0, std::ios::beg);

	std::array<std::uint8_t, 12> header{};
	if (!readExact(file, reinterpret_cast<char*>(header.data()), header.size())
		|| std::string(reinterpret_cast<char*>(header.data()), 4) != "RIFF"
		|| std::string(reinterpret_cast<char*>(header.data() + 8), 4) != "WAVE") {
		error = "O arquivo não é WAV RIFF válido."; return false;
	}
	const std::uint64_t riffEnd = std::uint64_t(u32(header.data() + 4)) + 8;
	if (riffEnd > std::uint64_t(fileSize) || riffEnd < header.size()) {
		error = "O tamanho RIFF excede o arquivo."; return false;
	}

	std::uint16_t format = 0, channels = 0, bits = 0, blockAlign = 0;
	std::uint32_t sampleRate = 0;
	std::uint64_t dataOffset = 0, dataSize = 0;
	bool hasFormat = false, hasData = false;
	while (std::uint64_t(file.tellg()) + 8 <= riffEnd) {
		std::array<std::uint8_t, 8> chunk{};
		if (!readExact(file, reinterpret_cast<char*>(chunk.data()), chunk.size())) break;
		const std::uint32_t chunkSize = u32(chunk.data() + 4);
		const auto payload = file.tellg();
		const std::uint64_t chunkEnd = std::uint64_t(payload) + chunkSize;
		if (chunkEnd > riffEnd) { error = "Um bloco WAV ultrapassa o limite RIFF."; return false; }
		const std::string tag(reinterpret_cast<char*>(chunk.data()), 4);

		if (tag == "fmt ") {
			if (chunkSize < 16 || chunkSize > 65536) {
				error = "Bloco fmt WAV inválido."; return false;
			}
			std::vector<std::uint8_t> fmt(chunkSize);
			if (!readExact(file, reinterpret_cast<char*>(fmt.data()), fmt.size())) {
				error = "Bloco fmt WAV truncado."; return false;
			}
			format = u16(fmt.data()); channels = u16(fmt.data() + 2);
			sampleRate = u32(fmt.data() + 4); blockAlign = u16(fmt.data() + 12);
			bits = u16(fmt.data() + 14);
			if (format == 0xFFFE) {
				if (fmt.size() < 40 || u16(fmt.data() + 16) < 22) {
					error = "Extensão WAV não suportada."; return false;
				}
				const std::array<std::uint8_t, 12> guidTail{
					0, 0, 0x10, 0, 0x80, 0, 0, 0xAA, 0, 0x38, 0x9B, 0x71};
				if (!std::equal(guidTail.begin(), guidTail.end(), fmt.begin() + 28)) {
					error = "Subformato WAV extensível não reconhecido."; return false;
				}
				const auto subformat = u32(fmt.data() + 24);
				if (subformat != 1 && subformat != 3) {
					error = "Subformato WAV extensível não suportado."; return false;
				}
				format = std::uint16_t(subformat);
				if (u16(fmt.data() + 18) != bits) {
					error = "WAV com profundidade válida diferente do contêiner não suportado.";
					return false;
				}
			}
			hasFormat = true;
		} else if (tag == "data" && !hasData) {
			dataOffset = std::uint64_t(payload);
			dataSize = chunkSize;
			hasData = true;
		}
		const std::uint64_t next = chunkEnd + (chunkSize & 1u);
		if (next > riffEnd) { error = "Padding de bloco WAV inválido."; return false; }
		file.seekg(std::streamoff(next), std::ios::beg);
		if (!file) { error = "Falha ao percorrer os blocos WAV."; return false; }
	}

	const bool pcm = format == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
	const bool floating = format == 3 && bits == 32;
	const std::uint32_t bytesPerSample = bits / 8;
	if (!hasFormat || !hasData || (!pcm && !floating) || channels == 0 || channels > 8
		|| sampleRate == 0 || sampleRate > 768000
		|| blockAlign != channels * bytesPerSample || blockAlign == 0
		|| dataSize == 0 || dataSize % blockAlign != 0) {
		error = "Formato WAV não suportado ou dados de áudio inválidos."; return false;
	}

	const std::uint64_t frameCount = dataSize / blockAlign;
	waveform.sampleRate = sampleRate;
	waveform.durationMs = (frameCount * 1000) / sampleRate;
	waveform.formatTag = format;
	waveform.channels = channels;
	waveform.bitsPerSample = bits;
	waveform.blockAlign = blockAlign;
	waveform.dataOffset = dataOffset;
	waveform.dataSize = dataSize;
	if (!buildPeaks) return true;
	waveform.peaks.assign(peakCount, 0.0f);
	file.clear();
	file.seekg(std::streamoff(dataOffset), std::ios::beg);
	std::vector<std::uint8_t> buffer(framesPerRead * blockAlign);
	std::uint64_t frame = 0;
	while (frame < frameCount) {
		const std::size_t frames = std::size_t(std::min<std::uint64_t>(framesPerRead, frameCount - frame));
		const std::size_t bytes = frames * blockAlign;
		if (!readExact(file, reinterpret_cast<char*>(buffer.data()), bytes)) {
			waveform = {}; error = "Dados de áudio WAV truncados."; return false;
		}
		for (std::size_t i = 0; i < frames; ++i, ++frame) {
			float peak = 0;
			const auto* samples = buffer.data() + i * blockAlign;
			for (std::uint16_t channel = 0; channel < channels; ++channel)
				peak = std::max(peak, sampleValue(samples + channel * bytesPerSample, format, bits));
			const std::size_t bin = std::min<std::size_t>(peakCount - 1,
				std::size_t((frame * peakCount) / frameCount));
			waveform.peaks[bin] = std::max(waveform.peaks[bin], peak);
		}
	}
	return true;
}

bool inspectWav(const std::filesystem::path& path, WavWaveform& metadata,
				std::string& error) {
	return readWav(path, metadata, error, false);
}
bool loadWavWaveform(const std::filesystem::path& path, WavWaveform& waveform,
					 std::string& error) {
	return readWav(path, waveform, error, true);
}
}
