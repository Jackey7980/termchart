// @concept C-01 C-11
// find_bar.hpp —— 查找栏
#ifndef TERMCHART_WIDGET_NAV_FIND_BAR_HPP
#define TERMCHART_WIDGET_NAV_FIND_BAR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(FindBarComponent, "find_bar", Generic, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_FIND_BAR_HPP
