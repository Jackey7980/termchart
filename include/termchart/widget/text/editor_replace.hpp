// @concept C-10 C-11
// editor_replace.hpp —— 替换
#ifndef TERMCHART_WIDGET_TEXT_EDITOR_REPLACE_HPP
#define TERMCHART_WIDGET_TEXT_EDITOR_REPLACE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(EditorReplaceComponent, "editor_replace", TextBox, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_EDITOR_REPLACE_HPP
