// @concept C-08
// matrix_runner.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：matrix_runner 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_HEADLESS_MATRIX_RUNNER_HPP
#define TERMCHART_BACKEND_ADAPTER_HEADLESS_MATRIX_RUNNER_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::headless {

// matrix_runner：低层语义组件，注册名 matrix_runner，tier A，角色 Generic。
class MatrixRunnerComponent final
    : public ::termchart::core::ComponentIdentity<MatrixRunnerComponent>,
      public ::termchart::core::NodeHandleHolder<MatrixRunnerComponent> {
public:
    static constexpr const char* kName = "matrix_runner";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr MatrixRunnerComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<MatrixRunnerComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::headless

#endif  // TERMCHART_BACKEND_ADAPTER_HEADLESS_MATRIX_RUNNER_HPP
