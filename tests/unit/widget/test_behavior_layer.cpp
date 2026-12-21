// test_behavior_layer.cpp —— 行为层四条判定线：内容测量 / 形状绘制 / 状态迁移 / 键位表
#include <doctest.h>

#include <string>

#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/form/slider.hpp"
#include "termchart/widget/form/text_input.hpp"
#include "termchart/widget/nav/tabs.hpp"

using namespace termchart;
using namespace termchart::widget;

namespace {
BuildContext kCtx;
Constraints box(CellLength minw, CellLength maxw, CellLength minh, CellLength maxh) {
    return Constraints(minw, maxw, minh, maxh);
}
}  // namespace

TEST_CASE("行为层-连续值: slider 有 value/min/max/step、键位增减、measure 看轨道、build 画轨道+游标") {
    ContinuousBehavior b(NodeHandle{1, 1}, "slider", Role::ProgressBar, 0, 100, 5);
    CHECK(b.minimum() == 0);
    CHECK(b.maximum() == 100);
    CHECK(b.step() == 5);
    b.apply(KeyAction::Increment);
    CHECK(b.value() == 5);
    b.apply(KeyAction::Last);
    CHECK(b.value() == 100);
    b.apply(KeyAction::First);
    CHECK(b.value() == 0);

    b.set_value(50);  // 半程：填充段非空
    Node n;
    b.build(kCtx, n);
    CHECK(n.children.size() == 3);  // 轨道 + 填充 + 游标
    CHECK(n.children[0].content == ContentKind::Fill);
    CHECK(n.children[1].content == ContentKind::Fill);
    CHECK(n.children[2].content == ContentKind::Glyph);
    CHECK(n.content_version != 0);
    const auto s = b.measure(box(CellLength::cell(0), CellLength::cell(200), CellLength::cell(0), CellLength::cell(10)));
    CHECK(s.w.fixed() == CellLength::cell(24).fixed());  // 24 格轨道，不是固定 min
}

TEST_CASE("行为层-离散: tabs 有 selected、键位换页、build 画每个标签、measure 累加宽度") {
    DiscreteBehavior b(NodeHandle{2, 1}, "tabs", Role::Tab, {"short", "much longer label"});
    b.apply(KeyAction::Increment);
    CHECK(b.selected() == 1);
    b.apply(KeyAction::Last);
    CHECK(b.selected() == 1);
    Node n;
    b.build(kCtx, n);
    CHECK(n.children.size() == 2);
    CHECK(n.children[1].content == ContentKind::Text);
    CHECK((n.children[1].state & kStateSelected) != 0);
    const auto s = b.measure(Constraints{});
    CHECK(s.w.fixed() > CellLength::cell(8).fixed());  // 宽度随内容，不是固定 min
}

TEST_CASE("行为层-文本编辑: text_input 有 text/cursor、insert/backspace、光标真实位置") {
    TextEditBehavior b(NodeHandle{3, 1}, "input", Role::TextBox, "ab");
    CHECK(b.cursor() == 2);
    b.insert(U'X');
    CHECK(b.text() == "abX");
    CHECK(b.cursor() == 3);
    b.apply(KeyAction::Backspace);
    CHECK(b.text() == "ab");
    CHECK(b.cursor() == 2);
    Node n;
    b.build(kCtx, n);
    CHECK(n.children.size() == 2);  // 文本 + 光标 Fill
    CHECK(n.children[0].content == ContentKind::Text);
    CHECK(n.children[1].content == ContentKind::Fill);
    CHECK(n.children[1].box.x == 2);  // 光标在文本末尾的真实格位置
}

TEST_CASE("行为层-二维滚动: table 有 rows/cols/scroll_top、PageDown、measure 看列宽行数") {
    TableBehavior b(NodeHandle{4, 1}, "grid", Role::Grid, 40, 5);
    b.set_col_width(10);
    b.apply(KeyAction::PageDown);
    CHECK(b.scroll_top() == 8);
    b.set_cell(0, 0, "hello");
    Node n;
    b.build(kCtx, n);
    CHECK(n.children.size() > 0);
    CHECK(n.children[0].content == ContentKind::Text);
    const auto s = b.measure(Constraints{});
    CHECK(s.w.fixed() == CellLength::cell(50).fixed());  // 5 列 × 10 格
    CHECK(s.h.fixed() == CellLength::cell(24).fixed());  // 最多 24 行
}

TEST_CASE("行为层-层级: tree 有 expanded、toggle、build 带展开状态") {
    TreeBehavior b(NodeHandle{5, 1}, "tree", Role::TreeItem, 3);
    b.set_row(0, "root");
    b.set_row(1, "child");
    CHECK_FALSE(b.expanded(0));
    b.toggle(0);
    CHECK(b.expanded(0));
    Node n;
    b.build(kCtx, n);
    CHECK(n.children.size() == 2);
    CHECK((n.children[0].state & kStateExpanded) != 0);
}

TEST_CASE("行为层-图表: chart 数据序列 → Fill 柱、measure 看数据点数") {
    ChartBehavior b(NodeHandle{6, 1}, "chart", Role::Image, {1, 3, 2, 5, 4});
    Node n;
    b.build(kCtx, n);
    CHECK(n.children.size() == 5);
    for (const auto& c : n.children) CHECK(c.content == ContentKind::Fill);
    CHECK(b.measure(Constraints{}).w.fixed() == CellLength::cell(5).fixed());
}

TEST_CASE("行为层-按钮: push 有 pressed、Activate/Cancel、build 画 label") {
    PushBehavior b(NodeHandle{7, 1}, "button", Role::Button, "OK");
    CHECK_FALSE(b.pressed());
    b.apply(KeyAction::Activate);
    CHECK(b.pressed());
    Node n;
    b.build(kCtx, n);
    CHECK(n.children.size() == 1);
    CHECK(n.children[0].content == ContentKind::Text);
    CHECK(n.children[0].text == "OK");
    b.apply(KeyAction::Cancel);
    CHECK_FALSE(b.pressed());
}

TEST_CASE("行为层-键位表: 方向/Home/End/Enter/Esc 都映射到动作") {
    ContinuousBehavior b(NodeHandle{8, 1}, "s", Role::ProgressBar, 0, 100, 1);
    CHECK(b.on_key({Key::Right, 0, 0}) == KeyAction::Increment);
    CHECK(b.on_key({Key::Left, 0, 0}) == KeyAction::Decrement);
    CHECK(b.on_key({Key::Home, 0, 0}) == KeyAction::First);
    CHECK(b.on_key({Key::End, 0, 0}) == KeyAction::Last);
    CHECK(b.on_key({Key::Enter, 0, 0}) == KeyAction::Activate);
    CHECK(b.on_key({Key::Escape, 0, 0}) == KeyAction::Cancel);
    CHECK(b.on_key({Key::F1, 0, 0}) == KeyAction::None);
}

TEST_CASE("行为层-组件接线: 真实组件 build/measure/键位都走行为层") {
    kit::widget::form::SliderComponent s(NodeHandle{9, 1});
    s.set_range(0, 10, 2);
    s.on_key({Key::Right, 0, 0});
    CHECK(s.value() == 2);
    Node n;
    BuildContext ctx;
    s.build(ctx, n);
    CHECK(n.children.size() == 3);
    CHECK(s.measure(Constraints{}).w.fixed() > 0);

    kit::widget::form::TextInputComponent in(NodeHandle{10, 1});
    const auto v0 = in.state_version();
    in.set_text("hello");
    CHECK(in.state_version() == v0);  // set_text 只改内容，建 IR 时体现在 text 节点
    Node tin;
    in.build(ctx, tin);
    CHECK(tin.children.size() >= 1);
    CHECK(tin.children[0].content == ContentKind::Text);
}
