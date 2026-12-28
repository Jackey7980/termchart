// @concept C-09
// container_query.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：container_query 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_LAYOUT_CORE_CONTAINER_QUERY_HPP
#define TERMCHART_LAYOUT_CORE_CONTAINER_QUERY_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::layout::core {

// container_query：低层语义组件，注册名 container_query，tier A，角色 Generic。
class ContainerQueryComponent final
    : public ::termchart::core::ComponentIdentity<ContainerQueryComponent>,
      public ::termchart::core::NodeHandleHolder<ContainerQueryComponent> {
public:
    static constexpr const char* kName = "container_query";
    static constexpr const char* kConcept = "C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr ContainerQueryComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<ContainerQueryComponent>(h) {}
};

}  // namespace termchart::kit::layout::core

#endif  // TERMCHART_LAYOUT_CORE_CONTAINER_QUERY_HPP
