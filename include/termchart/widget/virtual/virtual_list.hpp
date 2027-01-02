// @concept C-09 C-01
// virtual_list —— virtual_list.hpp —— 复用池、列虚拟化、滚动链与三个防呆（规格 1.12.5–1.12.10，header-only）
// virtual_list.hpp —— 复用池、列虚拟化、滚动链与三个防呆（规格 1.12.5–1.12.10，header-only）
#ifndef TERMCHART_WIDGET_VIRTUAL_VIRTUAL_LIST_HPP
#define TERMCHART_WIDGET_VIRTUAL_VIRTUAL_LIST_HPP

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/state_slot.hpp"
#include "termchart/widget/virtual/height_index.hpp"

namespace termchart::widget::virtual_list {

// S8.4 清交互、留选中：hover/pressed/focus 视觉全清，selected 跟着节点走。
struct ReuseState {
    std::uint8_t interaction = 0;  // hover | pressed | focus-visual
    bool selected = false;
    std::uint32_t content_version = 0;
};

class ReusePool {
public:
    void configure(std::size_t capacity) {
        states_.assign(capacity, ReuseState{});
        used_.assign(capacity, false);
    }
    [[nodiscard]] std::optional<std::size_t> acquire() noexcept {
        for (std::size_t i = 0; i < states_.size(); ++i) {
            if (!used_[i]) {
                used_[i] = true;
                clear_interaction(i);
                return i;
            }
        }
        return std::nullopt;
    }
    void release(std::size_t slot) noexcept {
        if (slot < states_.size()) {
            used_[slot] = false;
            clear_interaction(slot);  // selected 保留：滚动不能丢勾选
        }
    }
    [[nodiscard]] ReuseState& state(std::size_t slot) noexcept { return states_[slot]; }
    void clear_interaction(std::size_t slot) noexcept {
        states_[slot].interaction = 0;
    }

private:
    std::vector<ReuseState> states_;
    std::vector<bool> used_;
};

// S8.5 数据窗口能力位与请求版本：只有服务端支持范围查询才发请求。
enum class DataWindowCapability : std::uint8_t {
    None = 0,
    RandomAccess = 1u << 0,
    RangeHint = 1u << 1,
    Prefetch = 1u << 2,
};
struct DataRequest {
    std::uint32_t version = 0;
    std::size_t begin = 0;
    std::size_t end = 0;
};

class DataWindow {
public:
    void configure(std::uint8_t caps, std::size_t total, std::size_t window) noexcept {
        caps_ = caps;
        total_ = total;
        window_ = window;
    }
    [[nodiscard]] std::optional<DataRequest> request(std::size_t first_visible) const noexcept {
        if ((caps_ & static_cast<std::uint8_t>(DataWindowCapability::RandomAccess)) == 0) {
            return std::nullopt;  // 不支持随机访问：不许假装能提供数据
        }
        const std::size_t begin = std::min(first_visible, total_);
        const std::size_t end = std::min(total_, begin + window_);
        if (begin == served_begin_ && end == served_end_ && version_ == served_version_) {
            return std::nullopt;
        }
        return DataRequest{version_, begin, end};
    }
    void mark_served(const DataRequest& request) noexcept {
        served_begin_ = request.begin;
        served_end_ = request.end;
        served_version_ = request.version;
    }
    void invalidate() noexcept { ++version_; }

private:
    std::uint8_t caps_ = 0;
    std::size_t total_ = 0;
    std::size_t window_ = 0;
    std::size_t served_begin_ = 0;
    std::size_t served_end_ = 0;
    std::uint32_t version_ = 1;
    std::uint32_t served_version_ = 0;
};

// S8.3 冻结列三段坐标：左固定 | 可滚动 | 右固定，坐标一次算完，不靠渲染时猜。
struct ColumnSegments {
    std::int32_t left_w = 0;
    std::int32_t scroll_x = 0;
    std::int32_t scroll_w = 0;
    std::int32_t right_x = 0;
    std::int32_t right_w = 0;
};

[[nodiscard]] inline ColumnSegments freeze_columns(std::int32_t viewport_w,
                                                   std::int32_t leading_fixed,
                                                   std::int32_t trailing_fixed,
                                                   std::int32_t content_w,
                                                   std::int32_t scroll_x) noexcept {
    ColumnSegments out;
    out.left_w = std::min(leading_fixed, viewport_w / 2);
    out.right_w = std::min(trailing_fixed, viewport_w / 2);
    const std::int32_t middle_w = std::max(0, content_w - out.left_w - out.right_w);
    const std::int32_t visible_middle = std::max(0, viewport_w - out.left_w - out.right_w);
    const std::int32_t max_scroll = std::max(0, middle_w - visible_middle);
    out.scroll_x = std::clamp(scroll_x, 0, max_scroll);
    out.scroll_w = visible_middle;
    out.right_x = viewport_w - out.right_w;
    return out;
}

// S8.7 offset 受控 / velocity 托管：offset 走 StateSlot，velocity 只有端能测，不进 store。
struct ScrollState {
    StateSlot<std::int32_t> offset;   // External：App 可读可写
    std::int32_t velocity = 0;        // 端态：不进槽，不跨帧保存于组件
};

// S8.6 反向列表与树：索引映射一次算清，不靠渲染层倒序。
enum class ListDirection : std::uint8_t { Forward, Reverse };
[[nodiscard]] constexpr std::size_t map_index(std::size_t index, std::size_t count,
                                              ListDirection direction) noexcept {
    return direction == ListDirection::Reverse && count > 0 ? count - 1 - index : index;
}

// S8.8 三个防呆：越界滚动、高度未测就假装精确、反转后锚点错位。
struct VirtualView {
    std::size_t begin = 0;
    std::size_t end = 0;
    std::int64_t offset_in_row = 0;  // 定点
    bool approximate = false;
    bool clamped = false;
};

// 树的虚拟化：扁平化成可见行序列，折叠节点整棵跳过（S8.6）。
struct TreeRow {
    termchart::NodeHandle node{};
    std::uint8_t depth = 0;
    bool expandable = false;
};
[[nodiscard]] inline std::vector<TreeRow> flatten_visible(
    std::span<const TreeRow> rows, std::span<const termchart::NodeHandle> expanded) noexcept {
    std::vector<TreeRow> out;
    out.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i > 0 && rows[i].depth > rows[i - 1].depth && !rows[i - 1].expandable) {
            continue;  // 父不可展开却出现更深行：脏数据，跳过而不崩
        }
        bool hidden = false;
        for (std::size_t p = i; p > 0 && !hidden; --p) {
            if (rows[p - 1].depth >= rows[i].depth) break;
            if (!rows[p - 1].expandable) continue;
            const bool is_open = std::find(expanded.begin(), expanded.end(), rows[p - 1].node) !=
                                 expanded.end();
            if (!is_open) hidden = true;
        }
        if (!hidden) out.push_back(rows[i]);
    }
    return out;
}

[[nodiscard]] inline VirtualView visible_range(const HeightIndex& index,
                                               std::int64_t scroll_top,
                                               std::int32_t viewport_h,
                                               ListDirection direction) noexcept {
    VirtualView out;
    const std::size_t total = index.count();
    if (total == 0 || viewport_h <= 0) return out;

    const std::int64_t max_top = std::max<std::int64_t>(0, index.total_height() - viewport_h);
    out.clamped = scroll_top > max_top || scroll_top < 0;
    const std::int64_t top = std::clamp<std::int64_t>(scroll_top, 0, max_top);
    const std::size_t first = index.row_at(top);
    out.offset_in_row = top - index.offset_of(first);

    std::int64_t accumulated = 0;
    std::size_t row = first;
    while (row < total && accumulated < viewport_h) {
        accumulated += index.height(row);
        ++row;
    }
    if (direction == ListDirection::Reverse) {
        // 反向列表的可见区间是尾部镜像：[count - row, count - first)。
        out.begin = total - row;
        out.end = total - first;
    } else {
        out.begin = first;
        out.end = row;
    }
    // 防呆二：窗口里只要有一行还没实测，整窗就标记"近似"，不许对外称精确。
    for (std::size_t i = first; i < row; ++i) {
        if (!index.measured(i)) {
            out.approximate = true;
            break;
        }
    }
    // 防呆三：反向列表的 begin 必须仍小于 end（映射后重排）。
    if (out.begin > out.end) std::swap(out.begin, out.end);
    return out;
}

}  // namespace termchart::widget::virtual_list

#endif  // TERMCHART_WIDGET_VIRTUAL_VIRTUAL_LIST_HPP
