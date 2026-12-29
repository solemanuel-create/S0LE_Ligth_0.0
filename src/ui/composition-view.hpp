#pragma once
#include "show-workspace.hpp"
#include <QDockWidget>
#include <QWidget>
#include <functional>
class QSpinBox;
class QLineEdit;
class QComboBox;
class QTableWidget;
class QLabel;
class QPushButton;
class QSlider;
class QHBoxLayout;

class CompositionView : public QWidget {
public:
    explicit CompositionView(const sole::LightingState& state);
    void bind(ShowWorkspace* workspace);
    void select(QString id);
    void setShowColors(const std::vector<QColor>& colors);
    void setAudioPreview(sole::BandLevels, bool active);
    bool toggleDemo();
    bool toggleGridMode();
    bool gridMode() const { return gridMode_; }
    std::vector<QString> selectedIds() const { return selectedIds_; }
    std::function<void(QString)> onSelect;
    std::function<void(QString)> onMove;
protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
private:
    const sole::LightingState& state_;
    ShowWorkspace* workspace_ = nullptr;
    std::vector<QColor> colors_;
    QString selected_;
    std::vector<QString> selectedIds_;
    bool dragging_ = false, audio_ = false, demo_ = false, gridMode_ = false;
    QRectF area() const;
    QPointF point(const ShowFixture&) const;
};

class CompositionInspector : public QDockWidget {
public:
    CompositionInspector(ShowWorkspace& workspace, CompositionView* view, QWidget* parent);
    void select(QString id);
    void refresh();
    void updatePosition();
private:
    ShowWorkspace& workspace_;
    CompositionView* view_;
    QString selected_;
    QLineEdit* name_;
    QSpinBox *address_, *count_, *x_, *y_, *angle_;
    QComboBox* effect_;
    QTableWidget* channels_;
    QLabel* status_;
    QPushButton *apply_, *color_, *raw_;
    const ShowFixture* current() const;
    void load();
};

// Faixa de faders verticais (estilo QLC+): um por fixture do patch.
// Cada fader define o nível 0-100% do aparelho e é persistido no projeto.
class FaderStrip : public QWidget {
public:
    FaderStrip(ShowWorkspace& workspace, QWidget* parent = nullptr);
    void refresh();
    std::function<void(QString)> onSelect;
private:
    struct Channel {
        QString id;
        QSlider* slider;
        QLabel* value;
        QPushButton* name;
    };
    ShowWorkspace& workspace_;
    QHBoxLayout* row_;
    std::vector<Channel> channels_;
    void rebuild();
};
