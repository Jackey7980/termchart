// @concept C-08
// fake_clock_bridge.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：fake_clock_bridge 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_HEADLESS_FAKE_CLOCK_BRIDGE_HPP
#define TERMCHART_BACKEND_ADAPTER_HEADLESS_FAKE_CLOCK_BRIDGE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::headless {

// fake_clock_bridge：低层语义组件，注册名 fake_clock_bridge，tier A，角色 Generic。
class FakeClockBridgeComponent final
    : public ::termchart::core::ComponentIdentity<FakeClockBridgeComponent>,
      public ::termchart::core::NodeHandleHolder<FakeClockBridgeComponent> {
public:
    static constexpr const char* kName = "fake_clock_bridge";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr FakeClockBridgeComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<FakeClockBridgeComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::headless

#endif  // TERMCHART_BACKEND_ADAPTER_HEADLESS_FAKE_CLOCK_BRIDGE_HPP
