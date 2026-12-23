// @concept C-01 C-02 C-12
// otp_input.hpp —— 一次性密码输入
#ifndef TERMCHART_WIDGET_FORM_OTP_INPUT_HPP
#define TERMCHART_WIDGET_FORM_OTP_INPUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(OtpInputComponent, "otp_input", TextBox, Value, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_OTP_INPUT_HPP
