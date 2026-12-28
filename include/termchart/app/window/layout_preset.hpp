// @concept C-03
// layout_preset.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：layout_preset 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_APP_WINDOW_LAYOUT_PRESET_HPP
#define TERMCHART_APP_WINDOW_LAYOUT_PRESET_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::app::window {

// layout_preset：低层语义组件，注册名 layout_preset，tier A，角色 Group。
class LayoutPresetComponent final
    : public ::termchart::core::ComponentIdentity<LayoutPresetComponent>,
      public ::termchart::core::NodeHandleHolder<LayoutPresetComponent> {
public:
    static constexpr const char* kName = "layout_preset";
    static constexpr const char* kConcept = "C-03";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Group";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr LayoutPresetComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<LayoutPresetComponent>(h) {}
};

}  // namespace termchart::kit::app::window

#endif  // TERMCHART_APP_WINDOW_LAYOUT_PRESET_HPP
