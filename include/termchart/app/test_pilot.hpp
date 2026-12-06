// test_pilot.hpp —— UI 测试驾驶舱（Textual run_test()/Pilot 的 C++ 翻译）
//
// 不碰真实终端：按键/事件排进 PostQueue，由 inject Loop 时钟的帧推进器
// 逐帧消费；await_idle() 在队列连续两帧为空时返回，避免 sleep 式不确定等待。
#ifndef TERMCHART_APP_TEST_PILOT_HPP
#define TERMCHART_APP_TEST_PILOT_HPP

#include <cstddef>
#include <cstdint>

#include "termchart/app/loop.hpp"
#include "termchart/app/post.hpp"
#include "termchart/export.hpp"
#include "termchart/interaction/dispatcher.hpp"
#include "termchart/interaction/event.hpp"
#include "termchart/interaction/key.hpp"

namespace termchart::app {

class Pilot {
public:
    // dispatcher 非空时，投递的事件在帧推进时由它分发；空则只计为待处理任务。
    explicit Pilot(Loop& loop, interaction::Dispatcher* dispatcher = nullptr) noexcept
        : loop_(loop), dispatcher_(dispatcher) {}

    // 便捷按键：等价于 post(KeyEvent{Key::Char, ch, mods})。
    void press(char32_t ch, interaction::ModMask mods = interaction::mod::kNone) noexcept;
    void post(interaction::Event event) noexcept;
    // 直接投递任意 UI 任务（状态同步、重绘请求等）。
    void post_task(PostQueue::Task task) noexcept;

    [[nodiscard]] std::size_t pending() const noexcept { return pending_; }
    // 逐帧推进并返回实际帧数；队列连续两帧为空即视为空闲。
    [[nodiscard]] std::uint64_t await_idle(std::uint64_t max_frames = 1000);

private:
    Loop& loop_;
    interaction::Dispatcher* dispatcher_ = nullptr;
    PostQueue queue_;
    std::size_t pending_ = 0;
};

}  // namespace termchart::app

#endif  // TERMCHART_APP_TEST_PILOT_HPP
