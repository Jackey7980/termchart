#include "termchart/term/suspend.hpp"

namespace termchart::term {
namespace {

class ReenterGuard {
public:
    explicit ReenterGuard(Terminal& terminal) noexcept : terminal_(terminal) {}
    ~ReenterGuard() {
        if (armed_) {
            terminal_.enter();
        }
    }
    ReenterGuard(const ReenterGuard&) = delete;
    ReenterGuard& operator=(const ReenterGuard&) = delete;
    void disarm() noexcept { armed_ = false; }

private:
    Terminal& terminal_;
    bool armed_ = true;
};

}  // namespace

Status suspend(Terminal& terminal, const std::function<void()>& body) {
    if (!body) {
        return terminal.enter();
    }
    terminal.leave();
    ReenterGuard guard(terminal);
    body();
    const Status status = terminal.enter();
    guard.disarm();
    return status;
}

}  // namespace termchart::term
