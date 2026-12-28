// @concept C-08 C-09
// animation_frame.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：animation_frame 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_WEB_ANIMATION_FRAME_HPP
#define TERMCHART_BACKEND_ADAPTER_WEB_ANIMATION_FRAME_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::web {

// animation_frame：低层语义组件，注册名 animation_frame，tier A，角色 Generic。
class AnimationFrameComponent final
    : public ::termchart::core::ComponentIdentity<AnimationFrameComponent>,
      public ::termchart::core::NodeHandleHolder<AnimationFrameComponent> {
public:
    static constexpr const char* kName = "animation_frame";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr AnimationFrameComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<AnimationFrameComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::web

#endif  // TERMCHART_BACKEND_ADAPTER_WEB_ANIMATION_FRAME_HPP
