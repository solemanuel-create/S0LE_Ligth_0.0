#pragma once

namespace sole {
class LightingState {
public:
    void setIntensity(int percent) noexcept;
    void arm() noexcept;
    void stop() noexcept;
    [[nodiscard]] int intensity() const noexcept;
    [[nodiscard]] bool armed() const noexcept;
    [[nodiscard]] int outputPercent() const noexcept;
private:
    int intensity_ = 80;
    bool armed_ = false;
};
}
