// @concept C-06
// motion_curve.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：motion_curve 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_MATH_MOTION_CURVE_HPP
#define TERMCHART_MATH_MOTION_CURVE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::math {

// motion_curve：低层语义组件，注册名 motion_curve，tier A，角色 Generic。
class MotionCurveComponent final
    : public ::termchart::core::ComponentIdentity<MotionCurveComponent>,
      public ::termchart::core::NodeHandleHolder<MotionCurveComponent> {
public:
    static constexpr const char* kName = "motion_curve";
    static constexpr const char* kConcept = "C-06";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr MotionCurveComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<MotionCurveComponent>(h) {}
};

}  // namespace termchart::kit::math

#endif  // TERMCHART_MATH_MOTION_CURVE_HPP
