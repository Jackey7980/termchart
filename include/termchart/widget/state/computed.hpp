// @concept C-02 —— 本文件落地：计算状态（按版本号缓存计算结果）
// computed.hpp —— 计算状态
//   调用：Computed::recompute()/value()（重新计算；版本未变返回 false）；缓存值。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_STATE_COMPUTED_HPP
#define TERMCHART_WIDGET_STATE_COMPUTED_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::state {

// 计算状态：按版本缓存。
class Computed {
public:
    // 重新计算；版本未变返回 false。
    bool recompute(std::uint64_t version, std::string value) {
        if (version == version_) return false;
        version_ = version;
        value_ = std::move(value);
        return true;
    }
    // 缓存值。
    std::string_view value() const noexcept { return value_; }
private:
    std::uint64_t version_ = 0;
    std::string value_;
};

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_COMPUTED_HPP
