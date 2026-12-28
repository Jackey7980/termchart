// @concept C-08
// frame_capture.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：frame_capture 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_HEADLESS_FRAME_CAPTURE_HPP
#define TERMCHART_BACKEND_ADAPTER_HEADLESS_FRAME_CAPTURE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::headless {

// frame_capture：低层语义组件，注册名 frame_capture，tier A，角色 Generic。
class FrameCaptureComponent final
    : public ::termchart::core::ComponentIdentity<FrameCaptureComponent>,
      public ::termchart::core::NodeHandleHolder<FrameCaptureComponent> {
public:
    static constexpr const char* kName = "frame_capture";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr FrameCaptureComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<FrameCaptureComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::headless

#endif  // TERMCHART_BACKEND_ADAPTER_HEADLESS_FRAME_CAPTURE_HPP
