#include "effects-window.hpp"
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QFrame>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QSlider>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>

namespace {
QWidget* scrollablePage(QWidget* content) {
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setWidget(content);
    return scroll;
}
struct PDef { const char* label; float FxParams::* f; double lo, hi, step; };
const std::vector<std::vector<PDef>>& paramDefs() {
    static const std::vector<std::vector<PDef>> defs = {
        {{"Ganho LOW", &FxParams::gainLow, 0.5, 8, 0.1}, {"Ganho MID", &FxParams::gainMid, 0.5, 8, 0.1},
         {"Ganho HIGH", &FxParams::gainHigh, 0.5, 8, 0.1}},                                                        // 0 Bandas
        {{"Ganho", &FxParams::gain, 0.5, 8, 0.1}, {"Sensibilidade", &FxParams::sensitivity, 0.2, 3, 0.05},
         {"Decaimento ms", &FxParams::decayMs, 0, 1000, 10}},                                                       // 1 Pulso
        {{"Sensibilidade", &FxParams::sensitivity, 0.5, 6, 0.1}, {"Ganho", &FxParams::gain, 0.5, 8, 0.1}},       // 2 Batida
        {{"Velocidade", &FxParams::speed, 0, 4, 0.05}, {"Saturação", &FxParams::saturation, 0, 1, 0.02}},          // 3 Arco-íris
        {{"Velocidade", &FxParams::speed, 0, 4, 0.05}, {"Ganho", &FxParams::gain, 0.5, 8, 0.1}},                   // 4 Perseguição
        {{"Ganho", &FxParams::gain, 0.5, 8, 0.1}, {"Velocidade", &FxParams::speed, 0, 4, 0.05},
         {"Sensibilidade", &FxParams::sensitivity, 0.2, 3, 0.05}},                                                 // 5 Degradê
        {{"Ganho grave", &FxParams::bassGain, 2, 30, 0.5}, {"Sensibilidade", &FxParams::sensitivity, 0.2, 3, 0.05}}, // 6 Grave agudo
        {{"Velocidade", &FxParams::speed, 0, 4, 0.05}, {"Profundidade", &FxParams::depth, 0, 1, 0.02},
         {"Ganho", &FxParams::gain, 0.5, 8, 0.1}},                                                                 // 7 Respiração
        {{"Velocidade", &FxParams::speed, 0, 4, 0.05}},                                                            // 8 Gradiente
        {{"Sensibilidade", &FxParams::sensitivity, 1, 10, 0.1}, {"Ganho", &FxParams::gain, 0.5, 8, 0.1}},         // 9 Strobe
        {{"Velocidade", &FxParams::speed, 0, 4, 0.05}, {"Ganho", &FxParams::gain, 0.5, 8, 0.1}},                   // 10 Aurora
        {{"Velocidade", &FxParams::speed, 0, 4, 0.05}, {"Ganho", &FxParams::gain, 0.5, 8, 0.1}},                   // 11 Fogo
        {{"Velocidade", &FxParams::speed, 0, 4, 0.05}, {"Ganho", &FxParams::gain, 0.5, 8, 0.1}},                   // 12 Plasma
        {{"Ganho LOW", &FxParams::gainLow, 0.5, 8, 0.1}, {"Ganho MID", &FxParams::gainMid, 0.5, 8, 0.1},
         {"Ganho HIGH", &FxParams::gainHigh, 0.5, 8, 0.1}},                                                        // 13 Equalizador
    };
    return defs;
}
const QStringList& effectDescs() {
    static const QStringList d = {
        "LOW→Vermelho, MID→Azul, HI→Violeta. Efeito padrão.",
        "Intensidade segue o envelope geral do áudio.",
        "Flash vermelho nos graves (LOW).",
        "Ciclo de matizes com velocidade e saturação configuráveis.",
        "Cores percorrem os fixtures em sequência.",
        "Gradiente espacial vermelho→azul claro entre fixtures.",
        "Só graves (LOW), alta sensibilidade, cor âmbar.",
        "Fade lento sincronizado com o nível do áudio.",
        "Transição suave entre duas cores no tempo.",
        "Flash branco/colorido nos graves detectados.",
        "Matizes suaves e lentos, baixa saturação.",
        "Chama orgânica com ruído sobre o áudio.",
        "Padrão orgânico multioctave em movimento.",
        "Barras LOW/MID/HI direto em Vermelho/Verde/Azul.",
    };
    return d;
}
unsigned rgbInt(const QColor& c) { return (c.red() << 16) | (c.green() << 8) | c.blue(); }
QColor rgbColor(unsigned v) {
    return QColor::fromRgb((v >> 16) & 255, (v >> 8) & 255, v & 255);
}
}

FxPreview::FxPreview(ShowWorkspace& ws, std::function<sole::BandLevels()> levels, QWidget* parent)
    : QWidget(parent), ws_(ws), levels_(levels) {
    setMinimumHeight(140);
}
void FxPreview::setDraft(const std::vector<EffectLayer>& layers, int combine,
                         float gain, unsigned tint, const QStringList& targets) {
    layers_ = layers; combine_ = combine; gain_ = gain; tint_ = tint; targets_ = targets;
    update();
}
void FxPreview::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(7, 13, 20));
    auto b = levels_();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const auto& all = ws_.visualFixtures();
    std::vector<const ShowFixture*> fx;
    for (const auto& f : all) if (targets_.contains(f.id)) fx.push_back(&f);
    const int n = int(fx.size());
    const bool hasGrad = std::any_of(layers_.begin(), layers_.end(),
                                     [](const EffectLayer& l) { return l.type == 5; });
    int gradCount = hasGrad ? n : 0, gradRank = 0;
    const int cellW = qMax(70, (width() - 16) / qMax(1, n));
    for (int i = 0; i < n; ++i) {
        int rank = hasGrad ? gradRank++ : 0;
        FxRgb c = combineEffectLayers(layers_, combine_, b, now, i, n, rank, gradCount);
        unsigned t = tint_; float g = gain_;
        int tr = int(((t >> 16) & 255) * g / 255.f), tg = int(((t >> 8) & 255) * g / 255.f),
            tb = int((t & 255) * g / 255.f);
        QColor col(qMin(255, c.r * tr / 255), qMin(255, c.g * tg / 255), qMin(255, c.b * tb / 255));
        QRect cell(8 + i * cellW, 12, cellW - 8, height() - 46);
        p.setBrush(col); p.setPen(QPen(QColor(0, 229, 255, 90)));
        p.drawRoundedRect(cell, 8, 8);
        p.setPen(QColor(160, 190, 210));
        p.drawText(cell.adjusted(4, 4, -4, -4), Qt::AlignCenter | Qt::TextWordWrap,
                   fx[i]->name.section('/', 0, 0).trimmed());
    }
    if (n == 0) {
        p.setPen(QColor(120, 150, 170));
        p.drawText(rect(), Qt::AlignCenter, "Selecione ao menos um fixture de destino.");
    }
}

EffectsWindow::EffectsWindow(QWidget* parent, ShowWorkspace& workspace,
                             std::function<sole::BandLevels()> levels)
    : QDialog(parent, Qt::Tool), ws_(workspace), levels_(levels) {
    setWindowTitle("S0LE_Ligth — Efeitos Reativos");
    setStyleSheet(
        "QDialog { background: #070c12; color: #e8eef4; }"
        "QGroupBox { color: #9fc3d8; border: 1px solid #173247; border-radius: 8px;"
        "            margin-top: 10px; padding-top: 8px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }"
        "QListWidget { background: #0b1520; color: #e8eef4; border: 1px solid #173247;"
        "              border-radius: 6px; outline: none; }"
        "QListWidget::item { padding: 6px; }"
        "QListWidget::item:selected { background: #123247; color: #ffffff; }"
        "QPushButton { background: #0f2233; color: #e8eef4; border: 1px solid #1d4a63;"
        "              border-radius: 6px; padding: 6px 12px; }"
        "QPushButton:hover { background: #16405a; }"
        "QPushButton:pressed { background: #0d3145; }"
        "QComboBox { background: #0b1520; color: #e8eef4; border: 1px solid #173247;"
        "            border-radius: 6px; padding: 4px 8px; }"
        "QComboBox QAbstractItemView { background: #0b1520; color: #e8eef4;"
        "                              selection-background-color: #123247; }"
        "QTabWidget::pane { border: 1px solid #173247; border-radius: 6px; }"
        "QTabBar::tab { background: #0b1520; color: #9fc3d8; padding: 8px 18px;"
        "               border: 1px solid #173247; border-bottom: none;"
        "               border-top-left-radius: 6px; border-top-right-radius: 6px; }"
        "QTabBar::tab:selected { background: #123247; color: #ffffff; }"
        "QSlider::groove:horizontal { height: 6px; background: #0b1520;"
        "                             border: 1px solid #173247; border-radius: 3px; }"
        "QSlider::handle:horizontal { width: 16px; margin: -6px 0; background: #35c4ff;"
        "                             border-radius: 8px; }"
        "QSlider::sub-page:horizontal { background: #1d6a94; border-radius: 3px; }"
        "QCheckBox { color: #e8eef4; spacing: 8px; }"
        "QLabel { color: #c8d8e4; }");
    const QRect available = (parent && parent->screen())
        ? parent->screen()->availableGeometry()
        : (QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->availableGeometry()
                                            : QRect(0, 0, 920, 580));
    resize(QSize(920, 580).boundedTo(QSize(qMax(1, available.width() - 16),
                                          qMax(1, available.height() - 48))));
    auto* root = new QVBoxLayout(this);
    auto* tabs = new QTabWidget;
    root->addWidget(tabs, 1);

    // ---- Aba Efeitos ----
    auto* fxTab = new QWidget;
    auto* fxRow = new QHBoxLayout(fxTab);
    fxRow->setContentsMargins(8, 8, 8, 8);
    fxRow->setSpacing(10);

    auto* libBox = new QGroupBox("Biblioteca de efeitos  (máx. 5 ativos)");
    auto* libLay = new QVBoxLayout(libBox);
    library_ = new QListWidget;
    library_->setMaximumWidth(240);
    for (int i = 0; i < int(audioEffects.size()); ++i) {
        auto* item = new QListWidgetItem(audioEffects[i] + "\n" + effectDescs()[i]);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        item->setData(Qt::UserRole, i);
        library_->addItem(item);
    }
    libLay->addWidget(library_);
    fxRow->addWidget(libBox);

    auto* paramsBox = new QGroupBox("Parâmetros do efeito selecionado");
    paramsHost_ = new QStackedWidget;
    auto* paramsLay = new QVBoxLayout(paramsBox);
    paramsLay->addWidget(paramsHost_);
    fxRow->addWidget(paramsBox, 1);

    auto* prevBox = new QGroupBox("Preview  /  cor resultante com o áudio atual");
    auto* prevLay = new QVBoxLayout(prevBox);
    preview_ = new FxPreview(ws_, levels_);
    prevLay->addWidget(preview_, 1);
    fxRow->addWidget(prevBox, 1);
    tabs->addTab(scrollablePage(fxTab), "Efeitos");

    // ---- Aba Cores ----
    auto* colTab = new QWidget;
    auto* colLay = new QVBoxLayout(colTab);
    colLay->setContentsMargins(12, 12, 12, 12);
    colLay->setSpacing(10);
    auto* form = new QFormLayout;
    combineBox_ = new QComboBox;
    combineBox_->addItems({"Aditivo — cores somam", "Substitutivo — último prevalece",
                           "Máximo — maior valor por canal"});
    form->addRow("Combinação das camadas", combineBox_);
    auto* tintBtn = new QPushButton("Branco (sem tonalidade)");
    auto* gainSlider = new QSlider(Qt::Horizontal);
    gainSlider->setRange(0, 100); gainSlider->setValue(100);
    auto* gainVal = new QLabel("100%");
    auto* gainRow = new QWidget; auto* gainLay = new QHBoxLayout(gainRow);
    gainLay->setContentsMargins(0, 0, 0, 0); gainLay->addWidget(gainSlider, 1); gainLay->addWidget(gainVal);
    form->addRow("Fator de intensidade", gainRow);
    colLay->addLayout(form);
    colLay->addWidget(new QLabel("A combinação vale para todas as camadas de cada fixture. "
                                 "O fator e a tonalidade são aplicados sobre o resultado final."));
    colLay->addStretch(1);
    tabs->addTab(scrollablePage(colTab), "Cores");

    // ---- Barra inferior: destinos + aplicar + presets ----
    auto* botBox = new QGroupBox("Aplicar aos fixtures");
    auto* botLay = new QHBoxLayout(botBox);
    botLay->setContentsMargins(10, 8, 10, 8);
    auto* tgtBox = new QGroupBox("Destino");
    auto* tgtLay = new QVBoxLayout(tgtBox);
    targets_ = new QListWidget;
    targets_->setMaximumHeight(90);
    tgtLay->addWidget(targets_);
    botLay->addWidget(tgtBox);
    auto* btnCol = new QVBoxLayout;
    auto* applyBtn = new QPushButton("Aplicar aos Selecionados");
    auto* presetSave = new QPushButton("Salvar como Padrão");
    presetBox_ = new QComboBox; presetBox_->setMinimumWidth(180);
    btnCol->addWidget(applyBtn); btnCol->addWidget(presetSave); btnCol->addWidget(presetBox_);
    botLay->addLayout(btnCol);
    botLay->addStretch(1);
    root->addWidget(botBox);
    status_ = new QLabel("Marque até 5 efeitos, ajuste os parâmetros e aplique aos fixtures.");
    status_->setWordWrap(true);
    root->addWidget(status_);

    refreshTargets();
    syncLibraryChecks();
    rebuildParams();

    connect(library_, &QListWidget::itemChanged, this, [this](QListWidgetItem* item) {
        int type = item->data(Qt::UserRole).toInt();
        bool on = item->checkState() == Qt::Checked;
        auto it = std::find_if(draft_.begin(), draft_.end(),
                               [&](const EffectLayer& l) { return l.type == type; });
        if (on && it == draft_.end()) {
            if (draft_.size() >= size_t(kMaxFxLayers)) {
                QSignalBlocker b(library_);
                item->setCheckState(Qt::Unchecked);
                QMessageBox::information(this, "Efeitos reativos",
                    "Máximo de 5 efeitos ativos. Desmarque um para adicionar outro.");
                return;
            }
            draft_.push_back({type, FxParams{}});
        } else if (!on && it != draft_.end()) {
            draft_.erase(it);
        }
        syncLibraryChecks(); refreshPreview();
    });
    connect(library_, &QListWidget::currentRowChanged, this, [this](int) { rebuildParams(); });
    connect(combineBox_, &QComboBox::currentIndexChanged, this, [this](int i) {
        combine_ = i; refreshPreview();
    });
    connect(gainSlider, &QSlider::valueChanged, this, [this, gainVal](int v) {
        gain_ = v / 100.0f; gainVal->setText(QString::number(v) + "%"); refreshPreview();
    });
    connect(tintBtn, &QPushButton::clicked, this, [this, tintBtn] {
        QColor c = QColorDialog::getColor(rgbColor(tint_), this, "Tonality base");
        if (!c.isValid()) return;
        tint_ = rgbInt(c);
        tintBtn->setText(c == QColor(Qt::white) ? "Branco (sem tonalidade)"
                                                : QString("Tonality #%1").arg(tint_, 6, 16, QLatin1Char('0')).toUpper());
        refreshPreview();
    });
    connect(applyBtn, &QPushButton::clicked, this, [this] { applyDraft(); });
    connect(presetSave, &QPushButton::clicked, this, [this] { savePreset(); });
    connect(presetBox_, &QComboBox::activated, this, [this](int i) { loadPreset(i); });

    refresh_ = new QTimer(this);
    connect(refresh_, &QTimer::timeout, this, [this] { preview_->update(); });
    refresh_->start(150);
    QSettings s("S0LE", "Lighting");
    for (const auto& v : QJsonDocument::fromJson(s.value("fxPresets").toByteArray()).array())
        presetBox_->addItem(v.toObject()["name"].toString());
}

void EffectsWindow::refreshTargets() {
    targets_->clear();
    for (const auto& f : ws_.visualFixtures()) {
        auto* item = new QListWidgetItem(f.name);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
        item->setData(Qt::UserRole, f.id);
        targets_->addItem(item);
    }
    refreshPreview();
}
QStringList EffectsWindow::checkedTargets() const {
    QStringList out;
    for (int i = 0; i < targets_->count(); ++i)
        if (targets_->item(i)->checkState() == Qt::Checked)
            out << targets_->item(i)->data(Qt::UserRole).toString();
    return out;
}
void EffectsWindow::syncLibraryChecks() {
    QSignalBlocker block(library_);
    for (int i = 0; i < library_->count(); ++i) {
        int type = library_->item(i)->data(Qt::UserRole).toInt();
        bool on = std::any_of(draft_.begin(), draft_.end(),
                              [&](const EffectLayer& l) { return l.type == type; });
        library_->item(i)->setCheckState(on ? Qt::Checked : Qt::Unchecked);
    }
}
void EffectsWindow::rebuildParams() {
    int row = library_->currentRow();
    selectedType_ = row >= 0 ? library_->item(row)->data(Qt::UserRole).toInt() : -1;
    while (paramsHost_->count()) {
        auto* w = paramsHost_->widget(0);
        paramsHost_->removeWidget(w);
        w->deleteLater();
    }
    if (selectedType_ < 0) return;
    auto it = std::find_if(draft_.begin(), draft_.end(),
                           [&](const EffectLayer& l) { return l.type == selectedType_; });
    auto* page = new QWidget;
    auto* form = new QFormLayout(page);
    form->setContentsMargins(6, 6, 6, 6);
    form->setSpacing(8);
    if (it == draft_.end()) {
        form->addRow(new QLabel("Efeito inativo — marque “Ativo” na biblioteca para editá-lo."));
    } else {
        EffectLayer& layer = *it;
        for (const auto& def : paramDefs()[selectedType_]) {
            auto* slider = new QSlider(Qt::Horizontal);
            slider->setRange(int(def.lo * 1000), int(def.hi * 1000));
            slider->setValue(int(layer.p.*(def.f) * 1000));
            auto* val = new QLabel(QString::number(layer.p.*(def.f), 'f', 2));
            auto* roww = new QWidget; auto* rl = new QHBoxLayout(roww);
            rl->setContentsMargins(0, 0, 0, 0); rl->addWidget(slider, 1); rl->addWidget(val);
            form->addRow(def.label, roww);
            connect(slider, &QSlider::valueChanged, this, [this, &layer, def, val](int v) {
                layer.p.*(def.f) = float(v) / 1000.0f;
                val->setText(QString::number(layer.p.*(def.f), 'f', 2));
                refreshPreview();
            });
        }
        // Controles especiais por tipo
        if (selectedType_ == 3) {
            auto* dir = new QCheckBox("Sentido anti-horário");
            dir->setChecked(layer.p.direction < 0);
            form->addRow(dir);
            connect(dir, &QCheckBox::toggled, this, [this, &layer](bool on) {
                layer.p.direction = on ? -1 : 1; refreshPreview();
            });
        }
        if (selectedType_ == 8) {
            auto* mode = new QComboBox;
            mode->addItems({"Transição linear", "Transição senoidal", "Vai e volta"});
            mode->setCurrentIndex(layer.p.mode);
            form->addRow("Modo", mode);
            connect(mode, &QComboBox::currentIndexChanged, this, [this, &layer](int i) {
                layer.p.mode = i; refreshPreview();
            });
            for (int which = 0; which < 2; ++which) {
                auto* btn = new QPushButton(which ? "Cor B…" : "Cor A…");
                int rgb = which ? layer.p.colorB : layer.p.colorA;
                btn->setText(QString("%1 #%2").arg(which ? "Cor B" : "Cor A")
                             .arg(rgb ? QString::number(rgb, 16).rightJustified(6, '0') : "—"));
                form->addRow(btn);
                connect(btn, &QPushButton::clicked, this, [this, &layer, which, btn] {
                    int cur = which ? layer.p.colorB : layer.p.colorA;
                    QColor c = QColorDialog::getColor(cur ? rgbColor(cur) : QColor(Qt::red),
                                                      this, "Cor do efeito");
                    if (!c.isValid()) return;
                    int v = rgbInt(c);
                    if (which) layer.p.colorB = v; else layer.p.colorA = v;
                    btn->setText(QString("%1 #%2").arg(which ? "Cor B" : "Cor A")
                                 .arg(QString::number(v, 16).rightJustified(6, '0')));
                    refreshPreview();
                });
            }
        }
        if (selectedType_ == 9) {
            auto* btn = new QPushButton("Cor do flash…");
            form->addRow(btn);
            connect(btn, &QPushButton::clicked, this, [this, &layer, btn] {
                QColor c = QColorDialog::getColor(layer.p.colorA ? rgbColor(layer.p.colorA)
                                                                 : QColor(Qt::white),
                                                  this, "Cor do flash");
                if (!c.isValid()) return;
                layer.p.colorA = rgbInt(c); refreshPreview();
            });
        }
    }
    paramsHost_->addWidget(page);
    paramsHost_->setCurrentWidget(page);
}
void EffectsWindow::refreshPreview() {
    preview_->setDraft(draft_, combine_, gain_, tint_, checkedTargets());
}
void EffectsWindow::applyDraft() {
    auto targets = checkedTargets();
    if (targets.isEmpty()) {
        status_->setText("Selecione ao menos um fixture de destino."); return;
    }
    if (draft_.empty()) {
        status_->setText("Nenhum efeito ativo — o resultado será blackout.");
    }
    for (const auto& id : targets)
        ws_.setFixtureEffects(id, draft_, combine_, gain_, tint_);
    status_->setText(QString("Aplicado a %1 fixture(s). Salve o projeto para persistir.")
                     .arg(targets.size()));
}
void EffectsWindow::savePreset() {
    bool ok = false;
    QString name = QInputDialog::getText(this, "Salvar como Padrão",
                                         "Nome do preset:", QLineEdit::Normal, {}, &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    QSettings s("S0LE", "Lighting");
    auto doc = QJsonDocument::fromJson(s.value("fxPresets").toByteArray());
    QJsonArray arr = doc.isArray() ? doc.array() : QJsonArray{};
    QJsonArray kept;
    for (const auto& v : arr)
        if (v.toObject()["name"].toString() != name.trimmed()) kept.append(v);
    kept.append(QJsonObject{{"name", name.trimmed()}, {"layers", fxLayersToJson(draft_)},
                            {"combine", combine_}, {"gain", double(gain_)}, {"tint", int(tint_)}});
    arr = kept;
    s.setValue("fxPresets", QJsonDocument(arr).toJson(QJsonDocument::Compact));
    presetBox_->clear();
    for (const auto& v : arr) presetBox_->addItem(v.toObject()["name"].toString());
    status_->setText("Preset '" + name.trimmed() + "' salvo.");
}
void EffectsWindow::loadPreset(int index) {
    QSettings s("S0LE", "Lighting");
    auto arr = QJsonDocument::fromJson(s.value("fxPresets").toByteArray()).array();
    if (index < 0 || index >= arr.size()) return;
    auto o = arr[index].toObject();
    draft_ = fxLayersFromJson(o["layers"].toArray());
    combine_ = qBound(0, o["combine"].toInt(FxAdd), 2);
    gain_ = qBound(0.0f, float(o["gain"].toDouble(1.0)), 1.0f);
    tint_ = uint(o["tint"].toInt(0xFFFFFF));
    if (!tint_) tint_ = 0xFFFFFF;
    QSignalBlocker bb(combineBox_);
    combineBox_->setCurrentIndex(combine_);
    syncLibraryChecks(); rebuildParams(); refreshPreview();
    status_->setText("Preset '" + o["name"].toString() + "' carregado — revise e aplique.");
}
