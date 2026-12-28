// @concept C-07
// subscribe.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：subscribe 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_NETWORK_SUBSCRIBE_HPP
#define TERMCHART_NETWORK_SUBSCRIBE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::network {

// subscribe：低层语义组件，注册名 subscribe，tier A，角色 Generic。
class SubscribeComponent final
    : public ::termchart::core::ComponentIdentity<SubscribeComponent>,
      public ::termchart::core::NodeHandleHolder<SubscribeComponent> {
public:
    static constexpr const char* kName = "subscribe";
    static constexpr const char* kConcept = "C-07";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr SubscribeComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<SubscribeComponent>(h) {}
};

}  // namespace termchart::kit::network

#endif  // TERMCHART_NETWORK_SUBSCRIBE_HPP
