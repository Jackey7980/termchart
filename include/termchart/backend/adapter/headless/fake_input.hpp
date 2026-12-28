// @concept C-08
// fake_input.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：fake_input 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_HEADLESS_FAKE_INPUT_HPP
#define TERMCHART_BACKEND_ADAPTER_HEADLESS_FAKE_INPUT_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::headless {

// fake_input：低层语义组件，注册名 fake_input，tier A，角色 Generic。
class FakeInputComponent final
    : public ::termchart::core::ComponentIdentity<FakeInputComponent>,
      public ::termchart::core::NodeHandleHolder<FakeInputComponent> {
public:
    static constexpr const char* kName = "fake_input";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr FakeInputComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<FakeInputComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::headless

#endif  // TERMCHART_BACKEND_ADAPTER_HEADLESS_FAKE_INPUT_HPP
