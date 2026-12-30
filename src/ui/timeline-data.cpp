#include "timeline-data.hpp"

#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>
#include <cmath>
#include <utility>

namespace {

bool readInteger(const QJsonObject& object, const QString& key, qint64 defaultValue,
				 qint64 minimum, qint64 maximum, qint64& result, QString& error) {
	if (!object.contains(key)) {
		result = defaultValue;
		return true;
	}

	const QJsonValue value = object.value(key);
	if (!value.isDouble()) {
		error = QStringLiteral("O campo '%1' precisa ser um número inteiro.").arg(key);
		return false;
	}

	const double number = value.toDouble();
	if (!std::isfinite(number) || std::floor(number) != number
		|| number < static_cast<double>(minimum) || number > static_cast<double>(maximum)) {
		error = QStringLiteral("O campo '%1' está fora do intervalo permitido.").arg(key);
		return false;
	}

	result = static_cast<qint64>(number);
	return true;
}

bool fail(QString& error, const QString& message) {
	error = message;
	return false;
}

}

bool parseTimelineData(const QJsonValue& value, const QSet<QString>& sceneNames,
					   TimelineData& result, QString& error) {
	error.clear();
	TimelineData parsed;
	if (value.isUndefined()) {
		result = std::move(parsed);
		return true;
	}
	if (!value.isObject())
		return fail(error, QStringLiteral("A seção Timeline do projeto precisa ser um objeto."));

	const QJsonObject object = value.toObject();
	if (object.contains("audioFile")) {
		if (!object.value("audioFile").isString())
			return fail(error, QStringLiteral("O arquivo de áudio da Timeline está inválido."));
		parsed.audioFile = object.value("audioFile").toString();
	}

	qint64 bpm = parsed.bpm;
	if (!readInteger(object, QStringLiteral("bpm"), parsed.bpm, 1, 300, bpm, error))
		return false;
	parsed.bpm = static_cast<int>(bpm);

	if (object.contains("snapToBeat")) {
		if (!object.value("snapToBeat").isBool())
			return fail(error, QStringLiteral("A opção Snap da Timeline está inválida."));
		parsed.snapToBeat = object.value("snapToBeat").toBool();
	}

	if (object.contains("cues") && !object.value("cues").isArray())
		return fail(error, QStringLiteral("A lista de cues da Timeline está inválida."));

	const QJsonArray cues = object.value("cues").toArray();
	parsed.cues.reserve(static_cast<std::size_t>(cues.size()));
	for (const QJsonValue& valueCue : cues) {
		if (!valueCue.isObject())
			return fail(error, QStringLiteral("Um cue da Timeline não é um objeto válido."));

		const QJsonObject cue = valueCue.toObject();
		TimelineCueData parsedCue;
		if (cue.contains("name")) {
			if (!cue.value("name").isString())
				return fail(error, QStringLiteral("O nome de um cue da Timeline está inválido."));
			parsedCue.name = cue.value("name").toString();
		}
		if (parsedCue.name.isEmpty())
			parsedCue.name = QStringLiteral("Cue");

		if (!cue.value("sceneName").isString())
			return fail(error, QStringLiteral("Um cue da Timeline não referencia uma cena válida."));
		parsedCue.sceneName = cue.value("sceneName").toString();
		if (parsedCue.sceneName.isEmpty() || !sceneNames.contains(parsedCue.sceneName))
			return fail(error, QStringLiteral("O cue '%1' referencia uma cena inexistente.").arg(parsedCue.name));

		qint64 timestamp = parsedCue.timestampMs;
		if (!readInteger(cue, QStringLiteral("timestampMs"), parsedCue.timestampMs,
						 0, 3600000, timestamp, error))
			return false;
		parsedCue.timestampMs = timestamp;

		qint64 duration = parsedCue.durationMs;
		if (!readInteger(cue, QStringLiteral("durationMs"), parsedCue.durationMs,
						 0, 3600000, duration, error))
			return false;
		parsedCue.durationMs = static_cast<int>(duration);
		parsed.cues.push_back(std::move(parsedCue));
	}

	std::stable_sort(parsed.cues.begin(), parsed.cues.end(), [](const auto& left, const auto& right) {
		return left.timestampMs < right.timestampMs;
	});
	result = std::move(parsed);
	return true;
}
