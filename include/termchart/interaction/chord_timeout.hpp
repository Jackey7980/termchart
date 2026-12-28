// @concept C-03 C-07
// chord_timeout.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：chord_timeout 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_INTERACTION_CHORD_TIMEOUT_HPP
#define TERMCHART_INTERACTION_CHORD_TIMEOUT_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::interaction {

// chord_timeout：低层语义组件，注册名 chord_timeout，tier B，角色 Generic。
class ChordTimeoutComponent final
    : public ::termchart::core::ComponentIdentity<ChordTimeoutComponent>,
      public ::termchart::core::NodeHandleHolder<ChordTimeoutComponent> {
public:
    static constexpr const char* kName = "chord_timeout";
    static constexpr const char* kConcept = "C-03 C-07";
    static constexpr char kTier = 'B';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr ChordTimeoutComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<ChordTimeoutComponent>(h) {}
};

}  // namespace termchart::kit::interaction

#endif  // TERMCHART_INTERACTION_CHORD_TIMEOUT_HPP
