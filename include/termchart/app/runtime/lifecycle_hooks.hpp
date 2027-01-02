// @concept C-07 —— 本文件落地：生命周期钩子（按阶段登记并触发回调）
// lifecycle_hooks.hpp —— 生命周期钩子
//   调用：LifecycleHooks::on()/fire()（登记一个阶段的回调）；触发某阶段全部回调。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_LIFECYCLE_HOOKS_HPP
#define TERMCHART_APP_RUNTIME_LIFECYCLE_HOOKS_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// 生命周期阶段：构造、启动、停止、销毁。
enum class Phase : std::uint8_t { Construct, Start, Stop, Destroy };

// 生命周期钩子表：每阶段一组回调。
class LifecycleHooks {
public:
    // 登记一个阶段的回调。
    void on(Phase phase, std::function<void()> hook) { hooks_[static_cast<std::size_t>(phase)].push_back(std::move(hook)); }
    // 触发某阶段全部回调。
    void fire(Phase phase) const {
        const auto& list = hooks_[static_cast<std::size_t>(phase)];
        for (const auto& hook : list) if (hook) hook();
    }
private:
    std::vector<std::vector<std::function<void()>>> hooks_{4};
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_LIFECYCLE_HOOKS_HPP
