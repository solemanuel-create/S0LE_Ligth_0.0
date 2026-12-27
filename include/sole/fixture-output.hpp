#pragma once
#include "sole/fixture-plan.hpp"
#include "sole/artnet.hpp"
#include <algorithm>
#include <array>

namespace sole {
// Offsets are one-based within each fixture. Zero means unused.
struct ColorMap { int red = 0, green = 0, blue = 0, white = 0, dimmer = 0; };
struct ColorValue { unsigned char red = 0, green = 0, blue = 0, white = 0; };
inline bool validMap(ColorMap m, int footprint) {
    if (footprint <= 0 || !m.red || !m.green || !m.blue) return false;
    std::array<int, 5> offsets{m.red, m.green, m.blue, m.white, m.dimmer};
    for (std::size_t i = 0; i < offsets.size(); ++i) {
        if (offsets[i] < 0 || offsets[i] > footprint) return false;
        for (std::size_t j = 0; j < i; ++j)
            if (offsets[i] && offsets[i] == offsets[j]) return false;
    }
    return true;
}
inline void putColor(DmxFrame& frame, int address, ColorMap m, ColorValue color) {
    const int offsets[]{m.red, m.green, m.blue, m.white, m.dimmer};
    const unsigned char values[]{color.red, color.green, color.blue, color.white,
                                 static_cast<unsigned char>((color.red || color.green || color.blue || color.white) ? 255 : 0)};
    for (int i = 0; i < 5; ++i) {
        int index = address - 1 + offsets[i] - 1;
        if (offsets[i] > 0 && index >= 0 && index < int(frame.size())) frame[std::size_t(index)] = values[i];
    }
}
}
