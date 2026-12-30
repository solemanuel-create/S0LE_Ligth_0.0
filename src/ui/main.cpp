#include "sole/lighting.hpp"
#include "usb-devices.hpp"
#include "sole/artnet.hpp"
#include "wasapi-capture.hpp"
#include "midi-input.hpp"
#include "sole/fixture-plan.hpp"
#include "show-workspace.hpp"
#include "composition-view.hpp"
#include <QMenuBar>
#include <QCloseEvent>
#include <QScrollArea>
#include <QFrame>
#include <QFontMetrics>
#include "sole/fixture-output.hpp"
#include "open-dmx.hpp"
#include <QProgressBar>
#include <QElapsedTimer>
#include <QUdpSocket>
#include <QHostAddress>
#include <QSpinBox>
#include <QCheckBox>
#include <QMessageBox>
#include <QComboBox>
#include <QCursor>
#include <QUrl>
#include <QSettings>
#include <QTimer>
#include <QDateTime>
#include <QApplication>
#include <QIcon>
#include <QPixmap>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QGroupBox>
#include <QFileInfo>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QColorDialog>
#include <QLineEdit>
#include <functional>
#include <QSignalBlocker>
#include <QStyle>
#include <QVariant>
#include <QFont>
#include <QPolygonF>
#include <QGuiApplication>
#include <QJsonObject>
#include <QJsonObject>
#include <QScreen>
#include <algorithm>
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
        p.setPen(QPen(QColor(0, 229, 255, 110), 1));
        p.setBrush(QColor(7, 13, 20, 238));
        p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 10, 10);
    }
};

class ClickableLabel : public QLabel {
public:
    using QLabel::QLabel;
    std::function<void()> onClick;
protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && onClick) onClick();
        else QLabel::mousePressEvent(event);
    }
};

struct MidiLearnMapping {
    QString deviceName;
    int messageType = 0;
    int channel = 0;
    int control = 0;
    QString target;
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
        if (!e->buttons().testFlag(Qt::LeftButton)) return;
        QPoint position = e->globalPosition().toPoint() - offset;
        QScreen* screen = QGuiApplication::screenAt(e->globalPosition().toPoint());
        if (!screen) screen = QGuiApplication::primaryScreen();
        if (screen) {
            const QRect area = screen->availableGeometry();
            const QSize frame = window()->frameGeometry().size();
            position.setX(qBound(area.left(), position.x(), qMax(area.left(), area.right() - frame.width() + 1)));
            position.setY(qBound(area.top(), position.y(), qMax(area.top(), area.bottom() - frame.height() + 1)));
        }
        window()->move(position);
    }
};

using StageView = CompositionView;

// Layout fluido: os itens quebram para a linha seguinte quando a largura
// disponível diminui, em vez de espremer e cortar o texto dos botões.
class FlowLayout : public QLayout {
public:
    explicit FlowLayout(QWidget* parent = nullptr, int margin = -1,
                       int hSpacing = -1, int vSpacing = -1)
        : QLayout(parent), hSpace_(hSpacing), vSpace_(vSpacing) {
        setContentsMargins(margin, margin, margin, margin);
    }
    ~FlowLayout() override {
        QLayoutItem* item;
        while ((item = takeAt(0))) delete item;
    }
    int horizontalSpacing() const {
        return hSpace_ >= 0 ? hSpace_ : smartSpacing(QStyle::PM_LayoutHorizontalSpacing);
    }
    int verticalSpacing() const {
        return vSpace_ >= 0 ? vSpace_ : smartSpacing(QStyle::PM_LayoutVerticalSpacing);
    }
    void addItem(QLayoutItem* item) override { itemList_.append(item); }
    int count() const override { return int(itemList_.size()); }
    QLayoutItem* itemAt(int i) const override { return itemList_.at(i); }
    QLayoutItem* takeAt(int i) override { return itemList_.takeAt(i); }
    Qt::Orientations expandingDirections() const override { return {}; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override {
        return doLayout(QRect(0, 0, width, 0), testOnly);
    }
    void setGeometry(const QRect& rect) override {
        QLayout::setGeometry(rect);
        doLayout(rect, normal);
    }
    QSize sizeHint() const override { return minimumSize(); }
    QSize minimumSize() const override {
        QSize size(0, 0);
        for (const auto* item : itemList_)
            size = size.expandedTo(item->minimumSize());
        const QMargins margins = contentsMargins();
        size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
        return size;
    }
private:
    enum TestOnly { normal = 0, testOnly = 1 };
    int doLayout(const QRect& rect, TestOnly test) const {
        const bool check = test == testOnly;
        int x = rect.x(), y = rect.y(), lineHeight = 0;
        for (auto* item : itemList_) {
            const int nextX = x + item->minimumSize().width() + horizontalSpacing();
            if (nextX - horizontalSpacing() > rect.right() && lineHeight > 0) {
                x = rect.x(); y += lineHeight + verticalSpacing();
                lineHeight = 0;
            }
            if (!check)
                item->setGeometry(QRect(QPoint(x, y), item->minimumSize()));
            x += item->minimumSize().width() + horizontalSpacing();
            lineHeight = qMax(lineHeight, item->minimumSize().height());
        }
        return y + lineHeight - rect.y();
    }
    int smartSpacing(QStyle::PixelMetric pm) const {
        auto* style = parentWidget() ? parentWidget()->style() : QApplication::style();
        return style ? int(style->pixelMetric(pm, nullptr, parentWidget())) : 0;
    }
    QList<QLayoutItem*> itemList_;
    int hSpace_, vSpace_;
};

class WorkspaceWindow : public QMainWindow {
public:
    std::function<bool()> closeGuard;
    std::function<void()> safeShutdown;
protected:
    void closeEvent(QCloseEvent* e) override {
        if (closeGuard && !closeGuard()) { e->ignore(); return; }
        if (safeShutdown) safeShutdown();
        QMainWindow::closeEvent(e);
    }
};

static qreal uiScaleFactor() {
    return qBound(0.9, QGuiApplication::primaryScreen()
        ? QGuiApplication::primaryScreen()->availableGeometry().height() / 768.0
        : 1.0, 1.5);
}
static int uiSize(int v) { return qRound(v * uiScaleFactor()); }

static QIcon createApplicationIcon() {
    QIcon icon;
    for (const int size : {16, 24, 32, 48, 64, 128, 256}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(size / 64.0, size / 64.0);
        painter.setPen(QPen(QColor("#00e5ff"), 2.0));
        painter.setBrush(QColor("#05080d"));
        painter.drawRoundedRect(QRectF(3, 3, 58, 58), 12, 12);

        QPainterPath cyanBeam;
        cyanBeam.moveTo(25, 21); cyanBeam.lineTo(13, 49);
        cyanBeam.lineTo(32, 49); cyanBeam.lineTo(32, 21); cyanBeam.closeSubpath();
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 229, 255, 75));
        painter.drawPath(cyanBeam);

        QPainterPath magentaBeam;
        magentaBeam.moveTo(39, 21); magentaBeam.lineTo(51, 49);
        magentaBeam.lineTo(32, 49); magentaBeam.lineTo(32, 21); magentaBeam.closeSubpath();
        painter.setBrush(QColor(255, 46, 166, 70));
        painter.drawPath(magentaBeam);

        painter.setPen(QPen(QColor("#00e5ff"), 2.4));
        painter.setBrush(QColor("#101722"));
        painter.drawEllipse(QPointF(32, 18), 6, 6);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#ffffff"));
        painter.drawEllipse(QPointF(32, 18), 2.2, 2.2);
        painter.setPen(QPen(QColor("#00e5ff"), 2.0));
        painter.drawLine(QPointF(12, 51), QPointF(52, 51));
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

static QLabel* label(const QString& text, const char* style) {
    auto* result = new QLabel(text);
    result->setObjectName(style);
    return result;
}

static QVBoxLayout* floatingLayout(GlassPanel* panel, const QString& name) {
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(8);
    auto* header = new DragHeader(panel);
    auto* row = new QHBoxLayout(header);
    row->setContentsMargins(0, 0, 0, 0);
    auto* title = label(name, "panelTitle");
    title->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(title, 1);
    auto* close = new QPushButton("×");
    close->setObjectName("closeButton");
    close->setFixedSize(uiSize(30), uiSize(30));
    row->addWidget(close);
    QObject::connect(close, &QPushButton::clicked, panel, &QWidget::hide);
    layout->addWidget(header);

    auto* scroll = new QScrollArea(panel);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    auto* content = new QWidget(scroll);
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(12);
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);
    return contentLayout;
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    // Escala tipográfica adaptativa: referência 768 px de altura (tela de
    // referência do projeto), limitada entre 0.9x e 1.5x para manter
    // legibilidade em telas menores e não explodir em telas grandes.
    const qreal screenScale = uiScaleFactor();
    QFont baseFont(QStringLiteral("Courier New"));
    baseFont.setPointSizeF(10.0 * screenScale);
    app.setFont(baseFont);
    
    const QIcon appIcon = createApplicationIcon();
    app.setWindowIcon(appIcon);

    const QPixmap logoPixmap = appIcon.pixmap(256, 256);
    const qreal logoScale = qMin(uiScaleFactor() * 0.15, 1.5); // 15% da altura da tela, max 1.5x
    const QSize logoSize = QSize(qMax(64, qRound(256 * logoScale)), qMax(64, qRound(256 * logoScale)));
    
    sole::LightingState state;
    AudioCapture audio;
    WorkspaceWindow window;
    window.setWindowIcon(appIcon);
    window.setWindowTitle("Ligth_S0Le.0.1");
    const QRect primaryArea = QGuiApplication::primaryScreen()
        ? QGuiApplication::primaryScreen()->availableGeometry() : QRect(0, 0, 1380, 820);
    window.resize(QSize(1380, 820).boundedTo(primaryArea.size()));
    window.setMinimumSize(qMin(760, primaryArea.width()), qMin(500, primaryArea.height()));
    auto* root = new QWidget;
    root->setObjectName("root");
    auto* layout = new QVBoxLayout(root);
    layout->setContentsMargins(24, 18, 24, 18);
    layout->setSpacing(16);
    auto* topArea = new QVBoxLayout;
    topArea->setSpacing(10);
    auto* top = new QHBoxLayout;
    top->setContentsMargins(0, 0, 0, 0);
    
    // Logo do aplicativo - canto superior direito, elegante e não invasivo
    auto* logoLabel = new ClickableLabel;
    logoLabel->setPixmap(logoPixmap.scaled(logoSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setToolTip("S0LE Ligth 0.1 - Aplicativo de Iluminação Profissional");
    logoLabel->setCursor(Qt::PointingHandCursor);
    logoLabel->onClick = [&] {
        QMessageBox::about(&window, "Sobre o S0LE",
            "<h2>S0LE_Ligth 0.1</h2>"
            "<p>Aplicativo desktop de iluminação profissional</p>"
            "<p>Versão 0.1 - Desenvolvido para controle de iluminação DMX/Art-Net</p>"
            "<p>© 2026 S0Le - Todos os direitos reservados</p>");
    };
    // Empurrar os elementos restantes para a esquerda, logo fica à direita
    top->addStretch();
    top->addWidget(logoLabel);
    top->addWidget(label("S0LE", "brand"));
    top->addWidget(label("LIGHTING  /  CONTROL", "eyebrow"));
    auto* status = label("●  DESARMADO", "status");
    top->addWidget(status);
    auto* buttonFlow = new FlowLayout;
    buttonFlow->setContentsMargins(0, 0, 0, 0);
    auto* menuButton = new QPushButton("Painéis  ▾");
    auto* controlButton = new QPushButton("Controle  ↗");
    auto* usbButton = new QPushButton("Dispositivos  ○");
    buttonFlow->addWidget(usbButton);
    auto* slButton = new QPushButton("USB DMX  ○");
    slButton->setToolTip("Selecionar e ativar a saída USB Open DMX");
    buttonFlow->addWidget(slButton);
    auto* artButton = new QPushButton("Art-Net  ○");
    buttonFlow->addWidget(artButton);
    auto* faderButton = new QPushButton("Faders  ○");
    faderButton->setToolTip("Faders de nível por aparelho (estilo QLC+)");
    buttonFlow->addWidget(faderButton);
    auto* probeButton = new QPushButton("Sonda  ○");
    probeButton->setToolTip("Sonda DMX manual para identificar endereços e canais");
    buttonFlow->addWidget(probeButton);
    buttonFlow->addWidget(menuButton);
    buttonFlow->addWidget(controlButton);
    topArea->addLayout(top);
    topArea->addLayout(buttonFlow);
    layout->addLayout(topArea);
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
    auto* footer = label("ÁUDIO  ○  INATIVO      ART-NET  ○  INATIVO      USB DMX  ○  INATIVO", "footer");
    layout->addWidget(footer);
    window.setCentralWidget(root);

    const auto flags = Qt::Tool | Qt::FramelessWindowHint;
    auto* menu = new GlassPanel(&window, flags);
    auto* menuLayout = floatingLayout(menu, "Painéis");
    menuLayout->addWidget(label("Arraste pelo título para mover", "muted"));
    auto* grid = new QGridLayout;
    grid->setSpacing(8);
    menuLayout->addLayout(grid);
    const QStringList modules = {"Áudio", "Fixtures", "Cenas", "Faders", "Sonda"};
    auto place = [&](QWidget* panel, QWidget* anchor) {
        auto* screen = QGuiApplication::screenAt(anchor->mapToGlobal(anchor->rect().center()));
        if (!screen) screen = QGuiApplication::primaryScreen();
        if (!screen) return;
        const QRect area = screen->availableGeometry();
        const QSize limit(qMax(1, area.width() - 8), qMax(1, area.height() - 8));
        panel->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        panel->adjustSize();
        const QSize desired = panel->sizeHint();
        panel->setMaximumSize(limit);
        panel->resize(desired.boundedTo(limit));
        // Prefere abaixo do botão; se não couber, tenta acima; por fim ajusta.
        QPoint point = anchor->mapToGlobal(QPoint(anchor->width() - panel->width(), anchor->height() + 8));
        if (point.y() + panel->height() > area.bottom() && point.y() - panel->height() - 16 > area.top())
            point.setY(anchor->mapToGlobal(QPoint(0, -panel->height() - 8)).y());
        point.setX(qBound(area.left() + 4, point.x(), area.right() - panel->width() + 4));
        point.setY(qBound(area.top() + 4, point.y(), area.bottom() - panel->height() + 4));
        panel->move(point);
        panel->show();
        panel->raise();
    };
    auto* audioPanel = new GlassPanel(&window, flags);
    auto* audioLayout = floatingLayout(audioPanel, "Áudio  /  Yamaha MG10XUF");
    audioLayout->addWidget(label("ENTRADA USB  /  WASAPI", "panelTitle"));
    auto* audioDevice = new QComboBox;
    audioDevice->setMinimumWidth(uiSize(300));
    audioDevice->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    audioLayout->addWidget(audioDevice);
    auto* audioRefresh = new QPushButton("Atualizar entradas");
    audioLayout->addWidget(audioRefresh);
    auto* audioStart = new QPushButton("Iniciar sincronização local");
    audioLayout->addWidget(audioStart);

    auto* audioGainLow = new QSlider(Qt::Horizontal); audioGainLow->setRange(50, 800); audioGainLow->setValue(100);
    auto* audioGainMid = new QSlider(Qt::Horizontal); audioGainMid->setRange(50, 800); audioGainMid->setValue(100);
    auto* audioGainHigh = new QSlider(Qt::Horizontal); audioGainHigh->setRange(50, 800); audioGainHigh->setValue(100);
    auto* audioGain = new QSlider(Qt::Horizontal); audioGain->setRange(50, 400); audioGain->setValue(400);
    auto* audioSmoothing = new QSlider(Qt::Horizontal); audioSmoothing->setRange(0, 100); audioSmoothing->setValue(50);
    auto* audioStrobe = new QSlider(Qt::Horizontal); audioStrobe->setRange(0, 100); audioStrobe->setValue(70);
    auto* audioAgc = new QCheckBox("AGC automático");
    auto* audioScale = new QComboBox; audioScale->addItems({"Linear", "Raiz quadrada"});
    auto* audioIntensity = new QComboBox; audioIntensity->addItems({"Calm", "Normal", "Intense"}); audioIntensity->setCurrentIndex(1);

auto* midiMappingGroup = new QGroupBox("Controlador MIDI");
auto* midiLayout = new QVBoxLayout(midiMappingGroup);
auto* midiEnabled = new QCheckBox("Ativar entrada MIDI");
midiEnabled->setToolTip("Recebe controles MIDI para mapear intensidade e parâmetros de áudio.");
midiLayout->addWidget(midiEnabled);
midiLayout->addWidget(label("Dispositivo de entrada", "muted"));
auto* midiDevice = new QComboBox;
midiDevice->setMinimumWidth(uiSize(200));
midiLayout->addWidget(midiDevice);
midiLayout->addWidget(label("Parâmetro para MIDI Learn", "muted"));
auto* midiTarget = new QComboBox;
midiTarget->addItem("Intensidade mestre", "master");
midiTarget->addItem("Ganho geral do áudio", "audioGain");
midiTarget->addItem("Ganho LOW", "gainLow");
midiTarget->addItem("Ganho MID", "gainMid");
midiTarget->addItem("Ganho HI", "gainHigh");
midiTarget->addItem("Suavização", "smoothing");
midiTarget->addItem("Limiar de strobe", "strobeThreshold");
midiLayout->addWidget(midiTarget);
auto* learnBtn = new QPushButton("Aprender controle");
learnBtn->setToolTip("Selecione um parâmetro, clique aqui e mova um fader/knob ou pressione um pad.");
learnBtn->setEnabled(false);
midiLayout->addWidget(learnBtn);
auto* akaiStatus = label("Controlador Akai não detectado", "muted");
akaiStatus->setWordWrap(true);
midiLayout->addWidget(akaiStatus);
auto* midiStatus = label("Entrada MIDI desativada.", "muted");
midiStatus->setWordWrap(true);
midiLayout->addWidget(midiStatus);
audioLayout->addWidget(midiMappingGroup);

auto addAudioSlider = [&](const QString& title, QSlider* slider) {
        audioLayout->addWidget(label(title, "muted")); audioLayout->addWidget(slider); return slider;
    };
    addAudioSlider("Ganho LOW", audioGainLow);
    addAudioSlider("Ganho MID", audioGainMid);
    addAudioSlider("Ganho HI", audioGainHigh);
    addAudioSlider("Ganho geral", audioGain);
    addAudioSlider("Suavização", audioSmoothing);
    addAudioSlider("Limiar de strobe", audioStrobe);
    audioLayout->addWidget(audioAgc);
    audioLayout->addWidget(label("Escala de frequência", "muted")); audioLayout->addWidget(audioScale);
    audioLayout->addWidget(label("Intensidade", "muted")); audioLayout->addWidget(audioIntensity);

    QColor lowColor("#ed505d"), midColor("#4389ff"), highColor("#ad71ff");
    auto* lowHex = new QLineEdit(lowColor.name());
    auto* midHex = new QLineEdit(midColor.name());
    auto* highHex = new QLineEdit(highColor.name());
    auto* lowPick = new QPushButton("Cor LOW");
    auto* midPick = new QPushButton("Cor MID");
    auto* highPick = new QPushButton("Cor HI");
    auto* palette = new QComboBox;
    palette->addItems({"Cyberpunk", "Warm Stage", "Neon", "Minimal", "Personalizada"});
    audioLayout->addWidget(label("Paleta de cores", "muted")); audioLayout->addWidget(palette);
    audioLayout->addWidget(lowPick); audioLayout->addWidget(lowHex);
    audioLayout->addWidget(midPick); audioLayout->addWidget(midHex);
    audioLayout->addWidget(highPick); audioLayout->addWidget(highHex);
    auto makeMeter = [&](const QString& title, const QString& color) {
        audioLayout->addWidget(label(title, "muted"));
        auto* meter = new QProgressBar;
        meter->setRange(0, 100);
        meter->setValue(0);
        meter->setStyleSheet("QProgressBar { background: #0a1420; border: 1px solid #14384a; border-radius: 3px; text-align: center; color: #4d6a7d; } QProgressBar::chunk { background: " + color + "; border-radius: 2px; }");
        audioLayout->addWidget(meter);
        return meter;
    };
    auto* lowMeter = makeMeter("LOW  /  20–250 Hz  /  Vermelho", lowColor.name());
    auto* midMeter = makeMeter("MID  /  250–2000 Hz  /  Azul", midColor.name());
    auto* highMeter = makeMeter("HI  /  2000–12000 Hz  /  Violeta", highColor.name());
    auto* audioStatus = label("Selecione a entrada e inicie a prévia.", "muted");
    audioStatus->setWordWrap(true);
    audioStatus->setFixedWidth(uiSize(300));
    audioLayout->addWidget(audioStatus);
    std::vector<AudioEndpoint> endpoints;
    QSettings audioSettings("S0LE", "Lighting");
    sole::AudioBandsConfig audioConfig;

    std::function<void()> persistAudioConfig;
    auto buildAudioConfig = [&] {
        audioConfig.gainLow = audioGainLow->value() / 100.0f;
        audioConfig.gainMid = audioGainMid->value() / 100.0f;
        audioConfig.gainHigh = audioGainHigh->value() / 100.0f;
        audioConfig.gain = audioGain->value() / 100.0f;
        audioConfig.smoothing = audioSmoothing->value();
        audioConfig.strobeThreshold = audioStrobe->value();
        audioConfig.agc = audioAgc->isChecked();
        audioConfig.frequencyScale = audioScale->currentIndex() == 0
            ? sole::AudioFrequencyScale::Linear : sole::AudioFrequencyScale::SquareRoot;
        audioConfig.intensity = sole::AudioIntensity(audioIntensity->currentIndex());

        QJsonObject config;
        config["gainLow"] = double(audioConfig.gainLow);
        config["gainMid"] = double(audioConfig.gainMid);
        config["gainHigh"] = double(audioConfig.gainHigh);
        config["gain"] = double(audioConfig.gain);
        config["smoothing"] = audioConfig.smoothing;
        config["strobeThreshold"] = audioConfig.strobeThreshold;
        config["agc"] = audioConfig.agc;
        config["frequencyScale"] = int(audioConfig.frequencyScale);
        config["intensity"] = int(audioConfig.intensity);
        config["lowColor"] = lowHex->text().trimmed();
        config["midColor"] = midHex->text().trimmed();
        config["highColor"] = highHex->text().trimmed();
        return config;
    };

    MidiInput midiInput;
    std::vector<MidiLearnMapping> midiMappings;
    bool midiLearnMode = false;
    QString midiOpenDevice;

    auto enumerateMIDIDevices = [&] {
        const QString previous = audioSettings.value("midi/device").toString();
        midiDevice->clear();
        const UINT count = midiInGetNumDevs();
        bool apc25 = false;
        for (UINT deviceId = 0; deviceId < count; ++deviceId) {
            MIDIINCAPSW caps{};
            if (midiInGetDevCapsW(deviceId, &caps, sizeof(caps)) != MMSYSERR_NOERROR) continue;
            const QString name = QString::fromWCharArray(caps.szPname);
            midiDevice->addItem(name, uint(deviceId));
            apc25 = apc25 || name.contains("APC Key 25", Qt::CaseInsensitive)
                           || name.contains("APC25", Qt::CaseInsensitive);
        }
        const int oldIndex = midiDevice->findText(previous, Qt::MatchFixedString);
        if (oldIndex >= 0) midiDevice->setCurrentIndex(oldIndex);
        akaiStatus->setText(apc25 ? "Akai APC Key 25 detectado pelo Windows."
                                  : "Nenhum APC Key 25 detectado. Entradas MIDI listadas pelo Windows podem ser usadas.");
        if (count == 0) midiStatus->setText("Windows não reportou entradas MIDI.");
    };
    enumerateMIDIDevices();

    auto loadMidiMappings = [&] {
        for (const auto& entry : audioSettings.value("midi/mappings").toList()) {
            const QVariantMap map = entry.toMap();
            MidiLearnMapping item{map.value("device").toString(), map.value("type").toInt(),
                                  map.value("channel").toInt(), map.value("control").toInt(),
                                  map.value("target").toString()};
            if (!item.deviceName.isEmpty() && !item.target.isEmpty()) midiMappings.push_back(item);
        }
    };
    auto saveMidiMappings = [&] {
        QVariantList saved;
        for (const auto& item : midiMappings) {
            QVariantMap map;
            map.insert("device", item.deviceName); map.insert("type", item.messageType);
            map.insert("channel", item.channel); map.insert("control", item.control);
            map.insert("target", item.target); saved.push_back(map);
        }
        audioSettings.setValue("midi/mappings", saved);
        audioSettings.sync();
        return audioSettings.status() == QSettings::NoError;
    };
    loadMidiMappings();
    auto applyMidiTarget = [&](const QString& target, int value) {
        const auto scale = [value](int minimum, int maximum) {
            return minimum + (value * (maximum - minimum) + 63) / 127;
        };
        if (target == "master") slider->setValue(scale(0, 100));
        else if (target == "audioGain") audioGain->setValue(scale(50, 400));
        else if (target == "gainLow") audioGainLow->setValue(scale(50, 800));
        else if (target == "gainMid") audioGainMid->setValue(scale(50, 800));
        else if (target == "gainHigh") audioGainHigh->setValue(scale(50, 800));
        else if (target == "smoothing") audioSmoothing->setValue(scale(0, 100));
        else if (target == "strobeThreshold") audioStrobe->setValue(scale(0, 100));
    };
    auto* midiPollTimer = new QTimer(&window);
    QObject::connect(midiPollTimer, &QTimer::timeout, &window, [&] {
        for (const DWORD packed : midiInput.takeMessages()) {
            const int statusByte = int(packed & 0xff);
            const int messageType = statusByte & 0xf0;
            const int channel = statusByte & 0x0f;
            const int control = int((packed >> 8) & 0x7f);
            const int rawValue = int((packed >> 16) & 0x7f);
            if (messageType != 0xb0 && messageType != 0x90 && messageType != 0x80) continue;
            const int value = messageType == 0x80 || (messageType == 0x90 && rawValue == 0) ? 0 : rawValue;
            if (midiLearnMode) {
                MidiLearnMapping item{midiOpenDevice, messageType, channel, control,
                                      midiTarget->currentData().toString()};
                midiMappings.erase(std::remove_if(midiMappings.begin(), midiMappings.end(), [&](const auto& old) {
                    const bool notePair = (old.messageType == 0x80 || old.messageType == 0x90)
                        && (item.messageType == 0x80 || item.messageType == 0x90);
                    return old.deviceName == item.deviceName && (old.messageType == item.messageType || notePair)
                        && old.channel == item.channel && old.control == item.control;
                }), midiMappings.end());
                midiMappings.push_back(item);
                const bool saved = saveMidiMappings();
                midiLearnMode = false;
                learnBtn->setText("Aprender controle");
                midiStatus->setText(saved
                    ? QString("Controle MIDI %1 associado a %2.").arg(control).arg(midiTarget->currentText())
                    : "Controle associado nesta sessão, mas não foi possível salvar as preferências.");
                applyMidiTarget(item.target, value);
                continue;
            }
            for (const auto& item : midiMappings) {
                const bool notePair = (item.messageType == 0x80 || item.messageType == 0x90)
                    && (messageType == 0x80 || messageType == 0x90);
                if (item.deviceName == midiOpenDevice
                    && (item.messageType == messageType || notePair)
                    && item.channel == channel && item.control == control) {
                    applyMidiTarget(item.target, value);
                    break;
                }
            }
        }
    });
    midiPollTimer->start(10);
    QObject::connect(midiEnabled, &QCheckBox::toggled, &window, [&](bool enabled) {
        if (!enabled) {
            midiInput.close(); midiOpenDevice.clear(); midiLearnMode = false;
            midiDevice->setEnabled(true); learnBtn->setText("Aprender controle");
            learnBtn->setEnabled(false); midiStatus->setText("Entrada MIDI desativada.");
            return;
        }
        if (midiDevice->currentIndex() < 0) {
            QSignalBlocker blocker(midiEnabled); midiEnabled->setChecked(false);
            midiStatus->setText("Selecione uma entrada MIDI detectada antes de ativar.");
            return;
        }
        std::wstring error;
        if (!midiInput.open(midiDevice->currentData().toUInt(), error)) {
            QSignalBlocker blocker(midiEnabled); midiEnabled->setChecked(false);
            midiStatus->setText(QString::fromStdWString(error));
            return;
        }
        midiOpenDevice = midiDevice->currentText(); midiDevice->setEnabled(false);
        audioSettings.setValue("midi/device", midiOpenDevice);
        learnBtn->setEnabled(true);
        midiStatus->setText("Entrada aberta. MIDI Learn aceita CC e Note On/Off.");
    });
    QObject::connect(learnBtn, &QPushButton::clicked, &window, [&] {
        midiLearnMode = !midiLearnMode;
        learnBtn->setText(midiLearnMode ? "Cancelar aprendizado" : "Aprender controle");
        midiStatus->setText(midiLearnMode
            ? "Mova o controle físico que deseja atribuir ao parâmetro selecionado."
            : "Aprendizado cancelado.");
    });
    auto refreshInputs = [&] {
        auto old = audioDevice->currentData().toString();
        endpoints = audioInputs();
        audioDevice->clear();
        int preferred = -1;
        for (const auto& endpoint : endpoints) {
            QString name = QString::fromStdWString(endpoint.name);
            audioDevice->addItem((endpoint.loopback ? "Retorno local  /  " : "Entrada  /  ") + name, QString::fromStdWString(endpoint.id));
            if (!endpoint.loopback && name.contains("MG-XU", Qt::CaseInsensitive) && name.contains("2"))
                preferred = audioDevice->count() - 1;
        }
        if (old.isEmpty()) old = audioSettings.value("audio/endpoint").toString();
        int previous = audioDevice->findData(old);
        if (previous >= 0) audioDevice->setCurrentIndex(previous);
        else if (preferred >= 0) audioDevice->setCurrentIndex(preferred);
        audioStart->setEnabled(!endpoints.empty());
        audioStatus->setText(endpoints.empty() ? "Nenhuma entrada de áudio ativa." : "Entrada disponível. Captura desligada.");
    };
    auto stopAudio = [&] {
        audio.stop();
        audioDevice->setEnabled(true);
        audioRefresh->setEnabled(true);
        audioStart->setText("Iniciar sincronização local");
        stage->setAudioPreview({}, false);
        lowMeter->setValue(0); midMeter->setValue(0); highMeter->setValue(0);
    };

    auto applyAudioColors = [&] {
        const QColor low(lowHex->text().trimmed()), mid(midHex->text().trimmed()), high(highHex->text().trimmed());
        if (low.isValid()) lowMeter->setStyleSheet("QProgressBar { background: #0a1420; border: 1px solid #14384a; border-radius: 3px; text-align: center; color: #4d6a7d; } QProgressBar::chunk { background: " + low.name() + "; border-radius: 2px; }");
        if (mid.isValid()) midMeter->setStyleSheet("QProgressBar { background: #0a1420; border: 1px solid #14384a; border-radius: 3px; text-align: center; color: #4d6a7d; } QProgressBar::chunk { background: " + mid.name() + "; border-radius: 2px; }");
        if (high.isValid()) highMeter->setStyleSheet("QProgressBar { background: #0a1420; border: 1px solid #14384a; border-radius: 3px; text-align: center; color: #4d6a7d; } QProgressBar::chunk { background: " + high.name() + "; border-radius: 2px; }");
    };

    auto applyAudioConfigJson = [&](const QJsonObject& config) {
        audioGainLow->setValue(qBound(50, int(config.value("gainLow").toDouble(1.0) * 100), 800));
        audioGainMid->setValue(qBound(50, int(config.value("gainMid").toDouble(1.0) * 100), 800));
        audioGainHigh->setValue(qBound(50, int(config.value("gainHigh").toDouble(1.0) * 100), 800));
        audioGain->setValue(qBound(50, int(config.value("gain").toDouble(4.0) * 100), 400));
        audioSmoothing->setValue(qBound(0, config.value("smoothing").toInt(50), 100));
        audioStrobe->setValue(qBound(0, config.value("strobeThreshold").toInt(70), 100));
        audioAgc->setChecked(config.value("agc").toBool(false));
        audioScale->setCurrentIndex(qBound(0, config.value("frequencyScale").toInt(0), 1));
        audioIntensity->setCurrentIndex(qBound(0, config.value("intensity").toInt(1), 2));
        lowHex->setText(config.value("lowColor").toString("#ed505d"));
        midHex->setText(config.value("midColor").toString("#4389ff"));
        highHex->setText(config.value("highColor").toString("#ad71ff"));
        applyAudioColors();
        buildAudioConfig();
        audio.setConfig(audioConfig);
    };

    auto persistAndApply = [&] {
        QJsonObject config = buildAudioConfig();
        applyAudioColors();
        audio.setConfig(audioConfig);
        for (auto it = config.begin(); it != config.end(); ++it)
            audioSettings.setValue("audio/" + it.key(), it.value().toVariant());
        if (persistAudioConfig) persistAudioConfig();
    };
    QObject::connect(audioRefresh, &QPushButton::clicked, &window, refreshInputs);
    for (auto* slider : {audioGainLow, audioGainMid, audioGainHigh, audioGain, audioSmoothing, audioStrobe})
        QObject::connect(slider, &QSlider::valueChanged, &window, persistAndApply);
    QObject::connect(audioAgc, &QCheckBox::toggled, &window, persistAndApply);
    QObject::connect(audioScale, &QComboBox::currentIndexChanged, &window, persistAndApply);
    QObject::connect(audioIntensity, &QComboBox::currentIndexChanged, &window, persistAndApply);

    auto connectColor = [&](QLineEdit* hex, QPushButton* pick) {
        QObject::connect(pick, &QPushButton::clicked, &window, [&, hex] {
            QColor color = QColorDialog::getColor(QColor(hex->text()), &window, "Escolher cor da banda");
            if (!color.isValid()) return;
            hex->setText(color.name());
            persistAndApply();
        });
        QObject::connect(hex, &QLineEdit::editingFinished, &window, [&] {
            if (QColor(hex->text()).isValid()) persistAndApply();
        });
    };
    connectColor(lowHex, lowPick);
    connectColor(midHex, midPick);
    connectColor(highHex, highPick);
    QObject::connect(palette, &QComboBox::currentIndexChanged, &window, [&](int index) {
        if (index == 0) { lowHex->setText("#ff2ea6"); midHex->setText("#00e5ff"); highHex->setText("#a855f7"); }
        else if (index == 1) { lowHex->setText("#ff4d00"); midHex->setText("#ffd166"); highHex->setText("#fff4cc"); }
        else if (index == 2) { lowHex->setText("#ff006e"); midHex->setText("#00d4ff"); highHex->setText("#8338ec"); }
        else if (index == 3) { lowHex->setText("#d8e8f0"); midHex->setText("#7fa8bd"); highHex->setText("#4d6a7d"); }
        else return;
        persistAndApply();
    });
    QObject::connect(audioDevice, &QComboBox::currentIndexChanged, &window, [&](int) {
        if (audioDevice->currentIndex() >= 0)
            audioSettings.setValue("audio/endpoint", audioDevice->currentData());
    });
    QObject::connect(audioStart, &QPushButton::clicked, &window, [&] {
        if (audio.running()) {
            stopAudio();
            audioStatus->setText("Captura desligada.");
        } else if (audioDevice->currentIndex() >= 0
                   && audioDevice->currentIndex() < int(endpoints.size())) {
            audio.setConfig(audioConfig);
            audio.start(audioDevice->currentData().toString().toStdWString(),
                        endpoints[std::size_t(audioDevice->currentIndex())].loopback);
            audioDevice->setEnabled(false);
            audioRefresh->setEnabled(false);
            audioStart->setText("Parar sincronização local");
            audioStatus->setText("Capturando áudio para a prévia local.");
        }
    });
    auto* audioTimer = new QTimer(&window);
    QObject::connect(audioTimer, &QTimer::timeout, &window, [&] {
        if (audio.running()) {
            auto b = audio.levels();
            lowMeter->setValue(int(b.low * 100));
            midMeter->setValue(int(b.mid * 100));
            highMeter->setValue(int(b.high * 100));
            stage->setAudioPreview(b, true);
        } else if (!audioDevice->isEnabled()) {
            long error = audio.error();
            stopAudio();
            audioStatus->setText(QString("Captura interrompida. HRESULT 0x%1").arg(quint32(error), 8, 16, QLatin1Char('0')));
        }
    });
    audioTimer->start(50);
    QObject::connect(&app, &QApplication::aboutToQuit, &window, stopAudio);
    refreshInputs();
    ShowWorkspace workspace(&window, state, [&] { return audio.running(); },
        [&] { return audio.levels(); }, [&] { return audioDevice->currentData().toString(); },
        [&](QString id) {
            const bool wasRunning = audio.running();
            const QString runningId = audioDevice->currentData().toString();
            if (wasRunning) stopAudio();
            refreshInputs();
            int i = audioDevice->findData(id);
            if (i >= 0) audioDevice->setCurrentIndex(i);
            else if (!id.isEmpty()) audioStatus->setText("A entrada salva neste projeto está indisponível. Selecione outra.");
            // Se a entrada efetiva não mudou, retoma a captura automaticamente —
            // abrir um projeto não pode deixar o modo reativo mudo.
            if (wasRunning && audioDevice->currentData().toString() == runningId)
                audioStart->click();
        }, [&](const std::vector<QColor>& colors) { stage->setShowColors(colors); });

    persistAudioConfig = [&] {
        workspace.setAudioProjectConfig(buildAudioConfig());
    };
    std::function<void()> syncProjectAudioConfig;
    syncProjectAudioConfig = [&] {
        QJsonObject config = workspace.audioProjectConfig();
        if (config.isEmpty()) {
            config["gainLow"] = audioSettings.value("audio/gainLow", 1.0).toDouble();
            config["gainMid"] = audioSettings.value("audio/gainMid", 1.0).toDouble();
            config["gainHigh"] = audioSettings.value("audio/gainHigh", 1.0).toDouble();
            config["gain"] = audioSettings.value("audio/gain", 4.0).toDouble();
            config["smoothing"] = audioSettings.value("audio/smoothing", 50).toInt();
            config["strobeThreshold"] = audioSettings.value("audio/strobeThreshold", 70).toInt();
            config["agc"] = audioSettings.value("audio/agc", false).toBool();
            config["frequencyScale"] = audioSettings.value("audio/frequencyScale", 0).toInt();
            config["intensity"] = audioSettings.value("audio/intensity", 1).toInt();
            config["lowColor"] = audioSettings.value("audio/lowColor", "#ed505d").toString();
            config["midColor"] = audioSettings.value("audio/midColor", "#4389ff").toString();
            config["highColor"] = audioSettings.value("audio/highColor", "#ad71ff").toString();
        }
        applyAudioConfigJson(config);
    };
    syncProjectAudioConfig();

    QObject::connect(slButton, &QPushButton::clicked, &window, [&] { workspace.output(); });
    QAction* followAudioAction = nullptr;
    auto* outputStatusTimer = new QTimer(&window);
    QObject::connect(outputStatusTimer, &QTimer::timeout, &window, [&] {
        slButton->setText(workspace.usbActive() ? "USB DMX  ●" : "USB DMX  ○");
        const QString project = workspace.currentProjectName();
        const QString output = state.armed() ? "Saída Armada" : "Saída Desarmada";
        const QString audioStatus = audio.running() ? "Áudio Ativo" : "Áudio Inativo";
        const QString followStatus = workspace.followsAudio()
            ? (audio.running() ? "Seguindo áudio" : "Aguardando áudio") : "Modo manual";
        window.setWindowTitle("S0LE_Ligth — " + project + " — " + output + " — "
                              + audioStatus + " — " + followStatus);
        if (followAudioAction) {
            const QSignalBlocker blocker(followAudioAction);
            followAudioAction->setChecked(workspace.followsAudio());
            followAudioAction->setToolTip(workspace.followsAudio()
                ? (audio.running() ? "Seguimento ativo. Desmarque para manter o visual atual e usar cenas/valores manuais."
                                   : "Seguimento armado, aguardando captura. Inicie o áudio ou desmarque para controle manual.")
                : "Seguimento pausado. Efeitos e reações por canal não acompanham o áudio; marque para retomar.");
        }
        slButton->setToolTip(workspace.usbActive() ? "Saída USB ativa / " + workspace.usbName()
                                                   : "Selecionar e ativar a saída USB Open DMX");
    });
    outputStatusTimer->start(250);
    stage->bind(&workspace);
    auto* inspector = new CompositionInspector(workspace, stage, &window);
    window.addDockWidget(Qt::RightDockWidgetArea, inspector);
    stage->onSelect = [inspector](QString id) { inspector->select(id); };
    stage->onMove = [inspector](QString) { inspector->updatePosition(); };
    auto* faderPanel = new GlassPanel(&window, flags);
    auto* faderLayout = floatingLayout(faderPanel, "Faders  /  Nível por aparelho");
    faderLayout->addWidget(label("Arraste para ajustar  ·  0–100%  ·  salvo no projeto", "muted"));
    auto* faderStrip = new FaderStrip(workspace);
    faderLayout->addWidget(faderStrip, 1);
    faderStrip->onSelect = [inspector](QString id) { inspector->select(id); };
    QObject::connect(faderButton, &QPushButton::clicked, &window, [&] {
        if (faderPanel->isVisible()) faderPanel->hide();
        else { place(faderPanel, faderButton); faderStrip->refresh(); }
    });
    QObject::connect(audioDevice, &QComboBox::currentIndexChanged, &window, [&](int i) {
        if (i >= 0) workspace.audioSelectionChanged();
    });
    window.closeGuard = [&] { return workspace.canClose(); };
    window.safeShutdown = [&] {
        stopAudio();
        state.stop();
        workspace.shutdown();
    };
    auto* fileMenu = window.menuBar()->addMenu("Arquivo");
    auto* newAction = fileMenu->addAction("Novo");
    newAction->setShortcut(QKeySequence::New);
    newAction->setToolTip("Cria um projeto novo.");
    QObject::connect(newAction, &QAction::triggered, &window, [&] { workspace.newProject(); syncProjectAudioConfig(); inspector->refresh(); faderStrip->refresh(); });
    auto* openAction = fileMenu->addAction("Abrir…");
    openAction->setShortcut(QKeySequence::Open);
    openAction->setToolTip("Abre um projeto S0LE salvo em arquivo .s0le.json.");
    QObject::connect(openAction, &QAction::triggered, &window, [&] { workspace.openProject(); syncProjectAudioConfig(); inspector->refresh(); faderStrip->refresh(); });
    auto* saveAction = fileMenu->addAction("Salvar");
    saveAction->setShortcut(QKeySequence::Save);
    saveAction->setToolTip("Salva as alterações do projeto atual.");
    QObject::connect(saveAction, &QAction::triggered, &window, [&] { workspace.saveProject(); });
    auto* saveAs = fileMenu->addAction("Salvar como…");
    saveAs->setShortcut(QKeySequence::SaveAs);
    saveAs->setToolTip("Salva o projeto atual em outro arquivo .s0le.json.");
    QObject::connect(saveAs, &QAction::triggered, &window, [&] { workspace.saveProject(true); });
    auto* recentMenu = fileMenu->addMenu("Projetos recentes");
    std::function<void()> rebuildRecentMenu;
    rebuildRecentMenu = [&] {
        recentMenu->clear();
        for (const QString& path : workspace.recentProjects()) {
            QFileInfo info(path);
            auto* action = recentMenu->addAction(QFontMetrics(recentMenu->font())
                .elidedText(info.fileName(), Qt::ElideMiddle, uiSize(280)));
            action->setToolTip(path);
            QObject::connect(action, &QAction::triggered, &window, [&, path] {
                QSettings settings("S0LE", "Lighting");
                QStringList recent = settings.value("projects/recent").toStringList();
                if (!QFileInfo::exists(path)) {
                    recent.removeAll(path);
                    settings.setValue("projects/recent", recent);
                    rebuildRecentMenu();
                    QMessageBox::warning(&window, "Projeto recente indisponível",
                                         "O arquivo não foi encontrado e será removido da lista:\n" + path);
                    return;
                }
                workspace.openProject(path);
                syncProjectAudioConfig();
                inspector->refresh();
                faderStrip->refresh();
                rebuildRecentMenu();
            });
        }
        if (recentMenu->isEmpty()) recentMenu->addAction("Nenhum projeto recente")->setEnabled(false);
    };
    rebuildRecentMenu();
    QObject::connect(recentMenu, &QMenu::aboutToShow, &window, rebuildRecentMenu);
    fileMenu->addSeparator();
    QObject::connect(fileMenu->addAction("Sair"), &QAction::triggered, &window, [&] { window.close(); });
    auto* configMenu = window.menuBar()->addMenu("Configurações");
    auto* audioConfigAction = configMenu->addAction("Entrada de áudio…");
    audioConfigAction->setToolTip("Escolhe a entrada e ajusta a captura de áudio e o MIDI Learn.");
    QObject::connect(audioConfigAction, &QAction::triggered, &window,
                     [&] { place(audioPanel, menuButton); });
    auto* usbOutputAction = configMenu->addAction("Saída DMX USB…");
    usbOutputAction->setToolTip("Configura a interface USB DMX; a transmissão exige ativação e armamento separados.");
    QObject::connect(usbOutputAction, &QAction::triggered, &window,
                     [&] { workspace.output(); });
    auto* showMenu = window.menuBar()->addMenu("Espetáculo");
    auto* fixturesAction = showMenu->addAction("Fixtures e patch…");
    fixturesAction->setToolTip("Cadastra aparelhos e configura endereços e funções dos canais DMX.");
    QObject::connect(fixturesAction, &QAction::triggered, &window,
                     [&] { workspace.fixtures(); inspector->refresh(); faderStrip->refresh(); });
    auto* scenesAction = showMenu->addAction("Cenas…");
    scenesAction->setToolTip("Cria, edita e executa cenas do espetáculo.");
    QObject::connect(scenesAction, &QAction::triggered, &window,
                     [&] { workspace.scenes(); });
    auto* timelineAction = showMenu->addAction("Timeline / Cues…");
    timelineAction->setToolTip("Organiza cues por tempo e reproduz arquivos WAV compatíveis.");
    QObject::connect(timelineAction, &QAction::triggered, &window,
                     [&] { workspace.timeline(); });
    followAudioAction = showMenu->addAction("Seguir áudio");
    followAudioAction->setCheckable(true);
    followAudioAction->setChecked(workspace.followsAudio());
    followAudioAction->setStatusTip("Ativa os efeitos e as reações de canal ligados à captura de áudio.");
    followAudioAction->setToolTip("Ligado: efeitos e reações por canal acompanham o áudio. Desligado: mantém o controle manual/cenas.");
    QObject::connect(followAudioAction, &QAction::toggled, &window,
                     [&](bool enabled) { workspace.setAudioFollow(enabled); });
    auto* demoAction = showMenu->addAction("Preparar demonstração Yamaha / 5 PARs…");
    demoAction->setToolTip("Carrega um exemplo de 5 PARs e tenta selecionar a entrada Yamaha; não ativa nem arma a saída DMX.");
    QObject::connect(demoAction, &QAction::triggered, &window, [&] {
        if (!workspace.prepareDemo()) return;
        state.stop();
        slider->setValue(25);
        state.setIntensity(25);
        if (audio.running()) stopAudio();
        refreshInputs();
        int selected = -1;
        for (int i = 0; i < audioDevice->count(); ++i) {
            QString name = audioDevice->itemText(i);
            if (name.startsWith("Entrada") && name.contains("MG-XU", Qt::CaseInsensitive)) {
                if (selected < 0) selected = i;
                if (name.contains("2")) { selected = i; break; }
            }
        }
        if (selected >= 0) { audioDevice->setCurrentIndex(selected); audioStart->click(); }
        inspector->refresh(); faderStrip->refresh();
        stage->update();
        QMessageBox::information(&window, "Demonstração preparada",
            selected >= 0 ? "Entrada Yamaha selecionada. Confira os medidores. O perfil DMX é provisório. Valide os canais na sonda antes de ativar a saída USB e armar."
                          : "Perfil provisório preparado. Selecione a entrada Yamaha em Configurações de áudio. Valide os canais na sonda antes de ativar a saída USB e armar.");
    });
    auto* viewMenu = window.menuBar()->addMenu("Exibir");
    auto* inspectorAction = inspector->toggleViewAction();
    inspectorAction->setToolTip("Mostra ou oculta o painel de propriedades e canais do fixture selecionado.");
    viewMenu->addAction(inspectorAction);
    auto* helpMenu = window.menuBar()->addMenu("Ajuda");
    auto* helpAction = helpMenu->addAction("Guia de uso");
    helpAction->setShortcut(QKeySequence::HelpContents);
    helpAction->setToolTip("Abre o guia de operação e diagnóstico. Atalho: F1.");
    QObject::connect(helpAction, &QAction::triggered, &window, [&] { workspace.guide(); });
    QObject::connect(audioStart, &QPushButton::clicked, &window, [&] {
        if (audio.running()) workspace.followAudio();
    });
    auto* artPanel = new GlassPanel(&window, flags);
    auto* artLayout = floatingLayout(artPanel, "Saída Art-Net");
    artLayout->addWidget(label("Lumikit PRO 2 RDM", "panelTitle"));
    artLayout->addWidget(label("Destino  /  192.168.0.30:6454", "muted"));
    auto* universe0 = new QCheckBox("Universo 0");
    auto* universe1 = new QCheckBox("Universo 1");
    universe0->setChecked(true);
    artLayout->addWidget(universe0); artLayout->addWidget(universe1);
    auto* enableArt = new QCheckBox("Autorizar saída Art-Net", artPanel);
    enableArt->hide();
    auto* artToggle = new QPushButton("Ativar saída Art-Net");
    artLayout->addWidget(artToggle);
    auto* artProbe = new QPushButton("Sonda Art-Net (3s)");
    artLayout->addWidget(artProbe);
    auto* artStatus = label("Saída desativada.", "muted");
    artStatus->setWordWrap(true); artLayout->addWidget(artStatus);
    QUdpSocket artSocket;
    const QHostAddress artAddress("192.168.0.30");
    int sequence = 0;
    bool sentArt = false;
    auto sendArt = [&](bool blackout) {
        sequence = sequence % 255 + 1;
        auto frame = blackout ? sole::DmxFrame{} : workspace.outputFrame();
        const int active = blackout ? 0 : int(std::count_if(frame.begin(), frame.end(),
            [](unsigned char v) { return v != 0; }));
        bool ok = true;
        for (int universe = 0; universe < 2; ++universe) {
            if (!(universe == 0 ? universe0 : universe1)->isChecked()) continue;
            const auto packet = sole::makeArtDmx(static_cast<std::uint16_t>(universe),
                                                static_cast<std::uint8_t>(sequence), frame);
            auto written = artSocket.writeDatagram(reinterpret_cast<const char*>(packet.data()),
                                  qint64(packet.size()), artAddress, 6454);
            if (written != qint64(packet.size())) ok = false; else sentArt = true;
        }
        const QString statusText = blackout ? QStringLiteral("Quadro zero enviado.")
            : QStringLiteral("Composição enviada — %1 canais ativos.").arg(active);
        const QString text = ok ? statusText : "Falha UDP: " + artSocket.errorString();
        if (artStatus->text() != text) artStatus->setText(text);
    };
    auto stopArt = [&] { if (sentArt) { sendArt(true); sentArt = false; } };
    std::function<void()> stopProbeSequence;
    window.safeShutdown = [&] {
        if (stopProbeSequence) stopProbeSequence();
        stopAudio();
        stopArt();
        enableArt->setChecked(false);
        state.stop();
        workspace.shutdown();
    };
    QObject::connect(enableArt, &QCheckBox::toggled, &window, [&](bool enabled) {
        if (!enabled) { stopArt(); artStatus->setText("Saída desativada."); }
        else artStatus->setText("Saída autorizada. Arme o controle para transmitir.");
        universe0->setEnabled(!enabled); universe1->setEnabled(!enabled);
        artButton->setText(enabled ? "Art-Net  ●" : "Art-Net  ○");
        artToggle->setText(enabled ? "Desativar saída Art-Net" : "Ativar saída Art-Net");
    });
    QObject::connect(artToggle, &QPushButton::clicked, &window, [&] {
        if (enableArt->isChecked()) { enableArt->setChecked(false); return; }
        if (!universe0->isChecked() && !universe1->isChecked()) {
            artStatus->setText("Selecione ao menos um universo Art-Net."); return;
        }
        if (QMessageBox::warning(&window, "Autorizar Art-Net",
              "A composição será enviada aos universos selecionados. Os demais canais serão zerados. Confirme que estes universos estão reservados ao S0LE.",
              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        enableArt->setChecked(true);
    });
    sole::DmxFrame probeFrame{};
    for (const auto& p : sole::parPlan) {
        int channels = p.color == "RGB" ? 4 : 5;
        for (int c = 0; c < channels && c < p.footprint; ++c)
            probeFrame[std::size_t(p.address - 1 + c)] = 255;
    }
    int probeTicks = 0;
    auto* probeTimer = new QTimer(&window);
    probeTimer->setInterval(40);
    QObject::connect(probeTimer, &QTimer::timeout, &window, [&] {
        ++probeTicks;
        const bool last = probeTicks >= 75;
        sequence = sequence % 255 + 1;
        bool ok = true;
        for (int universe = 0; universe < 2; ++universe) {
            if (!(universe == 0 ? universe0 : universe1)->isChecked()) continue;
            auto frame = last ? sole::DmxFrame{} : probeFrame;
            const auto packet = sole::makeArtDmx(static_cast<std::uint16_t>(universe),
                                                static_cast<std::uint8_t>(sequence), frame);
            auto written = artSocket.writeDatagram(reinterpret_cast<const char*>(packet.data()),
                                  qint64(packet.size()), artAddress, 6454);
            if (written != qint64(packet.size())) ok = false;
        }
        if (!ok) artStatus->setText("Falha UDP: " + artSocket.errorString());
        if (last) { probeTimer->stop(); probeTicks = 0; artStatus->setText("Sonda Art-Net concluída."); }
    });
    QObject::connect(artProbe, &QPushButton::clicked, &window, [&] {
        if (!enableArt->isChecked()) {
            artStatus->setText("Ative a saída Art-Net antes da sonda."); return;
        }
        if (probeTimer->isActive()) { probeTimer->stop(); probeTicks = 0; return; }
        probeTicks = 0; probeTimer->start();
        artStatus->setText("Sonda Art-Net em andamento — todos os PARLEDs devem acender.");
    });
    auto* artTimer = new QTimer(&window);
    QObject::connect(artTimer, &QTimer::timeout, &window, [&] {
        if (enableArt->isChecked() && (state.armed() || workspace.probeActive())) sendArt(false); else stopArt();
    });
    artTimer->start(40);
    auto* probePanel = new GlassPanel(&window, flags);
    auto* probeLayout = floatingLayout(probePanel, "Sonda DMX  /  identificação física");
    probeLayout->addWidget(label("Ignora o espetáculo e mantém o último quadro até você mudar. "
                                 "Exige Art-Net autorizado ou USB DMX ativa.", "muted"));
    auto* probeTarget = new QComboBox;
    probeTarget->setMinimumWidth(uiSize(280));
    probeTarget->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    probeLayout->addWidget(probeTarget);
    auto* probeManualBox = new QWidget(probePanel);
    auto* probeManualRow = new QHBoxLayout(probeManualBox);
    probeManualRow->setContentsMargins(0, 0, 0, 0);
    auto* probeAddr = new QSpinBox; probeAddr->setRange(1, 512); probeAddr->setPrefix("Endereço ");
    auto* probeCount = new QSpinBox; probeCount->setRange(1, 24); probeCount->setValue(7); probeCount->setPrefix("Canais ");
    probeManualRow->addWidget(probeAddr); probeManualRow->addWidget(probeCount); probeManualRow->addStretch();
    probeManualBox->hide();
    probeLayout->addWidget(probeManualBox);
    auto* probeValueRow = new QHBoxLayout;
    auto* probeValue = new QSlider(Qt::Horizontal); probeValue->setRange(0, 255); probeValue->setValue(128);
    auto* probeValueSpin = new QSpinBox; probeValueSpin->setRange(0, 255); probeValueSpin->setValue(128);
    probeValueSpin->setFixedWidth(uiSize(70));
    probeValueRow->addWidget(probeValue, 1); probeValueRow->addWidget(probeValueSpin);
    probeLayout->addLayout(probeValueRow);
    probeLayout->addWidget(label("CANAIS  /  clique para isolar", "panelTitle"));
    auto* probeGrid = new QGridLayout;
    probeGrid->setSpacing(6);
    probeLayout->addLayout(probeGrid);
    auto* probeAll = new QPushButton("Todos os canais");
    auto* probeBlack = new QPushButton("Apagar tudo");
    probeBlack->setObjectName("stop");
    auto* probeBtnRow = new QHBoxLayout;
    probeBtnRow->addWidget(probeAll); probeBtnRow->addWidget(probeBlack); probeBtnRow->addStretch();
    probeLayout->addLayout(probeBtnRow);
    probeLayout->addWidget(label("SEQUÊNCIA AUTOMÁTICA", "panelTitle"));
    auto* probeSeqRow = new QHBoxLayout;
    auto* probeSeqMode = new QComboBox;
    probeSeqMode->addItem("Canal sozinho", 0);
    probeSeqMode->addItem("Todos menos o canal", 1);
    probeSeqMode->addItem("Todos acesos", 2);
    auto* probeSeqSecs = new QSpinBox; probeSeqSecs->setRange(2, 15); probeSeqSecs->setValue(5); probeSeqSecs->setSuffix(" s");
    auto* probeSeqBtn = new QPushButton("Iniciar sequência");
    probeSeqRow->addWidget(probeSeqMode, 1); probeSeqRow->addWidget(probeSeqSecs); probeSeqRow->addWidget(probeSeqBtn);
    probeLayout->addLayout(probeSeqRow);
    auto* probeStatus = label("Sonda inativa.", "muted");
    probeStatus->setWordWrap(true); probeStatus->setFixedWidth(uiSize(320));
    probeLayout->addWidget(probeStatus);
    auto probeTargetInfo = [&]() -> std::pair<int,int> {
        int idx = probeTarget->currentIndex();
        if (idx >= 0 && idx < int(workspace.visualFixtures().size())) {
            const auto& f = workspace.visualFixtures()[std::size_t(idx)];
            return {f.address, int(f.channels.size())};
        }
        return {probeAddr->value(), probeCount->value()};
    };
    auto probeApply = [&](int mode, int channel) {
        auto [addr, count] = probeTargetInfo();
        sole::DmxFrame frame{};
        const int v = probeValueSpin->value();
        for (int c = 0; c < count; ++c) {
            const int idx = addr - 1 + c;
            if (idx < 0 || idx >= 512) continue;
            if (mode == 0) frame[std::size_t(idx)] = (c == channel) ? std::uint8_t(v) : 0;
            else if (mode == 1) frame[std::size_t(idx)] = (c == channel) ? 0 : std::uint8_t(v);
            else frame[std::size_t(idx)] = std::uint8_t(v);
        }
        workspace.setProbeFrame(frame);
        QString desc;
        if (mode == 0) desc = QString("Canal %1 sozinho (d%2)").arg(channel + 1).arg(addr + channel, 3, 10, QLatin1Char('0'));
        else if (mode == 1) desc = QString("Todos menos canal %1").arg(channel + 1);
        else desc = "Todos os canais";
        probeStatus->setText(QString("Sonda ativa — %1 @%2% · valor %3. Observe o aparelho; mude ou apague quando terminar.")
            .arg(desc).arg(addr, 3, 10, QLatin1Char('0')).arg(v));
        return frame;
    };
    QVector<QPair<QString, sole::DmxFrame>> seqSteps;
    int seqIndex = -1;
    qint64 seqLastMs = 0;
    auto* seqTimer = new QTimer(&window);
    seqTimer->setInterval(100);
    auto seqRefreshButtons = [&] {
        probeSeqBtn->setText(seqTimer->isActive() ? "Parar sequência" : "Iniciar sequência");
    };
    auto seqStop = [&] {
        seqTimer->stop(); seqIndex = -1; seqRefreshButtons();
    };
    stopProbeSequence = seqStop;
    auto seqBuild = [&] {
        seqSteps.clear();
        auto [addr, count] = probeTargetInfo();
        const int v = probeValueSpin->value();
        const int mode = probeSeqMode->currentData().toInt();
        auto makeFrame = [&](int only) {
            sole::DmxFrame frame{};
            for (int c = 0; c < count; ++c) {
                const int idx = addr - 1 + c;
                if (idx < 0 || idx >= 512) continue;
                if (mode == 2 || (mode == 0 && c == only) || (mode == 1 && c != only))
                    frame[std::size_t(idx)] = std::uint8_t(v);
            }
            return frame;
        };
        if (mode == 2) {
            seqSteps.append({QString("Todos acesos @d%1").arg(addr, 3, 10, QLatin1Char('0')), makeFrame(-1)});
        } else {
            for (int c = 0; c < count; ++c) {
                const QString label = mode == 0
                    ? QString("Canal %1 sozinho (d%2)").arg(c + 1).arg(addr + c, 3, 10, QLatin1Char('0'))
                    : QString("Todos menos canal %1").arg(c + 1);
                seqSteps.append({label, makeFrame(c)});
            }
        }
        seqSteps.append({QString("Fim — quadro zerado"), sole::DmxFrame{}});
    };
    QObject::connect(seqTimer, &QTimer::timeout, &window, [&] {
        if (seqSteps.isEmpty() || seqIndex < 0) { seqStop(); return; }
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (now - seqLastMs < qint64(probeSeqSecs->value()) * 1000) return;
        seqLastMs = now;
        workspace.setProbeFrame(seqSteps[std::size_t(seqIndex)].second);
        probeStatus->setText(QString("Sequência %1/%2 — %3. Observe o aparelho.")
            .arg(seqIndex + 1).arg(seqSteps.size()).arg(seqSteps[std::size_t(seqIndex)].first));
        ++seqIndex;
        if (seqIndex >= seqSteps.size()) {
            seqStop();
            probeStatus->setText("Sequência concluída — quadro zerado transmitido. Apague ou inicie outra.");
        }
    });
    auto seqStart = [&] {
        if (seqTimer->isActive()) { seqStop(); return; }
        if (!enableArt->isChecked() && !workspace.usbActive()) {
            probeStatus->setText("Ative a saída Art-Net ou USB DMX antes de sondar."); return;
        }
        seqBuild();
        if (seqSteps.isEmpty()) return;
        seqIndex = 0; seqLastMs = QDateTime::currentMSecsSinceEpoch();
        seqTimer->start(); seqRefreshButtons();
        probeStatus->setText(QString("Sequência iniciada — %1 etapas de %2s.")
            .arg(seqSteps.size()).arg(probeSeqSecs->value()));
    };
    QObject::connect(probeSeqBtn, &QPushButton::clicked, &window, seqStart);
    auto rebuildProbeGrid = [&] {
        while (QLayoutItem* item = probeGrid->takeAt(0)) { delete item->widget(); delete item; }
        auto [addr, count] = probeTargetInfo();
        for (int c = 0; c < count && c < 16; ++c) {
            auto* b = new QPushButton(QString("C%1").arg(c + 1));
            b->setToolTip(QString("Isolar canal %1 — endereço d%2").arg(c + 1).arg(addr + c, 3, 10, QLatin1Char('0')));
            const int ch = c;
            QObject::connect(b, &QPushButton::clicked, &window, [&, ch] { probeApply(0, ch); });
            probeGrid->addWidget(b, c / 4, c % 4);
        }
        if (count > 16) probeStatus->setText(QString("Aparelho com %1 canais — use os botões C1–C16 ou a sequência.").arg(count));
    };
    auto refreshProbeTargets = [&] {
        const QString previous = probeTarget->currentText();
        probeTarget->clear();
        const auto& fixtures = workspace.visualFixtures();
        for (int i = 0; i < int(fixtures.size()); ++i) {
            const auto& f = fixtures[std::size_t(i)];
            probeTarget->addItem(QString("%1  ·  d%2  ·  %3 canais").arg(f.name).arg(f.address, 3, 10, QLatin1Char('0')).arg(f.channels.size()), i);
        }
        probeTarget->addItem("— Manual —", -1);
        int idx = probeTarget->findText(previous);
        probeTarget->setCurrentIndex(idx >= 0 ? idx : 0);
        const bool manual = probeTarget->currentData().toInt() < 0;
        probeManualBox->setVisible(manual);
        rebuildProbeGrid();
    };
    QObject::connect(probeTarget, &QComboBox::currentIndexChanged, &window, [&](int) {
        const bool manual = probeTarget->currentData().toInt() < 0;
        probeManualBox->setVisible(manual);
        if (!manual) {
            const int fi = probeTarget->currentData().toInt();
            if (fi >= 0 && fi < int(workspace.visualFixtures().size())) {
                const auto& f = workspace.visualFixtures()[std::size_t(fi)];
                probeAddr->setValue(f.address); probeCount->setValue(int(f.channels.size()));
            }
        }
        rebuildProbeGrid();
    });
    QObject::connect(probeValue, &QSlider::valueChanged, &window, [&](int v) {
        QSignalBlocker block(probeValueSpin); probeValueSpin->setValue(v);
    });
    QObject::connect(probeValueSpin, &QSpinBox::valueChanged, &window, [&](int v) {
        QSignalBlocker block(probeValue); probeValue->setValue(v);
    });
    QObject::connect(probeAll, &QPushButton::clicked, &window, [&] { seqStop(); probeApply(2, -1); });
    QObject::connect(probeBlack, &QPushButton::clicked, &window, [&] {
        seqStop(); workspace.setProbeFrame(sole::DmxFrame{});
        probeStatus->setText("Sonda ativa — todos os canais zerados. Aparelhos devem apagar.");
    });
    if (auto* closeBtn = probePanel->findChild<QPushButton*>("closeButton"))
        QObject::connect(closeBtn, &QPushButton::clicked, &window, [&] { seqStop(); workspace.clearProbe(); });
    QObject::connect(probeButton, &QPushButton::clicked, &window, [&] {
        if (probePanel->isVisible()) { probePanel->hide(); seqStop(); workspace.clearProbe(); }
        else { refreshProbeTargets(); place(probePanel, probeButton); }
    });
    auto* footerTimer = new QTimer(&window);
    QObject::connect(footerTimer, &QTimer::timeout, &window, [&] {
        footer->setText((audio.running() ? QStringLiteral("ÁUDIO  ●  SINCRONIZANDO")
                                         : QStringLiteral("ÁUDIO  ○  INATIVO")) +
            QStringLiteral("      ") +
            (enableArt->isChecked() ? QStringLiteral("ART-NET  ●  ATIVO")
                                    : QStringLiteral("ART-NET  ○  INATIVO")) +
            QStringLiteral("      ") +
            (workspace.usbActive() ? QStringLiteral("USB DMX  ●  ATIVO")
                                   : QStringLiteral("USB DMX  ○  INATIVO")));
        faderButton->setText(faderPanel->isVisible() ? "Faders  ●" : "Faders  ○");
        probeButton->setText(probePanel->isVisible() ? "Sonda  ●" : "Sonda  ○");
    });
    footerTimer->start(250);
    QObject::connect(&app, &QApplication::aboutToQuit, &window, stopArt);
    QObject::connect(artButton, &QPushButton::clicked, &window, [&] {
        if (artPanel->isVisible()) artPanel->hide(); else place(artPanel, artButton);
    });
    auto* artOutputAction = configMenu->addAction("Saída Art-Net…");
    artOutputAction->setToolTip("Configura e controla a saída Art-Net; habilitar a saída não arma o espetáculo.");
    QObject::connect(artOutputAction, &QAction::triggered, &window,
                     [&] { place(artPanel, artButton); });
    auto* usbPanel = new GlassPanel(&window, flags);
    auto* usbLayout = floatingLayout(usbPanel, "Interfaces de iluminação");
    usbLayout->addWidget(label("Dispositivos locais e perfis", "muted"));
    auto* devices = new QComboBox;
    devices->setMinimumWidth(uiSize(290));
    devices->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    usbLayout->addWidget(devices);
    auto* showUnknown = new QCheckBox("Mostrar outros dispositivos USB/HID");
    usbLayout->addWidget(showUnknown);
    auto* usbInfo = label("Aguardando dispositivo.", "muted");
    usbInfo->setWordWrap(true);
    usbInfo->setFixedWidth(uiSize(290));
    usbInfo->setMinimumHeight(58);
    usbLayout->addWidget(usbInfo);
    usbLayout->addWidget(label("Perfil local  /  informe o modelo", "muted"));
    auto* profile = new QComboBox;
    profile->setEditable(true);
    profile->setSizeAdjustPolicy(QComboBox::AdjustToContents);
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
              " Configure a saída em Configurações → Saída DMX USB.");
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
        usbButton->setText(candidates.isEmpty() ? "Dispositivos  ○"
            : QString("Dispositivos  • %1").arg(candidates.size()));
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
            menu->hide();
            if (i == 0) place(audioPanel, menuButton);
            else if (i == 1) { workspace.fixtures(); inspector->refresh(); faderStrip->refresh(); }
            else if (i == 2) workspace.scenes();
            else if (i == 3) { place(faderPanel, faderButton); faderStrip->refresh(); }
            else if (i == 4) { refreshProbeTargets(); place(probePanel, probeButton); }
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
    auto stopState = [&] {
        state.stop(); stopArt(); workspace.blackout(); refresh();
    };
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
    const auto uiPx = [&](int v) { return QString::number(qRound(v * screenScale)); };
    app.setStyleSheet(QStringLiteral(R"(
        QWidget { color: #d8e8f0; font-family: 'Courier New'; font-size: %5px; background: transparent; }
        QWidget#root { background: #05080d; }
        QLabel#brand { color: #00e5ff; font-size: %1px; font-weight: 700; letter-spacing: 2px; }
        QLabel#eyebrow, QLabel#footer { color: #4d6a7d; font-size: %2px; font-weight: 700; letter-spacing: 1px; }
        QLabel#heading { color: #eaf6ff; font-size: %3px; font-weight: 700; letter-spacing: 1px; }
        QLabel#panelTitle { color: #00e5ff; font-size: %4px; font-weight: 700; letter-spacing: 1px; }
        QLabel#muted { color: #6d8798; }
        QLabel#value { color: #00e5ff; font-size: %3px; font-weight: 700; }
        QLabel#status { color: #9fd8e8; background: #0a1420; border: 1px solid #14384a; border-radius: 4px; padding: 7px 12px; }
        QLabel#status[armed="true"] { color: #3dffc8; border-color: #1f7a5c; }
        QPushButton#faderName { color: #9fd8e8; background: #0a1420; border: 1px solid #14384a; border-radius: 4px; padding: 4px 2px; font-size: %2px; }
        QPushButton#faderName:hover { color: #00e5ff; border-color: #1f6a80; }
        QPushButton#faderName:pressed { background: #0f2432; }
        QLabel#faderValue { color: #00e5ff; font-size: %2px; font-weight: 700; }
        QDialog, QMessageBox, QFileDialog, QInputDialog { background: #070f18; color: #d8e8f0; }
        QDialog QLabel, QMessageBox QLabel { color: #d8e8f0; }
        QScrollArea, QScrollArea > QWidget > QWidget, QStackedWidget { background: transparent; }
        QGroupBox { color: #9fd8e8; background: #0a1420; border: 1px solid #14384a;
            border-radius: 4px; margin-top: 10px; padding: 10px 8px 8px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; background: #0a1420; }
        QLineEdit, QSpinBox, QComboBox, QTableWidget, QListWidget, QTextBrowser, QPlainTextEdit {
            color: #d8e8f0; background: #0a1420; border: 1px solid #14384a;
            selection-background-color: #0e5a70; selection-color: #ffffff;
        }
        QLineEdit, QSpinBox, QComboBox { min-height: 24px; border-radius: 3px; padding: 2px 5px; }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus, QTableWidget:focus, QListWidget:focus { border-color: #00e5ff; }
        QComboBox QAbstractItemView, QAbstractItemView { color: #d8e8f0; background: #0a1420;
            border: 1px solid #14384a; selection-background-color: #0e5a70; selection-color: #ffffff; }
        QTableWidget { gridline-color: #14384a; alternate-background-color: #0d1a26; }
        QTableWidget::item, QListWidget::item { padding: 5px; }
        QHeaderView::section { color: #7fa8bd; background: #0d1c2a; border: 1px solid #14384a; padding: 5px; font-weight: 700; }
        QTabWidget::pane { background: #070f18; border: 1px solid #14384a; }
        QTabBar::tab { color: #9fd8e8; background: #0a1420; border: 1px solid #14384a;
            padding: 7px 12px; min-height: 22px; }
        QTabBar::tab:selected { color: #ffffff; background: #0e3545; border-bottom-color: #00e5ff; }
        QTabBar::tab:hover:!selected { background: #102331; }
        QTextBrowser a { color: #00e5ff; }
        QDockWidget::title { background: #0a1420; color: #00e5ff; padding: 8px; font-weight: 700; letter-spacing: 1px; }
        QMenu, QMenuBar { color: #d8e8f0; background: #070f18; border: 1px solid #14384a; }
        QMenu::item:selected, QMenuBar::item:selected { background: #0e5a70; color: #ffffff; }
        QMenu::separator { height: 1px; background: #14384a; }
        QPushButton { background: #0d1c2a; border: 1px solid #1f4a5e; border-radius: 3px; padding: 8px 14px; color: #cfe6f2; }
        QPushButton:hover { background: #12303f; border-color: #00e5ff; color: #ffffff; }
        QPushButton:pressed { background: #0f4256; }
        QPushButton:disabled { color: #3d5563; background: #0a121c; border-color: #122430; }
        QPushButton#stop { color: #ff7d9c; background: #2a0f1c; border-color: #7a2b4a; }
        QPushButton#stop:hover { border-color: #ff2ea6; }
        QPushButton#closeButton { padding: 0; border: none; color: #4d6a7d; }
        QPushButton#closeButton:hover { color: #ff2ea6; background: transparent; }
        QCheckBox { color: #9fd8e8; spacing: 6px; }
        QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #1f4a5e; border-radius: 2px; background: #0a1420; }
        QCheckBox::indicator:checked { background: #00e5ff; border-color: #00e5ff; }
        QProgressBar { background: #0a1420; border: 1px solid #14384a; border-radius: 3px; text-align: center; color: #4d6a7d; }
        QProgressBar::chunk { border-radius: 2px; }
        QSlider::groove:horizontal { height: 5px; background: #10222f; border-radius: 2px; }
        QSlider::sub-page:horizontal { background: #00e5ff; border-radius: 2px; }
        QSlider::handle:horizontal { background: #d8fbff; width: 14px; margin: -5px 0; border-radius: 2px; border: 1px solid #00e5ff; }
        QSlider::groove:vertical { width: 5px; background: #10222f; border-radius: 2px; }
        QSlider::sub-page:vertical { background: #00e5ff; border-radius: 2px; }
        QSlider::handle:vertical { background: #d8fbff; height: 14px; margin: 0 -5px; border-radius: 2px; border: 1px solid #00e5ff; }
        QSlider::add-page:vertical { background: #0d1c2a; border-radius: 2px; }
        QToolTip { color: #d8e8f0; background: #0a1420; border: 1px solid #00e5ff; padding: 4px 6px; }
        QScrollBar:vertical { background: #0a1420; width: 10px; }
        QScrollBar::handle:vertical { background: #14384a; border-radius: 3px; min-height: 24px; }
        QScrollBar::handle:vertical:hover { background: #1f6a80; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar:horizontal { background: #0a1420; height: 10px; }
        QScrollBar::handle:horizontal { background: #14384a; border-radius: 3px; min-width: 24px; }
        QScrollBar::handle:horizontal:hover { background: #1f6a80; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
    )").arg(uiPx(32), uiPx(12), uiPx(28), uiPx(16), uiPx(14)));
    refresh();
    window.show();
    return app.exec();
}






