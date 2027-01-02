// @concept C-06 —— 本文件落地：图标集（按名字登记图标字符串）
// icon_set.hpp —— 图标集
//   调用：IconSet::set()/get()（登记一个图标）；查询图标；未登记返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_ICON_SET_HPP
#define TERMCHART_WIDGET_THEME_ICON_SET_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::theme {

// 图标集：名字到图标字符。
class IconSet {
public:
    // 登记一个图标。
    void set(std::string_view name, std::string glyph) { icons_[std::string(name)] = std::move(glyph); }
    // 查询图标；未登记返回空串。
    std::string_view get(std::string_view name) const {
        auto it = icons_.find(std::string(name));
        return it == icons_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> icons_;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_ICON_SET_HPP
