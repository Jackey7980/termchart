// @concept C-01 C-11
// tabs.hpp —— 标签页
#ifndef TERMCHART_WIDGET_NAV_TABS_HPP
#define TERMCHART_WIDGET_NAV_TABS_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(TabsComponent, "tabs", Tab, ChildrenText, 'A', DiscreteBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_TABS_HPP
