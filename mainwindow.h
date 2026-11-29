#pragma once
#include <QMainWindow>
#include <QRectF>

class QCheckBox;
class QComboBox;
class QGraphicsView;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class QVariantAnimation;
class TreeController;
class TreeScene;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;
    void resizeEvent(QResizeEvent* ev) override;

private slots:
    void onTypeChanged(int index);
    void onAddRandom();
    void onAddKey();
    void onSpeedChanged(int value);
    void onKeyClicked(int key, const QPoint& globalPos);
    void onBounds(const QRectF& bounds);
    void onAutoFitToggled(bool on);

private:
    void applyFit(bool animated);

    TreeScene* scene_ = nullptr;
    TreeController* controller_ = nullptr;
    QGraphicsView* view_ = nullptr;
    QComboBox* typeBox_ = nullptr;
    QSpinBox* countSpin_ = nullptr;
    QSpinBox* keySpin_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QCheckBox* animRebuild_ = nullptr;
    QCheckBox* autoFit_ = nullptr;
    QLabel* stepLabel_ = nullptr;
    QLabel* countLabel_ = nullptr;
    QPushButton* undoBtn_ = nullptr;
    QVariantAnimation* fitAnim_ = nullptr;
    QRectF lastBounds_;
};
