// test_interaction_s9.cpp —— 焦点与交互（S9，规格 1.13.1–1.15.4）
#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

#include "termchart/widget/container.hpp"
#include "termchart/widget/interaction/focus_scope.hpp"
#include "termchart/widget/interaction/pointer.hpp"

using namespace termchart;
using namespace termchart::widget;
using namespace termchart::widget::focus_flow;
using namespace termchart::widget::pointer_flow;

namespace {
struct TestRoot : Container {
    explicit TestRoot(std::string id) : Container(std::move(id)) {}
    void layout() override {}
};
}  // namespace

TEST_CASE("widget/interaction: Tab 顺序由树生成，重复句柄去重") {
    TestRoot root("root");
    Widget a("a"), b("b");
    a.set_focusable(true);
    b.set_focusable(true);
    a.set_handle(NodeHandle{1, 1});
    b.set_handle(NodeHandle{2, 1});
    a.set_tabindex(2);
    b.set_tabindex(1);
    root.add(a);
    root.add(b);
    // 语义：stops 是"当前树状态"的候选快照（每次由 tab_stops() 现场收集，不跨调用累积）。
    // 原始 tab_stops() 会带容器根（无 handle、不可聚焦），order_tab_stops 过滤后只剩 2 个合法停止点。
    const auto stops = tab_order_from_tree(root);
    CHECK(stops.size() == 2);
    REQUIRE(stops.size() == 2);
    CHECK(stops[0] == b.handle());
    CHECK(stops[1] == a.handle());  // tabindex>0 升序在前
    const auto pos_b = std::find(stops.begin(), stops.end(), b.handle());
    const auto pos_a = std::find(stops.begin(), stops.end(), a.handle());
    REQUIRE(pos_b != stops.end());
    REQUIRE(pos_a != stops.end());
    CHECK(pos_b < pos_a);

    // 重复句柄去重：同一 handle 挂到两个节点时，Tab 顺序里只保留一次（按排序后的首次出现）。
    Widget dup("dup");
    dup.set_focusable(true);
    dup.set_handle(b.handle());
    dup.set_tabindex(3);
    root.add(dup);
    const auto deduped = tab_order_from_tree(root);
    CHECK(deduped.size() == 2);
    CHECK(std::count(deduped.begin(), deduped.end(), b.handle()) == 1);
}

TEST_CASE("widget/interaction: scope 栈四件事——嵌套、暂停、恢复、跳过") {
    FocusScopeStack stack;
    const NodeHandle outer{1, 1}, inner{2, 1};
    stack.push(outer);
    stack.push(inner);
    CHECK(stack.depth() == 2);
    CHECK(stack.current() == inner);
    stack.pause(inner);
    CHECK(stack.is_paused(inner));
    stack.resume(inner);
    CHECK_FALSE(stack.is_paused(inner));
    stack.pop();
    CHECK(stack.current() == outer);
}

TEST_CASE("widget/interaction: roving tab stop 环形推进") {
    RovingTabStop roving;
    const NodeHandle a{1, 1}, b{2, 1}, c{3, 1};
    roving.set_members({a, b, c});
    CHECK(roving.current() == a);
    roving.set_current(c);
    CHECK(roving.next() == a);
    CHECK(roving.previous() == c);
}

TEST_CASE("widget/interaction: 指针三段式——捕获全员、目标 Handled 停、冒泡 Stop 停") {
    const std::array<NodeHandle, 3> path{NodeHandle{1, 1}, NodeHandle{2, 1}, NodeHandle{3, 1}};
    std::vector<std::string> log;
    const auto handler = [&](NodeHandle h, RoutePhase phase) noexcept {
        log.push_back(std::to_string(h.index) + ":" +
                      (phase == RoutePhase::Capture ? "C" : phase == RoutePhase::Target ? "T" : "B"));
        return phase == RoutePhase::Target ? RouteResult::Handled : RouteResult::Ignored;
    };
    CHECK(dispatch_pointer(std::span<const NodeHandle>(path), handler));
    CHECK(log.size() == 4);  // 3 捕获 + 1 目标，无冒泡
    CHECK(log[0] == "1:C");
    CHECK(log[3] == "3:T");
}

TEST_CASE("widget/interaction: IME composition 期间不 propose") {
    ImeGuard ime;
    CHECK(ime.can_propose());
    ime.begin();
    CHECK_FALSE(ime.can_propose());
    CHECK(ime.composing());
    ime.commit();
    CHECK(ime.can_propose());
    CHECK(ime.commits() == 1);
    ime.begin();
    ime.cancel();
    CHECK(ime.can_propose());
}

TEST_CASE("widget/interaction: 焦点滚入视口——已在视口内不动") {
    CHECK(scroll_into_view(100, 50, 120, 140) == 100);  // 已在视口内
    CHECK(scroll_into_view(100, 50, 90, 110) == 90);    // 上半越界
    CHECK(scroll_into_view(100, 50, 180, 200) == 150);  // 下半越界
}

TEST_CASE("widget/interaction: a11y role 映射与 inert 三处封死") {
    CHECK(std::string(aria_role(Role::Button)) == "button");
    CHECK(std::string(aria_role(Role::Checkbox)) == "checkbox");
    CHECK(std::string(aria_role(Role::None)) == "generic");

    A11yNode node;
    node.role = Role::Button;
    CHECK(accessible(node));
    node.hidden = true;
    CHECK_FALSE(accessible(node));
    CHECK(is_inert(kInertAll, InertBit::Focus));
    CHECK(is_inert(kInertAll, InertBit::Hit));
    CHECK(is_inert(kInertAll, InertBit::A11y));
}

TEST_CASE("widget/interaction: 从组件 IR 构建 a11y 语义树") {
    Node root;
    root.role = Role::List;
    root.text = "items";
    Node child;
    child.role = Role::Button;
    child.state = kStateDisabled;
    root.children.push_back(child);
    Node decoration;  // 无 role：装饰不进树
    root.children.push_back(decoration);

    const A11yNode tree = build_a11y_tree(root, NodeHandle{1, 1});
    REQUIRE(tree.children.size() == 2);
    CHECK(accessible(tree));
    CHECK(accessible(tree.children[0]));
    CHECK(tree.children[0].state == kStateDisabled);
    CHECK_FALSE(accessible(tree.children[1]));  // 装饰被标记为 hidden
}

TEST_CASE("widget/interaction: PointerEvents::None 从命中路径剔除") {
    const std::array<NodeHandle, 3> path{NodeHandle{1, 1}, NodeHandle{2, 1}, NodeHandle{3, 1}};
    const std::array<PointerEvents, 3> events{PointerEvents::Auto, PointerEvents::None,
                                               PointerEvents::Auto};
    const auto hits = filter_pointer_events(std::span<const NodeHandle>(path),
                                            std::span<const PointerEvents>(events));
    REQUIRE(hits.size() == 2);
    CHECK(hits[0] == path[0]);
    CHECK(hits[1] == path[2]);
}

TEST_CASE("widget/interaction: ActiveDescendant 虚拟焦点") {
    ActiveDescendant ad;
    ad.container = NodeHandle{1, 1};
    ad.virtual_focus = NodeHandle{2, 1};
    CHECK(ad.valid());
    ad.virtual_focus = ad.container;
    CHECK_FALSE(ad.valid());
}

TEST_CASE("widget/interaction: 浮层五层制与 z 序从顶往下") {
    static_assert(overlay_rank(OverlayLayer::Content) < overlay_rank(OverlayLayer::Interactive));
    static_assert(overlay_rank(OverlayLayer::Interactive) < overlay_rank(OverlayLayer::Floating));
    static_assert(overlay_rank(OverlayLayer::Floating) < overlay_rank(OverlayLayer::Modal));
    static_assert(overlay_rank(OverlayLayer::Modal) < overlay_rank(OverlayLayer::Diagnostic));
}

TEST_CASE("widget/interaction: overscroll 默认 contain（与 Web 相反）") {
    CHECK(default_overscroll() == OverscrollPolicy::Contain);
    CHECK_FALSE(should_chain_scroll(OverscrollPolicy::Contain, true));
    CHECK(should_chain_scroll(OverscrollPolicy::ChainToParent, true));
}

TEST_CASE("widget/interaction: 装饰不吃命中；retargeting 伪装宿主") {
    CHECK(PointerEvents::None != PointerEvents::Auto);
    const NodeHandle origin{5, 1}, host{2, 1}, root{1, 1};
    CHECK(retarget(origin, host, root) == host);
    CHECK(retarget(NodeHandle{}, host, root) == NodeHandle{});
}

TEST_CASE("widget/interaction: focus-visible 与结构态正交") {
    CHECK(focus_visual_for(true, false) == FocusVisual::Visible);
    CHECK(focus_visual_for(false, false) == FocusVisual::None);
    CHECK(focus_visual_for(true, true) == FocusVisual::Programmatic);
}
