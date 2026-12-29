#include "effect-layer.hpp"
#include <QCoreApplication>
#include <iostream>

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

	std::cout << "Effects stress OK: 15000 ticks, 14 types, 3 combine modes\n";
	return 0;
}
