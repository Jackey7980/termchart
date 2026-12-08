#pragma once
// data/indexing/slice_spec.hpp —— 切片描述与归一化。
//
// 规范来源：data_layer_conventions v5.0
//   §23.2  切片返回视图，不拷贝；负索引按长度归一
//   §23.3  step 不可为 0；负 step 合法（翻转）
//   §24.3  非法切片用 Result 报错，不抛异常
//   §28    constexpr 范围：归一化是纯算术，可进 constexpr
//
// 与 L04 结构文档一致：支持省略号与 newaxis 标记，但两者只作为**描述**存在，
// 由 indexing.hpp 在编译期决定秩，不做运行期变秩。

#include <cstddef>
#include <limits>
#include <string_view>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::data {

/// 一维切片描述。三种角色互斥：普通切片 / 整数索引 / newaxis / 省略号。
struct SliceSpec {
    enum class Kind : unsigned char { Slice = 0, Index, NewAxis, Ellipsis };

    Kind kind = Kind::Slice;
    std::ptrdiff_t start = 0;
    /// 半开区间右端；kToEnd 表示"到该维末尾"（写 ":" 时的默认）。
    std::ptrdiff_t stop = kToEnd;
    std::ptrdiff_t step = 1;

    static constexpr std::ptrdiff_t kToEnd = std::numeric_limits<std::ptrdiff_t>::max();

    [[nodiscard]] constexpr bool is_slice() const noexcept { return kind == Kind::Slice; }
    [[nodiscard]] constexpr bool is_index() const noexcept { return kind == Kind::Index; }
    [[nodiscard]] constexpr bool is_newaxis() const noexcept { return kind == Kind::NewAxis; }
    [[nodiscard]] constexpr bool is_ellipsis() const noexcept { return kind == Kind::Ellipsis; }
};

/// 归一化后的切片：start/count/step 三者即可确定视图。
struct NormalizedSlice {
    std::ptrdiff_t start = 0;
    std::size_t count = 0;
    std::ptrdiff_t step = 1;
};

// ---------------------------------------------------------------------------
// 构造语法糖（与 NumPy 的 a[1:5:2] / a[3] / a[..., None] 对应）
// ---------------------------------------------------------------------------
[[nodiscard]] constexpr SliceSpec all() noexcept { return SliceSpec{}; }

[[nodiscard]] constexpr SliceSpec range(std::ptrdiff_t start, std::ptrdiff_t stop,
                                        std::ptrdiff_t step = 1) noexcept {
    return SliceSpec{SliceSpec::Kind::Slice, start, stop, step};
}

[[nodiscard]] constexpr SliceSpec from(std::ptrdiff_t start) noexcept {
    return SliceSpec{SliceSpec::Kind::Slice, start, SliceSpec::kToEnd, 1};
}

[[nodiscard]] constexpr SliceSpec upto(std::ptrdiff_t stop) noexcept {
    return SliceSpec{SliceSpec::Kind::Slice, 0, stop, 1};
}

[[nodiscard]] constexpr SliceSpec every(std::ptrdiff_t step) noexcept {
    return SliceSpec{SliceSpec::Kind::Slice, 0, SliceSpec::kToEnd, step};
}

[[nodiscard]] constexpr SliceSpec index(std::ptrdiff_t i) noexcept {
    return SliceSpec{SliceSpec::Kind::Index, i, 0, 1};
}

[[nodiscard]] constexpr SliceSpec newaxis() noexcept { return SliceSpec{SliceSpec::Kind::NewAxis, 0, 0, 1}; }

[[nodiscard]] constexpr SliceSpec ellipsis() noexcept { return SliceSpec{SliceSpec::Kind::Ellipsis, 0, 0, 1}; }

[[nodiscard]] constexpr SliceSpec flip_all() noexcept {
    return SliceSpec{SliceSpec::Kind::Slice, 0, SliceSpec::kToEnd, -1};
}

// ---------------------------------------------------------------------------
// 归一化：负索引按 dim 归一；越界钳到边界（与 Python 一致）；step==0 报错
// ---------------------------------------------------------------------------
[[nodiscard]] constexpr Result<NormalizedSlice> normalize(const SliceSpec& spec, std::size_t dim) noexcept {
    if (spec.step == 0) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    const std::ptrdiff_t n = static_cast<std::ptrdiff_t>(dim);
    const bool forward = spec.step > 0;

    std::ptrdiff_t first = spec.start;
    std::ptrdiff_t last = (spec.stop == SliceSpec::kToEnd) ? (forward ? n : -1) : spec.stop;

    if (first < 0) {
        first += n;
    }
    if (last < 0 && spec.stop != SliceSpec::kToEnd) {
        last += n;
    }
    if (first < 0) {
        first = forward ? 0 : -1;
    }
    if (first > n) {
        first = forward ? n : n - 1;
    }
    if (last > n) {
        last = n;
    }
    if (last < (forward ? 0 : -1)) {
        last = forward ? 0 : -1;
    }

    const std::ptrdiff_t span = last - first;
    std::size_t count = 0;
    if (forward) {
        count = span > 0 ? static_cast<std::size_t>((span + spec.step - 1) / spec.step) : 0;
    } else {
        const std::ptrdiff_t back = first - last;
        count = back > 0 ? static_cast<std::size_t>((back + (-spec.step) - 1) / (-spec.step)) : 0;
    }
    return NormalizedSlice{first, count, spec.step};
}

// ---------------------------------------------------------------------------
// 文本解析（供 DSL / 绘图表达式使用）："1:5:2" / ":" / "3" / "-1" / "..." / "None"
// ---------------------------------------------------------------------------
[[nodiscard]] TERMCHART_API Result<SliceSpec> parse_slice(std::string_view text) noexcept;

}  // namespace termchart::data
