// @concept C-08 C-09
// font_metrics.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：font_metrics 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_WEB_FONT_METRICS_HPP
#define TERMCHART_BACKEND_ADAPTER_WEB_FONT_METRICS_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::web {

// font_metrics：低层语义组件，注册名 font_metrics，tier A，角色 Generic。
class FontMetricsComponent final
    : public ::termchart::core::ComponentIdentity<FontMetricsComponent>,
      public ::termchart::core::NodeHandleHolder<FontMetricsComponent> {
public:
    static constexpr const char* kName = "font_metrics";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr FontMetricsComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<FontMetricsComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::web

#endif  // TERMCHART_BACKEND_ADAPTER_WEB_FONT_METRICS_HPP
