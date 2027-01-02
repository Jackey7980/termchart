// @concept C-12 —— 本文件落地：输入脚本（按序播放预录输入）
// input_script.hpp —— 输入脚本
//   调用：InputScript::add()/next()/done()（追加一条输入）；取下一条输入；已播完返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_INPUT_SCRIPT_HPP
#define TERMCHART_APP_TEST_INPUT_SCRIPT_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::test {

// 输入脚本：预录输入序列与播放游标。
class InputScript {
public:
    // 追加一条输入。
    void add(std::string_view input) { inputs_.emplace_back(input); }
    // 取下一条输入；已播完返回空串。
    std::string next() {
        if (cursor_ >= inputs_.size()) return {};
        return inputs_[cursor_++];
    }
    // 是否已播完。
    bool done() const noexcept { return cursor_ >= inputs_.size(); }
private:
    std::vector<std::string> inputs_;
    std::size_t cursor_ = 0;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_INPUT_SCRIPT_HPP
