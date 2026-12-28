// @concept C-08 C-09
// title.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：title 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_ANSI_TITLE_HPP
#define TERMCHART_BACKEND_ADAPTER_ANSI_TITLE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::ansi {

// title：低层语义组件，注册名 title，tier A，角色 Generic。
class TitleComponent final
    : public ::termchart::core::ComponentIdentity<TitleComponent>,
      public ::termchart::core::NodeHandleHolder<TitleComponent> {
public:
    static constexpr const char* kName = "title";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr TitleComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<TitleComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::ansi

#endif  // TERMCHART_BACKEND_ADAPTER_ANSI_TITLE_HPP
