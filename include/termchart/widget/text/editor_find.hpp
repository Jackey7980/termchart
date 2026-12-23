// @concept C-10 C-11
// editor_find.hpp —— 查找
#ifndef TERMCHART_WIDGET_TEXT_EDITOR_FIND_HPP
#define TERMCHART_WIDGET_TEXT_EDITOR_FIND_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(EditorFindComponent, "editor_find", SearchBox, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_EDITOR_FIND_HPP
