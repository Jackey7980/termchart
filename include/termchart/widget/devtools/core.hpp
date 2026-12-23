// @concept C-12
// core.hpp —— 核心检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_CORE_HPP
#define TERMCHART_WIDGET_DEVTOOLS_CORE_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(CoreComponent, "core", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_CORE_HPP
