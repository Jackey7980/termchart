// @concept C-01 —— 本文件落地：懒加载标记（记录是否已加载）
// lazy.hpp —— 懒加载标记
//   调用：Lazy::load()/loaded()（标记已加载）；是否已加载。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_LAZY_HPP
#define TERMCHART_WIDGET_CORE_LAZY_HPP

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

// 懒加载标记：是否已加载。
class Lazy {
public:
    // 标记已加载。
    void load() noexcept { loaded_ = true; }
    // 是否已加载。
    bool loaded() const noexcept { return loaded_; }
private:
    bool loaded_ = false;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_LAZY_HPP
