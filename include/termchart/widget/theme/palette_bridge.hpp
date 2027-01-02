// @concept C-06 —— 本文件落地：调色板桥（把调色板索引映射为名称）
// palette_bridge.hpp —— 调色板桥
//   调用：PaletteBridge::set()/name()（登记一个索引名）；查询名称；未登记返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_PALETTE_BRIDGE_HPP
#define TERMCHART_WIDGET_THEME_PALETTE_BRIDGE_HPP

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

// 调色板桥：索引到名称。
class PaletteBridge {
public:
    // 登记一个索引名。
    void set(std::uint8_t index, std::string name) { names_[index] = std::move(name); }
    // 查询名称；未登记返回空串。
    std::string_view name(std::uint8_t index) const {
        auto it = names_.find(index);
        return it == names_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::uint8_t, std::string> names_;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_PALETTE_BRIDGE_HPP
