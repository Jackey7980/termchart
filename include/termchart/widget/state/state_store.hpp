// @concept C-02 —— 本文件落地：状态存储（按名字保存状态值）
// state_store.hpp —— 状态存储
//   调用：StateStore::set()/get()/size()（设置状态值）；读取状态值；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_STATE_STATE_STORE_HPP
#define TERMCHART_WIDGET_STATE_STATE_STORE_HPP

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

// 状态存储：名字到状态值。
class StateStore {
public:
    // 设置状态值。
    void set(std::string_view name, std::string value) { values_[std::string(name)] = std::move(value); }
    // 读取状态值；不存在返回空串。
    std::string_view get(std::string_view name) const {
        auto it = values_.find(std::string(name));
        return it == values_.end() ? std::string_view{} : std::string_view(it->second);
    }
    // 状态数。
    std::size_t size() const noexcept { return values_.size(); }
private:
    std::unordered_map<std::string, std::string> values_;
};

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_STATE_STORE_HPP
