#include "fixture-profile.hpp"

#include <QByteArray>
#include <QStringList>
#include <iostream>

namespace {
const QStringList roles{"Não identificado", "Vermelho", "Verde", "Azul", "Branco",
						"Dimmer", "Obturador", "Estrobo", "Programa", "Outro"};
int failures = 0;

void expect(bool condition, const char* message) {
	if (!condition) {
		std::cerr << "FAIL: " << message << '\n';
		++failures;
	}
}

bool parse(const QByteArray& json, FixtureProfileData& result, QString& error) {
	return parseFixtureProfile(json, roles, result, error);
}

void reject(const QByteArray& json, const char* description) {
	FixtureProfileData result;
	QString error;
	expect(!parse(json, result, error), description);
	expect(!error.isEmpty(), "invalid profile supplies a diagnostic");
}

QByteArray profileWithChannels(int count) {
	QByteArray json = R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":[)";
	for (int i = 0; i < count; ++i) {
		if (i != 0) json += ',';
		json += R"({"role":"Dimmer"})";
	}
	json += "]}";
	return json;
}
}

int main() {
	FixtureProfileData result;
	QString error;
	expect(parse(R"({"format":"S0LE fixture profile","version":1,"name":" PAR ","channels":[{"role":"Vermelho","idle":32,"audioSource":2}]})",
				 result, error), "accepts exported version-1 profile");
	expect(result.name == "PAR" && result.channels.size() == 1, "trims name and imports channel");
	expect(result.channels[0].role == "Vermelho" && result.channels[0].idle == 32
		   && result.channels[0].audioSource == 2, "preserves valid channel values");
	expect(parse(R"({"format":"S0LE fixture profile","version":1,"name":"Bounds","channels":[{"role":"Dimmer","idle":0,"audioSource":0},{"role":"Dimmer","idle":255,"audioSource":4}]})",
				 result, error), "accepts inclusive minimum and maximum channel values");
	expect(result.channels[0].idle == 0 && result.channels[0].audioSource == 0
		   && result.channels[1].idle == 255 && result.channels[1].audioSource == 4,
		   "preserves values at both accepted range boundaries");

	expect(parse(R"({"format":"S0LE fixture profile","version":1,"name":"Legacy","channels":[{"role":"Dimmer"}]})",
				 result, error), "accepts omitted optional version-1 fields");
	expect(result.channels[0].idle == 0 && result.channels[0].audioSource == 0,
		   "uses documented defaults for omitted optional fields");

	reject("not json", "rejects malformed JSON");
	reject("[]", "rejects a non-object JSON root");
	reject(R"({"format":"other","version":1,"name":"x","channels":[{"role":"Dimmer"}]})",
		   "rejects another profile format");
	reject(R"({"format":"S0LE fixture profile","version":2,"name":"x","channels":[{"role":"Dimmer"}]})",
		   "rejects unsupported schema version");
	reject(R"({"format":"S0LE fixture profile","version":1.5,"name":"x","channels":[{"role":"Dimmer"}]})",
		   "rejects fractional schema version");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":" ","channels":[{"role":"Dimmer"}]})",
		   "rejects empty profile name");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":[]})",
		   "rejects empty channel list");
	expect(parse(profileWithChannels(512), result, error), "accepts the 512-channel limit");
	expect(result.channels.size() == 512, "imports every channel at the maximum limit");
	reject(profileWithChannels(513), "rejects more than 512 channels");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":["Dimmer"]})",
		   "rejects non-object channel");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":[{"role":"Missing"}]})",
		   "rejects unknown channel role");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":[{"role":"Dimmer","idle":256}]})",
		   "rejects idle outside DMX range");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":[{"role":"Dimmer","idle":1.5}]})",
		   "rejects fractional idle values");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":[{"role":"Dimmer","audioSource":5}]})",
		   "rejects unsupported audio reaction");
	reject(R"({"format":"S0LE fixture profile","version":1,"name":"x","channels":[{"role":"Dimmer","audioSource":"LOW"}]})",
		   "rejects non-numeric audio reaction");
	const QString previousName = result.name;
	const std::size_t previousChannelCount = result.channels.size();
	expect(!parse(R"({"format":"S0LE fixture profile","version":1,"name":"Partial","channels":[{"role":"Vermelho","idle":99},{"role":"Missing"}]})",
				  result, error), "rejects a later invalid channel after parsing valid data");
	expect(result.name == previousName && result.channels.size() == previousChannelCount
		   && result.channels[0].role == "Dimmer" && result.channels[0].idle == 0
		   && result.channels[0].audioSource == 0,
		   "preserves all destination data after a partial parse failure");

	if (failures != 0) return 1;
	std::cout << "Fixture profile validation tests passed.\n";
	return 0;
}
