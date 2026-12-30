#include "timeline-data.hpp"

#include <QJsonArray>
#include <QJsonObject>
#include <QSet>

namespace {

QJsonObject cue(const QString& name, const QString& scene, double timestamp, double duration = 1000) {
	return {{QStringLiteral("name"), name},
			{QStringLiteral("sceneName"), scene},
			{QStringLiteral("timestampMs"), timestamp},
			{QStringLiteral("durationMs"), duration}};
}

bool rejects(const QJsonValue& value, const QSet<QString>& scenes) {
	TimelineData result;
	result.audioFile = QStringLiteral("unchanged.wav");
	QString error;
	return !parseTimelineData(value, scenes, result, error)
		&& !error.isEmpty()
		&& result.audioFile == QStringLiteral("unchanged.wav");
}

}

int main() {
	const QSet<QString> scenes{QStringLiteral("Intro"), QStringLiteral("Final")};
	TimelineData parsed;
	QString error;

	if (!parseTimelineData(QJsonValue(QJsonValue::Undefined), scenes, parsed, error)
		|| parsed.bpm != 120 || parsed.snapToBeat || !parsed.cues.empty())
		return 1;

	const QJsonObject timeline{
		{QStringLiteral("audioFile"), QStringLiteral("show.wav")},
		{QStringLiteral("bpm"), 128},
		{QStringLiteral("snapToBeat"), true},
		{QStringLiteral("cues"), QJsonArray{
			cue(QStringLiteral("Late"), QStringLiteral("Final"), 2000),
			cue(QStringLiteral("First"), QStringLiteral("Intro"), 0),
			cue(QStringLiteral("First tie"), QStringLiteral("Final"), 0, 0)}}};
	if (!parseTimelineData(timeline, scenes, parsed, error)
		|| parsed.audioFile != QStringLiteral("show.wav") || parsed.bpm != 128
		|| !parsed.snapToBeat || parsed.cues.size() != 3
		|| parsed.cues[0].name != QStringLiteral("First")
		|| parsed.cues[1].name != QStringLiteral("First tie")
		|| parsed.cues[2].name != QStringLiteral("Late")
		|| parsed.cues[1].durationMs != 0)
		return 2;

	if (!rejects(QJsonObject{{QStringLiteral("cues"), QStringLiteral("invalid")}}, scenes)
		|| !rejects(QJsonObject{{QStringLiteral("cues"), QJsonArray{QJsonValue(5)}}}, scenes)
		|| !rejects(QJsonObject{{QStringLiteral("cues"), QJsonArray{
				cue(QStringLiteral("Missing"), QStringLiteral("Deleted"), 0)}}}, scenes)
		|| !rejects(QJsonObject{{QStringLiteral("cues"), QJsonArray{
				cue(QStringLiteral("Negative"), QStringLiteral("Intro"), -1)}}}, scenes)
		|| !rejects(QJsonObject{{QStringLiteral("cues"), QJsonArray{
				cue(QStringLiteral("Too late"), QStringLiteral("Intro"), 3600001)}}}, scenes)
		|| !rejects(QJsonObject{{QStringLiteral("cues"), QJsonArray{
				cue(QStringLiteral("Fractional"), QStringLiteral("Intro"), 1.5)}}}, scenes)
		|| !rejects(QJsonObject{{QStringLiteral("bpm"), 0}}, scenes))
		return 3;

	return 0;
}
