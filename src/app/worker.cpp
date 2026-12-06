#include "termchart/app/worker.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace termchart::app {

Worker::Worker()
    : state_changed_(std::make_shared<widget::Observable<State>>(State::Idle)),
      progress_(std::make_shared<widget::Observable<double>>(0.0)) {}

Worker::~Worker() {
    cancel();
    if (thread_.joinable()) {
        thread_.join();
    }
}

bool Worker::start(Task task, PostQueue&) {
    if (!task || state_.load() == State::Running) {
        return false;
    }
    cancel_requested_.store(false);
    pending_progress_.store(0.0);
    state_.store(State::Running);
    state_changed_->set(State::Running);
    thread_ = std::jthread([this, task = std::move(task)]() mutable {
        task();
        const State final = cancel_requested_.load() ? State::Cancelled : State::Done;
        state_.store(final);
    });
    return true;
}

void Worker::cancel() noexcept {
    cancel_requested_.store(true);
    if (state_.load() == State::Running) {
        state_.store(State::Cancelled);
    }
    if (thread_.joinable()) {
        thread_.request_stop();
    }
}

void Worker::report_progress(double value) noexcept {
    const double v = std::isfinite(value) ? std::clamp(value, 0.0, 1.0) : 0.0;
    pending_progress_.store(v);
}

void Worker::sync(PostQueue& ui_queue) {
    const State current = state_.load();
    if (state_observable().get() != current) {
        const auto shared = state_changed_;
        ui_queue.post([shared, current]() { shared->set(current); });
    }
    const double reported = pending_progress_.load();
    if (progress_observable().get() != reported) {
        const auto shared = progress_;
        ui_queue.post([shared, reported]() { shared->set(reported); });
    }
}

}  // namespace termchart::app
