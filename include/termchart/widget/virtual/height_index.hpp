// @concept C-09 —— 本文件落地：大列表高度索引：分块和、估算、修正与锚定（规格 1.12.1–1.12.4，header-only）
// height_index.hpp —— 大列表高度索引：分块和、估算、修正与锚定（规格 1.12.1–1.12.4，header-only）
//   调用：HeightIndex::reset()/count()/estimated()/measured()/height()/set_height()（行首相对列表顶部的定点偏移（超出末尾饱和到总高））；视口顶部 y → 所在行：先按块跳，再块内线性。
//   拒绝：越界值钳位到合法区间。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_VIRTUAL_HEIGHT_INDEX_HPP
#define TERMCHART_WIDGET_VIRTUAL_HEIGHT_INDEX_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::widget::virtual_list {

inline constexpr std::size_t kBlockRows = 1024;

class HeightIndex {
public:
    void reset(std::size_t count, std::int32_t estimated_fixed) noexcept {
        count_ = count;
        estimated_ = estimated_fixed > 0 ? estimated_fixed : 64;
        heights_.assign(count_, estimated_);
        measured_.assign(count_, false);
        blocks_.assign((count_ + kBlockRows - 1) / kBlockRows, 0);
        for (std::size_t b = 0; b < blocks_.size(); ++b) {
            const std::size_t begin = b * kBlockRows;
            const std::size_t end = std::min(count_, begin + kBlockRows);
            std::int64_t sum = 0;
            for (std::size_t i = begin; i < end; ++i) sum += heights_[i];
            blocks_[b] = sum;
        }
    }
    [[nodiscard]] std::size_t count() const noexcept { return count_; }
    [[nodiscard]] std::int32_t estimated() const noexcept { return estimated_; }
    [[nodiscard]] bool measured(std::size_t index) const noexcept {
        return index < count_ && measured_[index];
    }
    [[nodiscard]] std::int32_t height(std::size_t index) const noexcept {
        return index < count_ ? heights_[index] : 0;
    }

    void set_height(std::size_t index, std::int32_t fixed) noexcept {
        if (index >= count_ || fixed <= 0 || heights_[index] == fixed) {
            return;
        }
        blocks_[index / kBlockRows] += fixed - static_cast<std::int64_t>(heights_[index]);
        heights_[index] = fixed;
        measured_[index] = true;
    }

    // 行首相对列表顶部的定点偏移（超出末尾饱和到总高）。
    [[nodiscard]] std::int64_t offset_of(std::size_t index) const noexcept {
        if (index == 0) return 0;
        if (index >= count_) return total_height();
        std::int64_t sum = 0;
        for (std::size_t b = 0; b < index / kBlockRows; ++b) sum += blocks_[b];
        for (std::size_t i = (index / kBlockRows) * kBlockRows; i < index; ++i) {
            sum += heights_[i];
        }
        return sum;
    }
    [[nodiscard]] std::int64_t total_height() const noexcept {
        std::int64_t sum = 0;
        for (std::int64_t block_sum : blocks_) sum += block_sum;
        return sum;
    }

    // 视口顶部 y → 所在行：先按块跳，再块内线性。
    [[nodiscard]] std::size_t row_at(std::int64_t y_fixed) const noexcept {
        if (y_fixed <= 0 || count_ == 0) return 0;
        std::size_t block = 0;
        std::int64_t rest = y_fixed;
        while (block < blocks_.size() && rest >= blocks_[block]) {
            rest -= blocks_[block];
            ++block;
        }
        std::size_t row = block * kBlockRows;
        while (row < count_ && rest >= heights_[row]) {
            rest -= heights_[row];
            ++row;
        }
        return row < count_ ? row : count_ - 1;
    }

    // 高度修正后的锚定：保持 scroll_top 所在行的相对位置不变。
    [[nodiscard]] std::int64_t reanchor(std::size_t anchor_row, std::int64_t old_row_offset,
                                        std::int64_t scroll_top) const noexcept {
        return scroll_top + offset_of(anchor_row) - old_row_offset;
    }

private:
    std::size_t count_ = 0;
    std::int32_t estimated_ = 64;
    std::vector<std::int32_t> heights_;
    std::vector<bool> measured_;
    std::vector<std::int64_t> blocks_;  // 每块内高度和，不是累计值
};

}  // namespace termchart::widget::virtual_list

#endif  // TERMCHART_WIDGET_VIRTUAL_HEIGHT_INDEX_HPP
