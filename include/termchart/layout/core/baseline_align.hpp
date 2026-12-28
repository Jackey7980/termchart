// @concept C-09
// baseline_align.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：baseline_align 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_LAYOUT_CORE_BASELINE_ALIGN_HPP
#define TERMCHART_LAYOUT_CORE_BASELINE_ALIGN_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::layout::core {

// baseline_align：低层语义组件，注册名 baseline_align，tier A，角色 Generic。
class BaselineAlignComponent final
    : public ::termchart::core::ComponentIdentity<BaselineAlignComponent>,
      public ::termchart::core::NodeHandleHolder<BaselineAlignComponent> {
public:
    static constexpr const char* kName = "baseline_align";
    static constexpr const char* kConcept = "C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr BaselineAlignComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<BaselineAlignComponent>(h) {}
};

}  // namespace termchart::kit::layout::core

#endif  // TERMCHART_LAYOUT_CORE_BASELINE_ALIGN_HPP
