#include "sole/fixture-output.hpp"

int main() {
    sole::ColorMap map{2, 3, 4, 5, 1};
    if (!sole::validMap(map, 9) || sole::validMap({2, 2, 4, 0, 1}, 9)
        || sole::validMap(map, 4) || sole::validMap(map, 0)) return 1;
    sole::DmxFrame frame{};
    sole::putColor(frame, 17, map, {100, 20, 200, 50});
    if (frame[16] != 255 || frame[17] != 100 || frame[18] != 20
        || frame[19] != 200 || frame[20] != 50 || frame[15] || frame[21]) return 2;
    sole::putColor(frame, 17, map, {});
    for (auto value : frame) if (value) return 3;
}
