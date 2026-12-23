// @concept C-01 C-11
// table_editable.hpp —— 可编辑表
#ifndef TERMCHART_WIDGET_DATA_TABLE_EDITABLE_HPP
#define TERMCHART_WIDGET_DATA_TABLE_EDITABLE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(TableEditableComponent, "table_editable", Grid, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_TABLE_EDITABLE_HPP
