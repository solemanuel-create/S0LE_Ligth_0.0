#include "effect-layer.hpp"
#include <QCoreApplication>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>

int main(int argc, char** argv) {
	QCoreApplication app(argc, argv);

	std::vector<EffectLayer> layers;
	for (int type = 0; type < kFxTypeCount; ++type)
		layers.push_back({type, FxParams{}});

	if (layers.size() > size_t(kMaxFxLayers))
		layers.resize(kMaxFxLayers);

	sole::BandLevels bands{1.0f, 1.0f, 1.0f};
	for (int tick = 0; tick < 15000; ++tick) {
		for (int combine = FxAdd; combine <= FxMax; ++combine) {
			FxRgb rgb = combineEffectLayers(layers, combine, bands,
											tick * 40, tick % 20, 20, tick % 5, 5);
			if (rgb.r < 0 || rgb.r > 255 || rgb.g < 0 || rgb.g > 255
				|| rgb.b < 0 || rgb.b > 255)
				return 1;
		}

		for (int type = 0; type < kFxTypeCount; ++type) {
			FxRgb rgb = evalEffectLayer(type, FxParams{}, bands,
										tick * 40, tick % 20, 20, tick % 5, 5);
			if (rgb.r < 0 || rgb.r > 255 || rgb.g < 0 || rgb.g > 255
				|| rgb.b < 0 || rgb.b > 255)
				return 2;
		}
	}

	if (fxLayersFromJson(fxLayersToJson(layers)).size() != size_t(kMaxFxLayers))
		return 3;

	const std::int64_t epochMs = 1'800'000'000'000LL;
	FxParams periodic;
	const sole::BandLevels phaseBands{0.0f, 1.0f, 0.5f};
	const FxRgb rainbowAtEpoch = evalEffectLayer(3, periodic, phaseBands, epochMs, 2, 5, 0, 0);
	const FxRgb rainbowAtReducedTime = evalEffectLayer(3, periodic, phaseBands,
			epochMs % 10800, 2, 5, 0, 0);
	if (rainbowAtEpoch.r != rainbowAtReducedTime.r || rainbowAtEpoch.g != rainbowAtReducedTime.g
		|| rainbowAtEpoch.b != rainbowAtReducedTime.b)
		return 4;
	for (int index = 0; index < 5; ++index) {
		const FxRgb chaseAtEpoch = evalEffectLayer(4, periodic, phaseBands, epochMs, index, 5, 0, 0);
		const FxRgb chaseAtReducedTime = evalEffectLayer(4, periodic, phaseBands,
				epochMs % 550, index, 5, 0, 0);
		if (chaseAtEpoch.r != chaseAtReducedTime.r || chaseAtEpoch.g != chaseAtReducedTime.g
			|| chaseAtEpoch.b != chaseAtReducedTime.b)
			return 5;
	}

	FxParams extreme;
	extreme.speed = std::numeric_limits<float>::max();
	extreme.gain = std::numeric_limits<float>::infinity();
	extreme.saturation = std::numeric_limits<float>::quiet_NaN();
	const std::array<std::int64_t, 3> timestamps{
		1'800'000'000'000LL, std::numeric_limits<std::int64_t>::max(),
		std::numeric_limits<std::int64_t>::min()};
	for (const auto timestamp : timestamps) {
		for (int type = 0; type < kFxTypeCount; ++type) {
			const FxRgb rgb = evalEffectLayer(type, extreme, bands, timestamp, 3, 5, 1, 5);
			if (rgb.r < 0 || rgb.r > 255 || rgb.g < 0 || rgb.g > 255
				|| rgb.b < 0 || rgb.b > 255)
				return 6;
		}
	}

	std::cout << "Effects stress OK: 15000 ticks, 14 types, 3 combine modes, phase equivalence and extreme inputs\n";
	return 0;
}
