// @concept C-01 C-11
// status_bar.hpp —— 状态栏
#ifndef TERMCHART_WIDGET_NAV_STATUS_BAR_HPP
#define TERMCHART_WIDGET_NAV_STATUS_BAR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(StatusBarComponent, "status_bar", Generic, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_STATUS_BAR_HPP
