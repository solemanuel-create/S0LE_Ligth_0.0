#include "sole/artnet.hpp"
#include <algorithm>
#include <stdexcept>

namespace sole {
ArtDmxPacket makeArtDmx(std::uint16_t universe, std::uint8_t sequence, const DmxFrame& frame) {
    if (universe > 0x7fff) throw std::out_of_range("Art-Net port address");
    ArtDmxPacket packet{};
    constexpr std::array<std::uint8_t, 8> id{'A','r','t','-','N','e','t',0};
    std::copy(id.begin(), id.end(), packet.begin());
    packet[8] = 0x00; packet[9] = 0x50;
    packet[10] = 0; packet[11] = 14;
    packet[12] = sequence;
    packet[14] = static_cast<std::uint8_t>(universe & 0xff);
    packet[15] = static_cast<std::uint8_t>((universe >> 8) & 0x7f);
    packet[16] = 2; packet[17] = 0;
    std::copy(frame.begin(), frame.end(), packet.begin() + 18);
    return packet;
}
}
