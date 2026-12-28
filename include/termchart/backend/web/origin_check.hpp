// @concept C-08
// origin_check.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：origin_check 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_WEB_ORIGIN_CHECK_HPP
#define TERMCHART_BACKEND_WEB_ORIGIN_CHECK_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::web {

// origin_check：低层语义组件，注册名 origin_check，tier A，角色 Generic。
class OriginCheckComponent final
    : public ::termchart::core::ComponentIdentity<OriginCheckComponent>,
      public ::termchart::core::NodeHandleHolder<OriginCheckComponent> {
public:
    static constexpr const char* kName = "origin_check";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr OriginCheckComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<OriginCheckComponent>(h) {}
};

}  // namespace termchart::kit::backend::web

#endif  // TERMCHART_BACKEND_WEB_ORIGIN_CHECK_HPP
