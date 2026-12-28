// @concept C-08
// json_state.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：json_state 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_WEB_JSON_STATE_HPP
#define TERMCHART_BACKEND_WEB_JSON_STATE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::web {

// json_state：低层语义组件，注册名 json_state，tier A，角色 Generic。
class JsonStateComponent final
    : public ::termchart::core::ComponentIdentity<JsonStateComponent>,
      public ::termchart::core::NodeHandleHolder<JsonStateComponent> {
public:
    static constexpr const char* kName = "json_state";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr JsonStateComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<JsonStateComponent>(h) {}
};

}  // namespace termchart::kit::backend::web

#endif  // TERMCHART_BACKEND_WEB_JSON_STATE_HPP
