// @concept C-07 —— 本文件落地：App 生命周期状态机与五类钩子（S12.1，header-only）
// lifecycle.hpp —— App 生命周期状态机与五类钩子（S12.1，header-only）
//   调用：Lifecycle::Lifecycle()/freeze_registries()/registries_frozen()/register_before_construct()/transition()/fire()。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_LIFECYCLE_HPP
#define TERMCHART_APP_RUNTIME_LIFECYCLE_HPP

#include <cstdint>
#include <functional>
#include <vector>

namespace termchart::app::runtime {

enum class AppPhase : std::uint8_t {
    Constructing = 0,
    Ready,
    Running,
    Suspended,
    ShuttingDown,
    Destroyed,
};

enum class HookPoint : std::uint8_t {
    OnMount,
    OnResume,
    OnSuspend,
    OnUnmount,
    OnShutdown,
};

class Lifecycle {
public:
    Lifecycle() { phases_.push_back(AppPhase::Constructing); }

    void freeze_registries() noexcept { registries_frozen_ = true; }
    [[nodiscard]] bool registries_frozen() const noexcept { return registries_frozen_; }

    void register_before_construct(HookPoint point, std::function<void()> fn) {
        if (registries_frozen_) {
            return;  // 运行期注册无效：注册表在构造时已冻结快照
        }
        hooks_.push_back({point, std::move(fn)});
    }

    bool transition(AppPhase to) noexcept {
        const AppPhase from = phase();
        if (to == AppPhase::Constructing || from == AppPhase::Destroyed) return false;
        if (from == AppPhase::Running && to == AppPhase::Ready) return false;  // 不许倒退
        phases_.push_back(to);
        fire(to);
        return true;
    }

    [[nodiscard]] AppPhase phase() const noexcept { return phases_.back(); }
    [[nodiscard]] std::size_t history_size() const noexcept { return phases_.size(); }
    [[nodiscard]] std::size_t hook_count() const noexcept { return hooks_.size(); }

private:
    struct Hook {
        HookPoint point;
        std::function<void()> fn;
    };
    std::vector<AppPhase> phases_;
    std::vector<Hook> hooks_;
    bool registries_frozen_ = false;

    void fire(AppPhase phase) noexcept {
        const HookPoint point = phase == AppPhase::Ready ? HookPoint::OnMount
                              : phase == AppPhase::Running ? HookPoint::OnResume
                              : phase == AppPhase::Suspended ? HookPoint::OnSuspend
                              : phase == AppPhase::ShuttingDown ? HookPoint::OnShutdown
                                                                : HookPoint::OnUnmount;
        for (const Hook& hook : hooks_) {
            if (hook.point == point && hook.fn) hook.fn();
        }
    }
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_LIFECYCLE_HPP
