// @concept C-07
// envelope.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：envelope 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_NETWORK_ENVELOPE_HPP
#define TERMCHART_NETWORK_ENVELOPE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::network {

// envelope：低层语义组件，注册名 envelope，tier A，角色 Generic。
class EnvelopeComponent final
    : public ::termchart::core::ComponentIdentity<EnvelopeComponent>,
      public ::termchart::core::NodeHandleHolder<EnvelopeComponent> {
public:
    static constexpr const char* kName = "envelope";
    static constexpr const char* kConcept = "C-07";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr EnvelopeComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<EnvelopeComponent>(h) {}
};

}  // namespace termchart::kit::network

#endif  // TERMCHART_NETWORK_ENVELOPE_HPP
