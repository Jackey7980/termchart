// @concept C-12 —— 本文件落地：栈帧记录（保存符号化前的栈帧地址）
// stack_trace.hpp —— 栈帧记录
//   调用：StackTrace::push()/size()/at()（追加一帧）；帧数。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_STACK_TRACE_HPP
#define TERMCHART_APP_DIAG_STACK_TRACE_HPP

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

// 栈帧记录：保存帧名。
class StackTrace {
public:
    // 追加一帧。
    void push(std::string_view frame) { frames_.emplace_back(frame); }
    // 帧数。
    std::size_t size() const noexcept { return frames_.size(); }
    // 读取第 i 帧；越界返回空串。
    std::string_view at(std::size_t i) const { return i < frames_.size() ? std::string_view(frames_[i]) : std::string_view{}; }
private:
    std::vector<std::string> frames_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_STACK_TRACE_HPP
