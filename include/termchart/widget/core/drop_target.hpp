// @concept C-01 —— 本文件落地：放置目标标记（记录接受的负载名）
// drop_target.hpp —— 放置目标标记
//   调用：DropTarget::accept()/accepts()（设置接受的负载名）；是否接受某负载。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_DROP_TARGET_HPP
#define TERMCHART_WIDGET_CORE_DROP_TARGET_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 放置目标标记：接受的负载名。
class DropTarget {
public:
    // 设置接受的负载名。
    void accept(std::string_view payload) { accepted_ = payload; }
    // 是否接受某负载。
    bool accepts(std::string_view payload) const { return accepted_ == payload; }
private:
    std::string accepted_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_DROP_TARGET_HPP
