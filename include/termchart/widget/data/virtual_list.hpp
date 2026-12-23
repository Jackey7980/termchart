// @concept C-01 C-11
// virtual_list.hpp —— 虚拟化列表
#ifndef TERMCHART_WIDGET_DATA_VIRTUAL_LIST_HPP
#define TERMCHART_WIDGET_DATA_VIRTUAL_LIST_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(VirtualListComponent, "virtual_list", List, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_VIRTUAL_LIST_HPP
