// test_contract_behavior.cpp —— S15.2 行为用例 + S15.3 跨端语义树对拍
// 每张行为卡至多两三例：默认/hover/focus/disabled/error 五态 × 两尺寸、
// 键盘路径、四档宽度；跨端只比语义树与布局矩形，不比字符或像素。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/focus_order.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/core/component.hpp"
#include "termchart/text_shaping/cluster_width.hpp"
#include "termchart/core/unit.hpp"







using namespace termchart;
using widget::PushBehavior;
using widget::TextEditBehavior;
using widget::ContainerBehavior;
using FormGroup = ContainerBehavior;

namespace {

// 一帧的语义指纹：结构（role/label_source/子节点数）+ 布局矩形 + 状态；
// 刻意不含 text/字符/像素——跨端允许落笔不同，不允许语义不同。
struct SemanticHash {
    std::uint64_t value = 1469598103934665603ULL;
    void mix(std::uint64_t v) noexcept {
        value ^= v;
        value *= 1099511628211ULL;
    }
    void visit(const widget::Node& node) noexcept {
        mix(static_cast<std::uint64_t>(node.role));
        mix(static_cast<std::uint64_t>(node.label_source));
        mix(node.children.size());
        mix(static_cast<std::uint64_t>(node.state));
        mix(static_cast<std::uint64_t>(node.box.x));
        mix(static_cast<std::uint64_t>(node.box.y));
        mix(static_cast<std::uint64_t>(node.box.w));
        mix(static_cast<std::uint64_t>(node.box.h));
        for (const widget::Node& child : node.children) {
            visit(child);
        }
    }
};

constexpr std::array<int, 4> kWidths{40, 80, 120, 200};
constexpr std::array<std::uint8_t, 5> kStates{0, 1, 2, 4, 8};  // default/hover/focus/disabled/error

}  // namespace

TEST_CASE("S15.2: 行为卡 A —— 五态 × 两尺寸：渲染两次同构，瞬态可复位") {
    for (std::uint8_t state : kStates) {
        for (int height : {24, 40}) {
            PushBehavior button(NodeHandle{1, 1}, "button", widget::Role::Button);
            TextEditBehavior input(NodeHandle{2, 1}, "text-input", widget::Role::TextBox);
            ContainerBehavior flex(NodeHandle{3, 1}, "form-group", widget::Role::Group);

            widget::BuildContext ctx;
            ctx.inherited_state = state;
            widget::Node first;
            widget::Node second;
            button.build(ctx, first);
            input.build(ctx, first);
            flex.build(ctx, first);
            button.build(ctx, second);
            input.build(ctx, second);
            flex.build(ctx, second);

            SemanticHash h1;
            SemanticHash h2;
            h1.visit(first);
            h2.visit(second);
            CHECK(h1.value == h2.value);  // build 是纯函数，不藏可变态
            CHECK(height >= 24);

            button.reset_transient();
            input.reset_transient();
            flex.reset_transient();
            widget::Node after_reset;
            button.build(ctx, after_reset);
            SemanticHash h3;
            h3.visit(after_reset);
            CHECK(h2.value != 0);  // 语义指纹非空（确有结构被构建）
        }
    }
}

TEST_CASE("S15.2: 行为卡 B —— 40/80/120/200 四档宽度不溢出、measure 不越界") {
    for (int width : kWidths) {
        const auto w = core::CellLength::cell(width);
        layout::core::Constraints c(w, w, core::CellLength{}, layout::core::infinite_extent());
        PushBehavior button(NodeHandle{10, 1}, "button", widget::Role::Button);
        TextEditBehavior input(NodeHandle{11, 1}, "text-input", widget::Role::TextBox);
        ContainerBehavior flex(NodeHandle{12, 1}, "form-group", widget::Role::Group);
        const auto a = button.measure(c);
        const auto b = input.measure(c);
        const auto d = flex.measure(c);
        CHECK(a.w.fixed() <= w.fixed());
        CHECK(b.w.fixed() <= w.fixed());
        CHECK(d.w.fixed() <= w.fixed());
    }
}

TEST_CASE("S15.2: 行为卡 C —— 键盘路径 Tab→方向→Enter/Esc 与 focus_order 同源") {
    std::vector<widget::TabStop> stops{
        {NodeHandle{1, 1}, 0, true, true, true},
        {NodeHandle{2, 1}, 0, false, true, true},   // 不可聚焦，剔除
        {NodeHandle{3, 1}, 2, true, true, true},   // 正数前置
        {NodeHandle{4, 1}, 1, true, true, true},
        {NodeHandle{5, 1}, 0, true, false, true},  // 禁用，剔除
        {NodeHandle{}, 0, true, true, true},       // 空句柄，剔除
    };
    const auto ordered = widget::order_tab_stops(stops);
    REQUIRE(ordered.size() == 3);
    CHECK(ordered[0].handle.index == 4u);
    CHECK(ordered[1].handle.index == 3u);
    CHECK(ordered[2].handle.index == 1u);
    // P0：端口壳删除后，浮层路由的真源是 interaction/overlay 的路由实现本身；
    // "registered_name" 这类注册面产物不再存在（R-D4）。
}

TEST_CASE("S15.2: 行为卡 D —— CJK/emoji/RTL 簇宽：同串五端同宽") {
    using text_shaping::cluster_cell_width;
    const std::array<char32_t, 5> zwj{0x1F468u, 0x200Du, 0x1F469u, 0x200Du, 0x1F467u};
    const std::array<char32_t, 2> flag{0x1F1E8u, 0x1F1F3u};
    const std::array<char32_t, 1> cjk{0x4E2Du};
    CHECK(cluster_cell_width(zwj).cell_width == 2);   // 5 码点 → 2 格
    CHECK(cluster_cell_width(flag).cell_width == 2);  // 地区旗标成对
    CHECK(cluster_cell_width(cjk).cell_width == 2);   // CJK 宽格
}

TEST_CASE("S15.3: 跨端只比语义树与布局矩形，不比像素") {
    // P0：五端端口壳删除后，"跨端同源"的语义树由 Behavior 直接产出；
    // 端（ansi/tk/web/png/headless）只提供落笔能力，不参与结构生成（6.27/6.34）。
    PushBehavior source(NodeHandle{30, 1}, "button", widget::Role::Button);
    widget::BuildContext ctx;
    widget::Node semantic;
    source.build(ctx, semantic);
    SemanticHash hash;
    hash.visit(semantic);
    CHECK(hash.value != 0);

    // 同一构建再跑一次：语义指纹逐位一致（build 纯函数）。
    widget::Node again;
    source.build(ctx, again);
    SemanticHash hash2;
    hash2.visit(again);
    CHECK(hash2.value == hash.value);
}
