// @concept C-10 C-11
// editor_multi_cursor.hpp —— 多光标
#ifndef TERMCHART_WIDGET_TEXT_EDITOR_MULTI_CURSOR_HPP
#define TERMCHART_WIDGET_TEXT_EDITOR_MULTI_CURSOR_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(EditorMultiCursorComponent, "editor_multi_cursor", Generic, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_EDITOR_MULTI_CURSOR_HPP
