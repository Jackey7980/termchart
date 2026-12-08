#pragma once
// data/core/mask.hpp —— 有效位图 Bitset。
//
// 规范来源：data_layer_conventions v5.0 §31（缺失值不入 Data 层：
// 「逐格缺失归系列层 Segment{data, Bitset}」）。因此本类型不是「掩码数组」，
// 只是给 Series 逐格标记有效性的一维位图，**不随 DataArray 走、不参与运算**。
//
// 零成本特例（§31.7）：默认构造 / 长度为 0 的 Bitset 表示「全有效」，
// 此时不分配任何 word；只有第一次 set(i, false) 才物化整张位图。

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/export.hpp"

namespace termchart::data {

class TERMCHART_API Bitset {
public:
    Bitset() noexcept = default;

    /// 构造 n 位；init_valid 决定初值（false = 全部无效）。
    explicit Bitset(std::size_t n, bool init_valid = true);

    [[nodiscard]] static Bitset all_valid(std::size_t n);
    [[nodiscard]] static Bitset all_invalid(std::size_t n);

    [[nodiscard]] std::size_t size() const noexcept { return n_; }

    /// 是否处于「全有效且无位图」的零成本态。
    [[nodiscard]] bool empty() const noexcept { return n_ == 0; }

    /// 第 i 位的有效性；越界视为无效。
    [[nodiscard]] bool test(std::size_t i) const noexcept;

    /// 写第 i 位。首次写入 invalid 会物化整张位图（先全置 1 再清该位）。
    void set(std::size_t i, bool value) noexcept;

    void set_all(bool value) noexcept;

    [[nodiscard]] std::size_t valid_count() const noexcept;
    [[nodiscard]] std::size_t invalid_count() const noexcept;
    [[nodiscard]] bool all_valid() const noexcept;
    [[nodiscard]] bool any_invalid() const noexcept;
    [[nodiscard]] bool any_valid() const noexcept;

    [[nodiscard]] std::uint64_t* words() noexcept { return w_.data(); }
    [[nodiscard]] const std::uint64_t* words() const noexcept { return w_.data(); }
    [[nodiscard]] std::size_t word_count() const noexcept { return w_.size(); }

    [[nodiscard]] bool operator==(const Bitset& other) const noexcept;
    [[nodiscard]] bool operator!=(const Bitset& other) const noexcept { return !(*this == other); }

    /// 改变长度；扩容部分按 init_valid 填。
    void resize(std::size_t n, bool init_valid = true);

    /// 回到「全有效」零成本态。
    void clear() noexcept;

private:
    void materialize(bool init_valid) noexcept;

    std::size_t n_ = 0;
    std::vector<std::uint64_t> w_;
};

// §31.7 便捷谓词：与 Bitset 成员等价，供泛型代码按自由函数形态调用。
[[nodiscard]] TERMCHART_API std::size_t valid_count(const Bitset& bits) noexcept;
[[nodiscard]] TERMCHART_API bool all_valid(const Bitset& bits) noexcept;
[[nodiscard]] TERMCHART_API bool any_invalid(const Bitset& bits) noexcept;

}  // namespace termchart::data
