// @concept C-01 C-02 C-12
// command_input.hpp —— 命令输入
#ifndef TERMCHART_WIDGET_FORM_COMMAND_INPUT_HPP
#define TERMCHART_WIDGET_FORM_COMMAND_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(CommandInputComponent, "command_input", TextBox, Text, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_COMMAND_INPUT_HPP
