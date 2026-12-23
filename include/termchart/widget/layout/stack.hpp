// @concept C-09
// stack.hpp —— 堆叠容器
#ifndef TERMCHART_WIDGET_LAYOUT_STACK_HPP
#define TERMCHART_WIDGET_LAYOUT_STACK_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::layout {
TERMCHART_WIDGET_COMPONENT(StackComponent, "stack", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::layout
#endif  // TERMCHART_WIDGET_LAYOUT_STACK_HPP
