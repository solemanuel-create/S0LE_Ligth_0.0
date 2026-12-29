#include "effect-layer.hpp"
#include <QColor>
#include <algorithm>
#include <cmath>

namespace {
int clamp8(float v) { return std::clamp(int(v), 0, 255); }
}

FxRgb evalEffectLayer(int type, const FxParams& p, const sole::BandLevels& b,
                      std::int64_t nowMs, int index, int count,
                      int gradRank, int gradCount) {
    FxRgb c;
    switch (type) {
    case 0: { // Bandas
        c.r = clamp8(b.low * p.gainLow * 255 + b.high * p.gainHigh * 110);
        c.b = clamp8(b.mid * p.gainMid * 160 + b.high * p.gainHigh * 255);
        break;
    }
    case 1: { // Pulso
        int v = clamp8((b.low + b.mid + b.high) * p.gain * 85 * p.sensitivity);
        c.r = v; c.g = v * 2 / 3; c.b = v; break;
    }
    case 2: { // Batida
        int v = clamp8(b.low * p.gain * 255 * p.sensitivity);
        c.r = v; c.b = v / 4; break;
    }
    case 3: { // Arco-íris
        int v = clamp8((0.30f + (b.mid + b.high) * p.gain * 0.70f) * 255);
        int hue = int(nowMs / 30.0 * p.speed + index * 50.0) % 360;
        if (hue < 0) hue += 360;
        if (p.direction < 0) hue = (360 - hue) % 360;
        float s = std::clamp(p.saturation, 0.0f, 1.0f);
        QColor hsv = QColor::fromHsv(hue, int(255 * s), v);
        c.r = hsv.red(); c.g = hsv.green(); c.b = hsv.blue(); break;
    }
    case 4: { // Perseguição
        int step = count ? int(nowMs * p.speed / 110) % count : 0;
        int v = index == step ? clamp8((b.low + b.mid) * p.gain * 255) : 0;
        c.r = v; c.b = std::min(255, v * 2 / 3); break;
    }
    case 5: { // Degradê espacial
        float t = gradCount > 1 ? float(gradRank) / float(gradCount - 1) : 0.5f;
        float m = std::clamp((b.low * 0.7f + b.mid + b.high * 1.2f) * p.gain * 0.35f
                             * p.sensitivity, 0.0f, 1.0f);
        c.r = int((255.f + (70.f - 255.f) * t) * m);
        c.g = int((20.f + (185.f - 20.f) * t) * m);
        c.b = int((25.f + (255.f - 25.f) * t) * m);
        break;
    }
    case 6: { // Grave agudo
        int v = clamp8(b.low * p.bassGain * 255 * p.sensitivity);
        c.r = v; c.g = v * 2 / 5; c.b = v / 10; break;
    }
    default: break;
    }
    return c;
}

FxRgb combineEffectLayers(const std::vector<EffectLayer>& layers, int combine,
                          const sole::BandLevels& b, std::int64_t nowMs,
                          int index, int count, int gradRank, int gradCount) {
    if (layers.empty()) {
        FxParams d;
        return evalEffectLayer(0, d, b, nowMs, index, count, gradRank, gradCount);
    }
    FxRgb out;
    if (combine == FxSub) {
        // O efeito mais recente sobrescreve os anteriores.
        return evalEffectLayer(layers.back().type, layers.back().p, b, nowMs,
                               index, count, gradRank, gradCount);
    }
    for (const auto& layer : layers) {
        FxRgb c = evalEffectLayer(layer.type, layer.p, b, nowMs, index, count,
                                  gradRank, gradCount);
        if (combine == FxMax) {
            out.r = std::max(out.r, c.r); out.g = std::max(out.g, c.g);
            out.b = std::max(out.b, c.b);
        } else {
            out.r += c.r; out.g += c.g; out.b += c.b;
        }
    }
    if (combine != FxMax)
        for (int* v : {&out.r, &out.g, &out.b}) *v = std::min(255, *v);
    return out;
}
