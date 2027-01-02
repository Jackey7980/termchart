// @concept C-12 —— 本文件落地：ARIA 属性表（按名字保存 ARIA 属性）
// aria.hpp —— ARIA 属性表
//   调用：Aria::set()/get()（设置一个属性）；读取属性；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_ARIA_HPP
#define TERMCHART_WIDGET_A11Y_ARIA_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::a11y {

// ARIA 属性表：名字到值。
class Aria {
public:
    // 设置一个属性。
    void set(std::string_view key, std::string value) { attrs_[std::string(key)] = std::move(value); }
    // 读取属性；不存在返回空串。
    std::string_view get(std::string_view key) const {
        auto it = attrs_.find(std::string(key));
        return it == attrs_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> attrs_;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_ARIA_HPP
