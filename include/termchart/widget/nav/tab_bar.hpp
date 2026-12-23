// @concept C-01 C-11
// tab_bar.hpp —— 标签栏
#ifndef TERMCHART_WIDGET_NAV_TAB_BAR_HPP
#define TERMCHART_WIDGET_NAV_TAB_BAR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(TabBarComponent, "tab_bar", Tab, ChildrenText, 'A', DiscreteBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_TAB_BAR_HPP
