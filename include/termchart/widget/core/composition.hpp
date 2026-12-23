// @concept C-01
// composition.hpp —— 组合根容器
#ifndef TERMCHART_WIDGET_CORE_COMPOSITION_HPP
#define TERMCHART_WIDGET_CORE_COMPOSITION_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::core {
TERMCHART_WIDGET_COMPONENT(CompositionComponent, "composition", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::core
#endif  // TERMCHART_WIDGET_CORE_COMPOSITION_HPP
