// @concept C-01 C-11
// table_virtual.hpp —— 虚拟化表
#ifndef TERMCHART_WIDGET_DATA_TABLE_VIRTUAL_HPP
#define TERMCHART_WIDGET_DATA_TABLE_VIRTUAL_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(TableVirtualComponent, "table_virtual", Grid, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_TABLE_VIRTUAL_HPP
