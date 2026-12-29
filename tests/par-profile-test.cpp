#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStringList>
#include <cstdio>
#include <vector>

namespace {

struct Channel {
    QString role;
    int idle = 0;
};

struct Fixture {
    QString id;
    QString name;
    int address = 0;
    std::vector<Channel> channels;
};

bool loadProject(const QString& path, QJsonObject& root, std::vector<Fixture>& fixtures) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "Não foi possível abrir %s\n", qPrintable(path));
        return false;
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        std::fprintf(stderr, "JSON inválido em %s: %s\n", qPrintable(path), qPrintable(err.errorString()));
        return false;
    }
    root = doc.object();
    if (root["version"].toInt() != 1 || !root["fixtures"].isArray()) return false;
    QSet<QString> ids;
    for (const auto& v : root["fixtures"].toArray()) {
        const QJsonObject o = v.toObject();
        Fixture f;
        f.id = o["id"].toString();
        f.name = o["name"].toString();
        f.address = o["address"].toInt();
        if (f.id.isEmpty() || ids.contains(f.id) || f.name.isEmpty()) return false;
        ids.insert(f.id);
        for (const auto& cv : o["channels"].toArray()) {
            const QJsonObject co = cv.toObject();
            f.channels.push_back({co["role"].toString("Não identificado"), qBound(0, co["idle"].toInt(), 255)});
        }
        if (f.address < 1 || f.channels.empty()) return false;
        fixtures.push_back(f);
    }
    // Verifica sobreposição de universo (mesma regra de ShowWorkspace::validPatch).
    QSet<int> used;
    for (const auto& f : fixtures) {
        const qint64 last = qint64(f.address) + qint64(f.channels.size()) - 1;
        if (last > 512) return false;
        for (qint64 a = f.address; a <= last; ++a)
            if (used.contains(int(a))) return false;
            else used.insert(int(a));
    }
    return true;
}

void printFixture(const Fixture& f) {
    std::printf("  %s @%03d (%d canais)\n", qPrintable(f.name), f.address, int(f.channels.size()));
    for (std::size_t i = 0; i < f.channels.size(); ++i)
        std::printf("    %2zu  %-18s  idle=%d\n", i + 1,
                    qPrintable(f.channels[i].role), f.channels[i].idle);
}

const Fixture* findFixture(const std::vector<Fixture>& fixtures, const QString& id) {
    for (const auto& f : fixtures) if (f.id == id) return &f;
    return nullptr;
}

bool checkMmt155(const Fixture* f, const QString& label) {
    if (!f) {
        std::fprintf(stderr, "Fixture %s ausente\n", qPrintable(label));
        return false;
    }
    const QStringList confirmed{"Dimmer", "Vermelho", "Verde", "Azul", "Branco"};
    if (f->channels.size() != 9) {
        std::fprintf(stderr, "%s deve ter 9 canais\n", qPrintable(label));
        return false;
    }
    for (int i = 0; i < 5; ++i) {
        if (f->channels[i].role != confirmed[i] || f->channels[i].idle != 0) {
            std::fprintf(stderr, "%s canal %d: esperado '%s' idle=0, obtido '%s' idle=%d\n",
                         qPrintable(label), i + 1, qPrintable(confirmed[i]),
                         qPrintable(f->channels[i].role), f->channels[i].idle);
            return false;
        }
    }
    // Canais sem efeito observado permanecem não identificados e zerados.
    for (int i : {5, 7, 8}) {
        if (f->channels[i].role != "Não identificado" || f->channels[i].idle != 0) {
            std::fprintf(stderr, "%s canal %d: esperado 'Não identificado' idle=0\n",
                         qPrintable(label), i + 1);
            return false;
        }
    }
    // Canal 7: aproximação observada pelo usuário ("pisca, provável estrobo").
    // Obrigatório 'Estrobo' com valor aberto 0, mantendo o canal travado e
    // sem acionar estrobo na operação normal.
    const auto& ch7 = f->channels[6];
    if (ch7.role != "Estrobo" || ch7.idle != 0) {
        std::fprintf(stderr, "%s canal 7: esperado 'Estrobo' idle=0, obtido '%s' idle=%d\n",
                     qPrintable(label), qPrintable(ch7.role), ch7.idle);
        return false;
    }
    return true;
}

bool checkChannelProfile(const Fixture* f, const QStringList& expected, const QString& label) {
    if (!f) {
        std::fprintf(stderr, "Fixture %s ausente\n", qPrintable(label));
        return false;
    }
    const int expectedCount = int(expected.size());
    if (int(f->channels.size()) != expectedCount) {
        std::fprintf(stderr, "%s deve ter %d canais\n", qPrintable(label), expectedCount);
        return false;
    }
    for (int i = 0; i < expectedCount; ++i) {
        if (f->channels[i].role != expected[i] || f->channels[i].idle != 0) {
            std::fprintf(stderr, "%s canal %d: esperado '%s' idle=0, obtido '%s' idle=%d\n",
                         qPrintable(label), i + 1, qPrintable(expected[i]),
                         qPrintable(f->channels[i].role), f->channels[i].idle);
            return false;
        }
    }
    return true;
}

bool checkParRgb(const Fixture* f, const QString& label) {
    return checkChannelProfile(f, QStringList{"Dimmer", "Vermelho", "Verde", "Azul",
        "Não identificado", "Não identificado", "Não identificado"}, label);
}

bool checkParRgbw7(const Fixture* f, const QString& label) {
    return checkChannelProfile(f, QStringList{"Dimmer", "Não identificado", "Programa",
        "Não identificado", "Vermelho", "Verde", "Estrobo"}, label);
}

} // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QString path = argc > 1 ? QString::fromLocal8Bit(argv[1])
                                  : QStringLiteral("examples/par-led-mmt155-validado.s0le.json");
    QJsonObject root;
    std::vector<Fixture> fixtures;
    if (!loadProject(path, root, fixtures)) {
        std::fprintf(stderr, "Falha ao validar patch: %s\n", qPrintable(path));
        return 1;
    }
    std::printf("Patch validado: %s (%d fixtures)\n", qPrintable(path), int(fixtures.size()));
    if (argc > 2) {
        for (const auto& f : fixtures) printFixture(f);
        return 0;
    }
    const Fixture* par1 = findFixture(fixtures, "par-1");
    const Fixture* par2 = findFixture(fixtures, "par-2");
    if (!checkMmt155(par1, "PAR 1") || !checkMmt155(par2, "PAR 2")) return 2;
    const Fixture* par3 = findFixture(fixtures, "par-3");
    const Fixture* par4 = findFixture(fixtures, "par-4");
    const Fixture* par5 = findFixture(fixtures, "par-5");
    if (!par3 || !par4 || !par5 || par1->address != 1 || par2->address != 17 ||
        par3->address != 33 || par4->address != 49 || par5->address != 65) {
        std::fprintf(stderr, "Endereços esperados: d001/d017/d033/d049/d065\n");
        return 3;
    }
    if (!checkParRgb(par3, "PAR 3") || !checkParRgbw7(par4, "PAR 4")
        || !checkParRgb(par5, "PAR 5")) return 8;
    if (par1->channels[6].role != par2->channels[6].role ||
        par1->channels[6].idle != par2->channels[6].idle) {
        std::fprintf(stderr, "PAR 1 e PAR 2 devem ter funções duplicadas\n");
        return 4;
    }
    if (root["provisionalDemo"].toBool(false)) {
        std::fprintf(stderr, "provisionalDemo deve ser false para que a sonda abra o dimmer\n");
        return 5;
    }
    const QStringList scenes{"LOW / Vermelho", "MID / Azul", "HI / Violeta"};
    for (const auto& s : scenes) {
        bool found = false;
        for (const auto& v : root["scenes"].toArray())
            if (v.toObject()["name"].toString() == s) found = true;
        if (!found) {
            std::fprintf(stderr, "Cena ausente: %s\n", qPrintable(s));
            return 6;
        }
    }
    for (const auto& v : root["scenes"].toArray()) {
        const auto colors = v.toObject()["colors"].toObject();
        for (const auto& f : fixtures)
            if (!colors.contains(f.id)) {
                std::fprintf(stderr, "Cena '%s' sem cor para %s\n",
                             qPrintable(v.toObject()["name"].toString()), qPrintable(f.id));
                return 9;
            }
    }
    if (root["audioDevice"].toString().isEmpty()) {
        std::fprintf(stderr, "Entrada de áudio não configurada\n");
        return 7;
    }
    printFixture(*par1);
    printFixture(*par2);
    std::printf("Patch SL3000 com cinco PARs configurado; sonda e áudio reativo prontos.\n");
    return 0;
}
