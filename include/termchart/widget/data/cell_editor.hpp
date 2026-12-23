// @concept C-01 C-11
// cell_editor.hpp —— 单元格编辑器
#ifndef TERMCHART_WIDGET_DATA_CELL_EDITOR_HPP
#define TERMCHART_WIDGET_DATA_CELL_EDITOR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::data {
TERMCHART_WIDGET_COMPONENT(CellEditorComponent, "cell_editor", Generic, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::data
#endif  // TERMCHART_WIDGET_DATA_CELL_EDITOR_HPP
