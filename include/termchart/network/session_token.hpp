// @concept C-07
// session_token.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：session_token 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_NETWORK_SESSION_TOKEN_HPP
#define TERMCHART_NETWORK_SESSION_TOKEN_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::network {

// session_token：低层语义组件，注册名 session_token，tier A，角色 Generic。
class SessionTokenComponent final
    : public ::termchart::core::ComponentIdentity<SessionTokenComponent>,
      public ::termchart::core::NodeHandleHolder<SessionTokenComponent> {
public:
    static constexpr const char* kName = "session_token";
    static constexpr const char* kConcept = "C-07";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr SessionTokenComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<SessionTokenComponent>(h) {}
};

}  // namespace termchart::kit::network

#endif  // TERMCHART_NETWORK_SESSION_TOKEN_HPP
