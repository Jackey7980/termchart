// @concept C-09
// resize_observer_layout.hpp —— 尺寸观察布局
#ifndef TERMCHART_WIDGET_LAYOUT_RESIZE_OBSERVER_LAYOUT_HPP
#define TERMCHART_WIDGET_LAYOUT_RESIZE_OBSERVER_LAYOUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::layout {
TERMCHART_WIDGET_COMPONENT(ResizeObserverLayoutComponent, "resize_observer_layout", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::layout
#endif  // TERMCHART_WIDGET_LAYOUT_RESIZE_OBSERVER_LAYOUT_HPP
