#include "effect-layer.hpp"
#include <QColor>
#include <algorithm>
#include <cmath>

namespace {
int clamp8(float value) {
    if (!std::isfinite(value)) return 0;
    return int(std::clamp(value, 0.0f, 255.0f));
}
int hueFromPhase(double phase) {
    if (!std::isfinite(phase)) return 0;
    phase = std::fmod(phase, 360.0);
    if (phase < 0.0) phase += 360.0;
    return int(phase);
}
int chaseStep(std::int64_t nowMs, float speed, int count) {
    if (count <= 0) return 0;
    double phase = std::fmod(double(nowMs) * double(speed) / 110.0, double(count));
    if (!std::isfinite(phase)) return 0;
    if (phase < 0.0) phase += count;
    return int(phase);
}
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
        int hue = hueFromPhase(double(nowMs) / 30.0 * p.speed + index * 50.0);
        if (p.direction < 0) hue = (360 - hue) % 360;
        const float saturation = std::isfinite(p.saturation)
            ? std::clamp(p.saturation, 0.0f, 1.0f) : 0.0f;
        QColor hsv = QColor::fromHsv(hue, int(255 * saturation), v);
        c.r = hsv.red(); c.g = hsv.green(); c.b = hsv.blue(); break;
    }
    case 4: { // Perseguição
        const int step = chaseStep(nowMs, p.speed, count);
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
    case 7: { // Respiração
        float avg = (b.low + b.mid + b.high) / 3.0f;
        float phase = std::fmod(nowMs * 0.001f * p.speed * 1.5708f, 6.2831853f);
        float m = 0.5f + 0.5f * std::sin(phase);
        int v = clamp8(avg * p.gain * 255 * (p.depth * m + (1 - p.depth) * 0.5f)
                       * p.sensitivity);
        c.r = v; c.g = int(v * 0.9f); c.b = int(v * 0.8f); break;
    }
    case 8: { // Gradiente temporal entre duas cores
        float t = std::fmod(nowMs * 0.0001 * p.speed + index * 0.13, 1.0);
        if (t < 0) t += 1;
        if (p.mode == 1) t = 0.5f - 0.5f * std::cos(3.14159265f * t);
        if (p.mode == 2) t = t < 0.5f ? t * 2.0f : 2.0f - t * 2.0f;
        int a = p.colorA ? p.colorA : 0xE02020;
        int d = p.colorB ? p.colorB : 0x40B0FF;
        auto mix = [&](int sh) {
            float ca = float((a >> sh) & 255), cb = float((d >> sh) & 255);
            return int(ca + (cb - ca) * t);
        };
        float lvl = std::clamp((b.low + b.mid + b.high) * p.gain * 0.4f
                               * p.sensitivity, 0.0f, 1.0f);
        c.r = int(mix(16) * lvl); c.g = int(mix(8) * lvl); c.b = int(mix(0) * lvl);
        break;
    }
    case 9: { // Strobe rítmico (decai junto com a banda LOW já suavizada)
        float x = std::clamp(b.low * p.sensitivity - 0.45f, 0.0f, 1.0f);
        int v = clamp8(std::pow(x, 0.6f) * 255 * std::min(1.0f, p.gain / 4.0f));
        if (p.colorA) {
            c.r = int(((p.colorA >> 16) & 255) * v / 255.f);
            c.g = int(((p.colorA >> 8) & 255) * v / 255.f);
            c.b = int((p.colorA & 255) * v / 255.f);
        } else { c.r = v; c.g = v; c.b = v; }
        break;
    }
    case 10: { // Aurora
        int hue = hueFromPhase(double(nowMs) * 0.02 * p.speed + index * 37.0);
        int v = clamp8((b.low * 0.5f + b.mid * 0.7f + b.high * 0.9f) * p.gain * 140
                       * p.sensitivity);
        QColor hsv = QColor::fromHsv(hue, 110, v);
        c.r = hsv.red(); c.g = hsv.green(); c.b = hsv.blue(); break;
    }
    case 11: { // Fogo
        float n = 0.5f + 0.5f * std::sin(nowMs * 0.004 * p.speed + index * 1.7)
                          * std::sin(nowMs * 0.0023 * p.speed + index * 0.6);
        float lvl = std::clamp((b.low + b.mid * 0.6f + b.high * 0.4f) * p.gain * 0.5f
                               * p.sensitivity, 0.0f, 1.0f);
        c.r = clamp8(255 * lvl * (0.6f + 0.4f * n));
        c.g = clamp8(140 * lvl * (0.3f + 0.7f * n));
        c.b = clamp8(30 * lvl * (1 - n) * 0.4f); break;
    }
    case 12: { // Plasma
        float w = std::sin(nowMs * 0.003 * p.speed + index * 0.9)
                + std::sin(nowMs * 0.0017 * p.speed * 1.3 + index * 2.1);
        int hue = hueFromPhase((w * 0.25 + 0.5) * 360 + index * 30);
        int v = clamp8((b.low + b.mid + b.high) * p.gain * 90 * p.sensitivity
                       + 20 * (0.5f + 0.5f * w));
        QColor hsv = QColor::fromHsv(hue, 200, v);
        c.r = hsv.red(); c.g = hsv.green(); c.b = hsv.blue(); break;
    }
    case 13: { // Equalizador: LOW->Vermelho, MID->Verde, HIGH->Azul
        c.r = clamp8(b.low * p.gainLow * 255);
        c.g = clamp8(b.mid * p.gainMid * 255);
        c.b = clamp8(b.high * p.gainHigh * 255); break;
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

namespace {
QJsonObject paramsToJson(const FxParams& p) {
    return {{"gainLow",p.gainLow},{"gainMid",p.gainMid},{"gainHigh",p.gainHigh},
            {"gain",p.gain},{"sensitivity",p.sensitivity},{"decayMs",p.decayMs},
            {"speed",p.speed},{"depth",p.depth},{"saturation",p.saturation},
            {"direction",p.direction},{"bassGain",p.bassGain},{"mode",p.mode},
            {"colorA",p.colorA},{"colorB",p.colorB}};
}
float paramNum(const QJsonObject& o, const char* key, float fallback, float lo, float hi) {
    return std::clamp(float(o.value(QLatin1String(key)).toDouble(fallback)), lo, hi);
}
FxParams paramsFromJsonImpl(const QJsonObject& o) {
    FxParams p;
    if (o.isEmpty()) return p;
    p.gainLow = paramNum(o,"gainLow",p.gainLow,0,20); p.gainMid = paramNum(o,"gainMid",p.gainMid,0,20);
    p.gainHigh = paramNum(o,"gainHigh",p.gainHigh,0,20); p.gain = paramNum(o,"gain",p.gain,0,20);
    p.sensitivity = paramNum(o,"sensitivity",p.sensitivity,0,10);
    p.decayMs = paramNum(o,"decayMs",p.decayMs,0,5000);
    p.speed = paramNum(o,"speed",p.speed,0,8); p.depth = paramNum(o,"depth",p.depth,0,2);
    p.saturation = paramNum(o,"saturation",p.saturation,0,1);
    p.direction = o.value("direction").toInt(p.direction) < 0 ? -1 : 1;
    p.bassGain = paramNum(o,"bassGain",p.bassGain,0,40);
    p.mode = o.value("mode").toInt(p.mode);
    p.colorA = o.value("colorA").toInt(p.colorA); p.colorB = o.value("colorB").toInt(p.colorB);
    return p;
}
}

QJsonObject fxParamsToJson(const FxParams& p) { return paramsToJson(p); }
FxParams fxParamsFromJson(const QJsonObject& o) { return paramsFromJsonImpl(o); }
QJsonArray fxLayersToJson(const std::vector<EffectLayer>& layers) {
    QJsonArray a;
    for (const auto& l : layers)
        a.append(QJsonObject{{"type",l.type},{"params",paramsToJson(l.p)}});
    return a;
}
std::vector<EffectLayer> fxLayersFromJson(const QJsonArray& a) {
    std::vector<EffectLayer> out;
    for (const auto& v : a) {
        if (out.size() >= size_t(kMaxFxLayers)) break;
        auto o = v.toObject();
        EffectLayer l;
        l.type = std::clamp(o["type"].toInt(0), 0, kFxTypeCount - 1);
        l.p = paramsFromJsonImpl(o["params"].toObject());
        out.push_back(l);
    }
    return out;
}
