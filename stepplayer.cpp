#include "stepplayer.h"
#include <algorithm>
#include "appsettings.h"

StepPlayer::StepPlayer(QObject* parent) : QObject(parent) {
    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, &StepPlayer::tick);
}

// Чем длиннее очередь (например, «добавить 50 ключей»), тем быстрее проигрываем.
double StepPlayer::boost() const {
    return 1.0 + std::min(5.0, static_cast<double>(queue_.size()) / 40.0);
}

double StepPlayer::durationMs(StepKind k) const {
    double base = 400;
    switch (k) {
    case StepKind::Insert:    base = 500; break;
    case StepKind::Remove:    base = 600; break;
    case StepKind::Rotate:    base = 750; break;
    case StepKind::Recolor:   base = 450; break;
    case StepKind::Split:     base = 750; break;
    case StepKind::Merge:     base = 750; break;
    case StepKind::Rebalance: base = 500; break;
    case StepKind::Info:      base = 350; break;
    case StepKind::Done:      base = 120; break;
    }
    return base / (settings().speed * boost());
}

void StepPlayer::enqueue(const std::vector<Step>& steps) {
    for (const Step& s : steps) queue_.push_back(s);
    if (!timer_.isActive()) timer_.start();
}

void StepPlayer::clear() {
    queue_.clear();
    running_ = false;
    timer_.stop();
}

void StepPlayer::skipToEnd() {
    if (!busy()) return;
    const Snapshot last = queue_.empty() ? current_.snap : queue_.back().snap;
    clear();
    emit jumpedTo(last);
    emit idle();
}

void StepPlayer::tick() {
    if (!running_) {
        if (queue_.empty()) {
            timer_.stop();
            emit idle();
            return;
        }
        current_ = std::move(queue_.front());
        queue_.pop_front();
        running_ = true;
        phase_ = Phase::Move;
        curDuration_ = durationMs(current_.kind);
        clock_.restart();
        emit stepBegan(current_);
        return;
    }
    const double ms = static_cast<double>(clock_.elapsed());
    if (phase_ == Phase::Move) {
        const double t = curDuration_ > 0 ? ms / curDuration_ : 1.0;
        if (t >= 1.0) {
            emit progress(1.0);
            emit stepEnded();
            phase_ = Phase::Hold;
            curHold_ = (current_.kind == StepKind::Done ? 0.0 : settings().baseHoldMs) /
                       (settings().speed * boost());
            clock_.restart();
        } else {
            emit progress(t);
        }
    } else if (ms >= curHold_) {
        running_ = false;
    }
}
