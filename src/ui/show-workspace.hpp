#pragma once
#include "sole/lighting.hpp"
#include "sole/audio-bands.hpp"
#include "sole/artnet.hpp"
#include "open-dmx.hpp"
#include "wasapi-playback.hpp"
#include "effect-layer.hpp"
#include <QColor>
#include <QDialog>
#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <functional>
#include <vector>
class QTimer;

struct ShowChannel {
    QString role = "Não identificado";
    int idle = 0;
    sole::AudioBandSource audioSource = sole::AudioBandSource::Effect;
};
struct ShowFixture {
    QString id, name;
    int address = 1;
    std::vector<ShowChannel> channels;
    int x = 500, y = 250, angle = 90;
    std::vector<EffectLayer> effects;
    int combine = FxAdd;
    float fxGain = 1.0f;
    unsigned fxTint = 0xFFFFFF;
    int primaryEffect() const { return effects.empty() ? 0 : effects.front().type; }
};
inline const QStringList audioEffects{"Bandas", "Pulso", "Batida", "Arco-íris", "Perseguição",
    "Degradê", "Grave agudo", "Respiração", "Gradiente", "Strobe rítmico",
    "Aurora", "Fogo", "Plasma", "Equalizador"};
struct ShowScene {
    QString name;
    QMap<QString, QColor> colors;
    QMap<QString, std::vector<int>> values;
};
struct ShowCue {
    QString name;
    QString sceneName;
    qint64 timestampMs = 0;
    int durationMs = 1000;
};

class ShowWorkspace : public QObject {
public:
    ShowWorkspace(QWidget* parent, const sole::LightingState& state,
                  std::function<bool()> audioRunning, std::function<sole::BandLevels()> levels,
                  std::function<QString()> audioDevice, std::function<void(QString)> selectAudio,
                  std::function<void(const std::vector<QColor>&)> preview);
    void newProject();
    void openProject(const QString& selectedPath = {});
    void saveProject(bool saveAs = false);
    void fixtures();
    void scenes();
    void timeline();
    void output();
    bool prepareDemo();
    bool usbActive() const { return outputEnabled_; }
    QString usbName() const { return outputSerial_; }
    void guide();
    void blackout();
    void shutdown();
    const std::vector<ShowFixture>& visualFixtures() const { return fixtures_; }
    bool updateVisual(const ShowFixture& fixture, QString* error = nullptr);
    QString addVisual(const QString& source = {});
    void removeVisual(const QString& id);
    void moveVisual(const QString& id, int x, int y);
    void alignVisuals(const std::vector<QString>& ids, const QString& axis);
    void distributeVisuals(const std::vector<QString>& ids, const QString& axis);
    void setVisualColor(const QString& id, QColor color);
    void setRawValues(const QString& id, const std::vector<int>& values);
    std::vector<int> rawValues(const QString& id) const;
    QColor visualColor(const QString& id) const { return colors_.value(id, QColor(0,0,0)); }
    sole::DmxFrame outputFrame() const { return (state_.armed() || probeActive_) ? frame() : sole::DmxFrame{}; }
    void setProbeFrame(const sole::DmxFrame& frame) { probeFrame_ = frame; probeActive_ = true; }
    void clearProbe() { probeActive_ = false; probeFrame_ = sole::DmxFrame{}; }
    bool probeActive() const { return probeActive_; }
    bool canClose() { return discardAllowed(); }
    QString currentProjectName() const;
    QString currentProjectPath() const { return path_; }
    QStringList recentProjects() const;
    QJsonObject audioProjectConfig() const { return audioProjectConfig_; }
    void setAudioProjectConfig(const QJsonObject& config) { audioProjectConfig_ = config; changed(); }
    void followAudio();
    void setAudioFollow(bool enabled);
    bool followsAudio() const { return audioFollow_; }
    void audioSelectionChanged() { changed(); }
    QMap<QString, int> faderLevels() const { return faderLevels_; }
    int faderLevel(const QString& id) const { return faderLevels_.value(id, 100); }
    void setFaderLevel(const QString& id, int level);
    void setFixtureEffects(const QString& id, const std::vector<EffectLayer>& layers,
                           int combine, float gain, unsigned tint);
    void setChannelAudioSource(const QString& id, std::size_t channel, sole::AudioBandSource source);
private:
    QWidget* parent_;
    const sole::LightingState& state_;
    std::function<bool()> audioRunning_;
    std::function<sole::BandLevels()> levels_;
    std::function<QString()> audioDevice_;
    std::function<void(QString)> selectAudio_;
    std::function<void(const std::vector<QColor>&)> preview_;
    std::vector<ShowFixture> fixtures_;
    std::vector<ShowScene> scenes_;
    std::vector<ShowCue> cues_;
    QMap<QString, QColor> colors_;
    QMap<QString, std::vector<int>> rawOverrides_;
    QMap<QString, int> faderLevels_;
    QString path_;
    QString timelineAudioFile_;
    int timelineBpm_ = 120;
    bool timelineSnapToBeat_ = false;
    QJsonObject audioProjectConfig_;
    bool dirty_ = false;
    bool audioFollow_ = true, outputEnabled_ = false;
    bool provisionalDemo_ = false;
    OpenDmx dmx_;
    WasapiPlayback wavPlayback_;
    QTimer* timer_;
    QDialog* fixtureDialog_ = nullptr;
    QDialog* sceneDialog_ = nullptr;
    QDialog* outputDialog_ = nullptr;
    QString outputSerial_;
    int probeFixture_ = -1, probeChannel_ = 0, probeValue_ = 0;
    qint64 probeUntil_ = 0;
    sole::DmxFrame probeFrame_{};
    bool probeActive_ = false;
    void defaults();
    bool discardAllowed();
    void tick();
    void tickImpl();
    void tickFault(struct _EXCEPTION_POINTERS* ep);
    void changed() { dirty_ = true; }
    bool validPatch(QString* reason = nullptr) const;
    bool mapped(const ShowFixture& f) const;
    sole::DmxFrame frame() const;
};
