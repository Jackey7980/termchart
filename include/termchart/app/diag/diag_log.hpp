// @concept C-12 —— 本文件落地：日志环形缓冲（固定容量环形缓冲，写满覆盖最旧）
// log.hpp —— 日志环形缓冲
//   调用：Log::Log()/write()/size()/at()（用容量构造）；写一行日志。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_LOG_HPP
#define TERMCHART_APP_DIAG_LOG_HPP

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

// 环形日志缓冲：固定容量，写满覆盖最旧行。
class Log {
public:
    // 用容量构造。
    explicit Log(std::size_t capacity) : capacity_(capacity ? capacity : 1), lines_(capacity ? capacity : 1) {}
    // 写一行日志。
    void write(std::string line) { lines_[cursor_] = std::move(line); cursor_ = (cursor_ + 1) % capacity_; if (count_ < capacity_) ++count_; }
    // 当前行数。
    std::size_t size() const noexcept { return count_; }
    // 读取第 i 行（i=0 最旧）；越界返回空串。
    std::string_view at(std::size_t i) const {
        if (i >= count_) return {};
        std::size_t start = count_ < capacity_ ? 0 : cursor_;
        return lines_[(start + i) % capacity_];
    }
private:
    std::size_t capacity_;
    std::size_t cursor_ = 0;
    std::size_t count_ = 0;
    std::vector<std::string> lines_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_LOG_HPP
