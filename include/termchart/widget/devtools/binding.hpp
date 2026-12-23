// @concept C-12
// binding.hpp —— 数据绑定检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_BINDING_HPP
#define TERMCHART_WIDGET_DEVTOOLS_BINDING_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(BindingComponent, "binding", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_BINDING_HPP
