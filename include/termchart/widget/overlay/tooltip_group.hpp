// @concept C-03 C-12
// tooltip_group.hpp —— 提示组
#ifndef TERMCHART_WIDGET_OVERLAY_TOOLTIP_GROUP_HPP
#define TERMCHART_WIDGET_OVERLAY_TOOLTIP_GROUP_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::overlay {
TERMCHART_WIDGET_COMPONENT(TooltipGroupComponent, "tooltip_group", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::overlay
#endif  // TERMCHART_WIDGET_OVERLAY_TOOLTIP_GROUP_HPP
