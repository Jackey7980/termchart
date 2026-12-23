// @concept C-03 C-12
// context_menu.hpp —— 上下文菜单
#ifndef TERMCHART_WIDGET_OVERLAY_CONTEXT_MENU_HPP
#define TERMCHART_WIDGET_OVERLAY_CONTEXT_MENU_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::overlay {
TERMCHART_WIDGET_COMPONENT(ContextMenuComponent, "context_menu", Group, ChildrenText, 'A', TreeBehavior)
}  // namespace termchart::kit::widget::overlay
#endif  // TERMCHART_WIDGET_OVERLAY_CONTEXT_MENU_HPP
