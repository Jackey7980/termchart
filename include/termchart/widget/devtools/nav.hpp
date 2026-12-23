// @concept C-12
// nav.hpp —— 导航检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_NAV_HPP
#define TERMCHART_WIDGET_DEVTOOLS_NAV_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(NavComponent, "nav", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_NAV_HPP
