#include "mainwindow.h"
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QWheelEvent>
#include <algorithm>
#include "appsettings.h"
#include "stepplayer.h"
#include "treecontroller.h"
#include "treescene.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QString::fromUtf8("Визуализатор деревьев: AVL, RB, Treap, Splay, B-tree"));

    scene_ = new TreeScene(this);
    scene_->setSceneRect(-50000, -50000, 100000, 100000);   // «бесконечная» сцена; видимую область ведёт автомасштаб
    controller_ = new TreeController(scene_, this);

    // ---------- левая панель ----------
    auto* panel = new QWidget;
    panel->setFixedWidth(280);
    auto* pv = new QVBoxLayout(panel);

    pv->addWidget(new QLabel(QString::fromUtf8("Тип дерева:")));
    typeBox_ = new QComboBox;
    for (TreeType t : kAllTreeTypes) typeBox_->addItem(QString::fromUtf8(treeTitle(t)), static_cast<int>(t));
    pv->addWidget(typeBox_);

    auto* addBox = new QGroupBox(QString::fromUtf8("Добавление"));
    auto* av = new QVBoxLayout(addBox);
    auto* r1 = new QHBoxLayout;
    r1->addWidget(new QLabel("N ="));
    countSpin_ = new QSpinBox;
    countSpin_->setRange(1, 200);
    countSpin_->setValue(10);
    r1->addWidget(countSpin_);
    av->addLayout(r1);
    auto* addRandomBtn = new QPushButton(QString::fromUtf8("Добавить N случайных"));
    av->addWidget(addRandomBtn);
    auto* r2 = new QHBoxLayout;
    r2->addWidget(new QLabel(QString::fromUtf8("Ключ:")));
    keySpin_ = new QSpinBox;
    keySpin_->setRange(0, 999);
    keySpin_->setValue(50);
    r2->addWidget(keySpin_);
    av->addLayout(r2);
    auto* addKeyBtn = new QPushButton(QString::fromUtf8("Вставить ключ"));
    av->addWidget(addKeyBtn);
    pv->addWidget(addBox);

    auto* row = new QHBoxLayout;
    undoBtn_ = new QPushButton(QString::fromUtf8("Отменить"));
    auto* clearBtn = new QPushButton(QString::fromUtf8("Очистить"));
    row->addWidget(undoBtn_);
    row->addWidget(clearBtn);
    pv->addLayout(row);

    auto* animBox = new QGroupBox(QString::fromUtf8("Анимация"));
    auto* anv = new QVBoxLayout(animBox);
    anv->addWidget(new QLabel(QString::fromUtf8("Скорость:")));
    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(1, 24);     // value / 4 = множитель: 0.25x … 6x
    speedSlider_->setValue(4);
    anv->addWidget(speedSlider_);
    animRebuild_ = new QCheckBox(QString::fromUtf8("Анимировать перестроение\nпри смене дерева"));
    animRebuild_->setChecked(true);
    anv->addWidget(animRebuild_);
    autoFit_ = new QCheckBox(QString::fromUtf8("Автомасштаб (колесо мыши — вручную)"));
    autoFit_->setChecked(true);
    anv->addWidget(autoFit_);
    auto* skipBtn = new QPushButton(QString::fromUtf8("Пропустить анимацию"));
    anv->addWidget(skipBtn);
    pv->addWidget(animBox);

    countLabel_ = new QLabel(QString::fromUtf8("Ключей: 0"));
    pv->addWidget(countLabel_);
    stepLabel_ = new QLabel(QString::fromUtf8("Кликните по узлу, чтобы удалить ключ."));
    stepLabel_->setWordWrap(true);
    stepLabel_->setMinimumHeight(70);
    stepLabel_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    pv->addWidget(stepLabel_);
    pv->addStretch();

    // ---------- вид ----------
    view_ = new QGraphicsView(scene_);
    view_->setRenderHint(QPainter::Antialiasing);
    view_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view_->setDragMode(QGraphicsView::ScrollHandDrag);
    view_->setFrameShape(QFrame::NoFrame);
    view_->viewport()->installEventFilter(this);

    auto* central = new QWidget;
    auto* h = new QHBoxLayout(central);
    h->addWidget(panel);
    h->addWidget(view_, 1);
    setCentralWidget(central);

    fitAnim_ = new QVariantAnimation(this);
    fitAnim_->setDuration(350);
    fitAnim_->setEasingCurve(QEasingCurve::InOutCubic);
    connect(fitAnim_, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& v) { view_->fitInView(v.toRectF(), Qt::KeepAspectRatio); });

    // ---------- связи ----------
    connect(typeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onTypeChanged);
    connect(addRandomBtn, &QPushButton::clicked, this, &MainWindow::onAddRandom);
    connect(addKeyBtn, &QPushButton::clicked, this, &MainWindow::onAddKey);
    connect(clearBtn, &QPushButton::clicked, controller_, &TreeController::clearAll);
    connect(undoBtn_, &QPushButton::clicked, controller_, &TreeController::undo);
    connect(skipBtn, &QPushButton::clicked, controller_, &TreeController::skipAnimation);
    connect(speedSlider_, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);
    connect(autoFit_, &QCheckBox::toggled, this, &MainWindow::onAutoFitToggled);
    connect(scene_, &TreeScene::keyClicked, this, &MainWindow::onKeyClicked);
    connect(scene_, &TreeScene::contentBoundsChanged, this, &MainWindow::onBounds);
    connect(controller_, &TreeController::countChanged, this, [this](int n) {
        countLabel_->setText(QString::fromUtf8("Ключей: %1").arg(n));
    });
    connect(controller_->player(), &StepPlayer::stepBegan, this, [this](const Step& s) {
        stepLabel_->setText(QString::fromStdString(s.text));
    });
    connect(controller_->player(), &StepPlayer::idle, this, [this] {
        stepLabel_->setText(QString::fromUtf8("Готово. Клик по узлу — удаление ключа."));
    });
    onSpeedChanged(speedSlider_->value());
}

void MainWindow::onTypeChanged(int index) {
    const TreeType t = static_cast<TreeType>(typeBox_->itemData(index).toInt());
    controller_->setType(t, animRebuild_->isChecked());
}

void MainWindow::onAddRandom() { controller_->addRandom(countSpin_->value()); }
void MainWindow::onAddKey() { controller_->addKey(keySpin_->value()); }

void MainWindow::onSpeedChanged(int value) { settings().speed = value / 4.0; }

void MainWindow::onKeyClicked(int key, const QPoint& globalPos) {
    QMenu menu(this);
    QAction* del = menu.addAction(QString::fromUtf8("Удалить ключ %1").arg(key));
    if (menu.exec(globalPos) == del) controller_->removeKey(key);
}

void MainWindow::onBounds(const QRectF& bounds) {
    lastBounds_ = bounds;
    if (autoFit_->isChecked()) applyFit(true);
}

void MainWindow::onAutoFitToggled(bool on) {
    if (on) applyFit(true);
}

// Вписывает дерево в окно: ширина дерева целиком помещается на экран (с уменьшением,
// если нужно), но мелкое дерево не увеличивается выше maxAutoScale. Корень — у верхнего края.
void MainWindow::applyFit(bool animated) {
    if (lastBounds_.isNull()) return;
    QRectF r = lastBounds_.adjusted(-30, -30, 30, 30);
    const QSizeF vp = view_->viewport()->size();
    if (vp.isEmpty()) return;
    const double s = std::min({vp.width() / r.width(), vp.height() / r.height(), settings().maxAutoScale});
    const double w = vp.width() / s, hh = vp.height() / s;
    r = QRectF(r.center().x() - w / 2, r.top(), w, hh);

    fitAnim_->stop();
    if (!animated) {
        view_->fitInView(r, Qt::KeepAspectRatio);
        return;
    }
    const QRectF cur = view_->mapToScene(view_->viewport()->rect()).boundingRect();
    fitAnim_->setStartValue(cur);
    fitAnim_->setEndValue(r);
    fitAnim_->start();
}

bool MainWindow::eventFilter(QObject* obj, QEvent* ev) {
    if (view_ && obj == view_->viewport() && ev->type() == QEvent::Wheel) {
        auto* we = static_cast<QWheelEvent*>(ev);
        autoFit_->setChecked(false);
        fitAnim_->stop();
        const double f = we->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
        view_->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
        view_->scale(f, f);
        return true;
    }
    return QMainWindow::eventFilter(obj, ev);
}

void MainWindow::resizeEvent(QResizeEvent* ev) {
    QMainWindow::resizeEvent(ev);
    if (autoFit_ && autoFit_->isChecked()) applyFit(false);
}
