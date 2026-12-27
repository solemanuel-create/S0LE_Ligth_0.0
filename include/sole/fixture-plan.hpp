#pragma once
#include <array>
#include <string_view>

namespace sole {
struct FixturePlan {
    int address;
    int footprint;
    std::string_view color;
};
inline constexpr std::array<FixturePlan, 5> parPlan{{
    {1, 9, "RGBW"}, {17, 9, "RGBW"}, {33, 7, "RGB"},
    {49, 7, "RGBW"}, {65, 7, "RGB"}
}};
}
