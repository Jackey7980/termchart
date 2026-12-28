// @concept C-08 C-09
// mouse_report.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：mouse_report 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_ANSI_MOUSE_REPORT_HPP
#define TERMCHART_BACKEND_ADAPTER_ANSI_MOUSE_REPORT_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::ansi {

// mouse_report：低层语义组件，注册名 mouse_report，tier A，角色 Generic。
class MouseReportComponent final
    : public ::termchart::core::ComponentIdentity<MouseReportComponent>,
      public ::termchart::core::NodeHandleHolder<MouseReportComponent> {
public:
    static constexpr const char* kName = "mouse_report";
    static constexpr const char* kConcept = "C-08 C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr MouseReportComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<MouseReportComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::ansi

#endif  // TERMCHART_BACKEND_ADAPTER_ANSI_MOUSE_REPORT_HPP
