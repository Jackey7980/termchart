// @concept C-09
// constraint.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：constraint 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_LAYOUT_CORE_CONSTRAINT_HPP
#define TERMCHART_LAYOUT_CORE_CONSTRAINT_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::layout::core {

// constraint：低层语义组件，注册名 constraint，tier A，角色 Generic。
class ConstraintComponent final
    : public ::termchart::core::ComponentIdentity<ConstraintComponent>,
      public ::termchart::core::NodeHandleHolder<ConstraintComponent> {
public:
    static constexpr const char* kName = "constraint";
    static constexpr const char* kConcept = "C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr ConstraintComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<ConstraintComponent>(h) {}
};

}  // namespace termchart::kit::layout::core

#endif  // TERMCHART_LAYOUT_CORE_CONSTRAINT_HPP
