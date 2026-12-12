// transform_stack.hpp —— 变换栈（场景图 push/pop，header-only）
//
// 场景图遍历时每进一层乘一个局部矩阵、出层还原——用栈而不是递归传参，
// 好处是深度优先遍历里只有一条"当前矩阵"，任何时刻取它就是世界矩阵。
//
// 语义：`push()` 先把当前矩阵复制压栈（不改变当前），`push(m)` 再左乘 m；
// `pop()` 出栈恢复。深度上限固定，栈满时 push 变成 no-op（不抛异常）——
// 图表场景图的深度是个位数，触顶说明写错了调用方，no-op 至少不会崩。
#ifndef TERMCHART_MATH_SPATIAL3D_TRANSFORM_STACK_HPP
#define TERMCHART_MATH_SPATIAL3D_TRANSFORM_STACK_HPP

#include <array>
#include <cstddef>

#include "termchart/math/spatial3d/mat4.hpp"

namespace termchart::math::spatial3d {

class TransformStack {
public:
    static constexpr std::size_t kMaxDepth = 32;

    [[nodiscard]] const Mat4& current() const noexcept { return stack_[depth_]; }
    [[nodiscard]] std::size_t depth() const noexcept { return depth_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return kMaxDepth; }

    void reset(const Mat4& m = Mat4{}) noexcept {
        stack_[0] = m;
        depth_ = 0;
    }

    // 保存当前矩阵，并左乘 m。
    void push(const Mat4& m) noexcept {
        if (depth_ + 1 >= kMaxDepth) return;
        stack_[depth_ + 1] = stack_[depth_] * m;
        ++depth_;
    }

    // 保存当前矩阵但不改变它（只做作用域配对时用）。
    void push() noexcept { push(Mat4{}); }

    // 回退一层；已在根层时 no-op。
    void pop() noexcept {
        if (depth_ > 0) --depth_;
    }

    [[nodiscard]] Mat4 world() const noexcept { return stack_[depth_]; }

private:
    std::array<Mat4, kMaxDepth> stack_{};
    std::size_t depth_ = 0;
};

// RAII 作用域：构造 push、析构 pop。用于"忘记 pop"的地方（早退/异常路径）。
class TransformScope {
public:
    TransformScope(TransformStack& stack, const Mat4& m) noexcept : stack_(stack) { stack_.push(m); }
    ~TransformScope() { stack_.pop(); }
    TransformScope(const TransformScope&) = delete;
    TransformScope& operator=(const TransformScope&) = delete;
    TransformScope(TransformScope&&) = delete;
    TransformScope& operator=(TransformScope&&) = delete;

private:
    TransformStack& stack_;
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_TRANSFORM_STACK_HPP
