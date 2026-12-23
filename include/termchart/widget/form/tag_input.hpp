// @concept C-01 C-02 C-12
// tag_input.hpp —— 标签输入
#ifndef TERMCHART_WIDGET_FORM_TAG_INPUT_HPP
#define TERMCHART_WIDGET_FORM_TAG_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(TagInputComponent, "tag_input", TextBox, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_TAG_INPUT_HPP
