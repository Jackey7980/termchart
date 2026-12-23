// @concept C-01 C-02 C-12
// password_input.hpp —— 密码输入
#ifndef TERMCHART_WIDGET_FORM_PASSWORD_INPUT_HPP
#define TERMCHART_WIDGET_FORM_PASSWORD_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(PasswordInputComponent, "password_input", TextBox, Text, 'B', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_PASSWORD_INPUT_HPP
