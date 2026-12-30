#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <vector>

struct FixtureProfileChannel {
	QString role;
	int idle = 0;
	int audioSource = 0;
};

struct FixtureProfileData {
	QString name;
	std::vector<FixtureProfileChannel> channels;
};

const QStringList& fixtureProfileRoles();
bool parseFixtureProfile(const QByteArray& json, const QStringList& allowedRoles,
						 FixtureProfileData& profile, QString& error);
