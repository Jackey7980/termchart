// @concept C-12
// state.hpp —— 状态检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_STATE_HPP
#define TERMCHART_WIDGET_DEVTOOLS_STATE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(StateComponent, "state", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_STATE_HPP
