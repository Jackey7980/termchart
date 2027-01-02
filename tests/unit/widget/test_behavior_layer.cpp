// test_behavior_layer.cpp —— 行为层四条判定线：内容测量 / 形状绘制 / 状态迁移 / 键位表
#include <doctest.h>

#include <string>

#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/behaviors.hpp"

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

TEST_CASE("行为层-二维滚动: table 表头/列线/边框、视口受约束、PageDown 滚动") {
    TableBehavior b(NodeHandle{4, 1}, "grid", Role::Grid, 40, 5);
    b.set_col_width(10);
    b.set_header(0, "A");
    b.set_viewport(3);
    b.apply(KeyAction::PageDown);
    CHECK(b.scroll_top() == 8);
    b.set_cell(8, 0, "hello");
    BuildContext ctx;
    ctx.constraints = Constraints{CellLength{}, CellLength::cell(100), CellLength{}, CellLength::cell(10)};
    Node n;
    b.build(ctx, n);
    CHECK(n.children[0].content == ContentKind::Line);      // 上边框
    CHECK(n.children.back().content == ContentKind::Line);  // 下边框
    int lines = 0, headers = 0, texts = 0;
    for (const auto& c : n.children) {
        if (c.content == ContentKind::Line) ++lines;
        if (c.content == ContentKind::Text) ++texts;
        if ((c.state & kStateFocusWithin) && c.content == ContentKind::Text) ++headers;
    }
    CHECK(lines > 0);      // 列线 + 表头分隔 + 边框
    CHECK(headers >= 1);   // 表头
    CHECK(texts >= 3);     // 数据格
    const auto s = b.measure(ctx.constraints);
    CHECK(s.w.fixed() == CellLength::cell(5 * 10 + 5 + 1).fixed());  // 5 列×10 + 6 列线
    CHECK(s.h.fixed() < CellLength::cell(24).fixed());               // 视口 3 行，非硬编码 24
}

TEST_CASE("行为层-层级: tree 真实缩进与折叠过滤（状态→显示接通）") {
    TreeBehavior b(NodeHandle{5, 1}, "tree", Role::TreeItem, 3);
    b.set_row(0, "root", 0);
    b.set_row(1, "child", 1);
    b.set_row(2, "grand", 2);
    CHECK_FALSE(b.expanded(0));
    // 折叠态：只显示 root 一行，后代被过滤
    Node folded;
    b.build(kCtx, folded);
    CHECK(folded.children.size() == 1);
    CHECK(folded.children[0].box.x == 0);
    // 展开 root：子行出现且缩进 2 格；grand 仍因 child 未展开而隐藏
    b.toggle(0);
    CHECK(b.expanded(0));
    Node opened;
    b.build(kCtx, opened);
    CHECK(opened.children.size() == 2);
    CHECK((opened.children[0].state & kStateExpanded) != 0);
    CHECK(opened.children[1].box.x == 2);  // depth=1 → indent=2
    // 展开 child：孙行出现且缩进 4 格
    b.toggle(1);
    Node all;
    b.build(kCtx, all);
    CHECK(all.children.size() == 3);
    CHECK(all.children[2].box.x == 4);  // depth=2 → indent=4
}

TEST_CASE("行为层-图表: chart 轴/刻度/标签/均分柱，高度受约束") {
    ChartBehavior b(NodeHandle{6, 1}, "chart", Role::Image, {1, 3, 2, 5, 4});
    Node n;
    b.build(kCtx, n);
    int axes = 0, bars = 0, labels = 0;
    for (const auto& c : n.children) {
        if (c.content == ContentKind::Line) ++axes;
        if (c.content == ContentKind::Fill) ++bars;
        if (c.content == ContentKind::Text) ++labels;
    }
    CHECK(axes >= 2);     // Y 轴 + X 轴
    CHECK(bars == 5);     // 5 个数据点各一柱
    CHECK(labels >= 3);   // 上下刻度 + 首末 X 标签
    CHECK(b.measure(Constraints{}).w.fixed() == CellLength::cell(24).fixed());
    // 柱宽均分 > 1 格（5 点 × 柱宽 >= 绘图宽 23）
    int max_bar_w = 0;
    for (const auto& c : n.children) if (c.content == ContentKind::Fill) max_bar_w = std::max(max_bar_w, c.box.w);
    CHECK(max_bar_w >= 4);
    // 受约束收缩
    BuildContext tight;
    tight.constraints = Constraints{CellLength{}, CellLength::cell(12), CellLength{}, CellLength::cell(6)};
    CHECK(b.measure(tight.constraints).w.fixed() == CellLength::cell(12).fixed());
    CHECK(b.measure(tight.constraints).h.fixed() == CellLength::cell(6).fixed());
}

TEST_CASE("行为层-容器: hbox/vbox/grid/dock 遍历孩子 measure 与真实摆放") {
    ContainerBehavior h(NodeHandle{21, 1}, "hbox", Role::Group, 3);
    h.set_layout(ContainerBehavior::Layout::HBox);
    h.set_gap(1);
    h.set_child_size(0, 4, 2);
    h.set_child_size(1, 3, 5);
    h.set_child_size(2, 2, 1);
    const auto hs = h.measure(Constraints{});
    CHECK(hs.w.fixed() == CellLength::cell(4 + 3 + 2 + 2).fixed());  // 主轴累加 + 2 间隙
    CHECK(hs.h.fixed() == CellLength::cell(5).fixed());               // 取最大高
    Node hn;
    h.build(kCtx, hn);
    CHECK(hn.children.size() == 3);
    CHECK(hn.children[0].box.x == 0);
    CHECK(hn.children[1].box.x == 5);  // 4 + gap 1
    CHECK(hn.children[2].box.x == 9);  // 5 + 3 + gap 1

    ContainerBehavior v(NodeHandle{22, 1}, "vbox", Role::Group, 2);
    v.set_layout(ContainerBehavior::Layout::VBox);
    v.set_gap(2);
    v.set_child_size(0, 6, 3);
    v.set_child_size(1, 2, 4);
    const auto vs = v.measure(Constraints{});
    CHECK(vs.w.fixed() == CellLength::cell(6).fixed());
    CHECK(vs.h.fixed() == CellLength::cell(3 + 4 + 2).fixed());

    ContainerBehavior g(NodeHandle{23, 1}, "grid", Role::Group, 4);
    g.set_layout(ContainerBehavior::Layout::Grid);
    g.set_child_size(0, 3, 2);
    g.set_child_size(1, 3, 2);
    g.set_child_size(2, 3, 2);
    g.set_child_size(3, 3, 2);
    const auto gs = g.measure(Constraints{});  // 默认 2 列
    CHECK(gs.w.fixed() == CellLength::cell(6).fixed());
    CHECK(gs.h.fixed() == CellLength::cell(4).fixed());

    ContainerBehavior d(NodeHandle{24, 1}, "dock", Role::Group, 2);
    d.set_layout(ContainerBehavior::Layout::Dock);
    d.set_child_size(0, 7, 3);
    d.set_child_size(1, 4, 9);
    const auto ds = d.measure(Constraints{});
    CHECK(ds.w.fixed() == CellLength::cell(7).fixed());  // 取最大
    CHECK(ds.h.fixed() == CellLength::cell(9).fixed());
}

TEST_CASE("行为层-连续值: track_cells_ 可配置、约束收缩、游标不越界") {
    ContinuousBehavior b(NodeHandle{25, 1}, "s", Role::ProgressBar, 0, 100, 1);
    b.set_track_cells(10);
    CHECK(b.track_cells() == 10);
    b.set_value(100);
    Node n;
    b.build(kCtx, n);
    // 游标在最右合法列 track-1=9，不在 x=10(轨道外)
    const Node& cursor = n.children.back();
    CHECK(cursor.content == ContentKind::Glyph);
    CHECK(cursor.box.x == 9);
    const auto m = b.measure(Constraints{CellLength{}, CellLength::cell(6), CellLength{}, CellLength::cell(1)});
    CHECK(m.w.fixed() == CellLength::cell(6).fixed());  // 受约束收缩到 6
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
    widget::ContinuousBehavior s(NodeHandle{9, 1}, "slider", widget::Role::None);  // P0：壳删除后直测 Behavior（§17.33）
    s.set_range(0, 10, 2);
    CHECK(s.on_key({Key::Right, 0, 0}) == KeyAction::Increment);
    CHECK(s.value() == 2);
    Node n;
    BuildContext ctx;
    s.build(ctx, n);
    CHECK(n.children.size() == 3);
    CHECK(s.measure(Constraints{}).w.fixed() > 0);

    widget::TextEditBehavior in(NodeHandle{10, 1}, "text-input", widget::Role::TextBox);
    const auto v0 = in.state_version();
    in.set_text("hello");
    CHECK(in.state_version() == v0);  // set_text 只改内容，建 IR 时体现在 text 节点
    Node tin;
    in.build(ctx, tin);
    CHECK(tin.children.size() >= 1);
    CHECK(tin.children[0].content == ContentKind::Text);
}
