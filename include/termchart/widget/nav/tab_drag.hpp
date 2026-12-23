// @concept C-01 C-11
// tab_drag.hpp —— 标签拖拽
#ifndef TERMCHART_WIDGET_NAV_TAB_DRAG_HPP
#define TERMCHART_WIDGET_NAV_TAB_DRAG_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(TabDragComponent, "tab_drag", Tab, ChildrenText, 'A', DiscreteBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_TAB_DRAG_HPP
