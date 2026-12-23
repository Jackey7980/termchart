// @concept C-01 C-11
// menu.hpp —— 菜单
#ifndef TERMCHART_WIDGET_NAV_MENU_HPP
#define TERMCHART_WIDGET_NAV_MENU_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(MenuComponent, "menu", MenuItem, ChildrenText, 'A', TreeBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_MENU_HPP
