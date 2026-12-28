// @concept C-08
// capability.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：capability 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_HOST_CAPABILITY_HPP
#define TERMCHART_BACKEND_HOST_CAPABILITY_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::host {

// capability：低层语义组件，注册名 capability，tier A，角色 Generic。
class CapabilityComponent final
    : public ::termchart::core::ComponentIdentity<CapabilityComponent>,
      public ::termchart::core::NodeHandleHolder<CapabilityComponent> {
public:
    static constexpr const char* kName = "capability";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr CapabilityComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<CapabilityComponent>(h) {}
};

}  // namespace termchart::kit::backend::host

#endif  // TERMCHART_BACKEND_HOST_CAPABILITY_HPP
