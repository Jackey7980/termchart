// @concept C-03 C-07
// repeat_last.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：repeat_last 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_INTERACTION_REPEAT_LAST_HPP
#define TERMCHART_INTERACTION_REPEAT_LAST_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::interaction {

// repeat_last：低层语义组件，注册名 repeat_last，tier B，角色 Generic。
class RepeatLastComponent final
    : public ::termchart::core::ComponentIdentity<RepeatLastComponent>,
      public ::termchart::core::NodeHandleHolder<RepeatLastComponent> {
public:
    static constexpr const char* kName = "repeat_last";
    static constexpr const char* kConcept = "C-03 C-07";
    static constexpr char kTier = 'B';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr RepeatLastComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<RepeatLastComponent>(h) {}
};

}  // namespace termchart::kit::interaction

#endif  // TERMCHART_INTERACTION_REPEAT_LAST_HPP
