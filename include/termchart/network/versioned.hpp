// @concept C-07
// versioned.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：versioned 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_NETWORK_VERSIONED_HPP
#define TERMCHART_NETWORK_VERSIONED_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::network {

// versioned：低层语义组件，注册名 versioned，tier A，角色 Generic。
class VersionedComponent final
    : public ::termchart::core::ComponentIdentity<VersionedComponent>,
      public ::termchart::core::NodeHandleHolder<VersionedComponent> {
public:
    static constexpr const char* kName = "versioned";
    static constexpr const char* kConcept = "C-07";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr VersionedComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<VersionedComponent>(h) {}
};

}  // namespace termchart::kit::network

#endif  // TERMCHART_NETWORK_VERSIONED_HPP
