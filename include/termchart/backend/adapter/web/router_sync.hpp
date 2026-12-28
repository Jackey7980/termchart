// @concept C-08 C-09
// router_sync.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：router_sync 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_WEB_ROUTER_SYNC_HPP
#define TERMCHART_BACKEND_ADAPTER_WEB_ROUTER_SYNC_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::web {

// router_sync：低层语义组件，注册名 router_sync，tier A，角色 Generic。
class RouterSyncComponent final
    : public ::termchart::core::ComponentIdentity<RouterSyncComponent>,
      public ::termchart::core::NodeHandleHolder<RouterSyncComponent> {
public:
    static constexpr const char* kName = "router_sync";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr RouterSyncComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<RouterSyncComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::web

#endif  // TERMCHART_BACKEND_ADAPTER_WEB_ROUTER_SYNC_HPP
