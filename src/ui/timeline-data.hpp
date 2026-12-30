#pragma once

#include <QJsonValue>
#include <QSet>
#include <QString>
#include <vector>

struct TimelineCueData {
	QString name;
	QString sceneName;
	qint64 timestampMs = 0;
	int durationMs = 1000;
};

struct TimelineData {
	QString audioFile;
	int bpm = 120;
	bool snapToBeat = false;
	std::vector<TimelineCueData> cues;
};

bool parseTimelineData(const QJsonValue& value, const QSet<QString>& sceneNames,
					   TimelineData& result, QString& error);
