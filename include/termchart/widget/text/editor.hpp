// @concept C-10 C-11
// editor.hpp —— 编辑器
#ifndef TERMCHART_WIDGET_TEXT_EDITOR_HPP
#define TERMCHART_WIDGET_TEXT_EDITOR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(EditorComponent, "editor", TextBox, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_EDITOR_HPP
