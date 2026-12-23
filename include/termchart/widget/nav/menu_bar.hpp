// @concept C-01 C-11
// menu_bar.hpp —— 菜单栏
#ifndef TERMCHART_WIDGET_NAV_MENU_BAR_HPP
#define TERMCHART_WIDGET_NAV_MENU_BAR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(MenuBarComponent, "menu_bar", MenuItem, ChildrenText, 'A', TreeBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_MENU_BAR_HPP
