// @concept C-12
// story.hpp —— 故事检查入口
#ifndef TERMCHART_WIDGET_DEVTOOLS_STORY_HPP
#define TERMCHART_WIDGET_DEVTOOLS_STORY_HPP
#include "termchart/widget/component_base.hpp"
namespace termchart::kit::widget::devtools {
TERMCHART_WIDGET_COMPONENT(StoryComponent, "story", Group, ChildrenText, 'A', ContainerBehavior)
}  // namespace termchart::kit::widget::devtools
#endif  // TERMCHART_WIDGET_DEVTOOLS_STORY_HPP
