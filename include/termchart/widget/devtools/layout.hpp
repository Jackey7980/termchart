// @concept C-12
// layout.hpp —— 布局检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_LAYOUT_HPP
#define TERMCHART_WIDGET_DEVTOOLS_LAYOUT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(LayoutComponent, "layout", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_LAYOUT_HPP
