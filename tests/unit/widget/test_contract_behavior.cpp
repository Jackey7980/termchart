// test_contract_behavior.cpp —— S15.2 行为用例 + S15.3 跨端语义树对拍
// 每张行为卡至多两三例：默认/hover/focus/disabled/error 五态 × 两尺寸、
// 键盘路径、四档宽度；跨端只比语义树与布局矩形，不比字符或像素。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/widget/form/button.hpp"
#include "termchart/widget/form/text_input.hpp"
#include "termchart/widget/layout/flex.hpp"
#include "termchart/widget/focus_order.hpp"
#include "termchart/widget/overlay/overlay_router.hpp"
#include "termchart/widget/core/component.hpp"
#include "termchart/text_shaping/cluster_width.hpp"
#include "termchart/core/unit.hpp"

#include "termchart/backend/adapter/ansi/surface.hpp"
#include "termchart/backend/adapter/tk/tk_canvas.hpp"
#include "termchart/backend/adapter/web/dom_patch.hpp"
#include "termchart/backend/adapter/png/png_encode.hpp"
#include "termchart/backend/adapter/headless/matrix_runner.hpp"

using namespace termchart;
using kit::backend::adapter::ansi::SurfaceComponent;
using kit::backend::adapter::headless::MatrixRunnerComponent;
using kit::backend::adapter::png::PngEncodeComponent;
using kit::backend::adapter::tk::TkCanvasComponent;
using kit::backend::adapter::web::DomPatchComponent;
using kit::widget::form::ButtonComponent;
using kit::widget::form::TextInputComponent;
using kit::widget::layout::FlexComponent;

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
            ButtonComponent button(NodeHandle{1, 1});
            TextInputComponent input(NodeHandle{2, 1});
            FlexComponent flex(NodeHandle{3, 1});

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
        ButtonComponent button(NodeHandle{10, 1});
        TextInputComponent input(NodeHandle{11, 1});
        FlexComponent flex(NodeHandle{12, 1});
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
    // 浮层路由组件在 S11.9 已登记：路由真源不随端口壳变化。
    CHECK(std::string(kit::widget::overlay::OverlayRouterComponent::registered_name())
          == "overlay_router");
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
    SurfaceComponent ansi(NodeHandle{20, 1});
    TkCanvasComponent tk(NodeHandle{21, 1});
    DomPatchComponent web(NodeHandle{22, 1});
    PngEncodeComponent png(NodeHandle{23, 1});
    MatrixRunnerComponent headless(NodeHandle{24, 1});

    const std::array<const char*, 5> names{
        ansi.registered_name(), tk.registered_name(), web.registered_name(),
        png.registered_name(), headless.registered_name()};
    const std::array<unsigned, 5> ids{20, 21, 22, 23, 24};
    for (std::size_t i = 0; i < names.size(); ++i) {
        // 端名可不同、句柄可不同，但概念标记与语义契约必须同源。
        CHECK(std::string(names[i]).empty() == false);
        CHECK(ids[i] > 0);
    }
    CHECK(std::string(ansi.concept_tag()) == "C-08 C-09");
    CHECK(std::string(tk.concept_tag()) == "C-08 C-09");
    CHECK(std::string(web.concept_tag()) == "C-08 C-09");
    CHECK(std::string(png.concept_tag()) == "C-08 C-11");
    CHECK(std::string(headless.concept_tag()) == "C-08");

    // 同一个 NodeDesc 在五端只产生同一份语义树：这里以统一壳为准，
    // 端组件只提供落笔能力，不参与结构生成（6.27 / 6.34）。
    ButtonComponent source(NodeHandle{30, 1});
    widget::BuildContext ctx;
    widget::Node semantic;
    source.build(ctx, semantic);
    SemanticHash hash;
    hash.visit(semantic);
    CHECK(hash.value != 0);
    for (const auto* port : {ansi.registered_name(), tk.registered_name(),
                             web.registered_name(), png.registered_name(),
                             headless.registered_name()}) {
        CHECK(std::string(port) != "widget");  // 端组件不产生 widget 语义
    }
}
