// @concept C-01 C-11
// table_group.hpp —— 分组表
#ifndef TERMCHART_WIDGET_DATA_TABLE_GROUP_HPP
#define TERMCHART_WIDGET_DATA_TABLE_GROUP_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(TableGroupComponent, "table_group", Grid, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_TABLE_GROUP_HPP
