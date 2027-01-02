// @concept C-12 —— 本文件落地：回放记录（记录用于回放的输入序列）
// replay.hpp.hpp —— 回放记录
// 本文件：记录用于回放的输入序列。
#ifndef TERMCHART_APP_DIAG_REPLAY_HPP
#define TERMCHART_APP_DIAG_REPLAY_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 回放记录：输入序列。
class Replay {
public:
    // 追加一条输入。
    void push(std::string_view input) { inputs_.emplace_back(input); }
    // 取出第 i 条；越界返回空串。
    std::string_view at(std::size_t i) const { return i < inputs_.size() ? std::string_view(inputs_[i]) : std::string_view{}; }
    // 清空记录。
    void clear() noexcept { inputs_.clear(); }
    // 记录数。
    std::size_t size() const noexcept { return inputs_.size(); }
private:
    std::vector<std::string> inputs_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_REPLAY_HPP
