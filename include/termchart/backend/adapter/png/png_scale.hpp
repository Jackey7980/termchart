// @concept C-08 C-11
// png_scale.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：png_scale 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_PNG_PNG_SCALE_HPP
#define TERMCHART_BACKEND_ADAPTER_PNG_PNG_SCALE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::png {

// png_scale：低层语义组件，注册名 png_scale，tier A，角色 Generic。
class PngScaleComponent final
    : public ::termchart::core::ComponentIdentity<PngScaleComponent>,
      public ::termchart::core::NodeHandleHolder<PngScaleComponent> {
public:
    static constexpr const char* kName = "png_scale";
    static constexpr const char* kConcept = "C-08 C-11";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr PngScaleComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<PngScaleComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::png

#endif  // TERMCHART_BACKEND_ADAPTER_PNG_PNG_SCALE_HPP
