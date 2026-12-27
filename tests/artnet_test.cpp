#include "sole/artnet.hpp"
#include <stdexcept>

int main() {
    sole::DmxFrame frame{};
    frame[511] = 255;
    auto p = sole::makeArtDmx(1, 7, frame);
    if (p[0] != 'A' || p[7] != 0 || p[8] != 0 || p[9] != 0x50) return 1;
    if (p[11] != 14 || p[12] != 7 || p[14] != 1 || p[15] != 0) return 2;
    if (p[16] != 2 || p[17] != 0 || p[529] != 255) return 3;
    auto q = sole::makeArtDmx(0x1234, 0, frame);
    if (q[14] != 0x34 || q[15] != 0x12) return 4;
    try { sole::makeArtDmx(0x8000, 0, frame); return 5; }
    catch (const std::out_of_range&) {}
}
