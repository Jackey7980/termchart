// @concept C-03
// pane_drag.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：pane_drag 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_APP_WINDOW_PANE_DRAG_HPP
#define TERMCHART_APP_WINDOW_PANE_DRAG_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::app::window {

// pane_drag：低层语义组件，注册名 pane_drag，tier A，角色 Group。
class PaneDragComponent final
    : public ::termchart::core::ComponentIdentity<PaneDragComponent>,
      public ::termchart::core::NodeHandleHolder<PaneDragComponent> {
public:
    static constexpr const char* kName = "pane_drag";
    static constexpr const char* kConcept = "C-03";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Group";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr PaneDragComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<PaneDragComponent>(h) {}
};

}  // namespace termchart::kit::app::window

#endif  // TERMCHART_APP_WINDOW_PANE_DRAG_HPP
