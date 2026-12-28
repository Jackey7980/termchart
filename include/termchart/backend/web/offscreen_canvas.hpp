// @concept C-08
// offscreen_canvas.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：offscreen_canvas 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_WEB_OFFSCREEN_CANVAS_HPP
#define TERMCHART_BACKEND_WEB_OFFSCREEN_CANVAS_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::web {

// offscreen_canvas：低层语义组件，注册名 offscreen_canvas，tier A，角色 Generic。
class OffscreenCanvasComponent final
    : public ::termchart::core::ComponentIdentity<OffscreenCanvasComponent>,
      public ::termchart::core::NodeHandleHolder<OffscreenCanvasComponent> {
public:
    static constexpr const char* kName = "offscreen_canvas";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr OffscreenCanvasComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<OffscreenCanvasComponent>(h) {}
};

}  // namespace termchart::kit::backend::web

#endif  // TERMCHART_BACKEND_WEB_OFFSCREEN_CANVAS_HPP
