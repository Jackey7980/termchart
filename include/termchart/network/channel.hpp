// @concept C-07
// channel.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：channel 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_NETWORK_CHANNEL_HPP
#define TERMCHART_NETWORK_CHANNEL_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::network {

// channel：低层语义组件，注册名 channel，tier A，角色 Generic。
class ChannelComponent final
    : public ::termchart::core::ComponentIdentity<ChannelComponent>,
      public ::termchart::core::NodeHandleHolder<ChannelComponent> {
public:
    static constexpr const char* kName = "channel";
    static constexpr const char* kConcept = "C-07";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr ChannelComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<ChannelComponent>(h) {}
};

}  // namespace termchart::kit::network

#endif  // TERMCHART_NETWORK_CHANNEL_HPP
