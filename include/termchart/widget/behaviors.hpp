// @concept C-02 C-09 C-11
// behaviors.hpp —— 八类真实行为的聚合伞（P0 拆分后只做转发；真身各在各文件）。
//
// 每类都是真算法：measure 从内容算尺寸，build 产出带 Fill/Line/Text 与真实
// box/text/state 的 Node IR，不是 shell_.build 转发。绘制只产 IR，不动设备。
#ifndef TERMCHART_WIDGET_BEHAVIORS_HPP
#define TERMCHART_WIDGET_BEHAVIORS_HPP

#include "termchart/widget/behavior/common.hpp"
#include "termchart/widget/behavior/continuous.hpp"
#include "termchart/widget/behavior/discrete.hpp"
#include "termchart/widget/behavior/table.hpp"
#include "termchart/widget/behavior/tree.hpp"
#include "termchart/widget/behavior/text_edit.hpp"
#include "termchart/widget/behavior/chart.hpp"
#include "termchart/widget/behavior/push.hpp"
#include "termchart/widget/behavior/container.hpp"

#endif  // TERMCHART_WIDGET_BEHAVIORS_HPP
