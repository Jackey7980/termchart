// @concept C-08 C-09
// a11y_inject.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：a11y_inject 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_WEB_A11Y_INJECT_HPP
#define TERMCHART_BACKEND_ADAPTER_WEB_A11Y_INJECT_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::web {

// a11y_inject：低层语义组件，注册名 a11y_inject，tier A，角色 Generic。
class A11yInjectComponent final
    : public ::termchart::core::ComponentIdentity<A11yInjectComponent>,
      public ::termchart::core::NodeHandleHolder<A11yInjectComponent> {
public:
    static constexpr const char* kName = "a11y_inject";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr A11yInjectComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<A11yInjectComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::web

#endif  // TERMCHART_BACKEND_ADAPTER_WEB_A11Y_INJECT_HPP
