// @concept C-06 —— 本文件落地：主题快照（保存主题键值表副本）
// theme_snapshot.hpp —— 主题快照
//   调用：ThemeSnapshot::ThemeSnapshot()/get()/size()（用当前表构造快照）；读取令牌；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_THEME_SNAPSHOT_HPP
#define TERMCHART_WIDGET_THEME_THEME_SNAPSHOT_HPP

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

// 主题快照：不可变键值表副本。
class ThemeSnapshot {
public:
    // 用当前表构造快照。
    explicit ThemeSnapshot(std::unordered_map<std::string, std::string> values) : values_(std::move(values)) {}
    // 读取令牌；不存在返回空串。
    std::string_view get(std::string_view key) const {
        auto it = values_.find(std::string(key));
        return it == values_.end() ? std::string_view{} : std::string_view(it->second);
    }
    // 令牌数。
    std::size_t size() const noexcept { return values_.size(); }
private:
    std::unordered_map<std::string, std::string> values_;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_THEME_SNAPSHOT_HPP
