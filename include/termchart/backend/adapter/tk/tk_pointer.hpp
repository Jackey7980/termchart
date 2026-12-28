// @concept C-08 C-09
// tk_pointer.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：tk_pointer 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_TK_TK_POINTER_HPP
#define TERMCHART_BACKEND_ADAPTER_TK_TK_POINTER_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::tk {

// tk_pointer：低层语义组件，注册名 tk_pointer，tier A，角色 Generic。
class TkPointerComponent final
    : public ::termchart::core::ComponentIdentity<TkPointerComponent>,
      public ::termchart::core::NodeHandleHolder<TkPointerComponent> {
public:
    static constexpr const char* kName = "tk_pointer";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr TkPointerComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<TkPointerComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::tk

#endif  // TERMCHART_BACKEND_ADAPTER_TK_TK_POINTER_HPP
