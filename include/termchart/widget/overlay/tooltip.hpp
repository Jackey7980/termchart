// @concept C-03 C-12
// tooltip.hpp —— 工具提示
#ifndef TERMCHART_WIDGET_OVERLAY_TOOLTIP_HPP
#define TERMCHART_WIDGET_OVERLAY_TOOLTIP_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::overlay {
TERMCHART_WIDGET_COMPONENT(TooltipComponent, "tooltip", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::overlay
#endif  // TERMCHART_WIDGET_OVERLAY_TOOLTIP_HPP
