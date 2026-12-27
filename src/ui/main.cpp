#include "sole/lighting.hpp"
#include "usb-devices.hpp"
#include "sole/artnet.hpp"
#include <QUdpSocket>
#include <QHostAddress>
#include <QSpinBox>
#include <QCheckBox>
#include <QMessageBox>
#include <QComboBox>
#include <QUrl>
#include <QSettings>
#include <QTimer>
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPainter>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QStyle>
#include <QVariant>
#include <QFont>
#include <QPolygonF>
#include <QGuiApplication>
#include <QScreen>
#include <functional>
#include <cmath>

class GlassPanel : public QWidget {
public:
    explicit GlassPanel(QWidget* parent = nullptr, Qt::WindowFlags flags = {})
        : QWidget(parent, flags) {
        if (flags.testFlag(Qt::Tool)) setAttribute(Qt::WA_TranslucentBackground);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor(89, 199, 203, 115), 1));
        p.setBrush(QColor(19, 31, 43, 232));
        p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 14, 14);
    }
};

class DragHeader : public QWidget {
    QPoint offset;
public:
    explicit DragHeader(QWidget* parent) : QWidget(parent) {
        setCursor(Qt::SizeAllCursor);
    }
protected:
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton)
            offset = e->globalPosition().toPoint() - window()->frameGeometry().topLeft();
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (e->buttons().testFlag(Qt::LeftButton))
            window()->move(e->globalPosition().toPoint() - offset);
    }
};

class StageView : public QWidget {
    const sole::LightingState& state;
public:
    explicit StageView(const sole::LightingState& s) : state(s) {
        setMinimumSize(360, 230);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient bg(0, 0, width(), height());
        bg.setColorAt(0, QColor("#111d2b"));
        bg.setColorAt(0.55, QColor("#101824"));
        bg.setColorAt(1, QColor("#192132"));
        p.setPen(Qt::NoPen);
        p.setBrush(bg);
        p.drawRoundedRect(rect(), 16, 16);
        p.setClipRect(rect().adjusted(1, 1, -1, -1));
        p.setPen(QPen(QColor(75, 133, 151, 45), 1));
        const double horizon = height() * .48;
        const double cx = width() * .5;
        for (int x = -width(); x <= width() * 2; x += 42)
            p.drawLine(QPointF(cx + (x - cx) * .15, horizon), QPointF(x, height()));
        for (int i = 0; i < 12; ++i) {
            double t = i / 11.0;
            double y = horizon + (height() - horizon) * t * t;
            p.drawLine(QPointF(0, y), QPointF(width(), y));
        }
        // A local intensity preview, drawn without physical fixture data.
        const double rigY = height() * .23;
        const double left = width() * .20;
        const double right = width() * .80;
        p.setPen(QPen(QColor(83, 133, 148, 140), 1));
        p.drawLine(QPointF(left, rigY), QPointF(right, rigY));
        p.drawLine(QPointF(left, rigY - 8), QPointF(right, rigY - 8));
        for (int i = 0; i < 20; ++i) {
            double a = left + (right - left) * i / 20;
            double b = left + (right - left) * (i + 1) / 20;
            p.drawLine(QPointF(a, rigY), QPointF(b, rigY - 8));
        }
        for (int i = 0; i < 5; ++i) {
            double x = left + (right - left) * (i + .5) / 5;
            QColor tint = i % 2 ? QColor("#a18af4") : QColor("#52ddce");
            int level = state.outputPercent();
            QLinearGradient beam(x, rigY + 8, x, height() * .78);
            tint.setAlpha(8 + level / 2);
            beam.setColorAt(0, tint);
            tint.setAlpha(0);
            beam.setColorAt(1, tint);
            p.setPen(Qt::NoPen);
            p.setBrush(beam);
            QPolygonF cone;
            cone << QPointF(x - 4, rigY + 8) << QPointF(x + 4, rigY + 8)
                 << QPointF(x + width() * .065, height() * .78)
                 << QPointF(x - width() * .065, height() * .78);
            p.drawPolygon(cone);
            p.setPen(QPen(QColor("#54838e"), 1));
            p.setBrush(QColor("#1c3441"));
            p.drawRoundedRect(QRectF(x - 9, rigY - 2, 18, 12), 3, 3);
            p.setPen(Qt::NoPen);
            tint.setAlpha(95 + level);
            p.setBrush(tint);
            p.drawEllipse(QPointF(x, rigY + 6), 3, 2);
        }
        QPointF center(cx, height() * .45);
        p.setBrush(Qt::NoBrush);
        for (int i = 0; i < 3; ++i) {
            double r = qMin(width(), height()) * (.14 + .075 * i);
            p.setPen(QPen(QColor(60, 207, 205, 80 - i * 18), 1));
            p.drawEllipse(center, r, r);
        }
        if (state.armed() && state.outputPercent() > 0) {
            QRadialGradient glow(center, qMin(width(), height()) * .38);
            glow.setColorAt(0, QColor(52, 235, 215, state.outputPercent() * 1.5));
            glow.setColorAt(1, QColor(52, 235, 215, 0));
            p.setPen(Qt::NoPen);
            p.setBrush(glow);
            p.drawEllipse(center, qMin(width(), height()) * .38, qMin(width(), height()) * .38);
        }
        p.setPen(QColor("#70dcd4"));
        p.drawLine(QPointF(cx - 8, center.y()), QPointF(cx + 8, center.y()));
        p.drawLine(QPointF(cx, center.y() - 8), QPointF(cx, center.y() + 8));
        p.setPen(QColor("#a8bdcb"));
        p.drawText(QRect(18, 12, width() - 36, 24), Qt::AlignLeft | Qt::AlignVCenter,
                   "VISUALIZAÇÃO LOCAL");
        p.drawText(QRect(18, height() - 34, width() - 36, 24),
                   Qt::AlignRight | Qt::AlignVCenter, "PRÉVIA LOCAL  /  INTENSIDADE");
    }
};

static QLabel* label(const QString& text, const char* style) {
    auto* result = new QLabel(text);
    result->setObjectName(style);
    return result;
}

static QVBoxLayout* floatingLayout(GlassPanel* panel, const QString& name) {
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(12);
    auto* header = new DragHeader(panel);
    auto* row = new QHBoxLayout(header);
    row->setContentsMargins(0, 0, 0, 0);
    auto* title = label(name, "panelTitle");
    title->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(title, 1);
    auto* close = new QPushButton("×");
    close->setObjectName("closeButton");
    close->setFixedSize(30, 30);
    row->addWidget(close);
    QObject::connect(close, &QPushButton::clicked, panel, &QWidget::hide);
    layout->addWidget(header);
    return layout;
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setFont(QFont("Segoe UI", 10));
    sole::LightingState state;
    QMainWindow window;
    window.setWindowTitle("S0LE Lighting");
    window.resize(1120, 720);
    window.setMinimumSize(760, 500);
    auto* root = new QWidget;
    root->setObjectName("root");
    auto* layout = new QVBoxLayout(root);
    layout->setContentsMargins(24, 18, 24, 18);
    layout->setSpacing(16);
    auto* top = new QHBoxLayout;
    auto* brand = label("S0LE", "brand");
    top->addWidget(brand);
    top->addWidget(label("LIGHTING  /  CONTROL", "eyebrow"));
    top->addStretch();
    auto* status = label("●  DESARMADO", "status");
    top->addWidget(status);
    auto* menuButton = new QPushButton("Painéis  ▾");
    auto* controlButton = new QPushButton("Controle  ↗");
    auto* usbButton = new QPushButton("USB  ○");
    top->addWidget(usbButton);
    auto* artButton = new QPushButton("Art-Net  ○");
    top->addWidget(artButton);
    top->addWidget(menuButton);
    top->addWidget(controlButton);
    layout->addLayout(top);
    auto* intro = new QHBoxLayout;
    auto* heading = new QVBoxLayout;
    heading->setSpacing(2);
    heading->addWidget(label("Workspace", "heading"));
    heading->addWidget(label("Monitoramento e controle da sessão local", "muted"));
    intro->addLayout(heading);
    intro->addStretch();
    intro->addWidget(label("SESSÃO  /  LOCAL", "eyebrow"));
    layout->addLayout(intro);
    auto* stage = new StageView(state);
    layout->addWidget(stage, 1);
    auto* controls = new GlassPanel;
    auto* controlLayout = new QHBoxLayout(controls);
    controlLayout->setContentsMargins(18, 14, 18, 14);
    controlLayout->setSpacing(16);
    auto* value = label("0%", "value");
    auto* info = new QVBoxLayout;
    info->setSpacing(0);
    info->addWidget(label("INTENSIDADE", "eyebrow"));
    info->addWidget(value);
    controlLayout->addLayout(info);
    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);
    controlLayout->addWidget(slider, 1);
    auto* arm = new QPushButton("Armar");
    auto* stop = new QPushButton("Parada segura");
    stop->setObjectName("stop");
    controlLayout->addWidget(arm);
    controlLayout->addWidget(stop);
    layout->addWidget(controls);
    auto* footer = label("ÁUDIO  ○  INATIVO       MIDI  ○  INATIVO       ART-NET  ○  INATIVO", "footer");
    layout->addWidget(footer);
    window.setCentralWidget(root);

    const auto flags = Qt::Tool | Qt::FramelessWindowHint;
    auto* menu = new GlassPanel(&window, flags);
    auto* menuLayout = floatingLayout(menu, "Painéis");
    menuLayout->addWidget(label("Arraste pelo título para mover", "muted"));
    auto* grid = new QGridLayout;
    grid->setSpacing(8);
    menuLayout->addLayout(grid);
    auto* detail = new GlassPanel(&window, flags);
    auto* detailLayout = floatingLayout(detail, "Módulo");
    auto* detailTitle = label("", "heading");
    auto* detailText = label("Módulo pendente de implementação.", "muted");
    detailText->setWordWrap(true);
    detailLayout->addWidget(detailTitle);
    detailLayout->addWidget(detailText);
    detail->resize(300, 150);
    const QStringList modules = {"Áudio", "Mapeamento", "Fixtures", "Cenas",
                                 "Efeitos", "MIDI", "OSC", "Rede", "Diagnóstico", "Configurações"};
    auto place = [&](QWidget* panel, QWidget* anchor) {
        panel->adjustSize();
        QPoint point = anchor->mapToGlobal(QPoint(anchor->width() - panel->width(), anchor->height() + 8));
        if (auto* screen = QGuiApplication::screenAt(point)) {
            const QRect area = screen->availableGeometry();
            if (point.x() + panel->width() > area.right())
                point.setX(area.right() - panel->width() + 1);
            if (point.y() + panel->height() > area.bottom())
                point.setY(area.bottom() - panel->height() + 1);
            point.setX(qMax(area.left(), point.x()));
            point.setY(qMax(area.top(), point.y()));
        }
        panel->move(point);
        panel->show();
        panel->raise();
    };
    auto* artPanel = new GlassPanel(&window, flags);
    auto* artLayout = floatingLayout(artPanel, "Lumikit PRO 2 RDM");
    artLayout->addWidget(label("DESTINO  /  192.168.0.30:6454", "panelTitle"));
    auto* artHelp = label("Unidade local de intensidade. Canal 0 deixa o universo sem mapeamento.", "muted");
    artHelp->setFixedWidth(280);
    artHelp->setWordWrap(true);
    artLayout->addWidget(artHelp);
    QSettings artSettings("S0LE", "Lighting");
    auto* channel0 = new QSpinBox;
    auto* channel1 = new QSpinBox;
    channel0->setRange(0, 512);
    channel1->setRange(0, 512);
    channel0->setValue(qBound(0, artSettings.value("artnet/channel0", 0).toInt(), 512));
    channel1->setValue(qBound(0, artSettings.value("artnet/channel1", 0).toInt(), 512));
    artLayout->addWidget(label("Universo Art-Net 0  /  canal", "muted"));
    artLayout->addWidget(channel0);
    artLayout->addWidget(label("Universo Art-Net 1  /  canal", "muted"));
    artLayout->addWidget(channel1);
    auto* enableArt = new QCheckBox("Autorizar saída Art-Net");
    artLayout->addWidget(enableArt);
    auto* artStatus = label("Envio desativado.", "muted");
    artStatus->setWordWrap(true);
    artStatus->setFixedWidth(280);
    artStatus->setMinimumHeight(44);
    artLayout->addWidget(artStatus);
    QUdpSocket artSocket;
    const QHostAddress artAddress("192.168.0.30");
    int sequence = 0;
    bool sentArt = false;
    auto sendArt = [&](bool blackout) {
        sequence = sequence % 255 + 1;
        bool ok = true;
        for (int universe = 0; universe < 2; ++universe) {
            int channel = universe == 0 ? channel0->value() : channel1->value();
            if (channel < 1) continue;
            sole::DmxFrame frame{};
            frame[static_cast<std::size_t>(channel - 1)] =
                static_cast<std::uint8_t>(blackout ? 0 : state.outputPercent() * 255 / 100);
            const auto packet = sole::makeArtDmx(static_cast<std::uint16_t>(universe),
                                                static_cast<std::uint8_t>(sequence), frame);
            const auto written = artSocket.writeDatagram(reinterpret_cast<const char*>(packet.data()),
                                  qint64(packet.size()), artAddress, 6454);
            if (written != qint64(packet.size())) ok = false;
            else sentArt = true;
        }
        artStatus->setText(ok ? (blackout ? "Quadro zero enviado." : "ArtDMX enviado ao destino.")
                              : "Falha UDP: " + artSocket.errorString());
        return ok;
    };
    auto stopArt = [&] {
        if (sentArt) {
            sendArt(true);
            sentArt = false;
        }
    };
    auto updateArtControls = [&] {
        enableArt->setEnabled(enableArt->isChecked() || (channel0->value() > 0 && channel1->value() > 0));
    };
    for (auto* channel : {channel0, channel1})
        QObject::connect(channel, &QSpinBox::valueChanged, &window, [&] {
            artSettings.setValue("artnet/channel0", channel0->value());
            artSettings.setValue("artnet/channel1", channel1->value());
            updateArtControls();
        });
    QObject::connect(enableArt, &QCheckBox::toggled, &window, [&](bool enabled) {
        if (enabled) {
            auto answer = QMessageBox::warning(&window, "Autorizar Art-Net",
                "A saída enviará 512 canais por universo. Os canais sem mapeamento serão zerados. "
                "Confirme somente se os universos 0 e 1 estiverem reservados para este aplicativo.",
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer != QMessageBox::Yes ||
                !artSocket.bind(QHostAddress::AnyIPv4, 6454, QAbstractSocket::DontShareAddress)) {
                QSignalBlocker block(enableArt);
                enableArt->setChecked(false);
                artStatus->setText(answer != QMessageBox::Yes ? "Envio desativado." : "Falha ao abrir a porta UDP: " + artSocket.errorString());
                updateArtControls();
                return;
            }
            artStatus->setText("Autorizado. Arme o controle local para enviar.");
        } else {
            stopArt();
            artSocket.close();
            artStatus->setText("Envio desativado.");
        }
        channel0->setEnabled(!enabled);
        channel1->setEnabled(!enabled);
        artButton->setText(enabled ? "Art-Net  ●" : "Art-Net  ○");
        footer->setText(enabled ? "ÁUDIO  ○  INATIVO       MIDI  ○  INATIVO       ART-NET  ●  AUTORIZADO" : "ÁUDIO  ○  INATIVO       MIDI  ○  INATIVO       ART-NET  ○  INATIVO");
        updateArtControls();
    });
    auto* artTimer = new QTimer(&window);
    QObject::connect(artTimer, &QTimer::timeout, &window, [&] {
        if (enableArt->isChecked() && state.armed()) sendArt(false);
        else stopArt();
    });
    artTimer->start(40);
    QObject::connect(&app, &QApplication::aboutToQuit, &window, stopArt);
    QObject::connect(artButton, &QPushButton::clicked, &window, [&] {
        if (artPanel->isVisible()) artPanel->hide(); else place(artPanel, artButton);
    });
    updateArtControls();
    auto* usbPanel = new GlassPanel(&window, flags);
    auto* usbLayout = floatingLayout(usbPanel, "Interfaces de iluminação");
    usbLayout->addWidget(label("Dispositivos locais e perfis", "muted"));
    auto* devices = new QComboBox;
    devices->setMinimumWidth(290);
    usbLayout->addWidget(devices);
    auto* showUnknown = new QCheckBox("Mostrar outros dispositivos USB/HID");
    usbLayout->addWidget(showUnknown);
    auto* usbInfo = label("Aguardando dispositivo.", "muted");
    usbInfo->setWordWrap(true);
    usbInfo->setFixedWidth(290);
    usbInfo->setMinimumHeight(58);
    usbLayout->addWidget(usbInfo);
    usbLayout->addWidget(label("Perfil local  /  informe o modelo", "muted"));
    auto* profile = new QComboBox;
    profile->setEditable(true);
    profile->addItems({"", "SL3000", "USB DMX genérica", "ENTTEC Open DMX",
                       "ENTTEC DMX USB Pro", "DMXKing", "Lumikit"});
    usbLayout->addWidget(profile);
    auto* bind = new QPushButton("Salvar associação");
    auto* unbind = new QPushButton("Remover associação");
    usbLayout->addWidget(bind);
    usbLayout->addWidget(unbind);
    usbLayout->addWidget(label("REDE  /  PERFIL CONFIGURADO", "panelTitle"));
    usbLayout->addWidget(label("Lumikit PRO 2 RDM  •  192.168.0.30", "muted"));
    auto* openArt = new QPushButton("Abrir perfil Art-Net");
    usbLayout->addWidget(openArt);
    QSettings usbSettings("S0LE", "Lighting");
    auto profileKey = [](const QString& id) {
        return "devices/usb/" + QString::fromLatin1(QUrl::toPercentEncoding(id)) + "/profile";
    };
    const QString legacy = usbSettings.value("usb/sl3000Instance").toString();
    if (!legacy.isEmpty() && !usbSettings.contains(profileKey(legacy)))
        usbSettings.setValue(profileKey(legacy), "SL3000");
    QStringList lastDevices;
    QVector<UsbDmxCandidate> candidates;
    auto updateDetails = [&] {
        const QString id = devices->currentData().toString();
        const auto saved = usbSettings.value(profileKey(id)).toString();
        QString suggested, transport;
        for (const auto& d : candidates) if (d.instanceId == id) {
            suggested = d.suggestedProfile;
            transport = d.transport;
            break;
        }
        profile->setCurrentText(saved.isEmpty() ? suggested : saved);
        profile->setEnabled(!id.isEmpty());
        bind->setEnabled(!id.isEmpty());
        unbind->setEnabled(!id.isEmpty() && !saved.isEmpty());
        usbInfo->setText(id.isEmpty() ? "Nenhum dispositivo local candidato."
            : transport + "  /  " + (saved.isEmpty()
                ? (suggested.isEmpty() ? "Função desconhecida. Informe o modelo para associar."
                                        : "Nome informado pelo driver. Confira o perfil.")
                : "Perfil associado localmente.") +
              " Saída USB ainda não implementada.");
    };
    auto updateUsb = [&] {
        candidates = findUsbDmxCandidates(showUnknown->isChecked());
        QStringList signature;
        for (const auto& d : candidates) signature << d.instanceId + "|" + d.name;
        if (signature != lastDevices) {
            const QString selected = devices->currentData().toString();
            {
                QSignalBlocker block(devices);
                devices->clear();
                for (const auto& d : candidates)
                    devices->addItem(d.name + "  •  " + d.transport, d.instanceId);
                int previous = devices->findData(selected);
                if (previous >= 0) devices->setCurrentIndex(previous);
            }
            lastDevices = signature;
            updateDetails();
        }
        usbButton->setText(candidates.isEmpty() ? "Interfaces  ○"
            : QString("Interfaces  • %1").arg(candidates.size()));
    };
    QObject::connect(devices, &QComboBox::currentIndexChanged, &window, [&](int) { updateDetails(); });
    QObject::connect(showUnknown, &QCheckBox::toggled, &window, [&](bool) { updateUsb(); });
    QObject::connect(bind, &QPushButton::clicked, &window, [&] {
        const QString id = devices->currentData().toString();
        const QString name = profile->currentText().trimmed();
        if (id.isEmpty() || name.isEmpty()) return;
        usbSettings.setValue(profileKey(id), name);
        usbSettings.sync();
        updateDetails();
    });
    QObject::connect(unbind, &QPushButton::clicked, &window, [&] {
        const QString id = devices->currentData().toString();
        if (id.isEmpty()) return;
        usbSettings.remove(profileKey(id));
        if (id == legacy) usbSettings.remove("usb/sl3000Instance");
        usbSettings.sync();
        updateDetails();
    });
    QObject::connect(openArt, &QPushButton::clicked, &window, [&] {
        usbPanel->hide();
        if (!artPanel->isVisible()) artButton->click();
    });
    QObject::connect(usbButton, &QPushButton::clicked, &window, [&] {
        if (usbPanel->isVisible()) usbPanel->hide(); else { updateUsb(); place(usbPanel, usbButton); }
    });
    auto* usbTimer = new QTimer(&window);
    QObject::connect(usbTimer, &QTimer::timeout, &window, updateUsb);
    updateUsb();
    updateDetails();
    usbTimer->start(6000);

    for (int i = 0; i < modules.size(); ++i) {
        auto* button = new QPushButton(modules[i]);
        grid->addWidget(button, i / 2, i % 2);
        QObject::connect(button, &QPushButton::clicked, &window, [&, i] {
            detailTitle->setText(modules[i]);
            menu->hide();
            place(detail, menuButton);
        });
    }
    auto* floating = new GlassPanel(&window, flags);
    auto* floatingLayoutBody = floatingLayout(floating, "Controle local");
    auto* floatValue = label("0%", "value");
    floatingLayoutBody->addWidget(floatValue);
    auto* floatSlider = new QSlider(Qt::Horizontal);
    floatSlider->setRange(0, 100);
    floatingLayoutBody->addWidget(floatSlider);
    auto* floatArm = new QPushButton("Armar");
    auto* floatStop = new QPushButton("Parada segura");
    floatStop->setObjectName("stop");
    floatingLayoutBody->addWidget(floatArm);
    floatingLayoutBody->addWidget(floatStop);
    floating->resize(260, 190);
    auto refresh = [&] {
        value->setText(QString::number(state.intensity()) + "%");
        floatValue->setText(value->text());
        QSignalBlocker blockA(slider), blockB(floatSlider);
        slider->setValue(state.intensity());
        floatSlider->setValue(state.intensity());
        status->setText(state.armed() ? "●  ARMADO" : "●  DESARMADO");
        status->setProperty("armed", state.armed());
        status->style()->unpolish(status);
        status->style()->polish(status);
        arm->setEnabled(!state.armed());
        floatArm->setEnabled(!state.armed());
        stage->update();
    };
    auto setIntensity = [&](int v) { state.setIntensity(v); refresh(); };
    auto armState = [&] { state.arm(); refresh(); };
    auto stopState = [&] { state.stop(); stopArt(); refresh(); };
    for (auto* s : {slider, floatSlider})
        QObject::connect(s, &QSlider::valueChanged, &window, setIntensity);
    for (auto* b : {arm, floatArm})
        QObject::connect(b, &QPushButton::clicked, &window, armState);
    for (auto* b : {stop, floatStop})
        QObject::connect(b, &QPushButton::clicked, &window, stopState);
    QObject::connect(menuButton, &QPushButton::clicked, &window, [&] {
        if (menu->isVisible()) menu->hide(); else place(menu, menuButton);
    });
    QObject::connect(controlButton, &QPushButton::clicked, &window, [&] {
        if (floating->isVisible()) floating->hide(); else place(floating, controlButton);
    });
    app.setStyleSheet(R"(
        QWidget { color: #e1edf3; font-family: 'Segoe UI'; font-size: 14px; background: transparent; }
        QWidget#root { background: #0c131d; }
        QLabel#brand { color: #65e1d5; font-size: 28px; font-weight: 700; }
        QLabel#eyebrow, QLabel#footer { color: #92afbf; font-size: 12px; font-weight: 600; }
        QLabel#heading { color: #edf6fa; font-size: 30px; font-weight: 600; }
        QLabel#panelTitle { color: #75ddd4; font-size: 17px; font-weight: 600; }
        QLabel#muted { color: #a6bbc9; }
        QLabel#value { color: #72e3d7; font-size: 27px; font-weight: 600; }
        QLabel#status { color: #a6bbc9; background: #182733; border: 1px solid #314958; border-radius: 12px; padding: 7px 12px; }
        QLabel#status[armed="true"] { color: #69e1bc; border-color: #3a987e; }
        QPushButton { background: #213342; border: 1px solid #3a5567; border-radius: 9px; padding: 9px 15px; }
        QPushButton:hover { background: #2b4453; border-color: #62d9d0; }
        QPushButton:pressed { background: #315664; }
        QPushButton:disabled { color: #738590; background: #192632; }
        QPushButton#stop { color: #ffb4b4; background: #39252f; border-color: #914953; }
        QPushButton#closeButton { padding: 0; }
        QSlider::groove:horizontal { height: 6px; background: #304858; border-radius: 3px; }
        QSlider::sub-page:horizontal { background: #45c8ba; border-radius: 3px; }
        QSlider::handle:horizontal { background: #9af3e7; width: 16px; margin: -6px 0; border-radius: 8px; }
    )");
    refresh();
    window.show();
    return app.exec();
}






