// @concept C-07 —— 本文件落地：动作（名字到回调的动作记录）
// action.hpp —— 动作
//   调用：Action::Action()/run()/name()（用名字与回调构造）；执行动作。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_ACTION_HPP
#define TERMCHART_APP_COMMAND_ACTION_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::command {

// 动作：名字与回调。
class Action {
public:
    // 用名字与回调构造。
    Action(std::string name, std::function<void()> fn) : name_(std::move(name)), fn_(std::move(fn)) {}
    // 执行动作。
    void run() const { if (fn_) fn_(); }
    // 动作名。
    const std::string& name() const noexcept { return name_; }
private:
    std::string name_;
    std::function<void()> fn_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_ACTION_HPP
