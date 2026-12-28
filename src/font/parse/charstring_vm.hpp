// charstring_vm.hpp —— 向量字形 CharString 解释器共享的栈/深度防护（内部）
//
// CFF（Type2）与 Type1 使用不同的操作码与语义，解释器必须各自独立实现；
// 这里只共享"防崩溃预算"这类与字符集无关的常量，避免两边各写一份魔数。
#ifndef TERMCHART_FONT_PARSE_CHARSTRING_VM_HPP
#define TERMCHART_FONT_PARSE_CHARSTRING_VM_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::font::parse::detail {

/// 子程序递归深度上限（含初始入口调用层数）。
constexpr int kMaxSubrDepth = 10;
/// 操作数栈上限（Type2 规范为 48；Type1 同样足够）。
constexpr std::size_t kMaxOperandStack = 48;
/// 单字形解释指令步数上限（跨 subr 共享，不能随递归重置）。
constexpr std::size_t kMaxInstructions = 100000;

/// 有界操作数栈：push 超限返回 false，由调用方转 ParseError/Unsupported。
class OperandStack {
public:
    [[nodiscard]] bool push(double v) noexcept {
        if (values_.size() >= kMaxOperandStack) {
            return false;
        }
        values_.push_back(v);
        return true;
    }
    [[nodiscard]] bool empty() const noexcept { return values_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return values_.size(); }
    [[nodiscard]] const double& back() const noexcept { return values_.back(); }
    [[nodiscard]] const double& at(std::size_t i) const noexcept { return values_[i]; }
    void pop() noexcept { values_.pop_back(); }
    void clear() noexcept { values_.clear(); }
    void drop(std::size_t n) noexcept {
        for (std::size_t i = 0; i < n && !values_.empty(); ++i) {
            values_.pop_back();
        }
    }

private:
    std::vector<double> values_{};
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_CHARSTRING_VM_HPP
