// @concept C-08 C-09
// resize_handler.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：resize_handler 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_ANSI_RESIZE_HANDLER_HPP
#define TERMCHART_BACKEND_ADAPTER_ANSI_RESIZE_HANDLER_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::ansi {

// resize_handler：低层语义组件，注册名 resize_handler，tier A，角色 Generic。
class ResizeHandlerComponent final
    : public ::termchart::core::ComponentIdentity<ResizeHandlerComponent>,
      public ::termchart::core::NodeHandleHolder<ResizeHandlerComponent> {
public:
    static constexpr const char* kName = "resize_handler";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr ResizeHandlerComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<ResizeHandlerComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::ansi

#endif  // TERMCHART_BACKEND_ADAPTER_ANSI_RESIZE_HANDLER_HPP
