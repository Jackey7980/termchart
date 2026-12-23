// @concept C-01 C-11
// table_frozen.hpp —— 冻结列表
#ifndef TERMCHART_WIDGET_DATA_TABLE_FROZEN_HPP
#define TERMCHART_WIDGET_DATA_TABLE_FROZEN_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(TableFrozenComponent, "table_frozen", Grid, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_TABLE_FROZEN_HPP
