#include "sole/lighting.hpp"
#include <algorithm>

namespace sole {
void LightingState::setIntensity(int percent) noexcept { intensity_ = std::clamp(percent, 0, 100); }
void LightingState::arm() noexcept { armed_ = true; }
void LightingState::stop() noexcept { armed_ = false; }
int LightingState::intensity() const noexcept { return intensity_; }
bool LightingState::armed() const noexcept { return armed_; }
int LightingState::outputPercent() const noexcept { return armed_ ? intensity_ : 0; }
}
