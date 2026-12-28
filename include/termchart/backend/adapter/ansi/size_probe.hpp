// @concept C-08 C-09
// size_probe.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：size_probe 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_ANSI_SIZE_PROBE_HPP
#define TERMCHART_BACKEND_ADAPTER_ANSI_SIZE_PROBE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::ansi {

// size_probe：低层语义组件，注册名 size_probe，tier A，角色 Generic。
class SizeProbeComponent final
    : public ::termchart::core::ComponentIdentity<SizeProbeComponent>,
      public ::termchart::core::NodeHandleHolder<SizeProbeComponent> {
public:
    static constexpr const char* kName = "size_probe";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr SizeProbeComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<SizeProbeComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::ansi

#endif  // TERMCHART_BACKEND_ADAPTER_ANSI_SIZE_PROBE_HPP
