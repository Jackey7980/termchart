// @concept C-08 C-09
// native_surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：native_surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_TK_NATIVE_SURFACE_HPP
#define TERMCHART_BACKEND_ADAPTER_TK_NATIVE_SURFACE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::tk {

// native_surface：低层语义组件，注册名 native_surface，tier A，角色 Generic。
class NativeSurfaceComponent final
    : public ::termchart::core::ComponentIdentity<NativeSurfaceComponent>,
      public ::termchart::core::NodeHandleHolder<NativeSurfaceComponent> {
public:
    static constexpr const char* kName = "native_surface";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr NativeSurfaceComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<NativeSurfaceComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::tk

#endif  // TERMCHART_BACKEND_ADAPTER_TK_NATIVE_SURFACE_HPP
