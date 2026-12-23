// @concept C-01 C-02 C-12
// text_input.hpp —— 文本输入
#ifndef TERMCHART_WIDGET_FORM_TEXT_INPUT_HPP
#define TERMCHART_WIDGET_FORM_TEXT_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(TextInputComponent, "text_input", TextBox, Value, 'B', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_TEXT_INPUT_HPP
