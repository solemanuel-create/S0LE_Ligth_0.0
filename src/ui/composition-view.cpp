#include "composition-view.hpp"
#include <QComboBox>
#include <QColorDialog>
#include <QFormLayout>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QFrame>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSlider>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <algorithm>
#include <cmath>
#include <numbers>

CompositionView::CompositionView(const sole::LightingState& state) : state_(state) {
    setMinimumSize(360, 260); setMouseTracking(true);
}
void CompositionView::bind(ShowWorkspace* w) { workspace_ = w; update(); }
void CompositionView::select(QString id) { selected_ = id; update(); }
void CompositionView::setShowColors(const std::vector<QColor>& colors) { colors_ = colors; update(); }
void CompositionView::setAudioPreview(sole::BandLevels, bool active) { audio_ = active; update(); }
bool CompositionView::toggleDemo() { demo_=!demo_; update(); return demo_; }
bool CompositionView::toggleGridMode() { gridMode_=!gridMode_; update(); return gridMode_; }
QRectF CompositionView::area() const { return QRectF(24, 48, qMax(1, width()-48), qMax(1, height()-86)); }
QPointF CompositionView::point(const ShowFixture& f) const {
    auto a = area(); return {a.left()+a.width()*f.x/1000, a.top()+a.height()*f.y/1000};
}
void CompositionView::paintEvent(QPaintEvent*) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient bg(0,0,width(),height()); bg.setColorAt(0,QColor("#0a121c")); bg.setColorAt(1,QColor("#060b12"));
    p.setPen(Qt::NoPen); p.setBrush(bg); p.drawRoundedRect(rect(),10,10);
    auto a = area();
    p.setPen(QPen(QColor("#0e2836"),1));
    for (int i=0;i<=20;++i) {
        double x=a.left()+a.width()*i/20, y=a.top()+a.height()*i/20;
        p.drawLine(QPointF(x,a.top()),QPointF(x,a.bottom()));
        p.drawLine(QPointF(a.left(),y),QPointF(a.right(),y));
    }
    p.setPen(QPen(QColor("#155e75"),1)); p.setBrush(Qt::NoBrush); p.drawRect(a);
    p.save(); p.setClipRect(a);
    if (workspace_) {
        const auto& fixtures = workspace_->visualFixtures();
        const std::array<QColor,5> palette{QColor("#f45b69"),QColor("#448aff"),QColor("#aa69ff"),
                                           QColor("#42d4b4"),QColor("#ffae52")};
        auto colorAt = [&](int i) {
            if (demo_) return palette[std::size_t(i)%palette.size()];
            return i<int(colors_.size()) ? colors_[i] : QColor(0,0,0);
        };
        for (int i=0;i<int(fixtures.size());++i) {
            const auto& f=fixtures[i]; QPointF origin=point(f);
            QColor c = colorAt(i);
            if (c.red() || c.green() || c.blue()) {
                double rad=f.angle*std::numbers::pi/180.0, length=qMin(a.width(),a.height())*.42;
                QPointF dir(std::cos(rad),std::sin(rad)), side(-dir.y(),dir.x());
                QPointF end=origin+dir*length;
                QPolygonF beam; beam << origin << end+side*length*.25 << end-side*length*.25;
                QLinearGradient g(origin,end); QColor bright=c; bright.setAlpha(150);
                QColor fade=c; fade.setAlpha(12); g.setColorAt(0,bright); g.setColorAt(1,fade);
                p.setPen(Qt::NoPen); p.setBrush(g); p.drawPolygon(beam);
            }
        }
        for (int i=0;i<int(fixtures.size());++i) {
            const auto& f=fixtures[i]; QPointF pos=point(f);
            bool selected=f.id==selected_;
            QColor c=colorAt(i);
            p.setPen(QPen(selected ? QColor("#00e5ff") : QColor("#1f5a6e"), selected ? 2.5 : 1.2));
            p.setBrush(QColor("#0d1c28")); p.drawRoundedRect(QRectF(pos.x()-12,pos.y()-9,24,18),3,3);
            p.setPen(Qt::NoPen); p.setBrush(c == QColor(0,0,0) ? QColor("#2a6a80") : c);
            p.drawEllipse(pos,4,4);
            p.setPen(selected ? QColor("#a8f6ff") : QColor("#7fa8bd"));
            p.drawText(QRectF(pos.x()-36,pos.y()+11,72,18),Qt::AlignCenter,QString("%1 · %2").arg(i+1).arg(f.address,3,10,QLatin1Char('0')));
        }
    }
    p.restore();
    if (gridMode_) {
        p.setPen(QPen(QColor("#2b6477"), 1));
        p.setBrush(Qt::NoBrush);
        for (int channel = 1; channel <= 512; channel += 32) {
            double x = a.left() + a.width() * (channel - 1) / 511.0;
            p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
            p.drawText(QRectF(x - 18, 8, 36, 28), Qt::AlignCenter,
                       QString::number(channel));
        }
    }
    p.setPen(QColor("#5f8296"));
    p.drawText(QRect(24,8,width()-48,30),Qt::AlignVCenter|Qt::AlignLeft,"PLANTA  /  COMPOSIÇÃO LOCAL");
    p.drawText(QRect(24,height()-32,width()-48,24),Qt::AlignVCenter|Qt::AlignRight,
               demo_ ? "DEMONSTRAÇÃO  /  SOMENTE LOCAL" : audio_ ? "ÁUDIO  /  PRÉVIA" : "Selecione e arraste um aparelho");
}
void CompositionView::mousePressEvent(QMouseEvent* e) {
    if (!workspace_ || e->button()!=Qt::LeftButton) return;
    QPointF mouse=e->position(); QString hit; double best=22;
    for (const auto& f : workspace_->visualFixtures()) {
        auto d=point(f)-mouse; double distance=std::hypot(d.x(),d.y());
        if (distance<best) { best=distance; hit=f.id; }
    }
    if (!hit.isEmpty() && (e->modifiers() & Qt::ControlModifier)) {
        auto found = std::find(selectedIds_.begin(), selectedIds_.end(), hit);
        if (found == selectedIds_.end()) selectedIds_.push_back(hit);
        else selectedIds_.erase(found);
        selected_ = hit;
    } else {
        selectedIds_.clear();
        if (!hit.isEmpty()) selectedIds_.push_back(hit);
        select(hit);
    }
    dragging_=!hit.isEmpty();
    if (onSelect) onSelect(hit);
}
void CompositionView::mouseMoveEvent(QMouseEvent* e) {
    if (!dragging_ || !workspace_ || !(e->buttons() & Qt::LeftButton)) return;
    auto a=area(); auto pos=e->position();
    int x = qBound(0, int((pos.x()-a.left())*1000/a.width()), 1000);
    int y = qBound(0, int((pos.y()-a.top())*1000/a.height()), 1000);
    if (selectedIds_.size() > 1) {

        const auto& fixtures = workspace_->visualFixtures();
        auto source = std::find_if(fixtures.begin(), fixtures.end(), [&](const ShowFixture& item) { return item.id == selected_; });
        if (source != fixtures.end()) {
            int dx = x - source->x;
            int dy = y - source->y;
            for (const QString& id : selectedIds_) {
                auto current = std::find_if(fixtures.begin(), fixtures.end(), [&](const ShowFixture& item) { return item.id == id; });
                if (current != fixtures.end())
                    workspace_->moveVisual(id, qBound(0, current->x + dx, 1000), qBound(0, current->y + dy, 1000));
            }
        }
    } else {
        workspace_->moveVisual(selected_, x, y);
    }
    if (onMove) onMove(selected_); update();
}
void CompositionView::mouseReleaseEvent(QMouseEvent*) { dragging_=false; }

CompositionInspector::CompositionInspector(ShowWorkspace& workspace, CompositionView* view, QWidget* parent)
    : QDockWidget("Propriedades",parent), workspace_(workspace), view_(view) {
    setObjectName("compositionInspector");
    setMinimumWidth(qRound(330 * qBound(0.9,
        QGuiApplication::primaryScreen()
            ? QGuiApplication::primaryScreen()->availableGeometry().height() / 768.0
            : 1.0, 1.5)));
    auto* body=new QWidget; auto* layout=new QVBoxLayout(body);
    auto* actions=new QHBoxLayout;
    auto* add=new QPushButton("+ Adicionar"); auto* copy=new QPushButton("Duplicar"); auto* remove=new QPushButton("Excluir");
    actions->addWidget(add); actions->addWidget(copy); actions->addWidget(remove); layout->addLayout(actions);
    auto* grid = new QPushButton("Modo Grade DMX"); layout->addWidget(grid);
    connect(grid, &QPushButton::clicked, this, [this, grid] {
        bool active = view_->toggleGridMode();
        grid->setText(active ? "Voltar à planta 2D" : "Modo Grade DMX");
    });
    auto* alignGrid = new QGridLayout;
    auto* alignX = new QPushButton("Alinhar X");
    auto* alignY = new QPushButton("Alinhar Y");
    auto* distX = new QPushButton("Distribuir X");
    auto* distY = new QPushButton("Distribuir Y");
    alignGrid->addWidget(alignX, 0, 0); alignGrid->addWidget(alignY, 0, 1);
    alignGrid->addWidget(distX, 1, 0); alignGrid->addWidget(distY, 1, 1);
    alignGrid->setColumnStretch(0, 1); alignGrid->setColumnStretch(1, 1);
    layout->addLayout(alignGrid);
    auto* demo=new QPushButton("Demonstrar na planta"); layout->addWidget(demo);
    connect(demo,&QPushButton::clicked,this,[this,demo] {
        bool active=view_->toggleDemo(); demo->setText(active ? "Encerrar demonstração" : "Demonstrar na planta");
    });
    auto* form=new QFormLayout; layout->addLayout(form);
    name_=new QLineEdit; form->addRow("Nome",name_);
    address_=new QSpinBox; address_->setRange(1,512); form->addRow("Endereço DMX",address_);
    count_=new QSpinBox; count_->setRange(1,512); form->addRow("Canais",count_);
    auto makePosition=[&](int max, const QString& suffix) {
        auto* s=new QSpinBox; s->setRange(0,max); s->setSuffix(suffix); return s;
    };
    x_=makePosition(1000," / 1000"); y_=makePosition(1000," / 1000"); angle_=makePosition(359,"°");
    form->addRow("Posição X",x_); form->addRow("Posição Y",y_); form->addRow("Direção",angle_);
    effect_=new QComboBox; effect_->addItems(audioEffects); form->addRow("Efeito de áudio",effect_);
    apply_=new QPushButton("Aplicar propriedades"); layout->addWidget(apply_);
    color_=new QPushButton("Cor de prévia / controle"); layout->addWidget(color_);
    auto* profile=new QPushButton("Editar perfis e funções"); layout->addWidget(profile);
    channels_=new QTableWidget(0,4); channels_->setHorizontalHeaderLabels({"Canal","Função","Reação","Valor"});
    channels_->setAlternatingRowColors(true);
    channels_->verticalHeader()->hide();
    channels_->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
    channels_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Interactive);
    channels_->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
    channels_->horizontalHeader()->setSectionResizeMode(3,QHeaderView::Fixed);
    channels_->setColumnWidth(0,48);
    channels_->setColumnWidth(1,96);
    channels_->setColumnWidth(3,58);
    layout->addWidget(channels_,1);
    raw_=new QPushButton("Aplicar valores DMX"); layout->addWidget(raw_);
    status_=new QLabel("Selecione um aparelho na planta."); status_->setWordWrap(true); layout->addWidget(status_);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setWidget(body);
    setWidget(scroll);
    connect(alignX, &QPushButton::clicked, this, [this] {
        auto ids = view_->selectedIds();
        if (ids.size() < 2) { status_->setText("Seleção múltipla necessária. Use Ctrl+clique na planta."); return; }
        workspace_.alignVisuals(ids, "x"); view_->update(); status_->setText("Fixtures alinhados horizontalmente.");
    });
    connect(alignY, &QPushButton::clicked, this, [this] {
        auto ids = view_->selectedIds();
        if (ids.size() < 2) { status_->setText("Seleção múltipla necessária. Use Ctrl+clique na planta."); return; }
        workspace_.alignVisuals(ids, "y"); view_->update(); status_->setText("Fixtures alinhados verticalmente.");
    });
    connect(distX, &QPushButton::clicked, this, [this] {
        auto ids = view_->selectedIds();
        if (ids.size() < 3) { status_->setText("Selecione pelo menos três fixtures."); return; }
        workspace_.distributeVisuals(ids, "x"); view_->update(); status_->setText("Fixtures distribuídos horizontalmente.");
    });
    connect(distY, &QPushButton::clicked, this, [this] {
        auto ids = view_->selectedIds();
        if (ids.size() < 3) { status_->setText("Selecione pelo menos três fixtures."); return; }
        workspace_.distributeVisuals(ids, "y"); view_->update(); status_->setText("Fixtures distribuídos verticalmente.");
    });
    connect(add,&QPushButton::clicked,this,[this] {
        auto id=workspace_.addVisual(); if (id.isEmpty()) { status_->setText("Sem espaço no universo DMX."); return; }
        select(id);
    });
    connect(copy,&QPushButton::clicked,this,[this] {
        if (!current()) return;
        auto id=workspace_.addVisual(selected_); if (id.isEmpty()) { status_->setText("Sem espaço no universo DMX."); return; }
        select(id);
    });
    connect(remove,&QPushButton::clicked,this,[this] {
        if (!current()) return;
        if (QMessageBox::question(this,"Excluir aparelho","Remover o aparelho selecionado da planta e das cenas?")
            != QMessageBox::Yes) return;
        workspace_.removeVisual(selected_); selected_.clear(); refresh();
    });
    connect(apply_,&QPushButton::clicked,this,[this] {
        if (!current()) return;
        auto f=*current(); f.name=name_->text().trimmed(); f.address=address_->value();
        const int requestedEffect = effect_->currentIndex();
        const bool effectChanged = requestedEffect != current()->primaryEffect();
        f.channels.resize(count_->value()); f.x=x_->value(); f.y=y_->value(); f.angle=angle_->value();
        if (effectChanged) {
            f.effects.assign(1, EffectLayer{requestedEffect, FxParams{}});
            f.combine = FxAdd;
        }
        QString error;
        if (!workspace_.updateVisual(f,&error)) { status_->setText(error); return; }
        load(); status_->setText("Propriedades aplicadas.");
    });
    connect(color_,&QPushButton::clicked,this,[this] {
        if (!current()) return;
        auto c=QColorDialog::getColor(workspace_.visualColor(selected_),this,"Cor do aparelho");
        if (c.isValid()) { workspace_.setVisualColor(selected_,c); view_->update(); status_->setText("Cor aplicada à prévia. Arme a saída para transmitir."); }
    });
    connect(profile,&QPushButton::clicked,this,[this] { workspace_.fixtures(); refresh(); });
    connect(raw_,&QPushButton::clicked,this,[this] {
        if (!current()) return;
        std::vector<int> values;
        for (int i=0;i<channels_->rowCount();++i)
            values.push_back(static_cast<QSpinBox*>(channels_->cellWidget(i,3))->value());
        workspace_.setRawValues(selected_,values); view_->update();
        status_->setText("Valores diretos aplicados. A saída física exige interface ativa e controle armado.");
    });
    refresh();
}
const ShowFixture* CompositionInspector::current() const {
    for (const auto& f:workspace_.visualFixtures()) if (f.id==selected_) return &f;
    return nullptr;
}
void CompositionInspector::select(QString id) { selected_=id; view_->select(id); load(); }
void CompositionInspector::refresh() {
    if (!current()) {
        const auto& fs=workspace_.visualFixtures();
        selected_=fs.empty() ? QString() : fs.front().id;
    }
    view_->select(selected_); load();
}
void CompositionInspector::updatePosition() {
    if (auto* f=current()) { x_->setValue(f->x); y_->setValue(f->y); }
}
void CompositionInspector::load() {
    auto* f=current();
    for (auto* w : std::initializer_list<QWidget*>{name_,address_,count_,x_,y_,angle_,effect_,apply_,color_,raw_,channels_})
        w->setEnabled(f!=nullptr);
    channels_->setRowCount(0);
    if (!f) { name_->clear(); status_->setText("Selecione ou adicione um aparelho."); return; }
    name_->setText(f->name); address_->setValue(f->address); count_->setValue(int(f->channels.size()));
    x_->setValue(f->x); y_->setValue(f->y); angle_->setValue(f->angle);
    effect_->setCurrentIndex(f->primaryEffect());
    auto values=workspace_.rawValues(selected_);
    channels_->setRowCount(int(f->channels.size()));
    const QStringList reactions{"Efeito do fixture", "LOW", "MID", "HI", "Mix LOW/MID/HI"};
    for (int i=0;i<int(f->channels.size());++i) {
        auto* number=new QTableWidgetItem(QString::number(i+1));
        auto* role=new QTableWidgetItem(f->channels[i].role);
        number->setFlags(number->flags() & ~Qt::ItemIsEditable);
        role->setFlags(role->flags() & ~Qt::ItemIsEditable);
        channels_->setItem(i,0,number); channels_->setItem(i,1,role);
        auto* reaction = new QComboBox;
        reaction->addItems(reactions);
        reaction->setCurrentIndex(int(f->channels[std::size_t(i)].audioSource));
        reaction->setToolTip("Efeito do fixture mantém o comportamento atual. LOW, MID, HI ou Mix levam o nível da banda diretamente a este canal DMX quando há captura ativa.");
        channels_->setCellWidget(i,2,reaction);
        auto* v=new QSpinBox; v->setRange(0,255); v->setValue(i<int(values.size()) ? values[i] : 0);
        channels_->setCellWidget(i,3,v);
        const QString fixtureId = f->id;
        connect(reaction, &QComboBox::currentIndexChanged, this, [this, fixtureId, i, reaction](int source) {
            workspace_.setChannelAudioSource(fixtureId, std::size_t(i), sole::AudioBandSource(source));
            QString message = QString("Canal %1: reação %2 aplicada.")
                .arg(i + 1).arg(reaction->currentText());
            if (!workspace_.followsAudio())
                message += " Seguimento pausado; marque Espetáculo → Seguir áudio para reagir à captura.";
            else
                message += " A reação direta exige captura ativa.";
            status_->setText(message);
            view_->update();
        });
    }
    status_->setText("Arraste na planta ou edite os valores e aplique.");
}

FaderStrip::FaderStrip(ShowWorkspace& workspace, QWidget* parent)
    : QWidget(parent), workspace_(workspace) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* content = new QWidget(scroll);
    row_ = new QHBoxLayout(content);
    row_->setContentsMargins(0, 0, 0, 0);
    row_->setSpacing(10);
    row_->setAlignment(Qt::AlignLeft | Qt::AlignBottom);
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);
    rebuild();
}
void FaderStrip::refresh() { rebuild(); }
void FaderStrip::rebuild() {
    while (row_->count()) {
        auto* item = row_->takeAt(0);
        delete item->widget();
        delete item;
    }
    channels_.clear();
    const auto& fixtures = workspace_.visualFixtures();
    for (const auto& f : fixtures) {
        auto* column = new QWidget;
        auto* colLayout = new QVBoxLayout(column);
        colLayout->setContentsMargins(2, 0, 2, 0);
        colLayout->setSpacing(4);
        auto* name = new QPushButton;
        name->setObjectName("faderName");
        const qreal uiScale = qBound(0.9,
            QGuiApplication::primaryScreen()
                ? QGuiApplication::primaryScreen()->availableGeometry().height() / 768.0
                : 1.0, 1.5);
        name->setFixedWidth(qRound(120 * uiScale));
        name->setToolTip(f.name);
        QFontMetrics fm(name->font());
        name->setText(QString("%1\n%2").arg(f.address, 3, 10, QLatin1Char('0'))
                      .arg(fm.elidedText(f.name, Qt::ElideRight, qRound(110 * uiScale))));
        colLayout->addWidget(name, 0, Qt::AlignHCenter);
        auto* slider = new QSlider(Qt::Vertical);
        slider->setRange(0, 100);
        slider->setFixedSize(34, 190);
        slider->setValue(workspace_.faderLevel(f.id));
        auto* value = new QLabel(QString::number(slider->value()) + "%");
        value->setObjectName("faderValue");
        value->setAlignment(Qt::AlignCenter);
        colLayout->addWidget(slider, 0, Qt::AlignHCenter);
        colLayout->addWidget(value, 0, Qt::AlignHCenter);
        const QString id = f.id;
        QObject::connect(name, &QPushButton::clicked, this, [this, id] {
            if (onSelect) onSelect(id);
        });
        QObject::connect(slider, &QSlider::valueChanged, this, [this, id, value](int v) {
            workspace_.setFaderLevel(id, v);
            value->setText(QString::number(v) + "%");
        });
        row_->addWidget(column);
        channels_.push_back({id, slider, value, name});
    }
    if (fixtures.empty()) {
        auto* empty = new QLabel("Nenhum aparelho no patch. Use Fixtures e patch.");
        empty->setObjectName("muted");
        row_->addWidget(empty);
    }
}
