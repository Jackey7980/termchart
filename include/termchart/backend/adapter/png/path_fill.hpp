// @concept C-08 C-11
// path_fill.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：path_fill 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_PNG_PATH_FILL_HPP
#define TERMCHART_BACKEND_ADAPTER_PNG_PATH_FILL_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::png {

// path_fill：低层语义组件，注册名 path_fill，tier A，角色 Generic。
class PathFillComponent final
    : public ::termchart::core::ComponentIdentity<PathFillComponent>,
      public ::termchart::core::NodeHandleHolder<PathFillComponent> {
public:
    static constexpr const char* kName = "path_fill";
    static constexpr const char* kConcept = "C-08 C-11";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr PathFillComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<PathFillComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::png

#endif  // TERMCHART_BACKEND_ADAPTER_PNG_PATH_FILL_HPP
