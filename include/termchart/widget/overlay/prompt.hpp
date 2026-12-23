// @concept C-03 C-12
// prompt.hpp —— 输入框弹窗
#ifndef TERMCHART_WIDGET_OVERLAY_PROMPT_HPP
#define TERMCHART_WIDGET_OVERLAY_PROMPT_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::overlay {
TERMCHART_WIDGET_COMPONENT(PromptComponent, "prompt", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::overlay
#endif  // TERMCHART_WIDGET_OVERLAY_PROMPT_HPP
