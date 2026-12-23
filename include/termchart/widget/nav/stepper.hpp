// @concept C-01 C-11
// stepper.hpp —— 步进器
#ifndef TERMCHART_WIDGET_NAV_STEPPER_HPP
#define TERMCHART_WIDGET_NAV_STEPPER_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::nav {
TERMCHART_WIDGET_COMPONENT(StepperComponent, "stepper", Generic, ChildrenText, 'A', DiscreteBehavior)
}  // namespace termchart::kit::widget::nav
#endif  // TERMCHART_WIDGET_NAV_STEPPER_HPP
