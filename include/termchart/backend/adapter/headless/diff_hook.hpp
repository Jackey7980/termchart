// @concept C-08
// diff_hook.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：diff_hook 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_HEADLESS_DIFF_HOOK_HPP
#define TERMCHART_BACKEND_ADAPTER_HEADLESS_DIFF_HOOK_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::headless {

// diff_hook：低层语义组件，注册名 diff_hook，tier A，角色 Generic。
class DiffHookComponent final
    : public ::termchart::core::ComponentIdentity<DiffHookComponent>,
      public ::termchart::core::NodeHandleHolder<DiffHookComponent> {
public:
    static constexpr const char* kName = "diff_hook";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr DiffHookComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<DiffHookComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::headless

#endif  // TERMCHART_BACKEND_ADAPTER_HEADLESS_DIFF_HOOK_HPP
