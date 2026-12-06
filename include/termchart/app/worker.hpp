// worker.hpp —— 后台任务 + UI 线程回投（Textual @work 的 C++ 翻译）
//
// widget::Observable 明写"单线程不加锁"，因此后台线程绝不直接 set 状态：
// 任务跑完后把状态变更排进 PostQueue，由 UI 主循环 drain() 时执行。
// Observable 以 shared_ptr 持有，任务 lambda 捕获的是共享指针，Worker 先析构
// 也不会让回投闭包悬空。
#ifndef TERMCHART_APP_WORKER_HPP
#define TERMCHART_APP_WORKER_HPP

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <thread>

#include "termchart/app/post.hpp"
#include "termchart/export.hpp"
#include "termchart/widget/reactive.hpp"

namespace termchart::app {

class Worker {
public:
    enum class State : std::uint8_t { Idle, Running, Done, Failed, Cancelled };

    using Task = std::function<void()>;

    Worker();
    ~Worker();
    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;

    // 启动后台任务；已在运行时返回 false（不重复启动）。
    [[nodiscard]] bool start(Task task, PostQueue& ui_queue);
    // 请求取消（协作式：任务通过 cancelled() 轮询）；不强制杀线程。
    void cancel() noexcept;
    [[nodiscard]] bool cancelled() const noexcept { return cancel_requested_.load(); }
    [[nodiscard]] State state() const noexcept { return state_.load(); }

    // 两个 Observable 只在 UI 线程 set()；订阅者直接在 UI 线程收到通知。
    [[nodiscard]] widget::Observable<State>& state_observable() noexcept { return *state_changed_; }
    [[nodiscard]] widget::Observable<double>& progress_observable() noexcept { return *progress_; }
    // 后台线程报告进度（线程安全：只写原子值，真正的 set 由 sync() 回投）。
    void report_progress(double value) noexcept;
    // 在主线程调用：把尚未同步的状态/进度投进 ui_queue。
    void sync(PostQueue& ui_queue);

private:
    std::atomic<State> state_{State::Idle};
    std::atomic<bool> cancel_requested_{false};
    std::atomic<double> pending_progress_{0.0};
    std::shared_ptr<widget::Observable<State>> state_changed_;
    std::shared_ptr<widget::Observable<double>> progress_;
    std::jthread thread_;
};

}  // namespace termchart::app

#endif  // TERMCHART_APP_WORKER_HPP
