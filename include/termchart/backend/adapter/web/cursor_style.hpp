// @concept C-08 C-09
// cursor_style.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：cursor_style 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_WEB_CURSOR_STYLE_HPP
#define TERMCHART_BACKEND_ADAPTER_WEB_CURSOR_STYLE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::web {

// cursor_style：低层语义组件，注册名 cursor_style，tier A，角色 Generic。
class CursorStyleComponent final
    : public ::termchart::core::ComponentIdentity<CursorStyleComponent>,
      public ::termchart::core::NodeHandleHolder<CursorStyleComponent> {
public:
    static constexpr const char* kName = "cursor_style";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr CursorStyleComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<CursorStyleComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::web

#endif  // TERMCHART_BACKEND_ADAPTER_WEB_CURSOR_STYLE_HPP
