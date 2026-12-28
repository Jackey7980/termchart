// @concept C-03
// title_bar.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：title_bar 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_APP_WINDOW_TITLE_BAR_HPP
#define TERMCHART_APP_WINDOW_TITLE_BAR_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::app::window {

// title_bar：低层语义组件，注册名 title_bar，tier A，角色 Group。
class TitleBarComponent final
    : public ::termchart::core::ComponentIdentity<TitleBarComponent>,
      public ::termchart::core::NodeHandleHolder<TitleBarComponent> {
public:
    static constexpr const char* kName = "title_bar";
    static constexpr const char* kConcept = "C-03";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Group";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr TitleBarComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<TitleBarComponent>(h) {}
};

}  // namespace termchart::kit::app::window

#endif  // TERMCHART_APP_WINDOW_TITLE_BAR_HPP
