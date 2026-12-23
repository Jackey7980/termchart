// @concept C-01 C-02 C-12
// range_slider.hpp —— 范围滑块
#ifndef TERMCHART_WIDGET_FORM_RANGE_SLIDER_HPP
#define TERMCHART_WIDGET_FORM_RANGE_SLIDER_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::form {
TERMCHART_WIDGET_COMPONENT(RangeSliderComponent, "range_slider", Generic, Value, 'A', ContinuousBehavior)
}  // namespace termchart::kit::widget::form
#endif  // TERMCHART_WIDGET_FORM_RANGE_SLIDER_HPP
