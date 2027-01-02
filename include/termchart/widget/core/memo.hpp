// @concept C-01 —— 本文件落地：记忆缓存（按版本缓存计算结果）
// memo.hpp —— 记忆缓存
//   调用：Memo::submit()/value()（提交一次结果；返回是否实际更新）；读取缓存值。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_MEMO_HPP
#define TERMCHART_WIDGET_CORE_MEMO_HPP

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

// 记忆缓存：按版本决定是否重算。
class Memo {
public:
    // 提交一次结果；返回是否实际更新。
    bool submit(std::uint64_t version, std::string value) {
        if (version == version_ && valid_) return false;
        version_ = version;
        value_ = std::move(value);
        valid_ = true;
        return true;
    }
    // 读取缓存值。
    std::string_view value() const noexcept { return valid_ ? std::string_view(value_) : std::string_view{}; }
private:
    std::uint64_t version_ = 0;
    std::string value_;
    bool valid_ = false;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_MEMO_HPP
