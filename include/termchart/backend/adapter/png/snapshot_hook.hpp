// @concept C-08 C-11
// snapshot_hook.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：snapshot_hook 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_PNG_SNAPSHOT_HOOK_HPP
#define TERMCHART_BACKEND_ADAPTER_PNG_SNAPSHOT_HOOK_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::png {

// snapshot_hook：低层语义组件，注册名 snapshot_hook，tier A，角色 Generic。
class SnapshotHookComponent final
    : public ::termchart::core::ComponentIdentity<SnapshotHookComponent>,
      public ::termchart::core::NodeHandleHolder<SnapshotHookComponent> {
public:
    static constexpr const char* kName = "snapshot_hook";
    static constexpr const char* kConcept = "C-08 C-11";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr SnapshotHookComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<SnapshotHookComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::png

#endif  // TERMCHART_BACKEND_ADAPTER_PNG_SNAPSHOT_HOOK_HPP
