// @concept C-08
// target_matrix.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：target_matrix 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_HOST_TARGET_MATRIX_HPP
#define TERMCHART_BACKEND_HOST_TARGET_MATRIX_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::host {

// target_matrix：低层语义组件，注册名 target_matrix，tier A，角色 Generic。
class TargetMatrixComponent final
    : public ::termchart::core::ComponentIdentity<TargetMatrixComponent>,
      public ::termchart::core::NodeHandleHolder<TargetMatrixComponent> {
public:
    static constexpr const char* kName = "target_matrix";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr TargetMatrixComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<TargetMatrixComponent>(h) {}
};

}  // namespace termchart::kit::backend::host

#endif  // TERMCHART_BACKEND_HOST_TARGET_MATRIX_HPP
