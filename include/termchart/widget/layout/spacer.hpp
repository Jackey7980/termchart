// @concept C-09
// spacer.hpp —— 间距
#ifndef TERMCHART_WIDGET_LAYOUT_SPACER_HPP
#define TERMCHART_WIDGET_LAYOUT_SPACER_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::layout {
TERMCHART_WIDGET_COMPONENT(SpacerComponent, "spacer", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::layout
#endif  // TERMCHART_WIDGET_LAYOUT_SPACER_HPP
