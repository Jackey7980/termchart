// @concept C-01 C-02 C-12
// mentions.hpp —— 提及输入
#ifndef TERMCHART_WIDGET_FORM_MENTIONS_HPP
#define TERMCHART_WIDGET_FORM_MENTIONS_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(MentionsComponent, "mentions", TextBox, ChildrenText, 'A', TextEditBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_MENTIONS_HPP
