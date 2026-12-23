// @concept C-01 C-11
// sidebar.hpp —— 侧边栏
#ifndef TERMCHART_WIDGET_NAV_SIDEBAR_HPP
#define TERMCHART_WIDGET_NAV_SIDEBAR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(SidebarComponent, "sidebar", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_SIDEBAR_HPP
