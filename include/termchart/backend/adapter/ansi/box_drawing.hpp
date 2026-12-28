// @concept C-08 C-09
// box_drawing.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：box_drawing 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_ANSI_BOX_DRAWING_HPP
#define TERMCHART_BACKEND_ADAPTER_ANSI_BOX_DRAWING_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::ansi {

// box_drawing：低层语义组件，注册名 box_drawing，tier A，角色 Generic。
class BoxDrawingComponent final
    : public ::termchart::core::ComponentIdentity<BoxDrawingComponent>,
      public ::termchart::core::NodeHandleHolder<BoxDrawingComponent> {
public:
    static constexpr const char* kName = "box_drawing";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr BoxDrawingComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<BoxDrawingComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::ansi

#endif  // TERMCHART_BACKEND_ADAPTER_ANSI_BOX_DRAWING_HPP
