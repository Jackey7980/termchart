// @concept C-12
// widget.hpp —— 组件检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_WIDGET_HPP
#define TERMCHART_WIDGET_DEVTOOLS_WIDGET_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(WidgetComponent, "widget", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_WIDGET_HPP
