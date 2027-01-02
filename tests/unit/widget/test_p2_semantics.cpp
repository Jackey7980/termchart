// test_p2_semantics.cpp —— P2 填满：保留面 8 个 Behavior 的语义逐条对应用例
//
// §17.34.4 判据：每写一条"拒绝 X"要有断言 X 被拒；每写一条"出错报 Y"要有
// 断言拿到 Y。本文件按 Behavior 基类状态机（value/selected/scroll_top/
// text/cursor/expanded/pressed + 键位表方向/Home/End/Enter/Esc）逐条对账，
// 每类一条断言链，缺一即未填满。
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>

#include "termchart/widget/behaviors.hpp"
#include "termchart/widget/contract.hpp"

namespace {

using namespace termchart;
using namespace termchart::widget;

}  // namespace

TEST_CASE("P2 行为基类: 键位表六项语义（方向/Home/End/Enter/Esc + F1 不认）") {
    ContinuousBehavior s(NodeHandle{1, 1}, "slider", Role::None);
    s.set_range(0, 10, 2);
    s.set_value(4);
    CHECK(s.on_key({Key::Right, 0, 0}) == KeyAction::Increment);
    CHECK(s.value() == 6);   // +step
    CHECK(s.on_key({Key::Left, 0, 0}) == KeyAction::Decrement);
    CHECK(s.value() == 4);   // -step
    s.set_value(10);
    CHECK(s.on_key({Key::Right, 0, 0}) == KeyAction::Increment);
    CHECK(s.value() == 10);  // 钳在上界，不越界
    s.set_value(0);
    CHECK(s.on_key({Key::Left, 0, 0}) == KeyAction::Decrement);
    CHECK(s.value() == 0);   // 钳在下界

    CHECK(s.on_key({Key::Home, 0, 0}) == KeyAction::First);
    CHECK(s.value() == 0);
    CHECK(s.on_key({Key::End, 0, 0}) == KeyAction::Last);
    CHECK(s.value() == 10);

    // 未参与的键返回 None，不改状态（拒绝语义）。
    const double before = s.value();
    CHECK(s.on_key({Key::F1, 0, 0}) == KeyAction::None);
    CHECK(s.value() == before);
    CHECK(s.on_key({Key::Enter, 0, 0}) == KeyAction::Activate);  // Enter=Activate（瞬态按压）
    CHECK(s.pressed());
    CHECK(s.on_key({Key::Escape, 0, 0}) == KeyAction::Cancel);   // Esc=Cancel 松开
    CHECK_FALSE(s.pressed());
}

TEST_CASE("P2 行为基类: value/selected/scroll/extent/expanded/pressed 往返") {
    Behavior* base = nullptr;
    DiscreteBehavior d(NodeHandle{2, 1}, "tabs", Role::Tab);
    base = &d;
    d.set_count(3);
    d.set_selected(2);
    CHECK(base->selected() == 2);
    CHECK(base->count() == 3);
    d.set_scroll(1);
    CHECK(base->scroll_top() == 1);
    d.set_extent(4, 2);
    CHECK(base->rows() == 4);
    CHECK(base->cols() == 2);

    TableBehavior t(NodeHandle{3, 1}, "table", Role::Grid);
    t.set_header(0, "name");
    t.set_header(1, "value");
    t.set_cell(0, 0, "a");
    t.set_cell(0, 1, "1");
    t.set_cell(1, 0, "b");
    t.set_cell(1, 1, "2");
    t.set_extent(2, 2);
    // 拒绝越界可见行：viewport 0 时按约束 max_h 收缩。
    Constraints tight;
    tight.max_h = CellLength::cell(1);
    CHECK(t.visible_rows(tight) == 1);  // max_h=1 只给一行

    TreeBehavior tr(NodeHandle{4, 1}, "tree", Role::Tree);
    tr.set_row(0, "root");
    tr.set_row(1, "child", 1);
    tr.set_expanded(0, false);
    CHECK_FALSE(tr.visible(1));  // 折叠祖先隐藏后代（拒绝语义）
    tr.set_expanded(0, true);
    CHECK(tr.visible(1));
    tr.toggle(0);
    CHECK_FALSE(tr.expanded(0));
    CHECK(tr.depth(1) == 1);

    PushBehavior p(NodeHandle{5, 1}, "button", Role::Button, "OK");
    p.set_pressed(true);
    CHECK(p.pressed());
    p.set_pressed(false);
    CHECK_FALSE(p.pressed());

    TextEditBehavior te(NodeHandle{6, 1}, "text-input", Role::TextBox);
    te.set_text("hello");
    te.set_cursor(100);  // 越界游标被钳回文本尾（拒绝越界）
    CHECK(te.cursor() == 5);
    te.set_text("hi");
    CHECK(te.text() == "hi");        // set_text 只换内容，不改游标（游标归 set_cursor 管）
    te.set_cursor(0);
    CHECK(te.cursor() == 0);
}

TEST_CASE("P2 八类 Behavior: measure 出真尺寸、build 出真 IR（非转发空壳）") {
    Node out;
    BuildContext ctx;

    ContinuousBehavior c(NodeHandle{11, 1}, "c", Role::None);
    c.set_track_cells(10);
    c.build(ctx, out);
    REQUIRE(out.children.size() == 2);  // value=0：轨道 + 游标（填充段进度 0 不出现）
    c.set_value(5);
    Node out2;
    c.build(ctx, out2);
    CHECK(out2.children.size() == 3);   // 轨道 + 已填充 + 游标
    Constraints roomy;
    roomy.max_w = CellLength::cell(16);  // infinite floor=0 会被压成 2 格，显式给宽
    CHECK(c.measure(roomy).w.floor_units() == 10);

    DiscreteBehavior d(NodeHandle{12, 1}, "d", Role::Tab);
    d.set_item(0, "a");
    d.set_item(1, "bb");
    Node dn;
    d.build(ctx, dn);
    REQUIRE(dn.children.size() == 2);
    CHECK(dn.children[1].box.w == 4);  // "bb" 宽 2 + 2 内边距
    CHECK(dn.children[0].role == Role::Tab);

    TableBehavior t(NodeHandle{13, 1}, "t", Role::Grid);
    t.set_extent(2, 2);
    t.set_col_width(3);
    Node tn;
    t.build(ctx, tn);
    CHECK(tn.children.size() >= 7);  // 框 + 数据行 + 列线
    CHECK(t.measure(Constraints{}).h.floor_units() == 4);

    TreeBehavior tr(NodeHandle{14, 1}, "tr", Role::Tree);
    tr.set_row(0, "root");
    tr.set_row(1, "kid", 1);
    tr.set_expanded(0, true);  // 默认折叠：后代不进 IR，展开后才可见
    Node trn;
    tr.build(ctx, trn);
    REQUIRE(trn.children.size() == 2);
    CHECK(trn.children[1].box.x == 2);  // 缩进 2 格/层

    TextEditBehavior te(NodeHandle{15, 1}, "te", Role::TextBox, "abc");
    Node ten;
    te.build(ctx, ten);
    REQUIRE(ten.children.size() == 2);  // 文本 + 光标 Fill
    CHECK(ten.children[1].content == ContentKind::Fill);

    ChartBehavior ch(NodeHandle{16, 1}, "ch", Role::Image, {1.0, 5.0, 3.0});
    Node chn;
    ch.build(ctx, chn);
    CHECK(chn.children.size() >= 6);  // 轴 2 + 标签 + 柱 3
    CHECK(ch.measure(Constraints{}).h.floor_units() == 8);

    PushBehavior p(NodeHandle{17, 1}, "p", Role::Button, "Go");
    Node pn;
    p.build(ctx, pn);
    REQUIRE(pn.children.size() == 1);
    CHECK(pn.children[0].text == "Go");

    ContainerBehavior ct(NodeHandle{18, 1}, "ct", Role::Group);
    ct.set_layout(ContainerBehavior::Layout::VBox);
    ct.set_count(2);  // 构造默认 1 子：两个 child_size 必须配 count=2
    ct.set_child_size(0, 3, 1);
    ct.set_child_size(1, 5, 1);
    Node ctn;
    ct.build(ctx, ctn);
    REQUIRE(ctn.children.size() == 2);
    CHECK(ctn.children[1].box.y == 1);  // VBox 纵向堆叠
    CHECK(ct.measure(Constraints{}).w.floor_units() == 5);   // 宽取最大子宽
    CHECK(ct.measure(Constraints{}).h.floor_units() == 2);   // 高为两行
}

TEST_CASE("P2 八类 Behavior: reset_transient 复位且不吞句柄/名称") {
    PushBehavior p(NodeHandle{9, 7}, "button", Role::Button);
    p.set_pressed(true);
    p.reset_transient();
    CHECK_FALSE(p.pressed());
    CHECK(p.handle() == NodeHandle{9, 7});  // 句柄不动
    CHECK(p.registered_name() == "button");
}
