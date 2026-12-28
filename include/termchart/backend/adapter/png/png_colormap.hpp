// @concept C-08 C-11
// png_colormap.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：png_colormap 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_PNG_PNG_COLORMAP_HPP
#define TERMCHART_BACKEND_ADAPTER_PNG_PNG_COLORMAP_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::png {

// png_colormap：低层语义组件，注册名 png_colormap，tier A，角色 Generic。
class PngColormapComponent final
    : public ::termchart::core::ComponentIdentity<PngColormapComponent>,
      public ::termchart::core::NodeHandleHolder<PngColormapComponent> {
public:
    static constexpr const char* kName = "png_colormap";
    static constexpr const char* kConcept = "C-08 C-11";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr PngColormapComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<PngColormapComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::png

#endif  // TERMCHART_BACKEND_ADAPTER_PNG_PNG_COLORMAP_HPP
