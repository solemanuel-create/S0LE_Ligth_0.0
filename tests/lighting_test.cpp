#include "sole/lighting.hpp"
#include <iostream>

int main() {
    sole::LightingState state;
    if (state.armed() || state.outputPercent() != 0) return 1;
    state.setIntensity(120);
    if (state.intensity() != 100 || state.outputPercent() != 0) return 2;
    state.arm();
    if (state.outputPercent() != 100) return 3;
    state.stop();
    if (state.outputPercent() != 0) return 4;
    state.setIntensity(-1);
    if (state.intensity() != 0) return 5;
    std::cout << "Lighting state OK\n";
}
