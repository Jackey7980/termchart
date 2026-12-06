// suspend.hpp —— 把终端控制权临时还给外部程序
//
// 翻译自 Textual 的 App.suspend()：退出交替屏幕/raw/隐藏光标/鼠标模式 →
// 执行外部命令（shell、编辑器、分页器）→ 重新进入并恢复先前状态。
// C++ 侧没有全局 App/终端单例，因此显式传入持有状态的 Terminal；这与
// term/terminal.hpp 的"唯一持有终端状态"纪律一致。
#ifndef TERMCHART_TERM_SUSPEND_HPP
#define TERMCHART_TERM_SUSPEND_HPP

#include <functional>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/term/terminal.hpp"

namespace termchart::term {

// 同步挂起：leave() → body() → enter()。body 抛异常或提前返回时由 RAII
// guard 保证 enter() 仍被调用（恢复失败不覆盖原异常）。body 为空是 no-op，
// 返回进入后的状态（未 entered 的 Terminal 会按 enter() 的正常语义处理）。
[[nodiscard]] TERMCHART_API Status suspend(Terminal& terminal,
                                            const std::function<void()>& body);

}  // namespace termchart::term

#endif  // TERMCHART_TERM_SUSPEND_HPP
