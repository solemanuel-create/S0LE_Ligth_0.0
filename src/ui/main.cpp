#include "sole/lighting.hpp"
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStatusBar>
#include <QStackedWidget>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QMainWindow window;
    window.setWindowTitle("S0LE Lighting");
    window.resize(1100, 720);
    sole::LightingState state;
    auto* root = new QWidget;
    auto* layout = new QVBoxLayout(root);
    auto* title = new QLabel("S0LE Lighting    |    Projeto local");
    title->setObjectName("title");
    layout->addWidget(title);
    auto* body = new QHBoxLayout;
    layout->addLayout(body, 1);
    auto* nav = new QListWidget;
    nav->setMaximumWidth(180);
    nav->addItems({"Dashboard", "Audio", "Mapping", "Fixtures", "Scenes", "Effects", "MIDI", "OSC", "Network", "Diagnostics", "Settings"});
    body->addWidget(nav);
    auto* pages = new QStackedWidget;
    body->addWidget(pages, 1);
    auto* dashboard = new QWidget;
    auto* panel = new QVBoxLayout(dashboard);
    auto* heading = new QLabel("Dashboard");
    heading->setObjectName("heading");
    panel->addWidget(heading);
    auto* card = new QWidget;
    card->setObjectName("card");
    auto* controls = new QVBoxLayout(card);
    controls->addWidget(new QLabel("CONTROLE LOCAL DE INTENSIDADE"));
    auto* value = new QLabel("Intensidade solicitada: 0%");
    controls->addWidget(value);
    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);
    controls->addWidget(slider);
    auto* output = new QLabel("Estado desarmado | Saída lógica: 0%");
    controls->addWidget(output);
    auto* arm = new QPushButton("Armar controle local");
    auto* stop = new QPushButton("Parada segura");
    controls->addWidget(arm);
    controls->addWidget(stop);
    panel->addWidget(card);
    panel->addWidget(new QLabel("Áudio e interfaces físicas ainda não configurados."));
    panel->addStretch();
    pages->addWidget(dashboard);
    for (int i = 1; i < nav->count(); ++i) {
        auto* page = new QWidget;
        auto* pageLayout = new QVBoxLayout(page);
        auto* label = new QLabel(nav->item(i)->text());
        label->setObjectName("heading");
        pageLayout->addWidget(label);
        pageLayout->addWidget(new QLabel("Módulo pendente de implementação."));
        pageLayout->addStretch();
        pages->addWidget(page);
    }
    auto refresh = [&] {
        value->setText(QString("Intensidade solicitada: %1%").arg(state.intensity()));
        output->setText(QString("%1 | Saída lógica: %2%").arg(state.armed() ? "Armado" : "Desarmado").arg(state.outputPercent()));
        arm->setEnabled(!state.armed());
    };
    QObject::connect(slider, &QSlider::valueChanged, &window, [&](int v) { state.setIntensity(v); refresh(); });
    QObject::connect(arm, &QPushButton::clicked, &window, [&] { state.arm(); refresh(); });
    QObject::connect(stop, &QPushButton::clicked, &window, [&] { state.stop(); refresh(); });
    QObject::connect(nav, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);
    nav->setCurrentRow(0);
    refresh();
    window.setCentralWidget(root);
    window.statusBar()->showMessage("Áudio: inativo    |    MIDI: inativo    |    Art-Net: inativo");
    app.setStyleSheet(
        "QWidget { background: #151A22; color: #E8EDF4; font-family: 'Segoe UI'; font-size: 14px; }"
        "QLabel#title, QWidget#card { background: #202936; padding: 10px; }"
        "QLabel#heading { font-size: 24px; font-weight: 600; padding: 8px; }"
        "QListWidget, QPushButton { background: #202936; border: 1px solid #303C4C; padding: 8px; }"
        "QListWidget::item { padding: 8px; }"
        "QListWidget::item:selected { background: #31C6B1; color: #151A22; }"
        "QPushButton:hover { border-color: #31C6B1; }"
        "QSlider::handle:horizontal { background: #31C6B1; width: 16px; }"
    );
    window.show();
    return app.exec();
}
