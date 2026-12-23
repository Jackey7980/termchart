// @concept C-03 C-12
// anchor.hpp —— 锚点
#ifndef TERMCHART_WIDGET_OVERLAY_ANCHOR_HPP
#define TERMCHART_WIDGET_OVERLAY_ANCHOR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::overlay {
TERMCHART_WIDGET_COMPONENT(AnchorComponent, "anchor", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::overlay
#endif  // TERMCHART_WIDGET_OVERLAY_ANCHOR_HPP
