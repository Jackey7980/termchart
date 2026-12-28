// @concept C-08
// caps_override.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：caps_override 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_HEADLESS_CAPS_OVERRIDE_HPP
#define TERMCHART_BACKEND_ADAPTER_HEADLESS_CAPS_OVERRIDE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::headless {

// caps_override：低层语义组件，注册名 caps_override，tier A，角色 Generic。
class CapsOverrideComponent final
    : public ::termchart::core::ComponentIdentity<CapsOverrideComponent>,
      public ::termchart::core::NodeHandleHolder<CapsOverrideComponent> {
public:
    static constexpr const char* kName = "caps_override";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr CapsOverrideComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<CapsOverrideComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::headless

#endif  // TERMCHART_BACKEND_ADAPTER_HEADLESS_CAPS_OVERRIDE_HPP
