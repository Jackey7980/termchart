// @concept C-01 C-02 C-12
// repeatable_group.hpp —— 可重复分组
#ifndef TERMCHART_WIDGET_FORM_REPEATABLE_GROUP_HPP
#define TERMCHART_WIDGET_FORM_REPEATABLE_GROUP_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(RepeatableGroupComponent, "repeatable_group", Group, ChildrenText, 'A', TableBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_REPEATABLE_GROUP_HPP
