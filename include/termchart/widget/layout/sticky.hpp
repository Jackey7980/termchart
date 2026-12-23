// @concept C-09
// sticky.hpp —— 粘性容器
#ifndef TERMCHART_WIDGET_LAYOUT_STICKY_HPP
#define TERMCHART_WIDGET_LAYOUT_STICKY_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::layout {
TERMCHART_WIDGET_COMPONENT(StickyComponent, "sticky", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::layout
#endif  // TERMCHART_WIDGET_LAYOUT_STICKY_HPP
