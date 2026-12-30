#include "fixture-profile.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <cmath>
#include <utility>

namespace {
bool readInteger(const QJsonValue& value, int fallback, int minimum, int maximum, int& result) {
	if (value.isUndefined()) {
		result = fallback;
		return true;
	}
	if (!value.isDouble()) return false;
	const double number = value.toDouble();
	if (!std::isfinite(number) || std::floor(number) != number || number < minimum || number > maximum)
		return false;
	result = int(number);
	return true;
}
}

const QStringList& fixtureProfileRoles() {
	static const QStringList roles{"Não identificado", "Vermelho", "Verde", "Azul", "Branco",
								   "Dimmer", "Obturador", "Estrobo", "Programa", "Outro"};
	return roles;
}

bool parseFixtureProfile(const QByteArray& json, const QStringList& allowedRoles,
						 FixtureProfileData& profile, QString& error) {
	QJsonParseError parseError{};
	const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
		error = "O arquivo não contém um objeto JSON válido: " + parseError.errorString();
		return false;
	}

	const QJsonObject root = document.object();
	const QJsonValue version = root.value("version");
	if (root.value("format").toString() != "S0LE fixture profile"
		|| !version.isDouble() || version.toDouble() != 1.0) {
		error = "Formato ou versão incompatível; esperado S0LE fixture profile versão 1.";
		return false;
	}

	FixtureProfileData parsed;
	parsed.name = root.value("name").toString().trimmed();
	const QJsonValue channelsValue = root.value("channels");
	if (parsed.name.isEmpty() || !channelsValue.isArray()) {
		error = "O perfil precisa de um nome e de uma lista de canais.";
		return false;
	}

	const QJsonArray channels = channelsValue.toArray();
	if (channels.isEmpty() || channels.size() > 512) {
		error = "O perfil precisa conter entre 1 e 512 canais.";
		return false;
	}

	parsed.channels.reserve(std::size_t(channels.size()));
	for (int i = 0; i < channels.size(); ++i) {
		if (!channels[i].isObject()) {
			error = QString("O canal %1 não é um objeto de perfil.").arg(i + 1);
			return false;
		}
		const QJsonObject channel = channels[i].toObject();
		const QJsonValue roleValue = channel.value("role");
		const QString role = roleValue.toString();
		int idle = 0;
		int audioSource = 0;
		if (!roleValue.isString() || !allowedRoles.contains(role)
			|| !readInteger(channel.value("idle"), 0, 0, 255, idle)
			|| !readInteger(channel.value("audioSource"), 0, 0, 4, audioSource)) {
			error = QString("Dados inválidos no canal %1; confira função, valor aberto (0–255) e reação (0–4).")
				.arg(i + 1);
			return false;
		}
		parsed.channels.push_back({role, idle, audioSource});
	}

	profile = std::move(parsed);
	error.clear();
	return true;
}
