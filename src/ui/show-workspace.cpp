#include "show-workspace.hpp"
#include "fixture-profile.hpp"
#include "timeline-data.hpp"
#include "sole/fixture-plan.hpp"
#include "sole/timeline-math.hpp"
#include "sole/wav-waveform.hpp"
#include <QApplication>
#include <QGuiApplication>
#include <QCheckBox>
#include <QFrame>
#include <QColorDialog>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QSettings>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPaintEvent>
#include <QMessageBox>
#include <QMouseEvent>
#include <QCursor>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QScrollArea>
#include <QScreen>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QElapsedTimer>
#include <QAbstractItemView>
#include <QUuid>
#include <QVBoxLayout>
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <cmath>
#include <filesystem>

namespace {
QVBoxLayout* scrollableDialogLayout(QDialog& dialog) {
    auto* outer = new QVBoxLayout(&dialog);
    auto* scroll = new QScrollArea(&dialog);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    auto* content = new QWidget(scroll);
    auto* layout = new QVBoxLayout(content);
    scroll->setWidget(content);
    outer->addWidget(scroll);
    return layout;
}
void fitDialogToScreen(QDialog& dialog, QSize preferred) {
    QScreen* screen = dialog.screen();
    if (!screen && dialog.parentWidget()) screen = dialog.parentWidget()->screen();
    if (!screen) screen = QGuiApplication::primaryScreen();
    if (!screen) { dialog.resize(preferred); return; }
    const QSize available = screen->availableGeometry().size();
    const QSize limit(qMax(1, available.width() - 16), qMax(1, available.height() - 48));
    dialog.resize(preferred.boundedTo(limit));
}
const QString unknown = "Não identificado";
const QString red = "Vermelho", green = "Verde", blue = "Azul", white = "Branco";
const QString dimmer = "Dimmer", shutter = "Obturador", strobo = "Estrobo", other = "Outro";
const QString programa = "Programa";
const QStringList roles = fixtureProfileRoles();
struct WaveformLoadResult {
    QString path;
    sole::WavWaveform waveform;
    std::string error;
    bool loaded = false;
};
class WaveformView final : public QWidget {
public:
    explicit WaveformView(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(96);
        setMouseTracking(true);
    }
    void setPeaks(std::vector<float> peaks) { peaks_ = std::move(peaks); update(); }
    void setDuration(qint64 durationMs) {
        durationMs_ = qMax<qint64>(10000, durationMs);
        for (const qint64 cueTime : cueTimesMs_) durationMs_ = qMax(durationMs_, cueTime);
        update();
    }
    void setTimeline(qint64 durationMs, int bpm, std::vector<qint64> cueTimesMs) {
        bpm_ = bpm;
        cueTimesMs_ = std::move(cueTimesMs);
        setDuration(durationMs);
    }
    void setPlayhead(qint64 positionMs) { playheadMs_ = qMax<qint64>(0, positionMs); update(); }
    void setCueEditingEnabled(bool enabled) { cueEditingEnabled_ = enabled; }
    void setCueMoveHandler(std::function<qint64(std::size_t, qint64, bool)> handler) {
        cueMoveHandler_ = std::move(handler);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#071018"));
        const QRect area = rect().adjusted(4, 4, -4, -4);
        if (area.width() <= 0 || area.height() <= 0) return;
        const int center = area.center().y();
        const auto timeToX = [&](qint64 timeMs) {
            const double fraction = double(qBound<qint64>(0, timeMs, durationMs_)) / double(durationMs_);
            return area.left() + qRound(fraction * area.width());
        };

        if (bpm_ > 0) {
            const double beatMs = 60000.0 / bpm_;
            const double beatPixels = beatMs * area.width() / double(durationMs_);
            const int beatStride = qMax(1, int(std::ceil(12.0 / qMax(0.01, beatPixels))));
            const qint64 beatCount = qint64(std::ceil(durationMs_ / beatMs));
            painter.setFont(QFont(font().family(), qMax(7, font().pointSize() - 2)));
            for (qint64 beat = 0; beat <= beatCount; beat += beatStride) {
                const int x = timeToX(qint64(beat * beatMs));
                const bool bar = (beat % 4) == 0;
                painter.setPen(QColor(0, 229, 255, bar ? 72 : 30));
                painter.drawLine(x, area.top(), x, area.bottom());
            }
        }

        painter.setPen(QColor("#25404c"));
        painter.drawLine(area.left(), center, area.right(), center);
        if (!peaks_.empty()) {
            painter.setPen(QColor("#00d9ff"));
            for (int x = 0; x < area.width(); ++x) {
                const auto index = (std::min<std::size_t>)(peaks_.size() - 1,
                    std::size_t(x) * peaks_.size() / (std::max)(1, area.width()));
                const int amplitude = int(peaks_[index] * (std::max)(1, area.height() / 2 - 3));
                painter.drawLine(area.left() + x, center - amplitude, area.left() + x, center + amplitude);
            }
        }

        painter.setPen(QPen(QColor("#ff62d2"), 2));
        for (std::size_t i = 0; i < cueTimesMs_.size(); ++i) {
            const qint64 cueTime = cueTimesMs_[i];
            if (cueTime < 0 || cueTime > durationMs_) continue;
            const int x = timeToX(cueTime);
            painter.drawLine(x, area.top(), x, area.bottom());
            painter.setBrush(QColor("#ff62d2"));
            painter.drawEllipse(QPoint(x, area.top() + 4), 4, 4);
        }
        const int playheadX = timeToX(playheadMs_);
        painter.setPen(QPen(QColor("#ffffff"), 2));
        painter.drawLine(playheadX, area.top(), playheadX, area.bottom());
    }
    void mousePressEvent(QMouseEvent* event) override {
        if (!cueEditingEnabled_ || event->button() != Qt::LeftButton) return;
        const int x = event->position().toPoint().x();
        dragCueIndex_ = hitCue(x);
        if (dragCueIndex_ >= 0) {
            setCursor(Qt::ClosedHandCursor);
            event->accept();
        }
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if (dragCueIndex_ < 0) {
            setCursor(cueEditingEnabled_ && hitCue(event->position().toPoint().x()) >= 0
                ? Qt::OpenHandCursor : Qt::ArrowCursor);
            return;
        }
        const qint64 timestamp = timestampAt(event->position().toPoint().x());
        if (std::size_t(dragCueIndex_) < cueTimesMs_.size())
            cueTimesMs_[std::size_t(dragCueIndex_)] = timestamp;
        if (cueMoveHandler_)
            cueTimesMs_[std::size_t(dragCueIndex_)] = cueMoveHandler_(std::size_t(dragCueIndex_), timestamp, false);
        update();
        event->accept();
    }
    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton || dragCueIndex_ < 0) return;
        const std::size_t index = std::size_t(dragCueIndex_);
        const qint64 timestamp = timestampAt(event->position().toPoint().x());
        if (index < cueTimesMs_.size()) cueTimesMs_[index] = timestamp;
        if (cueMoveHandler_ && index < cueTimesMs_.size())
            cueMoveHandler_(index, timestamp, true);
        dragCueIndex_ = -1;
        setCursor(Qt::ArrowCursor);
        event->accept();
    }
private:
    QRect drawingArea() const { return rect().adjusted(4, 4, -4, -4); }
    int timeToX(qint64 timeMs) const {
        const QRect area = drawingArea();
        const double fraction = double(qBound<qint64>(0, timeMs, durationMs_)) / double(durationMs_);
        return area.left() + qRound(fraction * area.width());
    }
    qint64 timestampAt(int x) const {
        const QRect area = drawingArea();
        if (area.width() <= 0) return 0;
        const double fraction = double(qBound(area.left(), x, area.right()) - area.left()) / area.width();
        return qBound<qint64>(0, qRound64(fraction * durationMs_), qint64(3600000));
    }
    int hitCue(int x) const {
        int closest = -1;
        int closestDistance = 9;
        for (std::size_t i = 0; i < cueTimesMs_.size(); ++i) {
            const int distance = qAbs(timeToX(cueTimesMs_[i]) - x);
            if (distance < closestDistance) {
                closestDistance = distance;
                closest = int(i);
            }
        }
        return closest;
    }
    std::vector<float> peaks_;
    std::vector<qint64> cueTimesMs_;
    std::function<qint64(std::size_t, qint64, bool)> cueMoveHandler_;
    qint64 durationMs_ = 10000;
    qint64 playheadMs_ = 0;
    int bpm_ = 120;
    int dragCueIndex_ = -1;
    bool cueEditingEnabled_ = true;
};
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
void rememberRecentProject(const QString& path) {
    if (path.isEmpty()) return;
    QSettings settings("S0LE", "Lighting");
    QStringList recent = settings.value("projects/recent").toStringList();
    recent.removeAll(path);
    recent.prepend(path);
    while (recent.size() > 10) recent.removeLast();
    settings.setValue("projects/recent", recent);
}
QStringList recentProjects() {
    QSettings settings("S0LE", "Lighting");
    QStringList recent = settings.value("projects/recent").toStringList();
    QStringList existing;
    for (const QString& path : recent)
        if (QFileInfo::exists(path) && !existing.contains(path)) existing.append(path);
    settings.setValue("projects/recent", existing);
    return existing;
}
bool createProjectBackup(const QString& path, QString& warning) {
    warning.clear();
    if (!QFileInfo::exists(path)) return true;

    const QString base = path + ".bak-" + QString::number(QDateTime::currentMSecsSinceEpoch());
    QString backup = base;
    for (int suffix = 1; QFileInfo::exists(backup); ++suffix)
        backup = base + "-" + QString::number(suffix);

    QFile source(path);
    if (!source.copy(backup)) {
        warning = "Não foi possível criar o backup do projeto: " + source.errorString();
        return false;
    }

    const QFileInfo sourceInfo(path);
    QDir dir(sourceInfo.absolutePath());
    const QStringList backups = dir.entryList(
        {sourceInfo.fileName() + ".bak-*"}, QDir::Files, QDir::Time);
    QStringList failedRemovals;
    for (int i = 5; i < backups.size(); ++i)
        if (!dir.remove(backups.at(i))) failedRemovals.append(backups.at(i));
    if (!failedRemovals.isEmpty())
        warning = "O backup foi criado, mas não foi possível remover backups antigos: "
            + failedRemovals.join(", ");
    return true;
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
    fixtures_.clear(); scenes_.clear(); cues_.clear(); timelineAudioFile_.clear(); timelineBpm_ = 120;
    timelineSnapToBeat_ = false;
    colors_.clear(); rawOverrides_.clear();
    faderLevels_.clear(); probeFixture_ = -1; clearProbe();
    const std::array<QString, 9> rgbw9{dimmer, red, green, blue, white, unknown, strobo, unknown, unknown};
    const std::array<QString, 9> rgb7{dimmer, red, green, blue, unknown, unknown, unknown, unknown, unknown};
    const std::array<QString, 9> rgbw7{dimmer, unknown, programa, unknown, red, green, strobo, unknown, unknown};
    for (int i = 0; i < 5; ++i) {
        const auto& plan = sole::parPlan[std::size_t(i)];
        ShowFixture f;
        f.id = id(); f.name = i < 2 ? QString("MiniMen MMT155 / %1").arg(i+1)
            : QString("PAR LED %1 / %2").arg(i == 3 ? "RGBW" : "RGB").arg(i+1);
        f.address = plan.address; f.channels.resize(std::size_t(plan.footprint));
        const auto& map = i < 2 ? rgbw9 : (i == 3 ? rgbw7 : rgb7);
        for (std::size_t c = 0; c < f.channels.size() && c < map.size(); ++c)
            f.channels[c].role = map[c];
        f.effects = {{0, FxParams{}}}; f.combine = FxAdd;
        f.x = 160 + i * 170; f.y = 240;
        fixtures_.push_back(f);
    }
    path_.clear(); dirty_ = false;
}
bool ShowWorkspace::prepareDemo() {
    if (!discardAllowed()) return false;
    if (QMessageBox::question(parent_, "Preparar demonstração",
        "Criar cinco PARs com o mapa validado pela sonda? MiniMen MMT155: Dimmer, R, G, B, W e "
        "Estrobo no canal 7. PAR 4: Dimmer, Programa no canal 3, Vermelho, Verde e Estrobo. "
        "PARs 3 e 5: Dimmer, R, G, B. Canais não identificados ficam sem função.",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return false;
    blackout(); dmx_.close(); outputEnabled_ = false; defaults();
    provisionalDemo_ = true;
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
QString ShowWorkspace::currentProjectName() const {
    if (path_.isEmpty()) return "Sem Projeto";
    return QFileInfo(path_).completeBaseName();
}
QStringList ShowWorkspace::recentProjects() const { return ::recentProjects(); }
void ShowWorkspace::saveProject(bool saveAs) {
    QString path = path_;
    if (saveAs || path.isEmpty())
        path = QFileDialog::getSaveFileName(parent_, "Salvar projeto", path, "Projetos S0LE (*.s0le.json)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".s0le.json", Qt::CaseInsensitive)) path += ".s0le.json";
    QJsonArray fixtures, scenes;
    for (const auto& f : fixtures_) {
        QJsonArray channels;
        for (const auto& c : f.channels)
            channels.append(QJsonObject{{"role", c.role}, {"idle", c.idle},
                                        {"audioSource", int(c.audioSource)}});
        fixtures.append(QJsonObject{{"id",f.id},{"name",f.name},{"address",f.address},{"channels",channels},
                                    {"x",f.x},{"y",f.y},{"angle",f.angle},{"effect",f.primaryEffect()},
                                    {"combine",f.combine},{"effects",fxLayersToJson(f.effects)},
                                    {"fxGain",f.fxGain},{"tint",QString::number(f.fxTint,16)}});
    }
    for (const auto& s : scenes_) {
        QJsonObject colors;
        for (auto it = s.colors.begin(); it != s.colors.end(); ++it) colors.insert(it.key(), it.value().name());
        scenes.append(QJsonObject{{"name",s.name},{"colors",colors},{"values",encodeValues(s.values)}});
    }
    QJsonArray cues;
    for (const auto& cue : cues_) {
        cues.append(QJsonObject{{"name", cue.name}, {"sceneName", cue.sceneName},
                                {"timestampMs", cue.timestampMs}, {"durationMs", cue.durationMs}});
    }
    QJsonObject timeline{{"audioFile", timelineAudioFile_}, {"bpm", timelineBpm_},
                         {"snapToBeat", timelineSnapToBeat_}, {"cues", cues}};
    QJsonObject liveLevels;
    for (auto it=faderLevels_.begin();it!=faderLevels_.end();++it)
        if (it.value()!=100) liveLevels.insert(it.key(),it.value());
    QString backupWarning;
    if (!createProjectBackup(path, backupWarning)) {
        QMessageBox::warning(parent_, "Salvar", backupWarning);
        return;
    }
    const QByteArray projectJson = QJsonDocument(QJsonObject{{"version",1},{"fixtures",fixtures},{"scenes",scenes},
                                            {"audioDevice",audioDevice_()},{"audioConfig",audioProjectConfig_},{"timeline",timeline},{"provisionalDemo",provisionalDemo_},{"audioFollow",audioFollow_},{"liveColors",encodeColors(colors_)},{"liveValues",encodeValues(rawOverrides_)},{"liveLevels",liveLevels}}).toJson();
    QSaveFile file(path);
    QString saveError;
    if (!file.open(QIODevice::WriteOnly))
        saveError = file.errorString();
    else if (file.write(projectJson) != projectJson.size()) {
        saveError = file.errorString();
        file.cancelWriting();
    } else if (!file.commit())
        saveError = file.errorString();
    if (!saveError.isEmpty()) {
        QMessageBox::warning(parent_, "Salvar", "Não foi possível salvar o projeto: " + saveError);
        return;
    }
    path_ = path; dirty_ = false;
    rememberRecentProject(path);
    if (!backupWarning.isEmpty())
        QMessageBox::warning(parent_, "Salvar", "O projeto foi salvo. " + backupWarning);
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
    fixtures_.erase(it); colors_.remove(key); rawOverrides_.remove(key); faderLevels_.remove(key);
    for (auto& s : scenes_) { s.colors.remove(key); s.values.remove(key); }
    probeFixture_ = -1; changed();
}
void ShowWorkspace::alignVisuals(const std::vector<QString>& ids, const QString& axis) {
    if (ids.size() < 2) return;
    if (axis == "x") {
        int y = 500;
        for (const auto& id : ids) {
            auto fixture = std::find_if(fixtures_.begin(), fixtures_.end(), [&](const ShowFixture& f) { return f.id == id; });
            if (fixture != fixtures_.end()) { y = fixture->y; break; }
        }
        for (const auto& id : ids) {
            auto fixture = std::find_if(fixtures_.begin(), fixtures_.end(), [&](const ShowFixture& f) { return f.id == id; });
            if (fixture != fixtures_.end()) { fixture->y = y; changed(); }
        }
    } else {
        int x = 500;
        for (const auto& id : ids) {
            auto fixture = std::find_if(fixtures_.begin(), fixtures_.end(), [&](const ShowFixture& f) { return f.id == id; });
            if (fixture != fixtures_.end()) { x = fixture->x; break; }
        }
        for (const auto& id : ids) {
            auto fixture = std::find_if(fixtures_.begin(), fixtures_.end(), [&](const ShowFixture& f) { return f.id == id; });
            if (fixture != fixtures_.end()) { fixture->x = x; changed(); }
        }
    }
}
void ShowWorkspace::distributeVisuals(const std::vector<QString>& ids, const QString& axis) {
    if (ids.size() < 3) return;
    std::vector<ShowFixture*> ordered;
    for (const auto& id : ids)
        for (auto& fixture : fixtures_) if (fixture.id == id) ordered.push_back(&fixture);
    if (ordered.size() < 3) return;
    std::sort(ordered.begin(), ordered.end(), [&](const ShowFixture* a, const ShowFixture* b) {
        return axis == "x" ? a->x < b->x : a->y < b->y;
    });
    int first = axis == "x" ? ordered.front()->x : ordered.front()->y;
    int last = axis == "x" ? ordered.back()->x : ordered.back()->y;
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        int value = ordered.size() == 1 ? first
            : first + int(i * (last - first) / int(ordered.size() - 1));
        if (axis == "x") ordered[i]->x = value; else ordered[i]->y = value;
    }
    changed();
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
void ShowWorkspace::followAudio() {
    const bool hadManualState = !rawOverrides_.isEmpty() || !colors_.isEmpty();
    const bool wasFollowing = audioFollow_;
    audioFollow_ = true;
    rawOverrides_.clear();
    colors_.clear();
    if (!wasFollowing || hadManualState) changed();
}
void ShowWorkspace::setAudioFollow(bool enabled) {
    if (enabled) { followAudio(); return; }
    if (!audioFollow_) return;
    audioFollow_ = false;
    changed();
}
std::vector<int> ShowWorkspace::rawValues(const QString& key) const {
    if (rawOverrides_.contains(key)) return rawOverrides_.value(key);
    for (const auto& f : fixtures_) if (f.id == key) {
        auto color = visualColor(key);
        std::vector<int> v(f.channels.size());
        const auto bandLevels = audioRunning_() ? levels_() : sole::BandLevels{};
        for (int i = 0; i < int(f.channels.size()); ++i) {
            const auto& c = f.channels[i];
            if (c.role == red) v[i] = color.red();
            else if (c.role == green) v[i] = color.green();
            else if (c.role == blue) v[i] = color.blue();
            else if (c.role == dimmer) v[i] = color.isValid() && color != QColor(0,0,0) ? 255 : 0;
            else if (c.role == shutter || c.role == strobo || c.role == other) v[i] = c.idle;
            if (c.audioSource != sole::AudioBandSource::Effect)
                v[i] = sole::audioBandDmxValue(c.audioSource, bandLevels);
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
void ShowWorkspace::openProject(const QString& selectedPath) {
    if (!discardAllowed()) return;
    QString path = selectedPath;
    if (path.isEmpty())
        path = QFileDialog::getOpenFileName(parent_, "Abrir projeto", {}, "Projetos S0LE (*.s0le.json)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { QMessageBox::warning(parent_, "Abrir", "Falha ao abrir arquivo."); return; }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(parent_, "Abrir", "O projeto não contém JSON válido: " + parseError.errorString());
        return;
    }
    if (!document.isObject()) {
        QMessageBox::warning(parent_, "Abrir", "A raiz do projeto precisa ser um objeto JSON.");
        return;
    }
    const QJsonObject root = document.object();
    std::vector<ShowFixture> fixtures;
    std::vector<ShowScene> scenes;
    QMap<QString, bool> ids;
    bool valid = root["version"].toInt() == 1 && root["fixtures"].isArray();
    for (const auto& v : root["fixtures"].toArray()) {
        auto o = v.toObject(); ShowFixture f;
        f.id = o["id"].toString(); f.name = o["name"].toString(); f.address = o["address"].toInt();
        f.x = qBound(0, o["x"].toInt(500), 1000); f.y = qBound(0, o["y"].toInt(240), 1000);
        f.angle = qBound(0, o["angle"].toInt(90), 359);
        f.combine = qBound(0, o["combine"].toInt(0), 2);
        f.effects = fxLayersFromJson(o["effects"].toArray());
        if (f.effects.empty())
            f.effects = {{qBound(0, o["effect"].toInt(0), kFxTypeCount - 1), FxParams{}}};
        f.fxGain = qBound(0.0f, float(o["fxGain"].toDouble(1.0)), 1.0f);
        f.fxTint = uint(o["tint"].toString().toUInt(nullptr, 16));
        if (!f.fxTint) f.fxTint = 0xFFFFFF;
        if (f.id.isEmpty() || ids.contains(f.id) || f.name.isEmpty()) valid = false;
        ids[f.id] = true;
        for (const auto& cv : o["channels"].toArray()) {
            auto c = cv.toObject(); QString role = c["role"].toString(unknown);
            if (!roles.contains(role)) valid = false;
            const int audioSource = c["audioSource"].toInt(0);
            const auto source = audioSource >= 0 && audioSource <= 4
                ? sole::AudioBandSource(audioSource) : sole::AudioBandSource::Effect;
            f.channels.push_back({role, qBound(0, c["idle"].toInt(), 255), source});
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
    QSet<QString> sceneNames;
    for (const auto& scene : scenes) {
        if (sceneNames.contains(scene.name)) {
            QMessageBox::warning(parent_, "Abrir", "O projeto contém nomes de cena duplicados.");
            return;
        }
        sceneNames.insert(scene.name);
    }
    TimelineData timelineData;
    QString timelineError;
    if (!parseTimelineData(root.value("timeline"), sceneNames, timelineData, timelineError)) {
        QMessageBox::warning(parent_, "Abrir", timelineError);
        return;
    }
    std::vector<ShowCue> cues;
    cues.reserve(timelineData.cues.size());
    for (const auto& cue : timelineData.cues)
        cues.push_back({cue.name, cue.sceneName, cue.timestampMs, cue.durationMs});
    auto old = fixtures_; fixtures_ = fixtures;
    if (!valid || !validPatch()) {
        fixtures_ = old; QMessageBox::warning(parent_, "Abrir", "Projeto inválido ou patch sobreposto."); return;
    }
    blackout(); dmx_.close(); outputEnabled_ = false;
    scenes_ = std::move(scenes);
    cues_ = std::move(cues);
    timelineAudioFile_ = timelineData.audioFile;
    timelineBpm_ = timelineData.bpm;
    timelineSnapToBeat_ = timelineData.snapToBeat;
    path_ = path; dirty_ = false;
    provisionalDemo_ = root["provisionalDemo"].toBool(false);
    audioProjectConfig_ = root["audioConfig"].toObject();
    const auto liveColors = root["liveColors"].toObject();
    for (auto it=liveColors.begin();it!=liveColors.end();++it) {
        QColor c(it.value().toString()); if (c.isValid() && ids.contains(it.key())) colors_[it.key()]=c;
    }
    rawOverrides_=decodeValues(root["liveValues"].toObject());
    audioFollow_ = root.contains("audioFollow")
        ? root["audioFollow"].toBool(true)
        : colors_.isEmpty() && rawOverrides_.isEmpty();
    if (audioFollow_) {
        colors_.clear();
        rawOverrides_.clear();
    }
    faderLevels_.clear();
    const auto liveLevels=root["liveLevels"].toObject();
    for (auto it=liveLevels.begin();it!=liveLevels.end();++it)
        if (ids.contains(it.key())) faderLevels_[it.key()]=qBound(0,it.value().toInt(100),100);
    selectAudio_(root["audioDevice"].toString());
    rememberRecentProject(path);
    dirty_ = false;
    for (auto** d : {&fixtureDialog_, &sceneDialog_, &outputDialog_})
        if (*d) { delete *d; *d = nullptr; }
}
bool ShowWorkspace::mapped(const ShowFixture& f) const {
    auto has = [&](const QString& role) {
        return std::any_of(f.channels.begin(), f.channels.end(), [&](const auto& c) { return c.role == role; });
    };
    return has(red) || has(green) || has(blue) || has(white);
}
sole::DmxFrame ShowWorkspace::frame() const {
    if (probeActive_) return probeFrame_;
    sole::DmxFrame out{};
    if (!validPatch()) return out;
    const bool hasDirectAudio = audioFollow_ && std::any_of(fixtures_.begin(), fixtures_.end(), [](const auto& fixture) {
        return std::any_of(fixture.channels.begin(), fixture.channels.end(), [](const auto& channel) {
            return channel.audioSource != sole::AudioBandSource::Effect;
        });
    });
    const bool audioActive = hasDirectAudio && audioRunning_();
    const auto bandLevels = audioActive ? levels_() : sole::BandLevels{};
    const float audioMaster = state_.armed() ? state_.outputPercent() / 100.0f : 1.0f;
    for (int i = 0; i < int(fixtures_.size()); ++i) {
        const auto& f = fixtures_[i];
        const float levelScale = faderLevels_.value(f.id, 100) / 100.0f;
        const bool fixtureHasDirectAudio = audioFollow_ && std::any_of(f.channels.begin(), f.channels.end(), [](const auto& channel) {
            return channel.audioSource != sole::AudioBandSource::Effect;
        });
        if (probeFixture_ < 0) {
            const auto overrideIt = rawOverrides_.constFind(f.id);
            if (overrideIt != rawOverrides_.constEnd()) {
                if (state_.outputPercent() > 0) {
                    const auto& values = overrideIt.value();
                    for (int c = 0; c < int(f.channels.size()) && c < int(values.size()); ++c) {
                        const auto& channel = f.channels[std::size_t(c)];
                        int value = values[c];
                        if (audioFollow_ && channel.audioSource != sole::AudioBandSource::Effect) {
                            value = audioActive ? sole::audioBandDmxValue(channel.audioSource, bandLevels) : 0;
                            value = int(value * audioMaster);
                        }
                        out[std::size_t(f.address - 1 + c)] = static_cast<unsigned char>(
                            qBound(0, int(value * levelScale), 255));
                    }
                }
                continue;
            }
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
                if (!mapped(f) && !fixtureHasDirectAudio) continue;
                if (ch.role == red) value = color.red() - w;
                else if (ch.role == green) value = color.green() - w;
                else if (ch.role == blue) value = color.blue() - w;
                else if (ch.role == white) value = w;
                else if (ch.role == dimmer) value = lit ? 255 : 0;
                else if ((ch.role == shutter || ch.role == strobo || ch.role == other) && lit) value = ch.idle;
                if (audioFollow_ && ch.audioSource != sole::AudioBandSource::Effect) {
                    value = audioActive ? sole::audioBandDmxValue(ch.audioSource, bandLevels) : 0;
                    value = qBound(0, int(value * levelScale * audioMaster), 255);
                }
            }
            out[std::size_t(f.address - 1 + c)] = static_cast<unsigned char>(value);
        }
    }
    return out;
}
void ShowWorkspace::setFaderLevel(const QString& id, int level) {
    const bool exists = std::any_of(fixtures_.begin(), fixtures_.end(),
        [&](const auto& f) { return f.id == id; });
    if (!exists) { faderLevels_.remove(id); return; }
    level = qBound(0, level, 100);
    if (faderLevels_.value(id, 100) == level) return;
    if (level == 100) faderLevels_.remove(id); else faderLevels_[id] = level;
    changed();
}
void ShowWorkspace::setFixtureEffects(const QString& id, const std::vector<EffectLayer>& layers,
                                      int combine, float gain, unsigned tint) {
    for (auto& f : fixtures_) if (f.id == id) {
        f.effects = layers;
        if (f.effects.size() > size_t(kMaxFxLayers)) f.effects.resize(kMaxFxLayers);
        f.combine = qBound(0, combine, 2);
        f.fxGain = qBound(0.0f, gain, 1.0f);
        f.fxTint = tint ? tint : 0xFFFFFF;
        changed(); return;
    }
}
void ShowWorkspace::setChannelAudioSource(const QString& id, std::size_t channel,
                                          sole::AudioBandSource source) {
    if (int(source) < int(sole::AudioBandSource::Effect) || int(source) > int(sole::AudioBandSource::Mix))
        return;
    for (auto& fixture : fixtures_) {
        if (fixture.id != id || channel >= fixture.channels.size()) continue;
        if (fixture.channels[channel].audioSource == source) return;
        fixture.channels[channel].audioSource = source;
        changed();
        return;
    }
}
void ShowWorkspace::shutdown() {
    blackout();
    dmx_.close();
    outputEnabled_ = false;
}
void ShowWorkspace::blackout() {
    probeFixture_ = -1; probeUntil_ = 0; colors_.clear(); rawOverrides_.clear();
    clearProbe();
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
        char line[384];
        std::snprintf(line, sizeof(line),
            "[tick] falha 0x%08lx addr=0x%llx rip=0x%llx rva=0x%llx rax=0x%llx rbx=0x%llx rcx=0x%llx rdx=0x%llx rsi=0x%llx rdi=0x%llx rbp=0x%llx rsp=0x%llx\n",
            (unsigned long)rec->ExceptionCode,
            (unsigned long long)(rec->NumberParameters > 1 ? rec->ExceptionInformation[1] : 0),
            (unsigned long long)ctx->Rip,
            (unsigned long long)(self ? (ULONG64)ctx->Rip - (ULONG64)self : 0),
            (unsigned long long)ctx->Rax, (unsigned long long)ctx->Rbx,
            (unsigned long long)ctx->Rcx, (unsigned long long)ctx->Rdx,
            (unsigned long long)ctx->Rsi, (unsigned long long)ctx->Rdi,
            (unsigned long long)ctx->Rbp, (unsigned long long)ctx->Rsp);
        std::fputs(line, stderr);
        // Persistência do fault: sem console (duplo-clique) stderr se perde;
        // o log em %TEMP% permite diagnosticar a recorrência do crash de live.
        if (const char* temp = std::getenv("TEMP")) {
            char path[512];
            if (std::snprintf(path, sizeof(path), "%s\\sole-tick.log", temp)
                    < static_cast<int>(sizeof(path))) {
                if (FILE* log = std::fopen(path, "ab")) {
                    SYSTEMTIME st{};
                    GetLocalTime(&st);
                    std::fprintf(log, "%04u-%02u-%02u %02u:%02u:%02u.%03u %s",
                        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute,
                        st.wSecond, st.wMilliseconds, line);
                    std::fclose(log);
                }
            }
        }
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
        colors_.clear();
        float master = state_.armed() ? state_.outputPercent()/100.0f : 1.0f;
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const int count = int(fixtures_.size());
        int gradCount = 0;
        for (const auto& f : fixtures_) gradCount += f.primaryEffect() == 5;
        int gradRank = 0;
        for (int i = 0; i < count; ++i) {
            const auto& f = fixtures_[i];
            int gradRankForFixture = 0;
            if (f.primaryEffect() == 5) gradRankForFixture = gradRank++;
            FxRgb rgb = combineEffectLayers(f.effects, f.combine, b, now, i, count,
                                            gradRankForFixture, gradCount);
            rgb.r = qBound(0, int(rgb.r * f.fxGain), 255);
            rgb.g = qBound(0, int(rgb.g * f.fxGain), 255);
            rgb.b = qBound(0, int(rgb.b * f.fxGain), 255);
            if (f.fxTint != 0xFFFFFF) {
                rgb.r = qBound(0, rgb.r * int((f.fxTint >> 16) & 255) / 255, 255);
                rgb.g = qBound(0, rgb.g * int((f.fxTint >> 8) & 255) / 255, 255);
                rgb.b = qBound(0, rgb.b * int(f.fxTint & 255) / 255, 255);
            }
            colors_[f.id] = scaled(QColor(rgb.r, rgb.g, rgb.b), master);
        }
    }
    std::vector<QColor> preview;
    for (const auto& f : fixtures_) preview.push_back(colors_.value(f.id, QColor(0,0,0)));
    if (probeFixture_ < 0) preview_(preview);
    if (state_.armed() || probeFixture_ >= 0 || probeActive_) dmx_.frame(frame());
    else dmx_.frame({});
}

void ShowWorkspace::fixtures() {
    QDialog dialog(parent_);
    dialog.setWindowTitle("Fixtures / Patch DMX");
    auto* layout = scrollableDialogLayout(dialog);
    fitDialogToScreen(dialog, QSize(580, 420));
    auto* search = new QLineEdit;
    search->setPlaceholderText("Buscar por nome, endereço DMX ou canais…");
    search->setClearButtonEnabled(true);
    layout->addWidget(search);
    auto* list = new QListWidget; layout->addWidget(list);
    auto* occupancy = new QLabel; occupancy->setWordWrap(true); layout->addWidget(occupancy);
    auto fixtureIndexForCurrent = [&] {
        const auto* item = list->currentItem();
        if (!item) return -1;
        const QString selectedId = item->data(Qt::UserRole).toString();
        for (int i = 0; i < int(fixtures_.size()); ++i)
            if (fixtures_[std::size_t(i)].id == selectedId) return i;
        return -1;
    };
    auto fill = [&](const QString& preferredId = QString{}) {
        QString selectedId = preferredId;
        if (selectedId.isEmpty() && list->currentItem())
            selectedId = list->currentItem()->data(Qt::UserRole).toString();
        list->clear();
        const QString query = search->text().trimmed();
        for (const auto& f : fixtures_) {
            const QString entry = QString("%1   ·   %2   ·   %3 canais")
                .arg(f.address, 3, 10, QLatin1Char('0')).arg(f.name).arg(f.channels.size());
            if (!query.isEmpty() && !entry.contains(query, Qt::CaseInsensitive)) continue;
            auto* item = new QListWidgetItem(entry);
            item->setData(Qt::UserRole, f.id);
            list->addItem(item);
            if (f.id == selectedId) list->setCurrentItem(item);
        }
        if (!list->currentItem() && list->count() > 0) list->setCurrentRow(0);
        std::array<bool, 512> used{};
        int occupied = 0;
        for (const auto& f : fixtures_) {
            if (f.address < 1 || f.channels.empty()) continue;
            for (int c = 0; c < int(f.channels.size()) && f.address - 1 + c < 512; ++c) {
                int n = f.address - 1 + c;
                if (n >= 0 && !used[std::size_t(n)]) { used[std::size_t(n)] = true; ++occupied; }
            }
        }
        QString blocks;
        for (int universeBlock = 0; universeBlock < 16; ++universeBlock) {
            blocks += "C" + QString::number(universeBlock * 32 + 1).rightJustified(3, '0') + "-";
            blocks += QString::number(universeBlock * 32 + 32).rightJustified(3, '0') + " "
                    + QString((universeBlock * 32 + 32 <= 512) ? "■" : "·") + "  ";
            if (universeBlock % 4 == 3) blocks += "\n";
        }
        occupancy->setText(QString("Ocupação DMX: %1/512 canais usados\n%2").arg(occupied).arg(blocks));
    };
    QObject::connect(search, &QLineEdit::textChanged, &dialog, [&](const QString&) { fill(); });
    auto findFreeAddress = [&](int footprint) {
        for (int address = 1; address + footprint - 1 <= 512; ++address) {
            const bool free = std::none_of(fixtures_.begin(), fixtures_.end(), [&](const ShowFixture& other) {
                return address < other.address + int(other.channels.size())
                    && address + footprint > other.address;
            });
            if (free) return address;
        }
        return 0;
    };
    auto* row = new QHBoxLayout; layout->addLayout(row);
    auto* add = button(row, "Adicionar");
    auto* edit = button(row, "Editar");
    auto* clone = button(row, "Duplicar");
    auto* remove = button(row, "Remover");
    auto* importProfile = button(row, "Importar perfil");
    auto* exportProfile = button(row, "Exportar perfil");
    auto editFixture = [&](ShowFixture& f) {
        QDialog editor(&dialog); editor.setWindowTitle("Perfil e canais");
        auto* body = scrollableDialogLayout(editor);
        fitDialogToScreen(editor, QSize(510, 500));
        auto* form = new QFormLayout; body->addLayout(form);
        auto* preset = new QComboBox;
        preset->addItem("Perfil personalizado");
        preset->addItem("PAR LED RGBW 7 canais");
        preset->addItem("PAR LED RGB 7 canais");
        preset->addItem("MiniMen MMT155 9 canais");
        preset->addItem("Moving Head genérico");
        form->addRow("Modelo inicial", preset);
        auto* name = new QLineEdit(f.name); form->addRow("Nome / modelo", name);
        auto* address = new QSpinBox; address->setRange(1, 512); address->setValue(f.address);
        form->addRow("Endereço inicial", address);
        auto* count = new QSpinBox; count->setRange(1, 512); count->setValue(int(f.channels.size()));
        form->addRow("Modo / canais", count);
        auto* mapPreview = new QLabel;
        mapPreview->setWordWrap(true);
        mapPreview->setTextFormat(Qt::RichText);
        mapPreview->setObjectName("patchMapPreview");
        body->addWidget(mapPreview);
        auto* table = new QTableWidget(0, 4);
        table->setHorizontalHeaderLabels({"Canal", "Função", "Reação", "Valor aberto"});
        table->setAlternatingRowColors(true);
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        body->addWidget(table);
        std::vector<ShowChannel> channels = f.channels;
        auto updateMapPreview = [&] {
            const int first = address->value();
            const int last = first + count->value() - 1;
            QStringList channelMap;
            for (int i = 0; i < int(channels.size()); ++i)
                channelMap << QString("C%1: %2").arg(i + 1).arg(channels[std::size_t(i)].role.toHtmlEscaped());
            QString status;
            if (last > 512) {
                status = QString("<span style='color:#ff6b6b'><b>Intervalo inválido:</b> DMX %1–%2 excede o universo 1–512.</span>")
                    .arg(first).arg(last);
            } else {
                QStringList overlaps;
                for (const auto& otherFixture : fixtures_) {
                    if (otherFixture.id == f.id) continue;
                    const int otherFirst = otherFixture.address;
                    const int otherLast = otherFirst + int(otherFixture.channels.size()) - 1;
                    if (first <= otherLast && otherFirst <= last)
                        overlaps << QString("%1 (DMX %2–%3)").arg(otherFixture.name.toHtmlEscaped())
                            .arg(otherFirst).arg(otherLast);
                }
                status = overlaps.isEmpty()
                    ? QString("<span style='color:#58d68d'><b>Faixa livre:</b> DMX %1–%2 (%3 canais).</span>")
                        .arg(first).arg(last).arg(count->value())
                    : QString("<span style='color:#ff6b6b'><b>Sobreposição:</b> DMX %1–%2 conflita com %3.</span>")
                        .arg(first).arg(last).arg(overlaps.join(", "));
            }
            mapPreview->setText(status + "<br><b>Mapa:</b> " + channelMap.join("  ·  "));
        };
        auto rebuild = [&] {
            channels.resize(count->value());
            table->setRowCount(count->value());
            for (int i = 0; i < count->value(); ++i) {
                auto* n = new QTableWidgetItem(QString::number(i+1));
                n->setFlags(n->flags() & ~Qt::ItemIsEditable); table->setItem(i, 0, n);
                auto* role = new QComboBox; role->addItems(roles); role->setCurrentText(channels[i].role);
                table->setCellWidget(i, 1, role);
                auto* reaction = new QComboBox;
                reaction->addItems({"Efeito do fixture", "LOW", "MID", "HI", "Mix LOW/MID/HI"});
                reaction->setCurrentIndex(int(channels[i].audioSource));
                reaction->setToolTip("Efeito do fixture mantém o comportamento atual. LOW/MID/HI/Mix levam a banda diretamente a este canal DMX.");
                table->setCellWidget(i, 2, reaction);
                auto* idle = new QSpinBox; idle->setRange(0, 255); idle->setValue(channels[i].idle);
                table->setCellWidget(i, 3, idle);
                QObject::connect(role, &QComboBox::currentTextChanged, &editor, [&, i](const QString& r) {
                    channels[std::size_t(i)].role = r;
                    updateMapPreview();
                });
                QObject::connect(reaction, &QComboBox::currentIndexChanged, &editor,
                    [&, i](int source) { channels[std::size_t(i)].audioSource = sole::AudioBandSource(source); });
                QObject::connect(idle, &QSpinBox::valueChanged, &editor, [&, i](int v) { channels[i].idle = v; });
            }
            updateMapPreview();
        };
        rebuild();
        QObject::connect(address, &QSpinBox::valueChanged, &editor, [&](int) { updateMapPreview(); });
        QObject::connect(preset, &QComboBox::currentIndexChanged, &editor, [&](int index) {
            if (index == 0) return;
            if (index == 1) {
                name->setText("PAR LED RGBW 7 canais");
                count->setValue(7);
                channels = {{dimmer,0},{unknown,0},{programa,0},{unknown,0},{red,0},{green,0},{strobo,0}};
                QMessageBox::information(&editor, "Perfil", "Mapa RGBW 7 canais selecionado: a ordem C1-C7 corresponde ao PAR4 validado pela sonda.");
            } else if (index == 2) {
                name->setText("PAR LED RGB 7 canais");
                count->setValue(7);
                channels = {{dimmer,0},{red,0},{green,0},{blue,0},{unknown,0},{unknown,0},{unknown,0}};
                QMessageBox::information(&editor, "Perfil", "Mapa RGB 7 canais iniciado como hipótese. Confirme fisicamente antes de declarar o perfil validado.");
            } else if (index == 3) {
                name->setText("MiniMen MMT155");
                count->setValue(9);
                channels = {{dimmer,0},{red,0},{green,0},{blue,0},{white,0},{unknown,0},{strobo,0},{unknown,0},{unknown,0}};
            } else {
                name->setText("Moving Head genérico");
                count->setValue(16);
                channels.assign(16, {unknown,0});
                channels[0] = {dimmer,0};
                channels[1] = {red,0}; channels[2] = {green,0}; channels[3] = {blue,0};
                QMessageBox::information(&editor, "Perfil", "Moving Head genérico criado sem atribuição presumida adicional. Identifique os canais pela sonda.");
            }
            rebuild();
        });
        QObject::connect(count, &QSpinBox::valueChanged, &editor, [&](int) { rebuild(); });
        body->addWidget(new QLabel("Valor aberto é usado no obturador e em Outro. 'Programa' fica em 0 no controle por cor para não ativar o modo programa. Consulte a tabela DMX do aparelho."));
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
        if (index < 0) fixtures_.push_back(f); else fixtures_[std::size_t(index)] = f;
        QString reason;
        if (!validPatch(&reason)) {
            fixtures_ = old; QMessageBox::warning(&dialog, "Patch", reason); return;
        }
        changed();
        if (!search->text().isEmpty()) search->clear();
        fill(f.id);
    };
    connect(add, &QPushButton::clicked, &dialog, [&] {
        const int address = findFreeAddress(7);
        if (address == 0) {
            QMessageBox::information(&dialog, "Patch cheio", "Não há espaço contínuo para um fixture de 7 canais neste universo.");
            return;
        }
        ShowFixture f{id(), "Novo PAR", address, std::vector<ShowChannel>(7)};
        if (editFixture(f)) commit(f, -1);
    });
    connect(edit, &QPushButton::clicked, &dialog, [&] {
        int i = fixtureIndexForCurrent(); if (i < 0) return;
        auto f = fixtures_[i]; if (editFixture(f)) commit(f, i);
    });
    connect(clone, &QPushButton::clicked, &dialog, [&] {
        int i = fixtureIndexForCurrent(); if (i < 0) return;
        auto f = fixtures_[std::size_t(i)];
        const int address = findFreeAddress(int(f.channels.size()));
        if (address == 0) {
            QMessageBox::information(&dialog, "Patch cheio", "Não há espaço contínuo para duplicar este fixture no universo.");
            return;
        }
        f.id = id(); f.name += " / cópia"; f.address = address;
        if (editFixture(f)) commit(f, -1);
    });
    connect(importProfile, &QPushButton::clicked, &dialog, [&] {
        QString path = QFileDialog::getOpenFileName(&dialog, "Importar perfil S0LE", {}, "Perfis S0LE (*.json)");
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(&dialog, "Perfil", "Não foi possível abrir o perfil."); return;
        }
        FixtureProfileData profile;
        QString profileError;
        if (!parseFixtureProfile(file.readAll(), roles, profile, profileError)) {
            QMessageBox::warning(&dialog, "Perfil inválido", profileError); return;
        }
        std::vector<ShowChannel> channels;
        channels.reserve(profile.channels.size());
        for (const auto& channel : profile.channels)
            channels.push_back({channel.role, channel.idle, sole::AudioBandSource(channel.audioSource)});
        const int address = findFreeAddress(int(channels.size()));
        if (address == 0) {
            QMessageBox::warning(&dialog, "Perfil", "Não há espaço no universo DMX para este perfil."); return;
        }
        ShowFixture f{id(), profile.name, address, channels};
        if (editFixture(f)) commit(f, -1);
    });
    connect(exportProfile, &QPushButton::clicked, &dialog, [&] {
        int i = fixtureIndexForCurrent();
        if (i < 0) { QMessageBox::information(&dialog, "Perfil", "Selecione um fixture para exportar."); return; }
        QString path = QFileDialog::getSaveFileName(&dialog, "Exportar perfil", fixtures_[std::size_t(i)].name + ".json", "Perfis S0LE (*.json)");
        if (path.isEmpty()) return;
        if (!path.endsWith(".json", Qt::CaseInsensitive)) path += ".json";
        QJsonArray channels;
        for (const auto& c : fixtures_[std::size_t(i)].channels)
            channels.append(QJsonObject{{"role", c.role}, {"idle", c.idle},
                                        {"audioSource", int(c.audioSource)}});
        QJsonObject root{{"format","S0LE fixture profile"},{"version",1},{"name",fixtures_[std::size_t(i)].name},{"channels",channels}};
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(root).toJson()) < 0 || !file.commit())
            QMessageBox::warning(&dialog, "Perfil", "Não foi possível exportar o perfil.");
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        int i = fixtureIndexForCurrent(); if (i < 0) return;
        if (QMessageBox::question(&dialog, "Remover fixture", "Remover este aparelho do patch?") != QMessageBox::Yes) return;
        QString key = fixtures_[std::size_t(i)].id;
        fixtures_.erase(fixtures_.begin()+i);
        for (auto& s : scenes_) { s.colors.remove(key); s.values.remove(key); }
        colors_.remove(key); rawOverrides_.remove(key); faderLevels_.remove(key);
        probeFixture_ = -1; changed(); fill();
    });
    auto* probe = new QPushButton("Sonda manual / identificar canais"); layout->addWidget(probe);
    auto* copy = new QPushButton("Copiar funções de outro perfil"); layout->addWidget(copy);
    connect(copy, &QPushButton::clicked, &dialog, [&] {
        int target = fixtureIndexForCurrent(); if (target < 0) return;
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
        QDialog p(&dialog); p.setWindowTitle("Sonda manual DMX");
        auto* body = scrollableDialogLayout(p);
        fitDialogToScreen(p, QSize(410, 340));
        body->addWidget(new QLabel("Observe o aparelho e registre a função de cada canal."));
        auto* fixture = new QComboBox;
        for (const auto& f : fixtures_) fixture->addItem(f.name, f.id);
        const int selectedFixture = fixture->findData(list->currentItem()
            ? list->currentItem()->data(Qt::UserRole) : QVariant{});
        fixture->setCurrentIndex(qMax(0, selectedFixture)); body->addWidget(fixture);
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
    QDialog dialog(parent_); dialog.setWindowTitle("Cenas / editor");
    auto* layout = scrollableDialogLayout(dialog);
    fitDialogToScreen(dialog, QSize(570, 420));
    auto* list = new QListWidget; layout->addWidget(list);
    auto* name = new QLineEdit; name->setPlaceholderText("Nome da cena"); layout->addWidget(name);
    auto* table = new QTableWidget(int(fixtures_.size()), 2);
    table->setHorizontalHeaderLabels({"Fixture", "Cor"});
    table->setAlternatingRowColors(true);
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
        const QString n = name->text().trimmed();
        if (n.isEmpty()) {
            QMessageBox::warning(&dialog, "Cena", "Informe um nome para a cena.");
            return;
        }
        const int i = list->currentRow();
        for (int j = 0; j < int(scenes_.size()); ++j) {
            if (j != i && scenes_[j].name.compare(n, Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(&dialog, "Cena", "Já existe uma cena com esse nome.");
                return;
            }
        }
        if (i < 0) scenes_.push_back({n,draft,draftValues});
        else {
            const QString oldName = scenes_[i].name;
            scenes_[i] = {n,draft,draftValues};
            for (auto& cue : cues_)
                if (cue.sceneName == oldName) cue.sceneName = n;
        }
        changed(); fill();
    });
    connect(play, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow(); if (i < 0) return;
        audioFollow_ = false; rawOverrides_ = scenes_[i].values; colors_ = scenes_[i].colors;
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow(); if (i < 0) return;
        if (QMessageBox::question(&dialog, "Excluir cena", "Excluir a cena selecionada?") != QMessageBox::Yes) return;
        QString removedName = scenes_[i].name;
        scenes_.erase(scenes_.begin()+i);
        cues_.erase(std::remove_if(cues_.begin(), cues_.end(), [&](const ShowCue& cue) {
            return cue.sceneName == removedName;
        }), cues_.end());
        changed(); fill();
    });
    auto* note = new QLabel("Para saída física, autorize a interface e arme o controle com intensidade acima de zero.");
    note->setWordWrap(true); layout->addWidget(note);
    auto* close = new QPushButton("Fechar"); layout->addWidget(close);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    fill(); display(); dialog.exec();
}

void ShowWorkspace::timeline() {
    QDialog dialog(parent_);
    dialog.setWindowTitle("Timeline / Cues");
    auto* layout = scrollableDialogLayout(dialog);
    fitDialogToScreen(dialog, QSize(760, 500));

    auto* audioRow = new QHBoxLayout;
    auto* audioFile = new QLineEdit(timelineAudioFile_);
    audioFile->setPlaceholderText("WAV reproduzível; MP3 fica como referência do projeto");
    audioFile->setReadOnly(true);
    auto* importAudio = new QPushButton("Selecionar MP3/WAV");
    audioRow->addWidget(new QLabel("Áudio"));
    audioRow->addWidget(audioFile, 1);
    audioRow->addWidget(importAudio);
    layout->addLayout(audioRow);
    auto* waveform = new WaveformView;
    auto* waveformStatus = new QLabel;
    waveformStatus->setWordWrap(true);
    layout->addWidget(waveform);
    auto* waveformLegend = new QLabel("Ciano: beats  •  Magenta: cues (arraste para mover)  •  Branco: posição");
    waveformLegend->setWordWrap(true);
    layout->addWidget(waveformLegend);
    layout->addWidget(waveformStatus);
    qint64 audioDurationMs = 0;
    auto showWaveform = [waveform, waveformStatus, &dialog, audioFile, &audioDurationMs](const QString& path) {
        waveform->setPeaks({});
        audioDurationMs = 0;
        waveform->setDuration(10000);
        if (path.isEmpty()) {
            waveformStatus->setText("Nenhum áudio selecionado. Play executa apenas os cues.");
            return;
        }
        if (!QFileInfo::exists(path)) {
            waveformStatus->setText("Arquivo não encontrado. A referência permanece no projeto.");
            return;
        }
        if (QFileInfo(path).suffix().compare("wav", Qt::CaseInsensitive) != 0) {
            waveformStatus->setText("MP3 selecionado: referência salva; waveform e reprodução não disponíveis.");
            return;
        }
        waveformStatus->setText("Analisando waveform WAV…");
        auto* watcher = new QFutureWatcher<WaveformLoadResult>(&dialog);
        QObject::connect(watcher, &QFutureWatcher<WaveformLoadResult>::finished, &dialog,
            [watcher, waveform, waveformStatus, audioFile, &audioDurationMs] {
                const auto result = watcher->result();
                watcher->deleteLater();
                if (audioFile->text() != result.path) return;
                if (!result.loaded) {
                    waveformStatus->setText("Não foi possível gerar waveform: " + QString::fromStdString(result.error));
                    return;
                }
                audioDurationMs = result.waveform.durationMs;
                waveform->setPeaks(result.waveform.peaks);
                waveform->setDuration(qMax<qint64>(10000, audioDurationMs));
                waveformStatus->setText(QString("WAV • %1 Hz • %2:%3 • Play usa a saída padrão; sincroniza cues, não a análise WASAPI")
                    .arg(result.waveform.sampleRate)
                    .arg(result.waveform.durationMs / 60000)
                    .arg((result.waveform.durationMs / 1000) % 60, 2, 10, QLatin1Char('0')));
            });
        watcher->setFuture(QtConcurrent::run([path] {
            WaveformLoadResult result;
            result.path = path;
            result.loaded = sole::loadWavWaveform(std::filesystem::path(path.toStdWString()),
                                                   result.waveform, result.error);
            return result;
        }));
    };
    showWaveform(timelineAudioFile_);

    auto* controls = new QHBoxLayout;
    auto* bpm = new QSpinBox;
    bpm->setRange(1, 300); bpm->setValue(timelineBpm_); bpm->setPrefix("BPM ");
    auto* tapTempo = new QPushButton("Tap Tempo");
    tapTempo->setToolTip("Marque alguns tempos para estimar o BPM pela mediana dos intervalos.");
    auto* snapToBeat = new QCheckBox("Snap ao beat");
    snapToBeat->setChecked(timelineSnapToBeat_);
    snapToBeat->setToolTip("Ajusta o timestamp do cue ao beat mais próximo ao salvar.");
    auto* tapStatus = new QLabel("Tap Tempo: aguardando toques");
    auto* loop = new QCheckBox("Loop");
    auto* play = new QPushButton("Play");
    auto* pause = new QPushButton("Pause");
    auto* stop = new QPushButton("Stop");
    controls->addWidget(bpm); controls->addWidget(tapTempo); controls->addWidget(snapToBeat);
    controls->addWidget(loop);
    controls->addWidget(play); controls->addWidget(pause); controls->addWidget(stop);
    layout->addLayout(controls);
    layout->addWidget(tapStatus);
    auto* playbackPosition = new QLabel("Parado");
    layout->addWidget(playbackPosition);

    auto* table = new QTableWidget(0, 4);
    table->setHorizontalHeaderLabels({"Tempo", "Cue", "Cena", "Duração"});
    table->setAlternatingRowColors(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(table, 1);

    auto fill = [&] {
        std::stable_sort(cues_.begin(), cues_.end(), [](const ShowCue& a, const ShowCue& b) {
            return a.timestampMs < b.timestampMs;
        });
        std::vector<qint64> cueTimes;
        qint64 cueEndMs = 0;
        for (const auto& cue : cues_) {
            cueTimes.push_back(cue.timestampMs);
            cueEndMs = qMax(cueEndMs, cue.timestampMs + cue.durationMs);
        }
        waveform->setTimeline(qMax<qint64>(10000, qMax(audioDurationMs, cueEndMs)), bpm->value(), std::move(cueTimes));
        table->setRowCount(int(cues_.size()));
        for (int i = 0; i < int(cues_.size()); ++i) {
            const auto& cue = cues_[i];
            table->setItem(i, 0, new QTableWidgetItem(QString("%1:%2.%3")
                .arg(cue.timestampMs / 60000)
                .arg((cue.timestampMs / 1000) % 60, 2, 10, QLatin1Char('0'))
                .arg((cue.timestampMs / 100) % 10)));
            table->setItem(i, 1, new QTableWidgetItem(cue.name));
            table->setItem(i, 2, new QTableWidgetItem(cue.sceneName));
            table->setItem(i, 3, new QTableWidgetItem(QString::number(cue.durationMs / 1000.0, 'f', 1) + " s"));
        }
    };

    auto* row = new QHBoxLayout;
    auto* add = new QPushButton("Adicionar cue");
    auto* edit = new QPushButton("Editar cue");
    auto* remove = new QPushButton("Excluir cue");
    row->addWidget(add); row->addWidget(edit); row->addWidget(remove);
    layout->addLayout(row);

    waveform->setCueMoveHandler([&](std::size_t index, qint64 timestampMs, bool finished) {
        if (index >= cues_.size()) return qint64(0);
        qint64 snapped = timestampMs;
        if (snapToBeat->isChecked())
            snapped = sole::snapCueTimestampMs(std::uint32_t(timestampMs), bpm->value());
        cues_[index].timestampMs = snapped;
        if (finished) {
            const QString cueName = cues_[index].name;
            const bool snappedToBeat = snapToBeat->isChecked();
            changed();
            fill();
            waveformStatus->setText(QString("Cue %1 reposicionado em %2 ms%3.")
                .arg(cueName).arg(snapped)
                .arg(snappedToBeat ? " com snap ao beat" : ""));
        }
        return snapped;
    });

    auto editCue = [&](ShowCue cue) {
        QDialog editor(&dialog);
        editor.setWindowTitle("Cue");
        auto* form = new QFormLayout(&editor);
        auto* name = new QLineEdit(cue.name);
        auto* timestamp = new QSpinBox;
        timestamp->setRange(0, 3600000); timestamp->setValue(int(cue.timestampMs));
        timestamp->setSuffix(" ms");
        auto* duration = new QSpinBox;
        duration->setRange(0, 3600000); duration->setValue(cue.durationMs); duration->setSuffix(" ms");
        auto* scene = new QComboBox;
        for (const auto& item : scenes_) scene->addItem(item.name);
        if (!cue.sceneName.isEmpty()) scene->setCurrentText(cue.sceneName);
        if (scene->count() == 0) {
            QMessageBox::warning(&dialog, "Timeline", "Crie uma cena antes de adicionar cues.");
            return false;
        }
        form->addRow("Nome", name); form->addRow("Timestamp", timestamp);
        if (snapToBeat->isChecked())
            form->addRow("Snap", new QLabel("Ao salvar, aproxima o timestamp ao beat mais próximo."));
        form->addRow("Duração", duration); form->addRow("Cena", scene);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &editor, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &editor, &QDialog::reject);
        if (editor.exec() != QDialog::Accepted) return false;
        cue.name = name->text().trimmed().isEmpty() ? "Cue" : name->text().trimmed();
        cue.timestampMs = timestamp->value();
        if (snapToBeat->isChecked())
            cue.timestampMs = sole::snapCueTimestampMs(std::uint32_t(cue.timestampMs), bpm->value());
        cue.durationMs = duration->value();
        cue.sceneName = scene->currentText();
        cues_.push_back(cue);
        changed(); fill();
        return true;
    };

    QObject::connect(importAudio, &QPushButton::clicked, &dialog, [&] {
        QString path = QFileDialog::getOpenFileName(&dialog, "Referenciar áudio", timelineAudioFile_, "Áudio (*.mp3 *.wav)");
        if (path.isEmpty()) return;
        timelineAudioFile_ = path;
        audioFile->setText(path);
        showWaveform(path);
        changed();
    });
    QObject::connect(bpm, &QSpinBox::valueChanged, &dialog, [&](int value) {
        timelineBpm_ = value;
        std::vector<qint64> cueTimes;
        for (const auto& cue : cues_) cueTimes.push_back(cue.timestampMs);
        qint64 cueEndMs = 0;
        for (const auto& cue : cues_) cueEndMs = qMax(cueEndMs, cue.timestampMs + cue.durationMs);
        waveform->setTimeline(qMax<qint64>(10000, qMax(audioDurationMs, cueEndMs)), value, std::move(cueTimes));
        changed();
    });
    QObject::connect(snapToBeat, &QCheckBox::toggled, &dialog, [&](bool enabled) {
        timelineSnapToBeat_ = enabled; changed();
    });
    std::vector<std::uint32_t> tapIntervals;
    QElapsedTimer tapClock;
    QObject::connect(tapTempo, &QPushButton::clicked, &dialog, [&] {
        if (!tapClock.isValid()) {
            tapClock.start();
            tapStatus->setText("Tap Tempo: marque o próximo beat");
            return;
        }
        const auto interval = std::uint32_t(tapClock.restart());
        if (interval < 250 || interval > 2000) {
            tapIntervals.clear();
            tapStatus->setText("Intervalo fora de 250–2000 ms; marque novamente.");
            return;
        }
        tapIntervals.push_back(interval);
        if (tapIntervals.size() > 8)
            tapIntervals.erase(tapIntervals.begin());
        const int estimate = sole::bpmFromTapIntervals(tapIntervals);
        if (estimate > 0) {
            bpm->setValue(estimate);
            tapStatus->setText(QString("Tap Tempo: %1 BPM • mediana de %2 intervalos")
                .arg(estimate).arg(tapIntervals.size()));
        }
    });

    QObject::connect(add, &QPushButton::clicked, &dialog, [&] { editCue({"Cue", {}, 0, 1000}); });
    QObject::connect(edit, &QPushButton::clicked, &dialog, [&] {
        int i = table->currentRow(); if (i < 0 || i >= int(cues_.size())) return;
        ShowCue cue = cues_[i]; cues_.erase(cues_.begin() + i); if (!editCue(cue)) { cues_.insert(cues_.begin() + i, cue); fill(); }
    });
    QObject::connect(remove, &QPushButton::clicked, &dialog, [&] {
        int i = table->currentRow(); if (i < 0 || i >= int(cues_.size())) return;
        cues_.erase(cues_.begin() + i); changed(); fill();
    });

    QMap<QString, std::vector<int>> fadeFromValues, fadeTargetValues;
    QMap<QString, QColor> fadeFromColors, fadeTargetColors;
    qint64 fadeStartMs = 0;
    int fadeDurationMs = 0;
    bool fadeActive = false;
    auto valuesForScene = [this](const ShowFixture& fixture, const ShowScene& scene) {
        std::vector<int> values(fixture.channels.size(), 0);
        const auto direct = scene.values.constFind(fixture.id);
        if (direct != scene.values.constEnd()) {
            for (std::size_t i = 0; i < values.size() && i < direct.value().size(); ++i)
                values[i] = qBound(0, direct.value()[i], 255);
            return values;
        }
        const QColor color = scene.colors.value(fixture.id, QColor(0, 0, 0));
        const bool lit = color.red() || color.green() || color.blue();
        const bool hasWhite = std::any_of(fixture.channels.begin(), fixture.channels.end(),
            [](const ShowChannel& channel) { return channel.role == white; });
        const int whiteValue = hasWhite ? qMin(color.red(), qMin(color.green(), color.blue())) : 0;
        for (std::size_t i = 0; i < fixture.channels.size(); ++i) {
            const auto& channel = fixture.channels[i];
            if (channel.role == red) values[i] = color.red() - whiteValue;
            else if (channel.role == green) values[i] = color.green() - whiteValue;
            else if (channel.role == blue) values[i] = color.blue() - whiteValue;
            else if (channel.role == white) values[i] = whiteValue;
            else if (channel.role == dimmer) values[i] = lit ? 255 : 0;
            else if ((channel.role == shutter || channel.role == strobo || channel.role == other) && lit)
                values[i] = channel.idle;
        }
        return values;
    };
    auto advanceFade = [&](qint64 atMs) {
        if (!fadeActive) return;
        const qint64 fadeElapsed = qMax<qint64>(0, atMs - fadeStartMs);
        if (fadeDurationMs <= 0 || fadeElapsed >= fadeDurationMs) {
            rawOverrides_ = fadeTargetValues;
            colors_ = fadeTargetColors;
            fadeActive = false;
            return;
        }
        for (const auto& fixture : fixtures_) {
            rawOverrides_[fixture.id] = sole::interpolateCueValues(
                fadeFromValues.value(fixture.id), fadeTargetValues.value(fixture.id),
                fadeElapsed, fadeDurationMs);
            const QColor from = fadeFromColors.value(fixture.id, QColor(0, 0, 0));
            const QColor to = fadeTargetColors.value(fixture.id, QColor(0, 0, 0));
            const double progress = double(fadeElapsed) / fadeDurationMs;
            auto blend = [progress](int a, int b) {
                return qBound(0, int(std::lround(a + (b - a) * progress)), 255);
            };
            colors_[fixture.id] = QColor(blend(from.red(), to.red()), blend(from.green(), to.green()),
                                         blend(from.blue(), to.blue()));
        }
    };

    QElapsedTimer clock;
    QTimer timelineTimer;
    bool playing = false, paused = false, playbackMode = false;
    qint64 elapsed = 0, lastPlaybackPosition = -1;
    std::vector<bool> fired;
    timelineTimer.setInterval(40);

    auto setEditingEnabled = [&](bool enabled) {
        importAudio->setEnabled(enabled);
        add->setEnabled(enabled); edit->setEnabled(enabled); remove->setEnabled(enabled);
        bpm->setEnabled(enabled); tapTempo->setEnabled(enabled); snapToBeat->setEnabled(enabled);
        waveform->setCueEditingEnabled(enabled);
        waveform->setCursor(Qt::ArrowCursor);
    };
    auto stopTimeline = [&] {
        timelineTimer.stop();
        wavPlayback_.stop();
        playing = false; paused = false; playbackMode = false;
        elapsed = 0; lastPlaybackPosition = -1; fadeActive = false;
        followAudio();
        setEditingEnabled(true);
        playbackPosition->setText("Parado");
        waveform->setPlayhead(0);
        pause->setEnabled(true); stop->setEnabled(false);
    };

    QObject::connect(loop, &QCheckBox::toggled, &dialog, [&](bool enabled) {
        wavPlayback_.setLoop(enabled);
    });
    QObject::connect(play, &QPushButton::clicked, &dialog, [&] {
        const bool hasWav = QFileInfo(timelineAudioFile_).suffix().compare("wav", Qt::CaseInsensitive) == 0;
        if (!playing && cues_.empty() && !hasWav) {
            waveformStatus->setText("Adicione ao menos um cue ou selecione um WAV antes de iniciar.");
            return;
        }
        if (playing && paused) {
            paused = false;
            if (playbackMode) wavPlayback_.resume(); else clock.start();
        } else if (!playing) {
            elapsed = 0; fired.assign(cues_.size(), false); clock.start();
            lastPlaybackPosition = -1;
            playbackMode = QFileInfo(timelineAudioFile_).suffix().compare("wav", Qt::CaseInsensitive) == 0;
            if (playbackMode) {
                wavPlayback_.play(timelineAudioFile_.toStdWString(), loop->isChecked());
                waveformStatus->setText("Iniciando reprodução WAV pela saída padrão…");
            } else if (!timelineAudioFile_.isEmpty()) {
                waveformStatus->setText("MP3 permanece como referência; Play executará apenas os cues.");
            }
            paused = false;
            setEditingEnabled(false);
        }
        playing = true;
        stop->setEnabled(true); timelineTimer.start();
    });
    QObject::connect(pause, &QPushButton::clicked, &dialog, [&] {
        if (!playing) return;
        if (!paused) {
            if (playbackMode) wavPlayback_.pause(); else elapsed += clock.elapsed();
            paused = true; timelineTimer.stop();
            playbackPosition->setText("Pausado");
        } else {
            paused = false;
            if (playbackMode) wavPlayback_.resume(); else clock.start();
            playbackPosition->setText("Retomando…");
            timelineTimer.start();
        }
    });
    QObject::connect(stop, &QPushButton::clicked, &dialog, stopTimeline);

    QObject::connect(&timelineTimer, &QTimer::timeout, &dialog, [&] {
        if (paused) return;
        const auto playbackStatus = wavPlayback_.status();
        if (playbackMode && playbackStatus == WasapiPlayback::Status::Failed) {
            const QString error = QString::fromStdString(wavPlayback_.error());
            stopTimeline();
            waveformStatus->setText("Falha na reprodução WAV: " + error);
            return;
        }
        qint64 now = playbackMode ? qint64(wavPlayback_.positionMs())
                                  : elapsed + (clock.isValid() ? clock.elapsed() : 0);
        if (playbackMode && lastPlaybackPosition >= 0 && now < lastPlaybackPosition) {
            fired.assign(cues_.size(), false);
            fadeActive = false;
        }
        lastPlaybackPosition = playbackMode ? now : -1;
        const QString playbackState = playbackMode
            ? (playbackStatus == WasapiPlayback::Status::Paused ? "Pausado" : "Reproduzindo WAV")
            : (paused ? "Pausado" : "Reproduzindo cues");
        waveform->setPlayhead(now);
        playbackPosition->setText(QString("%1:%2.%3 • %4")
            .arg(now / 60000)
            .arg((now / 1000) % 60, 2, 10, QLatin1Char('0'))
            .arg((now / 100) % 10)
            .arg(playbackState));
        for (std::size_t i = 0; i < cues_.size(); ++i) {
            const auto& cue = cues_[i];
            if (i < fired.size() && !fired[i] && cue.timestampMs <= now) {
                fired[i] = true;
                auto scene = std::find_if(scenes_.begin(), scenes_.end(),
                    [&](const ShowScene& item) { return item.name == cue.sceneName; });
                if (scene == scenes_.end()) continue;
                advanceFade(cue.timestampMs);
                fadeFromValues.clear();
                fadeTargetValues.clear();
                for (const auto& fixture : fixtures_) {
                    fadeFromValues.insert(fixture.id, rawValues(fixture.id));
                    fadeTargetValues.insert(fixture.id, valuesForScene(fixture, *scene));
                }
                fadeFromColors = colors_;
                fadeTargetColors = scene->colors;
                fadeStartMs = cue.timestampMs;
                fadeDurationMs = cue.durationMs;
                audioFollow_ = false;
                fadeActive = true;
                advanceFade(cue.timestampMs);
            }
        }
        advanceFade(now);
        if (playbackMode && playbackStatus == WasapiPlayback::Status::Completed) {
            stopTimeline();
            playbackPosition->setText("Reprodução WAV concluída.");
            waveformStatus->setText("Reprodução WAV concluída.");
            return;
        }
        qint64 total = cues_.empty() ? 0 : cues_.back().timestampMs + cues_.back().durationMs;
        if (!playbackMode && total > 0 && now >= total) {
            if (loop->isChecked()) {
                elapsed = 0; clock.start(); fired.assign(cues_.size(), false);
                fadeActive = false;
            } else {
                stopTimeline();
            }
        }
    });

    stop->setEnabled(false);
    fill(); dialog.exec();
    stopTimeline();
}

void ShowWorkspace::output() {
    QDialog dialog(parent_); dialog.setWindowTitle("Interfaces de saída");
    auto* layout = scrollableDialogLayout(dialog);
    fitDialogToScreen(dialog, QSize(430, 230));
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
    const std::string deviceError = dmx_.error();
    const QString initialStatus = outputEnabled_ ? "Saída ativa."
        : !deviceError.empty() ? QString::fromStdString(deviceError)
        : device->count() == 0 ? "Saída desativada. Nenhuma interface FTDI encontrada."
                               : "Saída desativada.";
    auto* status = new QLabel(initialStatus);
    status->setWordWrap(true); layout->addWidget(status);
    connect(enable, &QPushButton::clicked, &dialog, [&] {
        if (outputEnabled_) {
            outputEnabled_ = false; probeFixture_ = -1; dmx_.close();
            enable->setText("Ativar saída USB"); status->setText("Saída desativada."); return;
        }
        if (device->currentIndex() < 0) {
            const std::string error = dmx_.error();
            status->setText(error.empty()
                ? "Nenhuma interface FTDI encontrada. Verifique a conexão e o driver D2XX."
                : QString::fromStdString(error));
            return;
        }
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
    QDialog dialog(parent_); dialog.setWindowTitle("Ajuda / tutorial Ligth_S0Le.0.1");
    auto* layout = scrollableDialogLayout(dialog);
    fitDialogToScreen(dialog, QSize(720, 640));
    auto* text = new QTextBrowser; layout->addWidget(text);
    text->setOpenExternalLinks(true);
    text->setHtml(R"HTML(
    <h1>Tutorial — Ligth_S0Le.0.1</h1>
    <p>Guia completo e didático. Leia na ordem na primeira vez; depois use como consulta.</p>

    <h2>0. O que este aplicativo faz</h2>
    <p>O S0LE é um controlador de iluminação: ele recebe <b>áudio</b> (microfone/mesa de som),
    <b>cores e valores</b> que você define, e envia <b>dados DMX</b> para os aparelhos de luz
    através de uma interface física (USB ou Art-Net/rede). Pense nele como uma mesa de luz
    simplificada: você "pinta" os fixtures na planta e o app converte isso em sinais DMX.</p>
    <p><b>Regra de ouro de segurança:</b> o app sempre começa <b>desarmado</b> e com a saída
    <b>desativada</b>. Nada chega aos aparelhos até você autorizar a saída e armar o controle.
    A <b>Parada segura</b> desarma e zera tudo na hora.</p>

    <h2>1. Os 3 ingredientes de qualquer espetáculo</h2>
    <ol>
    <li><b>Patch</b> — a lista de aparelhos (fixtures) com endereço DMX e canais. Diz ao app
        "o PAR 1 começa no canal DMX 1 e tem 9 canais".</li>
    <li><b>Fonte de luz</b> — o que gera as cores: cores manuais (cenas/Prévia), valores DMX
        diretos, ou efeitos de áudio reagindo à música.</li>
    <li><b>Saída armada</b> — a interface física autorizada + controle armado + intensidade &gt; 0.
        Sem os três, o app calcula tudo mas envia zeros (segurança).</li>
    </ol>

    <h2>2. Como programar os parâmetros de cada aparelho (passo a passo coerente)</h2>
    <p>Siga esta ordem — cada passo depende do anterior:</p>
    <ol>
    <li><b>Cadastre o aparelho</b>: Espetáculo → Fixtures e patch → Adicionar (ou use a planta:
        Propriedades → + Adicionar). Informe <b>nome/modelo</b>, <b>endereço inicial DMX</b> e
        <b>quantidade de canais</b> do modo do aparelho (confira no manual ou no display dele).</li>
    <li><b>Identifique os canais</b>: abra a <b>Sonda</b> pelo botão no topo ou em
        <b>Painéis ▾ → Sonda</b>. Escolha o aparelho do projeto — endereço e canais vêm
        automaticamente — ou "— Manual —" para digitar endereço/canais de um aparelho
        ainda não cadastrado. Ajuste o valor, clique num canal (C1, C2...) para isolá-lo,
        "Todos os canais" para o conjunto, ou inicie a <b>sequência automática</b>
        (canal sozinho / todos menos o canal / todos acesos) com tempo por etapa.
        A sonda ignora o espetáculo e <b>mantém o último quadro até você mudar</b> —
        exige Art-Net autorizado ou USB DMX ativa. Ao terminar, feche o painel ou
        use "Apagar tudo". Anote a função de cada canal e registre no perfil do aparelho
        (Fixtures → Editar perfis e funções).</li>
    <li><b>Posicione na planta</b>: arraste o aparelho na Composição para representar a
        posição real do show.</li>
    <li><b>Escolha o efeito de áudio</b> (se quiser reação à música): Propriedades →
        "Efeito de áudio" → Aplicar propriedades.</li>
    <li><b>Crie cenas</b> (se quiser cues prontos): Espetáculo → Cenas → nova cena →
        escolha a cor de cada aparelho → Salvar cena.</li>
    <li><b>Ajuste os faders</b> (se quiser níveis individuais): painel Faders.</li>
    <li><b>Ative a saída física</b>: USB DMX ou Art-Net (ver seções 8 e 9).</li>
    <li><b>Arme e ajuste a intensidade</b>: botão Armar + slider de intensidade.</li>
    </ol>
    <p>Erro comum: pular o passo 2 (canais sem função) — o app envia zeros porque não sabe
    qual canal é cor. Outro erro: esquecer que armar/intensidade zeram a cada abertura.</p>

    <h2>3. Barra superior — cada botão</h2>
    <ul>
    <li><b>Dispositivos ○/●</b> — painel de interfaces USB locais: lista portas seriais/USB,
        associa perfis (SL3000, USB DMX genérica, ENTTEC, DMXKing, Lumikit) a cada aparelho
        pelo identificador. Serve para "ensinar" o app qual USB é sua interface.</li>
    <li><b>USB DMX ○/●</b> — ativa/desativa a saída por cabo USB (Open DMX/FTDI). Só envia
        quando armado.</li>
    <li><b>Art-Net ○/●</b> — ativa/desativa a saída por rede (Lumikit e compatíveis Art-Net).</li>
    <li><b>Faders ○/●</b> — abre a faixa de faders de nível por aparelho.</li>
    <li><b>Sonda ○/●</b> — abre a sonda DMX manual para identificar endereços e canais
        dos aparelhos no físico (funciona com Art-Net e USB; ver seção 2, passo 2).</li>
    <li><b>Painéis ▾</b> — menu com os painéis flutuantes: Áudio, Fixtures, Cenas, Faders, Sonda.</li>
    <li><b>Controle ↗</b> — abre o painel flutuante de intensidade/armar (igual ao da base).</li>
    <li><b>Status</b> — mostra DESARMADO/ARMADO. Armado = o app pode transmitir.</li>
    </ul>
    <p>Os painéis flutuantes movem-se arrastando pelo título e fecham no botão ×.
    O rodapé mostra ao vivo: ÁUDIO (capturando?), ART-NET (ativo?), USB DMX (ativo?).</p>

    <h2>4. Intensidade, Armar e Parada segura</h2>
    <ul>
    <li><b>Slider de intensidade</b> — controla o brilho geral de TUDO que é enviado
        (0–100%). É o "master" do show. Valor 0 = tudo apagado mesmo armado.</li>
    <li><b>Armar</b> — autoriza o app a transmitir pelos caminhos ativos (USB/Art-Net).
        Fica disponível uma vez; depois disso o controle está ARMADO até a parada.</li>
    <li><b>Parada segura</b> — desarma, zera a saída e limpa cores/valores. Use sempre
        que terminar ou algo parecer errado. É o botão do pânico.</li>
    </ul>

    <h2>5. Áudio — o que cada coisa faz</h2>
    <p>Menu Configurações → Entrada de áudio… abre o painel:</p>
    <ul>
    <li><b>Combo de entrada</b> — escolhe o que o app "ouve". Prefira a entrada de linha
        da mesa (ex.: "Entrada / Linha (2- MG-XU)") e não o microfone do Windows.</li>
    <li><b>Atualizar entradas</b> — refaz a lista de dispositivos de áudio do Windows.</li>
    <li><b>Iniciar/Parar sincronização local</b> — liga/desliga a captura. Quando ativo,
        os medidores se movem com o som.</li>
    <li><b>Medidores LOW/MID/HI</b> — mostram a energia de graves (20–250 Hz), médios
        (250–2000 Hz) e agudos (2000–12000 Hz). Servem para conferir se o áudio certo
        está chegando.</li>
    </ul>
    <p>Os efeitos de áudio usam esses três medidores para controlar a aparência dos fixtures
    quando <b>Seguir áudio</b> está ligado.</p>

    <h2>6. Controlador MIDI — MIDI Learn</h2>
    <p>Abra Configurações → Entrada de áudio… e role até o grupo <b>Controlador MIDI</b>.
    O Windows enumera entradas MIDI; selecione <b>APC Key 25</b> (ou outra entrada), marque
    <b>Ativar entrada MIDI</b>, escolha um parâmetro e clique em <b>Aprender controle</b>.
    Mova o fader/knob ou pressione o controle que deseja aprender. O status confirma a
    associação; a partir daí esse controle ajusta o parâmetro selecionado.</p>
    <p>Os parâmetros disponíveis são intensidade mestre, ganho geral, ganho LOW/MID/HI,
    suavização e limiar de strobe. São aceitas mensagens Control Change e Note On/Off;
    ao aprender uma tecla/pad, Note On ajusta o valor e Note Off o retorna a zero. Os
    mapeamentos são salvos nas preferências globais deste Windows, não no projeto.
    Para mudar um mapeamento, aprenda novamente o controle. Desmarque <b>Ativar entrada
    MIDI</b> para fechar a entrada.</p>
    <p><b>Limites atuais:</b> o APC Key 25 funciona como entrada MIDI genérica; não existe
    perfil automático, mapeamento de pads para cenas, saída/feedback MIDI ou integração
    especial com APC Key 40. A detecção na lista só confirma que o Windows enumera o
    dispositivo. Confirme a entrada física movendo controles com Learn ativo; não foi
    validada nesta etapa.</p>

    <h2>7. Efeitos de áudio — seleção por fixture</h2>
    <p>Selecione um aparelho na planta e, no painel <b>Propriedades</b>, escolha
    <b>Efeito de áudio</b> e pressione <b>Aplicar propriedades</b>. Cada aparelho pode
    usar seu próprio efeito; a reação depende da captura LOW/MID/HI e de
    <b>Seguir áudio</b> estar ligado. A lista disponível é: Bandas, Pulso, Batida,
    Arco-íris, Perseguição, Degradê, Grave agudo, Respiração, Gradiente, Strobe rítmico,
    Aurora, Fogo, Plasma e Equalizador.</p>
    <p>A tabela de canais do inspector e o editor de perfis também permitem definir a
    origem de reação de cada canal (efeito do fixture, LOW, MID, HI ou mix). Isso é
    independente da escolha do efeito do fixture.</p>
    <p><b>Limite atual:</b> a interface oferece a seleção do efeito por fixture e a reação
    por canal, mas não expõe o editor de camadas, parâmetros, preview ou presets da janela
    avançada de efeitos. Não conte com ajuste desses recursos pela interface nesta versão.</p>

    <h2>8. Cenas — o que são e como usar</h2>
    <p>Uma cena é um "cue" salvo: a cor de cada aparelho + valores DMX diretos opcionais.
    Menu Espetáculo → Cenas:</p>
    <ul>
    <li><b>Nova</b> — limpa para criar do zero.</li>
    <li><b>Lista</b> — selecione uma cena para ver/editar as cores na tabela.</li>
    <li><b>Salvar cena</b> — grava a cena com o nome do campo.</li>
    <li><b>Executar</b> — aplica a cena imediatamente (cores e/ou valores diretos) e pausa globalmente o seguimento de áudio. Use Espetáculo → Seguir áudio para retomar os efeitos reativos.</li>
    <li><b>Excluir</b> — remove a cena.</li>
    </ul>
    <p>Use cenas para momentos do show que não dependem de áudio (abertura, blackout
    cênico, cor fixa de um número).</p>

    <h2>9. Saída USB DMX — SL3000 e interfaces genéricas</h2>
    <p><b>O que é:</b> cabo USB → conversor DMX (FTDI/Open DMX) → luminárias.
    O app fala o protocolo "Open DMX" a 250 kbit/s — o mesmo da SL3000.</p>
    <p><b>Como reconhecer a interface:</b></p>
    <ul>
    <li>No painel <b>Dispositivos</b> ela aparece como porta serial/USB (ex.: "USB Serial
        Port (COM3)", "FT232R"). Interfaces FTDI usam o chip FT232 — o nome do driver
        costuma conter FTDI, USB Serial ou o modelo (SL3000, ENTTEC, DMXKing).</li>
    <li>O LED DMX da interface pisca/acende quando há dados sendo enviados.</li>
    </ul>
    <p><b>Fluxo:</b> 1) Dispositivos → selecione a porta → perfil → Salvar associação.
    2) Botão <b>USB DMX</b> → Ativar saída → confirme. 3) Arme o controle.
    Para desligar: USB DMX → Desativar, ou Parada segura.</p>
    <p><b>Atenção:</b> nem toda USB genérica fala Open DMX — o protocolo varia por
    fabricante. Se a interface não responder, confirme o modo break/mark do modelo
    antes de confiar na saída.</p>

    <h2>10. Saída Art-Net — Lumikit e rede</h2>
    <p><b>O que é:</b> o app envia pacotes UDP "Art-Net" pela rede Ethernet para a
    interface (ex.: Lumikit PRO 2 RDM em 192.168.0.30:6454), que converte em DMX.
    Equivalente ao USB, mas por cabo de rede.</p>
    <p><b>Como reconhecer/configurar a interface:</b></p>
    <ul>
    <li>PC e interface no mesmo range de rede (ex.: PC em 192.168.0.10, Lumikit em
        192.168.0.30). Acesse http://192.168.0.30 no navegador para configurar.</li>
    <li>Na Lumikit: modo "Saída DMX: conector 0" usa o <b>XLR 0</b> como saída
        (XLR 1 é entrada nesse modo). O universo de saída deve ser <b>0</b>.</li>
    <li>O LED Art-Net da interface fica <b>aceso</b> quando recebe sinal e
        <b>piscando</b> quando não recebe.</li>
    </ul>
    <p><b>Fluxo:</b> painel Art-Net → marque o(s) universo(s) → Ativar saída Art-Net →
    confirme → arme o controle. O painel mostra "Composição enviada — N canais ativos".
    <b>Sonda Art-Net (3s)</b> envia um quadro de teste fixo (todos os PARs acesos) —
    use para isolar problemas sem depender de projeto/cor/áudio.</p>
    <p>Universo Art-Net = 512 canais DMX. Endereços 1–512 do patch = universo 0.</p>

    <h2>11. Faders — nível por aparelho</h2>
    <p>Painel Faders (botão no topo): um fader vertical por fixture, 0–100%.
    Serve para "baixar" um aparelho específico sem mexer nos outros — ex.: um PAR
    de fundo mais fraco que os principais. Funciona em todos os modos (cores,
    valores DMX, áudio) e fica salvo no projeto. Clique no nome do aparelho no
    fader para selecioná-lo na planta.</p>

    <h2>12. Planta e Propriedades — edição visual</h2>
    <ul>
    <li><b>Clicar</b> num aparelho seleciona; <b>arrastar</b> reposiciona na planta.</li>
    <li><b>Nome</b> — identificação livre.</li>
    <li><b>Endereço DMX</b> — canal inicial do aparelho no universo (1–512).
        Deve ser conferido no display/manual do aparelho.</li>
    <li><b>Canais</b> — quantidade de canais do modo selecionado no aparelho.</li>
    <li><b>Posição X/Y e Direção</b> — só afetam a representação visual (o ângulo
        do feixe desenhado), não o aparelho físico.</li>
    <li><b>Efeito de áudio</b> — ver seção 7.</li>
    <li><b>Cor de prévia / controle</b> — define uma cor manual e pausa globalmente
        <b>Seguir áudio</b>; use Espetáculo → Seguir áudio para retomar.</li></li>
    <li><b>Tabela de canais</b> — mostra função e valor DMX de cada canal;
        "Aplicar valores DMX" envia valores crus (0–255) diretamente.</li>
    <li><b>Editar perfis e funções</b> — abre o editor completo de patch
        (adicionar/editar/duplicar/remover fixtures e canais).</li>
    </ul>

    <h2>13. Checklist: por que nada acontece?</h2>
    <ol>
    <li>O status mostra <b>ARMADO</b>? (Se não, clique Armar.)</li>
    <li>A <b>intensidade</b> está acima de 0%?</li>
    <li>A saída física foi <b>ativada</b> (USB DMX ou Art-Net) nesta sessão?</li>
    <li>O rodapé mostra ART-NET ● ou USB DMX ●?</li>
    <li>Algum fixture tem cor/cena/efeito gerando valores (painel Art-Net mostra
        "N canais ativos" — se 0, a composição está zerada)?</li>
    <li>O endpoint de áudio está correto (ex.: "Linha (2- MG-XU)") e capturando?</li>
    </ol>
    <p>Lembrete: autorização de saída e armamento <b>zeram a cada abertura</b> do app.</p>

    <h2>14. Projeto — o que é salvo</h2>
    <p>Arquivo .s0le.json guarda: patch (fixtures, endereços, canais, funções),
    cenas, posições na planta, efeitos de áudio por fixture, cores/valores atuais
    (liveColors/liveValues) e níveis dos faders (liveLevels). Ao abrir um projeto,
    o estado visual volta como foi salvo — mas saída e armamento continuam
    desativados por segurança.</p>

    <h2>15. Timeline e reprodução WAV</h2>
    <p>Abra Espetáculo → Timeline / Cues, escolha um WAV PCM ou float mono/estéreo
    compatível e pressione Play. A waveform mostra beats estimados pelo BPM configurado
    (ciano), timestamps dos cues (magenta, arrastáveis quando parado) e o cursor de
    reprodução (branco). Com Snap ao beat ligado, o arraste acompanha o beat mais próximo.
    A grade é uma referência matemática de tempo, não uma detecção de batidas do áudio.
    A saída WASAPI padrão reproduz o arquivo e a posição do áudio sincroniza os cues; Pause e
    Stop também controlam o arquivo. MP3 ainda é apenas uma referência e não toca. A reprodução do arquivo não alimenta a análise
    LOW/MID/HI da captura WASAPI, que continua sendo um fluxo separado. Se a saída não
    iniciar, confira o endpoint padrão do Windows e o formato do WAV; o status mostra
    o HRESULT ou a causa comunicada. Isso não arma a saída DMX.</p>

    <h2>16. Limitações conhecidas</h2>
    <ul>
    <li>RDM e OSC não estão implementados. MIDI oferece apenas entrada genérica e Learn dos parâmetros listados na seção 6; não há cenas/pads, feedback de saída nem suporte avançado a perfis.</li>
    <li>A prévia da planta é esquemática — não é fotometria nem render 3D.</li>
    <li>O PAR 4 (d049) responde com os canais 1–6 em 255 e canal 7 em 0 gerando
        vermelho estável; o canal 7 provoca estrobo/programa. O mapa individual
        dos canais 1–6 ainda está em investigação.</li>
    <li>A ordem de canais dos PARs 3–5 segue hipótese até confirmação pela sonda.</li>
    </ul>
    )HTML");
    auto* close = new QPushButton("Fechar"); layout->addWidget(close);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept); dialog.exec();
}
