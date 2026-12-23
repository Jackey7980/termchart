// @concept C-09
// aspect_ratio.hpp —— 宽高比容器
#ifndef TERMCHART_WIDGET_LAYOUT_ASPECT_RATIO_HPP
#define TERMCHART_WIDGET_LAYOUT_ASPECT_RATIO_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::layout {
TERMCHART_WIDGET_COMPONENT(AspectRatioComponent, "aspect_ratio", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::layout
#endif  // TERMCHART_WIDGET_LAYOUT_ASPECT_RATIO_HPP
