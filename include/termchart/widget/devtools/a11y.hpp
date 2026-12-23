// @concept C-12
// a11y.hpp —— 无障碍检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_A11Y_HPP
#define TERMCHART_WIDGET_DEVTOOLS_A11Y_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(A11yComponent, "a11y", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_A11Y_HPP
