#pragma once
#include <array>
#include <cstdint>

namespace sole {
using DmxFrame = std::array<std::uint8_t, 512>;
using ArtDmxPacket = std::array<std::uint8_t, 530>;
ArtDmxPacket makeArtDmx(std::uint16_t universe, std::uint8_t sequence, const DmxFrame& frame);
}
