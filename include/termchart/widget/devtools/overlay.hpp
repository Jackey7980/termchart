// @concept C-12
// overlay.hpp —— 浮层检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_OVERLAY_HPP
#define TERMCHART_WIDGET_DEVTOOLS_OVERLAY_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(OverlayComponent, "overlay", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_OVERLAY_HPP
