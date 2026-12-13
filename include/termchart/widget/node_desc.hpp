// @concept C-11 C-12
// node_desc.hpp —— 结构描述语言：14 元语 + 16 条编译期不变式（规格 1.22.5–1.22.9，header-only）
//
// 结构只用 constexpr NodeDesc 一种格式：没有 .tcc/.ui/JSON 描述树，没有 codegen。
// NodeDesc 是纯数据（无成员函数、无构造函数外的行为），类型形状本身就是分档依据。
// 指纹只看结构，样式与几何不进——结构不变就不必 relock golden / 重算样式匹配。
#ifndef TERMCHART_WIDGET_NODE_DESC_HPP
#define TERMCHART_WIDGET_NODE_DESC_HPP

#include <cstdint>
#include <ostream>
#include <source_location>
#include <span>
#include <string_view>

#include "termchart/layout/core/constraints.hpp"
#include "termchart/widget/role.hpp"

namespace termchart::widget {

using Extent = termchart::layout::core::Extent;
using SlotId = std::uint32_t;
using DataPath = std::string_view;

enum class NodeType : std::uint8_t {
    // 布局类 8
    Row, Column, Stack, Grid, Wrap, Scroll, Clip, Slot,
    // 内容类 6
    Text, Glyph, Raster, Path, Spacer, Overlay,
};
inline constexpr std::uint8_t kPrimitiveCount = 14;

enum class Align : std::uint8_t { Start, Center, End, Stretch, Baseline };
enum class Axis : std::uint8_t { None, Vertical, Horizontal, Both };

inline constexpr std::uint16_t kFlagVisible = 1u << 0;
inline constexpr std::uint16_t kFlagEnabled = 1u << 1;
inline constexpr std::uint16_t kFlagFocusable = 1u << 2;
inline constexpr std::uint16_t kFlagPointerEvents = 1u << 3;
inline constexpr std::uint16_t kFlagClipChildren = 1u << 4;
inline constexpr std::uint16_t kFlagEllipsis = 1u << 5;
inline constexpr std::uint16_t kFlagNoWrap = 1u << 6;
inline constexpr std::uint16_t kFlagMonospace = 1u << 7;
inline constexpr std::uint16_t kFlagBaseline = 1u << 8;
inline constexpr std::uint16_t kFlagScrollbar = 1u << 9;
inline constexpr std::uint16_t kFlagSticky = 1u << 10;

struct Insets {
    Extent top{};
    Extent right{};
    Extent bottom{};
    Extent left{};
};

struct SizeIntent {
    Extent min{};
    Extent max = termchart::layout::core::infinite_extent();
    Extent preferred{};
};

struct A11yTraits {
    Role role = Role::None;
    LabelSource label_source = LabelSource::None;
    std::string_view label_text;
};

// 纯数据：无构造函数、无方法、无虚表。辅助能力一律是自由函数。
struct NodeDesc {
    NodeType type = NodeType::Row;
    std::uint16_t flags = kFlagVisible | kFlagEnabled | kFlagPointerEvents;
    std::uint16_t _pad = 0;
    std::string_view key;
    std::string_view cls;
    std::string_view test_id;

    Insets padding{};
    Insets margin{};
    Extent gap{};
    SizeIntent width{};
    SizeIntent height{};
    Align align_self = Align::Stretch;
    Align align_items = Align::Stretch;
    Align justify = Align::Start;
    std::uint8_t grid_columns = 1;
    std::uint8_t grid_row_span = 1;
    std::uint8_t grid_col_span = 1;
    std::uint16_t z = 0;

    Axis scroll_axis = Axis::None;
    SlotId bind = 0;
    DataPath data;
    std::uint16_t max_lines = 0;
    std::int16_t tab_order = 0;

    std::span<const NodeDesc> children{};

    A11yTraits a11y{};

    std::source_location where = std::source_location::current();
};

[[nodiscard]] constexpr bool has_flag(const NodeDesc& d, std::uint16_t flag) noexcept {
    return (d.flags & flag) != 0;
}

[[nodiscard]] constexpr bool is_layout(NodeType t) noexcept {
    return static_cast<std::uint8_t>(t) <= static_cast<std::uint8_t>(NodeType::Slot);
}
[[nodiscard]] constexpr bool is_content(NodeType t) noexcept {
    return static_cast<std::uint8_t>(t) >= static_cast<std::uint8_t>(NodeType::Text);
}

// 不变式 #7：相邻子节点的 margin 只取 max，不求和（否则间距翻倍）。
[[nodiscard]] constexpr Extent effective_gap(Extent gap, Extent right_margin,
                                             Extent left_margin) noexcept {
    // 三者取 max，不是 gap + max(...)——后者会让间距翻倍。
    return right_margin > gap ? (left_margin > right_margin ? left_margin : right_margin)
                              : (left_margin > gap ? left_margin : gap);
}

// 16 条不变式里可由纯 desc 静态判定的 14 条。#10（handler）与 #16（Custom 注册表）
// 在门禁层查——desc 里没有 handler 字段，也没有 Custom 类型。
[[nodiscard]] constexpr bool valid_desc(const NodeDesc& d) noexcept {
    // #1 Slot 必须有 key
    if (d.type == NodeType::Slot && d.key.empty()) return false;
    // #2 Scroll 恰好一个孩子
    if (d.type == NodeType::Scroll && d.children.size() != 1) return false;
    // #3 Stack 的 gap 必须为 0
    if (d.type == NodeType::Stack && d.gap != Extent{}) return false;
    // #4 Grid 列数与跨度
    if (d.grid_columns == 0 || d.grid_col_span == 0 || d.grid_row_span == 0 ||
        d.grid_col_span > d.grid_columns) return false;
    // #5 内容节点不得有 children
    if (is_content(d.type) && !d.children.empty()) return false;
    // #6 容器必须有 children（Clip 至少一个）
    if (is_layout(d.type) && d.type != NodeType::Slot) {
        if (d.children.empty() || (d.type == NodeType::Clip && d.children.size() < 1)) return false;
    }
    // #8 min <= max
    if (d.width.min > d.width.max || d.height.min > d.height.max) return false;
    // #9 Ellipsis/NoWrap/max_lines 只在 Text 上有效
    if (d.type != NodeType::Text &&
        (has_flag(d, kFlagEllipsis) || has_flag(d, kFlagNoWrap) || d.max_lines != 0)) return false;
    // #11 可聚焦必须有语义角色
    if (has_flag(d, kFlagFocusable) && d.a11y.role == Role::None) return false;
    // #12 Overlay 只能在根级或 Slot 内（根级由 valid_tree 的 parent 参数判）
    // #13 bind 与 data 互斥
    if (d.bind != 0 && !d.data.empty()) return false;
    // #14 同一 children 作用域内 key 不重复（不同分支同名合法）
    for (std::size_t i = 0; i < d.children.size(); ++i) {
        if (d.children[i].key.empty()) continue;
        for (std::size_t j = i + 1; j < d.children.size(); ++j) {
            if (d.children[i].key == d.children[j].key) return false;
        }
        // 递归检查子树（每一级各自的作用域）
        if (!valid_desc(d.children[i])) return false;
    }
    // #15 显式 tab_order 必须可聚焦
    if (d.tab_order != 0 && !has_flag(d, kFlagFocusable)) return false;
    return true;
}

// #12 需父上下文：Overlay 只能是根，或 Slot 的直接孩子。
[[nodiscard]] constexpr bool valid_tree(const NodeDesc& d, bool is_root) noexcept {
    if (d.type == NodeType::Overlay && !is_root) {
        return false;  // 调用方遇到 Slot 孩子时用 is_root=true 递归
    }
    for (const NodeDesc& child : d.children) {
        const bool allowed = d.type == NodeType::Slot;
        if (!valid_tree(child, allowed)) return false;
    }
    return valid_desc(d);
}

// 结构指纹：type / flags / children 形状与顺序 / key / grid_* / bind / data / max_lines。
// 刻意排除 cls / test_id / where / padding / margin / gap / Align / SizeIntent。
[[nodiscard]] constexpr std::uint64_t fingerprint(const NodeDesc& d) noexcept {
    std::uint64_t h = 1469598103934665603ull;  // FNV-1a
    const auto mix = [&h](std::uint64_t v) noexcept {
        for (int i = 0; i < 8; ++i) {
            h ^= (v >> (i * 8)) & 0xffu;
            h *= 1099511628211ull;
        }
    };
    mix(static_cast<std::uint64_t>(d.type));
    mix(d.flags);
    for (char c : d.key) mix(static_cast<unsigned char>(c));
    mix(d.grid_columns);
    mix(d.grid_row_span);
    mix(d.grid_col_span);
    mix(d.bind);
    for (char c : d.data) mix(static_cast<unsigned char>(c));
    mix(d.max_lines);
    mix(d.children.size());
    for (const NodeDesc& child : d.children) {
        mix(fingerprint(child));  // 形状与顺序都进指纹
    }
    return h;
}

// debug 诊断：缩进树 + where 定位。release 不调用即可零开销。
inline void dump(std::ostream& os, const NodeDesc& d, int depth = 0) {
    for (int i = 0; i < depth; ++i) os << "  ";
    os << static_cast<int>(d.type) << " key=" << d.key << " cls=" << d.cls
       << " flags=0x" << std::hex << d.flags << std::dec
       << " children=" << d.children.size() << "\n";
    for (const NodeDesc& child : d.children) {
        dump(os, child, depth + 1);
    }
}

// consteval 工厂：参数化组合靠编译期函数，不给数据加语法。
template <std::size_t N>
[[nodiscard]] consteval NodeDesc make_row(const NodeDesc (&children)[N],
                                          std::string_view key = {}) noexcept {
    NodeDesc d{};
    d.type = NodeType::Row;
    d.key = key;
    d.children = std::span<const NodeDesc>(children, N);
    // source_location::current() 在 consteval 上下文不是常量表达式，诊断字段用空值。
    d.where = std::source_location{};
    return d;
}
template <std::size_t N>
[[nodiscard]] consteval NodeDesc make_column(const NodeDesc (&children)[N],
                                             std::string_view key = {}) noexcept {
    NodeDesc d{};
    d.type = NodeType::Column;
    d.key = key;
    d.children = std::span<const NodeDesc>(children, N);
    d.where = std::source_location{};
    return d;
}

// 契约卡 13 字段：CompositeWidget 与手写类必须满足同一份。
struct WidgetContract {
    char tier = 'A';                    // A 纯组合 / B 定制测量 / C 叶子渲染
    std::string_view primitives;
    bool has_measure = false;
    bool has_hit = false;
    std::string_view capabilities;
    std::string_view states;
    std::uint8_t keys = 0;
    std::string_view golden;
    std::uint32_t budget = 0;
    std::string_view containment;
    bool overflow_visible = false;
    Role role = Role::None;
    LabelSource label_source = LabelSource::None;
    std::string_view container;
};

[[nodiscard]] constexpr bool valid_contract(const WidgetContract& c) noexcept {
    if (c.tier != 'A' && c.tier != 'B' && c.tier != 'C') return false;
    if (c.tier == 'B' && (!c.has_measure || !c.has_hit)) return false;
    if (c.tier == 'C' && c.budget == 0) return false;
    // 叶子必须 contain:size；容器必须 contain:layout + paint。
    if (c.tier == 'C' && c.containment.find("size") == std::string_view::npos) return false;
    if (c.tier == 'A' &&
        (c.containment.find("layout") == std::string_view::npos ||
         c.containment.find("paint") == std::string_view::npos)) return false;
    // 有 role 必填可读名来源。
    if (c.role != Role::None && c.label_source == LabelSource::None) return false;
    return true;
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_NODE_DESC_HPP
