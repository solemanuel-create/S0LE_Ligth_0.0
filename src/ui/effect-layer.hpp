#pragma once
#include "sole/audio-bands.hpp"
#include <QJsonArray>
#include <QJsonObject>
#include <cstdint>
#include <vector>

// Indexed to stay compatible with the legacy "effect" integer in .s0le.json.
enum FxCombine : int { FxAdd = 0, FxSub = 1, FxMax = 2 };
constexpr int kMaxFxLayers = 5;
constexpr int kFxTypeCount = 14;

struct FxParams {
    float gainLow = 4.0f;     // Bandas: ganho da banda LOW
    float gainMid = 4.0f;     // Bandas: ganho da banda MID
    float gainHigh = 4.0f;    // Bandas: ganho da banda HIGH
    float gain = 4.0f;        // Pulso/Batida/Arco-íris/Perseguição/Degradê
    float sensitivity = 1.0f; // multiplicador geral de sensibilidade
    float decayMs = 0.0f;     // Pulso: reservado
    float speed = 1.0f;       // Arco-íris/Perseguição/Degradê
    float depth = 1.0f;       // profundidade (reservado)
    float saturation = 1.0f;  // Arco-íris
    int direction = 1;        // Arco-íris: sentido
    float bassGain = 11.8f;   // Grave agudo
    int mode = 0;             // Gradiente: 0 linear, 1 senoidal
    int colorA = 0;           // Gradiente/Strobe: cor A (0xRRGGBB)
    int colorB = 0;           // Gradiente: cor B (0xRRGGBB)
};

struct EffectLayer {
    int type = 0;
    FxParams p;
};

struct FxRgb {
    int r = 0, g = 0, b = 0;
};

FxRgb evalEffectLayer(int type, const FxParams& p, const sole::BandLevels& b,
                      std::int64_t nowMs, int index, int count,
                      int gradRank, int gradCount);
// Evaluates up to kMaxFxLayers layers and merges them with the combine mode.
// An empty layer list behaves as a single default "Bandas" layer.
FxRgb combineEffectLayers(const std::vector<EffectLayer>& layers, int combine,
                          const sole::BandLevels& b, std::int64_t nowMs,
                          int index, int count, int gradRank, int gradCount);

QJsonObject fxParamsToJson(const FxParams& p);
FxParams fxParamsFromJson(const QJsonObject& o);
QJsonArray fxLayersToJson(const std::vector<EffectLayer>& layers);
std::vector<EffectLayer> fxLayersFromJson(const QJsonArray& a);
