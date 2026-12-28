#include "show-workspace.hpp"
#include "sole/fixture-plan.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QUuid>
#include <QVBoxLayout>
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <array>

namespace {
const QString unknown = "Não identificado";
const QString red = "Vermelho", green = "Verde", blue = "Azul", white = "Branco";
const QString dimmer = "Dimmer", shutter = "Obturador", strobo = "Estrobo", other = "Outro";
const QStringList roles{unknown, red, green, blue, white, dimmer, shutter, strobo, other};
QString id() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }
QPushButton* button(QHBoxLayout* row, const QString& text) {
    auto* b = new QPushButton(text); row->addWidget(b); return b;
}
QJsonObject encodeValues(const QMap<QString, std::vector<int>>& values) {
    QJsonObject o;
    for (auto it=values.begin();it!=values.end();++it) {
        QJsonArray a; for (int v:it.value()) a.append(qBound(0,v,255));
        o.insert(it.key(),a);
    }
    return o;
}
QMap<QString, std::vector<int>> decodeValues(QJsonObject o) {
    QMap<QString, std::vector<int>> values;
    for (auto it=o.begin();it!=o.end();++it) {
        auto& v=values[it.key()];
        for (const auto& n:it.value().toArray()) v.push_back(qBound(0,n.toInt(),255));
    }
    return values;
}
QJsonObject encodeColors(const QMap<QString,QColor>& colors) {
    QJsonObject o;
    for (auto it=colors.begin();it!=colors.end();++it) o.insert(it.key(),it.value().name());
    return o;
}
QColor scaled(QColor c, float scale) {
    return QColor(int(c.red()*scale), int(c.green()*scale), int(c.blue()*scale));
}
}

ShowWorkspace::ShowWorkspace(QWidget* parent, const sole::LightingState& state,
    std::function<bool()> audioRunning, std::function<sole::BandLevels()> levels,
    std::function<QString()> audioDevice, std::function<void(QString)> selectAudio,
    std::function<void(const std::vector<QColor>&)> preview)
    : QObject(parent), parent_(parent), state_(state), audioRunning_(audioRunning),
      levels_(levels), audioDevice_(audioDevice), selectAudio_(selectAudio), preview_(preview) {
    defaults();
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, [this] { tick(); });
    timer_->start(40);
    connect(qApp, &QApplication::aboutToQuit, this, [this] { blackout(); dmx_.close(); });
}
void ShowWorkspace::defaults() {
    provisionalDemo_ = false; audioFollow_ = true;
    fixtures_.clear(); scenes_.clear(); colors_.clear(); rawOverrides_.clear();
    faderLevels_.clear(); probeFixture_ = -1;
    const std::array<QString, 9> rgbw9{dimmer, red, green, blue, white, unknown, strobo, unknown, unknown};
    const std::array<QString, 9> rgb7{dimmer, red, green, blue, unknown, unknown, unknown, unknown, unknown};
    const std::array<QString, 9> rgbw7{dimmer, red, green, blue, white, unknown, unknown, unknown, unknown};
    for (int i = 0; i < 5; ++i) {
        const auto& plan = sole::parPlan[std::size_t(i)];
        ShowFixture f;
        f.id = id(); f.name = i < 2 ? QString("MiniMen MMT155 / %1").arg(i+1)
            : QString("PAR LED %1 / %2").arg(i == 3 ? "RGBW" : "RGB").arg(i+1);
        f.address = plan.address; f.channels.resize(std::size_t(plan.footprint));
        const auto& map = i < 2 ? rgbw9 : (i == 3 ? rgbw7 : rgb7);
        for (std::size_t c = 0; c < f.channels.size() && c < map.size(); ++c)
            f.channels[c].role = map[c];
        f.x = 160 + i * 170; f.y = 240;
        fixtures_.push_back(f);
    }
    path_.clear(); dirty_ = false;
}
bool ShowWorkspace::prepareDemo() {
    if (!discardAllowed()) return false;
    if (QMessageBox::question(parent_, "Preparar demonstração",
        "Criar cinco PARs com canais provisórios? Nos MiniMen MMT155, o mapa usa Dimmer, R, G, B, W e "
        "Estrobo provável no canal 7. Nos demais PARs, a hipótese é Dimmer, R, G, B e W nos RGBW. A ordem precisa "
        "de validação física. Canais desconhecidos podem acionar efeitos.",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return false;
    blackout(); dmx_.close(); outputEnabled_ = false; defaults();
    provisionalDemo_ = true;
    for (int i=0; i<int(fixtures_.size()); ++i) {
        auto& f=fixtures_[i];
        f.channels[0]={dimmer,0}; f.channels[1]={red,0};
        f.channels[2]={green,0}; f.channels[3]={blue,0};
        if (i==0 || i==1 || i==3) f.channels[4]={white,0};
        if (i < 2 && f.channels.size() > 6) f.channels[6]={strobo,0};
    }
    for (const auto& entry : std::vector<std::pair<QString,QColor>>{
            {"LOW / Vermelho",QColor(180,0,0)}, {"MID / Azul",QColor(0,0,180)},
            {"HI / Violeta",QColor(105,0,180)}}) {
        ShowScene scene; scene.name=entry.first;
        for (const auto& f:fixtures_) scene.colors[f.id]=entry.second;
        scenes_.push_back(scene);
    }
    dirty_=true;
    return true;
}
bool ShowWorkspace::discardAllowed() {
    if (!dirty_) return true;
    auto a = QMessageBox::question(parent_, "Projeto alterado", "Salvar as alterações antes de continuar?",
                    QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (a == QMessageBox::Cancel) return false;
    if (a == QMessageBox::Discard) return true;
    saveProject();
    return !dirty_;
}
void ShowWorkspace::newProject() {
    if (!discardAllowed()) return;
    blackout(); dmx_.close(); outputEnabled_ = false; defaults();
    for (auto** d : {&fixtureDialog_, &sceneDialog_, &outputDialog_})
        if (*d) { delete *d; *d = nullptr; }
}
void ShowWorkspace::saveProject(bool saveAs) {
    QString path = path_;
    if (saveAs || path.isEmpty())
        path = QFileDialog::getSaveFileName(parent_, "Salvar projeto", path, "Projetos S0LE (*.s0le.json)");
    if (path.isEmpty()) return;
    QJsonArray fixtures, scenes;
    for (const auto& f : fixtures_) {
        QJsonArray channels;
        for (const auto& c : f.channels) channels.append(QJsonObject{{"role", c.role}, {"idle", c.idle}});
        fixtures.append(QJsonObject{{"id",f.id},{"name",f.name},{"address",f.address},{"channels",channels},
                                    {"x",f.x},{"y",f.y},{"angle",f.angle},{"effect",f.effect}});
    }
    for (const auto& s : scenes_) {
        QJsonObject colors;
        for (auto it = s.colors.begin(); it != s.colors.end(); ++it) colors.insert(it.key(), it.value().name());
        scenes.append(QJsonObject{{"name",s.name},{"colors",colors},{"values",encodeValues(s.values)}});
    }
    QJsonObject liveLevels;
    for (auto it=faderLevels_.begin();it!=faderLevels_.end();++it)
        if (it.value()!=100) liveLevels.insert(it.key(),it.value());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) ||
        file.write(QJsonDocument(QJsonObject{{"version",1},{"fixtures",fixtures},{"scenes",scenes},
                                            {"audioDevice",audioDevice_()},{"provisionalDemo",provisionalDemo_},{"liveColors",encodeColors(colors_)},{"liveValues",encodeValues(rawOverrides_)},{"liveLevels",liveLevels}}).toJson()) < 0
        || !file.commit()) {
        QMessageBox::warning(parent_, "Salvar", "Não foi possível salvar o projeto."); return;
    }
    path_ = path; dirty_ = false;
}
bool ShowWorkspace::validPatch(QString* reason) const {
    std::array<bool, 512> used{};
    for (const auto& f : fixtures_) {
        if (f.address < 1 || f.channels.empty() || f.address + int(f.channels.size()) - 1 > 512) {
            if (reason) *reason = "Endereço fora do universo DMX."; return false;
        }
        for (int i = 0; i < int(f.channels.size()); ++i) {
            int n = f.address - 1 + i;
            if (used[n]) { if (reason) *reason = "Há endereços sobrepostos."; return false; }
            used[n] = true;
        }
    }
    return true;
}
bool ShowWorkspace::updateVisual(const ShowFixture& fixture, QString* error) {
    for (auto& f : fixtures_) if (f.id == fixture.id) {
        auto old = f;
        f = fixture;
        if (f.name.trimmed().isEmpty() || !validPatch(error)) {
            f = old; if (error && error->isEmpty()) *error = "Informe um nome."; return false;
        }
        f.x = qBound(0, f.x, 1000); f.y = qBound(0, f.y, 1000); f.angle = qBound(0, f.angle, 359);
        rawOverrides_.remove(f.id); changed(); return true;
    }
    if (error) *error = "Fixture não encontrado.";
    return false;
}
QString ShowWorkspace::addVisual(const QString& source) {
    ShowFixture f;
    if (!source.isEmpty()) {
        auto it = std::find_if(fixtures_.begin(), fixtures_.end(), [&](const auto& x) { return x.id == source; });
        if (it == fixtures_.end()) return {};
        f = *it; f.name += " / cópia"; f.x = qMin(1000, f.x + 40); f.y = qMin(1000, f.y + 40);
    } else {
        f.name = "Novo PAR"; f.channels.resize(7); f.x = 500; f.y = 500;
    }
    f.id = id(); f.address = 1;
    for (; f.address + int(f.channels.size()) - 1 <= 512; ++f.address) {
        bool free = true;
        for (const auto& x : fixtures_)
            if (f.address < x.address + int(x.channels.size())
                && x.address < f.address + int(f.channels.size())) free = false;
        if (free) { fixtures_.push_back(f); changed(); return f.id; }
    }
    return {};
}
void ShowWorkspace::removeVisual(const QString& key) {
    auto it = std::find_if(fixtures_.begin(), fixtures_.end(), [&](const auto& f) { return f.id == key; });
    if (it == fixtures_.end()) return;
    fixtures_.erase(it); colors_.remove(key); rawOverrides_.remove(key);
    for (auto& s : scenes_) { s.colors.remove(key); s.values.remove(key); }
    probeFixture_ = -1; changed();
}
void ShowWorkspace::moveVisual(const QString& key, int x, int y) {
    for (auto& f : fixtures_) if (f.id == key) {
        f.x = qBound(0, x, 1000); f.y = qBound(0, y, 1000); changed(); return;
    }
}
void ShowWorkspace::setVisualColor(const QString& key, QColor color) {
    if (!color.isValid()) return;
    audioFollow_ = false; rawOverrides_.remove(key); colors_[key] = color; changed();
}
std::vector<int> ShowWorkspace::rawValues(const QString& key) const {
    if (rawOverrides_.contains(key)) return rawOverrides_.value(key);
    for (const auto& f : fixtures_) if (f.id == key) {
        auto color = visualColor(key);
        std::vector<int> v(f.channels.size());
        for (int i = 0; i < int(f.channels.size()); ++i) {
            const auto& c = f.channels[i];
            if (c.role == red) v[i] = color.red();
            else if (c.role == green) v[i] = color.green();
            else if (c.role == blue) v[i] = color.blue();
            else if (c.role == dimmer) v[i] = color.isValid() && color != QColor(0,0,0) ? 255 : 0;
            else if (c.role == shutter || c.role == strobo || c.role == other) v[i] = c.idle;
        }
        return v;
    }
    return {};
}
void ShowWorkspace::setRawValues(const QString& key, const std::vector<int>& values) {
    for (const auto& f : fixtures_) if (f.id == key && f.channels.size() == values.size()) {
        audioFollow_ = false; rawOverrides_[key] = values;
        int r = 0, g = 0, b = 0, w = 0;
        for (int i = 0; i < int(values.size()); ++i) {
            int v = qBound(0, values[i], 255);
            if (f.channels[i].role == red) r = v;
            if (f.channels[i].role == green) g = v;
            if (f.channels[i].role == blue) b = v;
            if (f.channels[i].role == white) w = v;
        }
        colors_[key] = QColor(qMin(255,r+w),qMin(255,g+w),qMin(255,b+w)); changed(); return;
    }
}
void ShowWorkspace::openProject() {
    if (!discardAllowed()) return;
    QString path = QFileDialog::getOpenFileName(parent_, "Abrir projeto", {}, "Projetos S0LE (*.s0le.json *.json)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { QMessageBox::warning(parent_, "Abrir", "Falha ao abrir arquivo."); return; }
    auto root = QJsonDocument::fromJson(file.readAll()).object();
    std::vector<ShowFixture> fixtures;
    std::vector<ShowScene> scenes;
    QMap<QString, bool> ids;
    bool valid = root["version"].toInt() == 1 && root["fixtures"].isArray();
    for (const auto& v : root["fixtures"].toArray()) {
        auto o = v.toObject(); ShowFixture f;
        f.id = o["id"].toString(); f.name = o["name"].toString(); f.address = o["address"].toInt();
        f.x = qBound(0, o["x"].toInt(500), 1000); f.y = qBound(0, o["y"].toInt(240), 1000);
        f.angle = qBound(0, o["angle"].toInt(90), 359);
        f.effect = qBound(0, o["effect"].toInt(0), int(audioEffects.size()) - 1);
        if (f.id.isEmpty() || ids.contains(f.id) || f.name.isEmpty()) valid = false;
        ids[f.id] = true;
        for (const auto& cv : o["channels"].toArray()) {
            auto c = cv.toObject(); QString role = c["role"].toString(unknown);
            if (!roles.contains(role)) valid = false;
            f.channels.push_back({role, qBound(0, c["idle"].toInt(), 255)});
        }
        fixtures.push_back(f);
    }
    for (const auto& v : root["scenes"].toArray()) {
        auto o = v.toObject(); ShowScene s; s.name = o["name"].toString();
        s.values = decodeValues(o["values"].toObject());
        auto colors = o["colors"].toObject();
        for (auto it = colors.begin(); it != colors.end(); ++it) {
            QColor c(it.value().toString());
            if (c.isValid() && ids.contains(it.key())) s.colors[it.key()] = c;
        }
        if (!s.name.isEmpty()) scenes.push_back(s);
    }
    auto old = fixtures_; fixtures_ = fixtures;
    if (!valid || !validPatch()) {
        fixtures_ = old; QMessageBox::warning(parent_, "Abrir", "Projeto inválido ou patch sobreposto."); return;
    }
    blackout(); dmx_.close(); outputEnabled_ = false; scenes_ = scenes; path_ = path; dirty_ = false;
    provisionalDemo_ = root["provisionalDemo"].toBool(false);
    auto liveColors=root["liveColors"].toObject();
    for (auto it=liveColors.begin();it!=liveColors.end();++it) {
        QColor c(it.value().toString()); if (c.isValid() && ids.contains(it.key())) colors_[it.key()]=c;
    }
    rawOverrides_=decodeValues(root["liveValues"].toObject());
    audioFollow_=colors_.isEmpty() && rawOverrides_.isEmpty();
    faderLevels_.clear();
    auto liveLevels=root["liveLevels"].toObject();
    for (auto it=liveLevels.begin();it!=liveLevels.end();++it)
        if (ids.contains(it.key())) faderLevels_[it.key()]=qBound(0,it.value().toInt(100),100);
    selectAudio_(root["audioDevice"].toString());
    dirty_ = false;
    for (auto** d : {&fixtureDialog_, &sceneDialog_, &outputDialog_})
        if (*d) { delete *d; *d = nullptr; }
}
bool ShowWorkspace::mapped(const ShowFixture& f) const {
    auto has = [&](const QString& role) {
        return std::any_of(f.channels.begin(), f.channels.end(), [&](const auto& c) { return c.role == role; });
    };
    return has(red) && has(green) && has(blue);
}
sole::DmxFrame ShowWorkspace::frame() const {
    sole::DmxFrame out{};
    if (!validPatch()) return out;
    for (int i = 0; i < int(fixtures_.size()); ++i) {
        const auto& f = fixtures_[i];
        const float levelScale = faderLevels_.value(f.id, 100) / 100.0f;
        if (probeFixture_ < 0 && rawOverrides_.contains(f.id)) {
            if (state_.outputPercent() > 0) {
                const auto values = rawOverrides_.value(f.id);
                for (int c = 0; c < int(f.channels.size()) && c < int(values.size()); ++c)
                    out[std::size_t(f.address - 1 + c)] = static_cast<unsigned char>(
                        qBound(0, int(values[c] * levelScale), 255));
            }
            continue;
        }
        QColor color = scaled(colors_.value(f.id, QColor(0,0,0)), levelScale);
        if (!audioFollow_ && probeFixture_ < 0) color = scaled(color, state_.outputPercent()/100.0f);
        bool lit = color.red() || color.green() || color.blue();
        bool hasWhite = std::any_of(f.channels.begin(), f.channels.end(),
                                   [](const auto& c) { return c.role == white; });
        int w = hasWhite ? qMin(color.red(), qMin(color.green(), color.blue())) : 0;
        for (int c = 0; c < int(f.channels.size()); ++c) {
            const auto& ch = f.channels[c]; int value = 0;
            if (probeFixture_ >= 0) {
                if (i != probeFixture_) continue;
                if (!provisionalDemo_ && ch.role == dimmer) value = 255;
                if (!provisionalDemo_ && (ch.role == shutter || ch.role == strobo)) value = ch.idle;
                if (c == probeChannel_) value = probeValue_;
            } else {
                if (!mapped(f)) continue;
                if (ch.role == red) value = color.red() - w;
                else if (ch.role == green) value = color.green() - w;
                else if (ch.role == blue) value = color.blue() - w;
                else if (ch.role == white) value = w;
                else if (ch.role == dimmer) value = lit ? 255 : 0;
                else if ((ch.role == shutter || ch.role == strobo || ch.role == other) && lit) value = ch.idle;
            }
            out[std::size_t(f.address - 1 + c)] = static_cast<unsigned char>(value);
        }
    }
    return out;
}
void ShowWorkspace::setFaderLevel(const QString& id, int level) {
    level = qBound(0, level, 100);
    if (faderLevels_.value(id, 100) == level) return;
    if (level == 100) faderLevels_.remove(id); else faderLevels_[id] = level;
    changed();
}
void ShowWorkspace::blackout() {
    probeFixture_ = -1; probeUntil_ = 0; colors_.clear(); rawOverrides_.clear();
    dmx_.frame({}); preview_({});
}
void ShowWorkspace::tickFault(struct _EXCEPTION_POINTERS* ep) {
    static int faults = 0;
    ++faults;
    // Fail-safe: desliga o seguimento de áudio para os próximos quadros usarem
    // o caminho estático em vez de repetir a falha a cada tick.
    audioFollow_ = false;
    if (faults <= 5 || faults % 200 == 0) {
        const auto* rec = ep->ExceptionRecord;
        const auto* ctx = ep->ContextRecord;
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)ctx->Rip, &self);
        std::fprintf(stderr,
            "[tick] falha 0x%08lx addr=0x%llx rip=0x%llx rva=0x%llx rax=0x%llx rbx=0x%llx rcx=0x%llx rdx=0x%llx rsi=0x%llx rdi=0x%llx rbp=0x%llx rsp=0x%llx\n",
            (unsigned long)rec->ExceptionCode,
            (unsigned long long)(rec->NumberParameters > 1 ? rec->ExceptionInformation[1] : 0),
            (unsigned long long)ctx->Rip,
            (unsigned long long)(self ? (ULONG64)ctx->Rip - (ULONG64)self : 0),
            (unsigned long long)ctx->Rax, (unsigned long long)ctx->Rbx,
            (unsigned long long)ctx->Rcx, (unsigned long long)ctx->Rdx,
            (unsigned long long)ctx->Rsi, (unsigned long long)ctx->Rdi,
            (unsigned long long)ctx->Rbp, (unsigned long long)ctx->Rsp);
    }
}
void ShowWorkspace::tick() {
    // Fail-safe de live: qualquer falha interna do quadro de tick é isolada aqui
    // para nunca derrubar o processo no meio de um espetáculo.
    __try {
        tickImpl();
    } __except (tickFault(GetExceptionInformation()), EXCEPTION_EXECUTE_HANDLER) {
    }
}
void ShowWorkspace::tickImpl() {
    if (outputEnabled_ && !dmx_.error().empty()) {
        outputEnabled_ = false; dmx_.close();
        QMessageBox::warning(parent_, "Saída USB", QString::fromStdString(dmx_.error()));
    }
    if (probeFixture_ >= 0 && QDateTime::currentMSecsSinceEpoch() >= probeUntil_) {
        probeFixture_ = -1; dmx_.frame({});
    }
    if (probeFixture_ < 0 && audioFollow_ && !audioRunning_()) colors_.clear();
    if (probeFixture_ < 0 && audioFollow_ && audioRunning_()) {
        auto b = levels_();
        constexpr float gain = 4.0f;
        colors_.clear();
        float master = state_.armed() ? state_.outputPercent()/100.0f : 1.0f;
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const int count = int(fixtures_.size());
        static const bool tickDbg = std::getenv("SOLE_TICK_DEBUG") != nullptr;
        if (tickDbg)
            std::fprintf(stderr, "[tick] n=%d cap=%lld data=%p\n", count,
                         (long long)fixtures_.capacity(), (const void*)fixtures_.data());
        for (int i = 0; i < count; ++i) {
            if (tickDbg)
                std::fprintf(stderr, "[tick] i=%d fx=%p effect=%d\n", i,
                             (const void*)&fixtures_[i], fixtures_[i].effect);
            int r = 0, g = 0, bl = 0;
            switch (fixtures_[i].effect) {
            case 1: {
                int v = qBound(0, int((b.low + b.mid + b.high) * gain * 85), 255);
                r = v; g = v * 2 / 3; bl = v; break;
            }
            case 2: {
                int v = qBound(0, int(b.low * gain * 255), 255);
                r = v; bl = v / 4; break;
            }
            case 3: {
                int v = qBound(0, int((0.30f + (b.mid + b.high) * gain * 0.70f) * 255), 255);
                QColor c = QColor::fromHsv(int((now / 30 + i * 50) % 360), 255, v);
                r = c.red(); g = c.green(); bl = c.blue(); break;
            }
            case 4: {
                int step = count ? int(now / 110) % count : 0;
                int v = i == step ? qBound(0, int((b.low + b.mid) * gain * 255), 255) : 0;
                r = v; bl = qMin(255, v * 2 / 3); break;
            }
            default:
                r = qMin(255, int(b.low * gain * 255 + b.high * gain * 110));
                bl = qMin(255, int(b.mid * gain * 160 + b.high * gain * 255));
            }
            if (tickDbg) std::fprintf(stderr, "[tick] i=%d id-touch\n", i);
            colors_[fixtures_[i].id] = scaled(QColor(r, g, bl), master);
        }
    }
    std::vector<QColor> preview;
    for (const auto& f : fixtures_) preview.push_back(colors_.value(f.id, QColor(0,0,0)));
    if (probeFixture_ < 0) preview_(preview);
    if (state_.armed() || probeFixture_ >= 0) dmx_.frame(frame());
    else dmx_.frame({});
}

void ShowWorkspace::fixtures() {
    QDialog dialog(parent_);
    dialog.setWindowTitle("Fixtures / Patch DMX"); dialog.resize(580, 420);
    auto* layout = new QVBoxLayout(&dialog);
    auto* list = new QListWidget; layout->addWidget(list);
    auto fill = [&] {
        list->clear();
        for (const auto& f : fixtures_)
            list->addItem(QString("%1   ·   %2   ·   %3 canais").arg(f.address, 3, 10, QLatin1Char('0'))
                          .arg(f.name).arg(f.channels.size()));
    };
    auto* row = new QHBoxLayout; layout->addLayout(row);
    auto* add = button(row, "Adicionar");
    auto* edit = button(row, "Editar");
    auto* clone = button(row, "Duplicar");
    auto* remove = button(row, "Remover");
    auto editFixture = [&](ShowFixture& f) {
        QDialog editor(&dialog); editor.setWindowTitle("Perfil e canais"); editor.resize(510, 500);
        auto* body = new QVBoxLayout(&editor);
        auto* form = new QFormLayout; body->addLayout(form);
        auto* name = new QLineEdit(f.name); form->addRow("Nome / modelo", name);
        auto* address = new QSpinBox; address->setRange(1, 512); address->setValue(f.address);
        form->addRow("Endereço inicial", address);
        auto* count = new QSpinBox; count->setRange(1, 512); count->setValue(int(f.channels.size()));
        form->addRow("Modo / canais", count);
        auto* table = new QTableWidget(0, 3); table->setHorizontalHeaderLabels({"Canal", "Função", "Valor aberto"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        body->addWidget(table);
        std::vector<ShowChannel> channels = f.channels;
        auto rebuild = [&] {
            channels.resize(count->value());
            table->setRowCount(count->value());
            for (int i = 0; i < count->value(); ++i) {
                auto* n = new QTableWidgetItem(QString::number(i+1));
                n->setFlags(n->flags() & ~Qt::ItemIsEditable); table->setItem(i, 0, n);
                auto* role = new QComboBox; role->addItems(roles); role->setCurrentText(channels[i].role);
                table->setCellWidget(i, 1, role);
                auto* idle = new QSpinBox; idle->setRange(0, 255); idle->setValue(channels[i].idle);
                table->setCellWidget(i, 2, idle);
                QObject::connect(role, &QComboBox::currentTextChanged, &editor, [&, i](const QString& r) { channels[i].role = r; });
                QObject::connect(idle, &QSpinBox::valueChanged, &editor, [&, i](int v) { channels[i].idle = v; });
            }
        };
        rebuild();
        QObject::connect(count, &QSpinBox::valueChanged, &editor, [&](int) { rebuild(); });
        body->addWidget(new QLabel("Valor aberto é usado no obturador e em Outro. Consulte a tabela DMX do aparelho."));
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        body->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &editor, &QDialog::reject);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &editor, [&] {
            if (name->text().trimmed().isEmpty() || address->value() + count->value() - 1 > 512) {
                QMessageBox::warning(&editor, "Perfil", "Informe um nome e um intervalo dentro do universo."); return;
            }
            QStringList unique;
            for (const auto& c : channels) if (c.role != unknown && c.role != other) {
                if (unique.contains(c.role)) {
                    QMessageBox::warning(&editor, "Perfil", "Cada função de cor, dimmer, obturador ou estrobo deve aparecer uma vez."); return;
                }
                unique << c.role;
            }
            editor.accept();
        });
        if (editor.exec() != QDialog::Accepted) return false;
        f.name = name->text().trimmed(); f.address = address->value(); f.channels = channels;
        return true;
    };
    auto commit = [&](ShowFixture f, int index) {
        auto old = fixtures_;
        if (index < 0) fixtures_.push_back(f); else fixtures_[index] = f;
        QString reason;
        if (!validPatch(&reason)) {
            fixtures_ = old; QMessageBox::warning(&dialog, "Patch", reason); return;
        }
        changed(); fill();
        list->setCurrentRow(index < 0 ? int(fixtures_.size())-1 : index);
    };
    connect(add, &QPushButton::clicked, &dialog, [&] {
        ShowFixture f{id(), "Novo PAR", 1, std::vector<ShowChannel>(7)};
        while (f.address < 512) {
            bool free = true;
            for (const auto& x : fixtures_)
                if (f.address < x.address + int(x.channels.size()) && f.address + 7 > x.address) free = false;
            if (free) break;
            ++f.address;
        }
        if (editFixture(f)) commit(f, -1);
    });
    connect(edit, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow(); if (i < 0) return;
        auto f = fixtures_[i]; if (editFixture(f)) commit(f, i);
    });
    connect(clone, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow(); if (i < 0) return;
        auto f = fixtures_[i]; f.id = id(); f.name += " / cópia"; f.address = 1;
        while (f.address + int(f.channels.size()) - 1 <= 512) {
            bool free = true;
            for (const auto& x : fixtures_)
                if (f.address < x.address + int(x.channels.size())
                    && f.address + int(f.channels.size()) > x.address) free = false;
            if (free) break;
            ++f.address;
        }
        if (editFixture(f)) commit(f, -1);
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow(); if (i < 0) return;
        if (QMessageBox::question(&dialog, "Remover fixture", "Remover este aparelho do patch?") != QMessageBox::Yes) return;
        QString key = fixtures_[i].id;
        fixtures_.erase(fixtures_.begin()+i);
        for (auto& s : scenes_) { s.colors.remove(key); s.values.remove(key); }
        colors_.remove(key); probeFixture_ = -1; changed(); fill();
    });
    auto* probe = new QPushButton("Sonda manual / identificar canais"); layout->addWidget(probe);
    auto* copy = new QPushButton("Copiar funções de outro perfil"); layout->addWidget(copy);
    connect(copy, &QPushButton::clicked, &dialog, [&] {
        int target = list->currentRow(); if (target < 0) return;
        QStringList choices; std::vector<int> indices;
        for (int i = 0; i < int(fixtures_.size()); ++i) {
            if (i == target || fixtures_[i].channels.size() != fixtures_[target].channels.size()) continue;
            choices << QString("%1 / %2").arg(fixtures_[i].address).arg(fixtures_[i].name); indices.push_back(i);
        }
        if (choices.isEmpty()) return;
        bool ok = false;
        QString choice = QInputDialog::getItem(&dialog, "Copiar perfil", "Origem com o mesmo número de canais", choices, 0, false, &ok);
        if (!ok) return;
        fixtures_[target].channels = fixtures_[indices[choices.indexOf(choice)]].channels;
        changed();
    });
    connect(probe, &QPushButton::clicked, &dialog, [&] {
        if (fixtures_.empty()) return;
        QDialog p(&dialog); p.setWindowTitle("Sonda manual DMX"); p.resize(410, 340);
        auto* body = new QVBoxLayout(&p);
        body->addWidget(new QLabel("Observe o aparelho e registre a função de cada canal."));
        auto* fixture = new QComboBox;
        for (const auto& f : fixtures_) fixture->addItem(f.name);
        fixture->setCurrentIndex(qMax(0, list->currentRow())); body->addWidget(fixture);
        auto* channel = new QSpinBox; channel->setRange(1, 512); channel->setValue(1);
        channel->setPrefix("Canal relativo "); body->addWidget(channel);
        auto* value = new QSpinBox; value->setRange(0,255); value->setValue(32);
        value->setPrefix("Valor de teste "); body->addWidget(value);
        auto* role = new QComboBox; role->addItems(roles); body->addWidget(role);
        auto* idle = new QSpinBox; idle->setRange(0,255); idle->setPrefix("Valor aberto "); body->addWidget(idle);
        auto sync = [&] {
            int i = fixture->currentIndex();
            channel->setMaximum(int(fixtures_[i].channels.size()));
            const auto& c = fixtures_[i].channels[channel->value()-1];
            role->setCurrentText(c.role); idle->setValue(c.idle);
        };
        connect(fixture, &QComboBox::currentIndexChanged, &p, [&](int) { channel->setValue(1); sync(); });
        connect(channel, &QSpinBox::valueChanged, &p, [&](int) { sync(); });
        sync();
        auto* apply = new QPushButton("Aplicar canal por 3 segundos"); body->addWidget(apply);
        auto* record = new QPushButton("Registrar função observada"); body->addWidget(record);
        auto* status = new QLabel(outputEnabled_ ? "Saída USB habilitada." : "Ative a saída USB em Configurações para testar fisicamente.");
        status->setWordWrap(true); body->addWidget(status);
        connect(apply, &QPushButton::clicked, &p, [&] {
            if (!outputEnabled_) { status->setText("Saída USB desativada."); return; }
            probeFixture_ = fixture->currentIndex(); probeChannel_ = channel->value()-1;
            probeValue_ = value->value(); probeUntil_ = QDateTime::currentMSecsSinceEpoch()+3000;
            status->setText("Canal aplicado por 3 segundos. Observe o efeito.");
        });
        connect(record, &QPushButton::clicked, &p, [&] {
            auto& f = fixtures_[fixture->currentIndex()];
            QString r = role->currentText();
            for (int j = 0; j < int(f.channels.size()); ++j)
                if (j != channel->value()-1 && f.channels[j].role == r && r != unknown && r != other) {
                    status->setText("Essa função já está atribuída a outro canal."); return;
                }
            f.channels[channel->value()-1] = {r, idle->value()};
            changed(); status->setText("Função registrada no perfil.");
        });
        p.exec(); probeFixture_ = -1; dmx_.frame({});
    });
    auto* close = new QPushButton("Fechar"); layout->addWidget(close);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    fill(); dialog.exec();
}

void ShowWorkspace::scenes() {
    QDialog dialog(parent_); dialog.setWindowTitle("Cenas / editor"); dialog.resize(570, 420);
    auto* layout = new QVBoxLayout(&dialog);
    auto* list = new QListWidget; layout->addWidget(list);
    auto* name = new QLineEdit; name->setPlaceholderText("Nome da cena"); layout->addWidget(name);
    auto* table = new QTableWidget(int(fixtures_.size()), 2);
    table->setHorizontalHeaderLabels({"Fixture", "Cor"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); layout->addWidget(table);
    QMap<QString, QColor> draft = colors_;
    auto draftValues = rawOverrides_;
    auto display = [&] {
        for (int i = 0; i < int(fixtures_.size()); ++i) {
            auto f = fixtures_[i];
            table->setItem(i, 0, new QTableWidgetItem(f.name));
            auto* b = new QPushButton(draft.value(f.id, QColor(0,0,0)).name());
            b->setStyleSheet("background: " + draft.value(f.id, QColor(0,0,0)).name() + "; color: white;");
            table->setCellWidget(i, 1, b);
            connect(b, &QPushButton::clicked, &dialog, [&, f, b] {
                QColor c = QColorDialog::getColor(draft.value(f.id, QColor(0,0,0)), &dialog, "Cor do PAR");
                if (c.isValid()) {
                    draft[f.id] = c; draftValues.remove(f.id); b->setText(c.name());
                    b->setStyleSheet("background: " + c.name() + "; color: white;");
                }
            });
        }
    };
    auto fill = [&] { list->clear(); for (const auto& s : scenes_) list->addItem(s.name); };
    connect(list, &QListWidget::currentRowChanged, &dialog, [&](int i) {
        if (i < 0) return;
        name->setText(scenes_[i].name); draft = scenes_[i].colors; draftValues = scenes_[i].values; display();
    });
    auto* row = new QHBoxLayout; layout->addLayout(row);
    auto* fresh = button(row, "Nova");
    auto* save = button(row, "Salvar cena");
    auto* play = button(row, "Executar");
    auto* remove = button(row, "Excluir");
    connect(fresh, &QPushButton::clicked, &dialog, [&] {
        list->setCurrentRow(-1); name->clear(); draft.clear(); draftValues.clear(); display();
    });
    connect(save, &QPushButton::clicked, &dialog, [&] {
        auto n = name->text().trimmed(); if (n.isEmpty()) return;
        int i = list->currentRow();
        if (i < 0) scenes_.push_back({n,draft,draftValues}); else scenes_[i] = {n,draft,draftValues};
        changed(); fill();
    });
    connect(play, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow(); if (i < 0) return;
        audioFollow_ = false; rawOverrides_ = scenes_[i].values; colors_ = scenes_[i].colors;
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow(); if (i < 0) return;
        if (QMessageBox::question(&dialog, "Excluir cena", "Excluir a cena selecionada?") != QMessageBox::Yes) return;
        scenes_.erase(scenes_.begin()+i); changed(); fill();
    });
    auto* note = new QLabel("Para saída física, autorize a interface e arme o controle com intensidade acima de zero.");
    note->setWordWrap(true); layout->addWidget(note);
    auto* close = new QPushButton("Fechar"); layout->addWidget(close);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    fill(); display(); dialog.exec();
}

void ShowWorkspace::output() {
    QDialog dialog(parent_); dialog.setWindowTitle("Interfaces de saída"); dialog.resize(430, 230);
    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel("SL3000 / USB Open DMX (FTDI D2XX)"));
    auto* device = new QComboBox;
    for (const auto& d : dmx_.devices())
        device->addItem(QString::fromStdString(d.description + " / " + d.serial), QString::fromStdString(d.serial));
    if (outputEnabled_) {
        int i = device->findData(outputSerial_); if (i >= 0) device->setCurrentIndex(i);
    }
    layout->addWidget(device);
    auto* enable = new QPushButton(outputEnabled_ ? "Desativar saída" : "Ativar saída USB");
    layout->addWidget(enable);
    auto* status = new QLabel(outputEnabled_ ? "Saída ativa." : "Saída desativada.");
    status->setWordWrap(true); layout->addWidget(status);
    connect(enable, &QPushButton::clicked, &dialog, [&] {
        if (outputEnabled_) {
            outputEnabled_ = false; probeFixture_ = -1; dmx_.close();
            enable->setText("Ativar saída USB"); status->setText("Saída desativada."); return;
        }
        if (device->currentIndex() < 0) { status->setText("Nenhum FTDI disponível."); return; }
        QString warning = "A interface enviará 512 canais. Canais sem função atribuída ficam em zero. Confirme que o universo está reservado ao S0LE.";
        if (provisionalDemo_) warning += "\n\nO perfil de demonstração é provisório. Confira os canais pela sonda antes de transmitir. Canais incorretos podem acionar efeitos.";
        if (QMessageBox::warning(&dialog, "Autorizar saída", warning,
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        outputSerial_ = device->currentData().toString();
        if (!dmx_.open(outputSerial_.toStdString())) {
            status->setText("Falha ao abrir: " + QString::fromStdString(dmx_.error())); return;
        }
        outputEnabled_ = true; enable->setText("Desativar saída"); status->setText("Open DMX ativo.");
    });
    auto* close = new QPushButton("Fechar"); layout->addWidget(close);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

void ShowWorkspace::guide() {
    QDialog dialog(parent_); dialog.setWindowTitle("Ajuda / guia S0LE"); dialog.resize(650, 540);
    auto* layout = new QVBoxLayout(&dialog);
    auto* text = new QTextBrowser; layout->addWidget(text);
    text->setOpenExternalLinks(true);
    text->setHtml(R"HTML(
    <h1>Guia do Ligth_S0Le.0.1</h1>
    <h2>Demonstração</h2><p>Em Espetáculo → Preparar demonstração Yamaha / 5 PARs, carregue o perfil provisório. Os canais são hipóteses editáveis. Valide cada função na sonda antes de transmitir. Selecione a entrada MG-XU e confira os medidores. Ative a saída USB e arme somente após validar.</p>
    <h2>1. Projeto</h2><p>Use Arquivo → Novo, Abrir e Salvar para organizar cada espetáculo. O arquivo guarda o patch e as cenas.</p>
    <h2>Checklist: por que nada acontece?</h2><p>Quase sempre é um destes itens: (1) o controle não está <b>ARMADO</b>; (2) a intensidade está em 0%; (3) a saída física não foi <b>autorizada</b> no painel da interface; (4) nenhum fixture tem cor ou efeito gerando valores; (5) a entrada de áudio errada está selecionada. A autorização e o armamento zeram a cada abertura do aplicativo — é proposital, por segurança.</p>
    <h2>Interface SL3000 (USB DMX)</h2><p>1. Ligue a SL3000 na USB e na alimentação. 2. Abra o painel Dispositivos e selecione a porta FTDI correspondente. 3. Escolha o perfil SL3000 e salve a associação. 4. No painel USB DMX, clique em Ativar saída e confirme. 5. Arme o controle com intensidade acima de zero. Na fiação DMX: saída DMX da interface → primeiro PAR → daisy-chain nos demais. O LED DMX da interface deve piscar/acender com sinal.</p>
    <h2>Interface Lumikit PRO 2 RDM (Art-Net)</h2><p>1. Cabo de rede entre o PC e a Lumikit. O PC deve estar em 192.168.0.x (ex.: 192.168.0.10) e a Lumikit responde em 192.168.0.30. 2. Abra http://192.168.0.30 no navegador e confira o modo: "Saída DMX: conector 0" usa o XLR 0 como saída (o XLR 1 é entrada nesse modo) e o universo de saída deve ser 0. 3. No app, abra o painel Art-Net, mantenha o Universo 0 marcado e clique em Ativar saída Art-Net. 4. Arme o controle. O LED Art-Net da Lumikit fica aceso quando recebe sinal. Os PARs nos endereços 1–512 correspondem ao universo 0, exatamente como no SL3000.</p>
    <h2>Outras interfaces USB DMX genéricas</h2><p>Use o painel Dispositivos: selecione a porta FTDI ou HID do aparelho, informe o perfil (USB DMX genérica, ENTTEC Open DMX, DMXKing, Lumikit etc.) e salve a associação. O protocolo DMX por USB varia por fabricante — confirme o modo de break/mark do modelo antes de confiar na saída. O fluxo de autorização e armamento é o mesmo.</p>
    <h2>3. Fixtures</h2><p>Em Fixtures → Editar, informe modelo, endereço inicial e quantidade de canais do modo selecionado no aparelho. Adicionar cria um perfil e Duplicar reutiliza os canais com outro endereço. O editor verifica sobreposição.</p>
    <h2>4. Sonda manual</h2><p>Abra a sonda no painel Fixtures. Selecione o aparelho e um canal relativo, aplique um valor por 3 segundos e observe a luminária. Registre a função percebida. Comece com valores baixos. Canais desconhecidos podem acionar efeitos ou estrobo. Interrompa o teste se houver reação indesejada. Dimmer, obturador e estrobo já identificados são mantidos durante a sondagem. Informe o valor aberto do obturador conforme o manual.</p>
    <h2>5. Cenas</h2><p>Abra Cenas, crie uma cena, escolha a cor de cada aparelho e salve. Execute a cena e arme o controle com intensidade acima de zero para a saída física.</p>
    <h2>6. Áudio</h2><p>Em Configurações → Entrada de áudio, selecione a entrada correta do espetáculo — para a Yamaha MG-XU use "Entrada / Linha (2- MG-XU)", não o microfone Realtek. Inicie a sincronização e confira os medidores se moverem. LOW controla vermelho, MID azul e HI violeta. Em Propriedades, o campo "Efeito de áudio" escolhe o efeito de cada aparelho (Bandas, Pulso, Batida, Arco-íris ou Perseguição). Arme a intensidade para enviar as cores aos fixtures mapeados.</p>
    <h2>7. Composição local</h2><p>Clique em um aparelho na planta e arraste para posicioná-lo. Em Propriedades, ajuste nome, endereço, quantidade de canais e direção. Use Adicionar, Duplicar e Excluir para organizar a planta. Aplique alterações de propriedades e valores DMX pelos respectivos botões. A cor de prévia usa os canais identificados quando a saída é armada. Valores DMX diretos são enviados exatamente como informados quando o controle está armado e a intensidade é maior que zero.</p>
    <h2>8. Faders</h2><p>O painel Faders (botão "Faders" no topo ou Painéis → Faders) mostra um fader vertical por aparelho, de 0 a 100%. Arrastar o fader ajusta o nível daquele fixture em tempo real, em qualquer modo (manual, valores DMX ou áudio). O nível é salvo no projeto. Clique no nome do aparelho no fader para selecioná-lo na planta. A intensidade global continua sendo o controle mestre de saída.</p>
    <p>Referências de fluxo de trabalho <a href="https://docs.qlcplus.org/v4/fixture-definition-editor/channels">QLC+</a> e <a href="https://www.freestylersupport.com/wiki/fixture_creator%3Abefore_making_a_fixture">FreeStyler</a>.</p>
    )HTML");
    auto* close = new QPushButton("Fechar"); layout->addWidget(close);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept); dialog.exec();
}
