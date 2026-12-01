#pragma once
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <deque>
#include "operationsteps.h"

// Проигрывает очередь шагов по таймеру: на каждый шаг — плавный переход, затем пауза.
class StepPlayer : public QObject {
    Q_OBJECT
public:
    explicit StepPlayer(QObject* parent = nullptr);

    void enqueue(const std::vector<Step>& steps);
    void clear();          // бросить очередь без показа
    void skipToEnd();      // мгновенно показать итоговое состояние
    bool busy() const { return running_ || !queue_.empty(); }

signals:
    void stepBegan(const Step& step);
    void progress(double t);          // 0..1 внутри текущего шага
    void stepEnded();
    void jumpedTo(const Snapshot& snap);
    void idle();

private slots:
    void tick();

private:
    enum class Phase { Move, Hold };
    double boost() const;
    double durationMs(StepKind k) const;

    std::deque<Step> queue_;
    Step current_;
    bool running_ = false;
    Phase phase_ = Phase::Move;
    double curDuration_ = 0, curHold_ = 0;
    QTimer timer_;
    QElapsedTimer clock_;
};
