// @concept C-10 C-11
// editor_completion.hpp —— 补全
#ifndef TERMCHART_WIDGET_TEXT_EDITOR_COMPLETION_HPP
#define TERMCHART_WIDGET_TEXT_EDITOR_COMPLETION_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::text {
TERMCHART_WIDGET_COMPONENT(EditorCompletionComponent, "editor_completion", List, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::text
#endif  // TERMCHART_WIDGET_TEXT_EDITOR_COMPLETION_HPP
