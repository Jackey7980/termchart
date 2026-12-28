// @concept C-03
// which_key.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：which_key 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_APP_COMMAND_WHICH_KEY_HPP
#define TERMCHART_APP_COMMAND_WHICH_KEY_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::app::command {

// which_key：低层语义组件，注册名 which_key，tier A，角色 Group。
class WhichKeyComponent final
    : public ::termchart::core::ComponentIdentity<WhichKeyComponent>,
      public ::termchart::core::NodeHandleHolder<WhichKeyComponent> {
public:
    static constexpr const char* kName = "which_key";
    static constexpr const char* kConcept = "C-03";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Group";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr WhichKeyComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<WhichKeyComponent>(h) {}
};

}  // namespace termchart::kit::app::command

#endif  // TERMCHART_APP_COMMAND_WHICH_KEY_HPP
