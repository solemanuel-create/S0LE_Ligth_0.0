#pragma once
#include "show-workspace.hpp"
#include <QDialog>
#include <functional>
class QListWidget;
class QStackedWidget;
class QSlider;
class QLabel;
class QComboBox;
class QPushButton;
class QTimer;

class FxPreview : public QWidget {
public:
    FxPreview(ShowWorkspace& ws, std::function<sole::BandLevels()> levels,
              QWidget* parent = nullptr);
    void setDraft(const std::vector<EffectLayer>& layers, int combine,
                  float gain, unsigned tint, const QStringList& targets);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    ShowWorkspace& ws_;
    std::function<sole::BandLevels()> levels_;
    std::vector<EffectLayer> layers_;
    int combine_ = FxAdd;
    float gain_ = 1.0f;
    unsigned tint_ = 0xFFFFFF;
    QStringList targets_;
};

class EffectsWindow : public QDialog {
public:
    EffectsWindow(QWidget* parent, ShowWorkspace& workspace,
                  std::function<sole::BandLevels()> levels);
private:
    ShowWorkspace& ws_;
    std::function<sole::BandLevels()> levels_;
    std::vector<EffectLayer> draft_;
    int combine_ = FxAdd;
    float gain_ = 1.0f;
    unsigned tint_ = 0xFFFFFF;
    QListWidget* library_ = nullptr;
    QStackedWidget* paramsHost_ = nullptr;
    FxPreview* preview_ = nullptr;
    QListWidget* targets_ = nullptr;
    QComboBox* combineBox_ = nullptr;
    QComboBox* presetBox_ = nullptr;
    QLabel* status_ = nullptr;
    int selectedType_ = -1;
    QTimer* refresh_ = nullptr;
    void rebuildParams();
    void syncLibraryChecks();
    void refreshPreview();
    QStringList checkedTargets() const;
    void applyDraft();
    void loadPreset(int index);
    void savePreset();
    void refreshTargets();
};
