// test_widget_s0.cpp —— S0 基座的六项契约（破坏性改动一次做完后的护栏）
//
// 这一组不是"随便测几个 getter"，它逐条钉住 1.16.1/1.16.2 的六项：
//   1. 几何权威是 1/64 格定点，整格投影是覆盖包围盒；
//   2. focusable 默认 false（容器不许自带 Tab 站）；
//   3. 焦点两组三态（FocusState 结构态 / FocusVisual 视觉态），祖先收 Within；
//   4. tabindex / containment / overflow_visible 三个契约字段真的参与行为；
//   5. path_to 给出根→目标的链（三段式路由的路径来源在 widget 层）；
//   6. on_event 默认不消费 → 冒泡继续。
#include <doctest.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/core/node_handle.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/core/sub_rect.hpp"
#include "termchart/widget/container.hpp"
#include "termchart/widget/focus_order.hpp"
#include "termchart/widget/screen.hpp"
#include "termchart/widget/vbox.hpp"
#include "termchart/widget/widget.hpp"

using namespace termchart;
using namespace termchart::widget;

namespace {

// 最小 Screen：S0 只测焦点编排，不测绘制。
class ProbeScreen : public Screen {
public:
    ProbeScreen() : Screen("probe") {}
    void render(canvas::Canvas&, const ThemePalette&) override {}
};

// 带句柄 + 可聚焦的叶子，模拟真实控件（button 之类）。
struct Leaf : Widget {
    Leaf(std::string id, NodeHandle handle, std::int32_t tabindex = 0)
        : Widget(std::move(id)) {
        set_handle(handle);
        set_focusable(true);
        set_tabindex(tabindex);
    }
    bool hit_test(Point) const noexcept override { return true; }
};

}  // namespace

TEST_CASE("widget/s0: 亚格是几何权威，整格投影是覆盖包围盒") {
    Widget w("w");
    // 0.25 格偏移：定点必须精确到 16 亚格，整格投影向下取整到第 0 格。
    w.set_bounds(Rect{0.25, 0.25, 1.0, 1.0});

    CHECK(w.bounds_sub().x == kSubPerCell / 4);
    CHECK(w.bounds_sub().w == kSubPerCell);
    // bounds() 与 bounds_cells() 是同一投影的两种写法，不许分叉。
    CHECK(w.bounds() == w.bounds_cells());
    CHECK(w.bounds_cells().x == 0.0);
    CHECK(w.bounds_cells().w == 2.0);  // [0.25, 1.25) 覆盖 2 整格

    // 亚格级移动（整格投影不变）不触发 on_resize，只 bump paint。
    struct ResizeProbe : Widget {
        using Widget::Widget;
        int resizes = 0;
        void on_resize(Rect, Rect) noexcept override { ++resizes; }
    };
    ResizeProbe probe("p");
    probe.set_bounds(Rect{0, 0, 4, 4});
    const int resizes0 = probe.resizes;  // 首次落框（空 → 4×4）已经回调过一次
    const std::uint32_t paint0 = probe.invalidation().paint;
    const std::uint32_t measure0 = probe.invalidation().measure;

    // 亚格级收缩：整格投影仍是 [0,4)×[0,4)，布局结论不变 → 不该重排。
    probe.set_bounds(Rect{0.25, 0, 3.5, 4});
    CHECK(probe.resizes == resizes0);
    CHECK(probe.invalidation().paint == paint0 + 1);
    CHECK(probe.invalidation().measure == measure0);

    probe.set_bounds(Rect{0, 0, 5, 4});  // 整格投影变了 → 必须重排
    CHECK(probe.resizes == resizes0 + 1);
    CHECK(probe.invalidation().measure == measure0 + 1);
}

TEST_CASE("widget/s0: focusable 默认 false，容器与装饰件不进 Tab 顺序") {
    Widget raw("raw");
    CHECK_FALSE(raw.focusable());
    raw.set_focus(true);
    CHECK_FALSE(raw.focused());  // 不可聚焦时 set_focus 是 no-op，不是错误

    VBox box("box");
    CHECK_FALSE(box.focusable());
    box.set_focus_state(FocusState::Self);
    CHECK(box.focus_state() == FocusState::None);  // 不可聚焦的节点拿不到 Self

    // 显式开启后才真正参与。
    Leaf leaf("leaf", NodeHandle{3, 1});
    CHECK(leaf.focusable());
    leaf.set_focus(true);
    CHECK(leaf.focused());
}

TEST_CASE("widget/s0: 焦点两组三态——祖先收 Within、目标 Self、键盘给 Visible") {
    ProbeScreen screen;
    VBox box("box");
    box.set_handle(NodeHandle{1, 1});
    Leaf leaf("leaf", NodeHandle{2, 1});
    box.add(leaf);
    screen.add(box);

    screen.focus_node(NodeHandle{2, 1}, /*keyboard=*/false);
    CHECK(screen.focused_node() == NodeHandle(2, 1));
    CHECK(leaf.focus_state() == FocusState::Self);
    CHECK(leaf.focus_visual() == FocusVisual::Programmatic);  // 鼠标：弱环
    CHECK(box.focus_state() == FocusState::Within);           // :focus-within
    CHECK(box.focus_visual() == FocusVisual::None);
    CHECK(box.focus_within());
    CHECK_FALSE(box.focused());

    // 键盘导航：结构态不变，视觉档升级为 Visible。
    screen.focus_node(NodeHandle{2, 1}, /*keyboard=*/true);
    CHECK(leaf.focus_state() == FocusState::Self);
    CHECK(leaf.focus_visual() == FocusVisual::Visible);

    // 移走焦点：旧链必须全部退回 None，不能留下"幽灵 Within"。
    screen.focus_node(kNullNode);
    CHECK_FALSE(screen.focused_node().valid());
    CHECK(leaf.focus_state() == FocusState::None);
    CHECK(box.focus_state() == FocusState::None);
    CHECK(leaf.focus_visual() == FocusVisual::None);

    // 切到另一个目标时，上一个目标的 Within 祖先要清干净。
    Leaf other("other", NodeHandle{4, 1});
    VBox box2("box2");
    box2.set_handle(NodeHandle{5, 1});
    box2.add(other);
    screen.add(box2);

    screen.focus_node(NodeHandle{2, 1});
    CHECK(box.focus_state() == FocusState::Within);
    screen.focus_node(NodeHandle{4, 1});
    CHECK(box.focus_state() == FocusState::None);
    CHECK(box2.focus_state() == FocusState::Within);
    CHECK(other.focus_state() == FocusState::Self);

    // 过期句柄（槽号对、代际错）：焦点落空而不是"静默保留"。
    screen.focus_node(NodeHandle{4, 2});
    CHECK_FALSE(screen.focused_node().valid());
    CHECK(other.focus_state() == FocusState::None);
}

TEST_CASE("widget/s0: tabindex / containment / overflow 三个契约字段参与行为") {
    Leaf a("a", NodeHandle{1, 1}, /*tabindex=*/0);
    Leaf b("b", NodeHandle{2, 1}, /*tabindex=*/2);
    Leaf c("c", NodeHandle{3, 1}, /*tabindex=*/-1);

    VBox box("box");
    box.add(a);
    box.add(b);
    box.add(c);

    std::vector<TabStop> stops = box.tab_stops();
    std::vector<TabStop> ordered = order_tab_stops(stops);
    // tabindex>0 前置；tabindex<0 完全排除。
    CHECK(ordered.size() == 2);
    CHECK(ordered[0].handle == NodeHandle(2, 1));
    CHECK(ordered[1].handle == NodeHandle(1, 1));

    // 禁用 / 不可见直接从 Tab 顺序里剔除。
    b.set_enabled(false);
    CHECK(order_tab_stops(box.tab_stops()).size() == 1);
    b.set_enabled(true);
    a.set_visible(false);
    CHECK(order_tab_stops(box.tab_stops()).size() == 1);

    // containment 是位掩码：叠加、检测、strict 全含。
    Widget w("w");
    CHECK(w.containment() == Contain::None);
    w.set_containment(Contain::Size | Contain::Paint);
    CHECK(has_contain(w.containment(), Contain::Size));
    CHECK(has_contain(w.containment(), Contain::Paint));
    CHECK_FALSE(has_contain(w.containment(), Contain::Layout));
    CHECK_FALSE(has_contain(w.containment(), Contain::Strict));
    CHECK(has_contain(Contain::Strict, Contain::Layout));

    // overflow 白名单默认关，开了要 bump paint（脏区会扩张）。
    CHECK_FALSE(w.overflow_visible());
    const std::uint32_t paint0 = w.invalidation().paint;
    w.set_overflow_visible(true);
    CHECK(w.overflow_visible());
    CHECK(w.invalidation().paint == paint0 + 1);

    // role / label_source：默认为"未声明"，不是"泛型控件"。
    CHECK(w.role() == Role::None);
    CHECK(w.label_source() == LabelSource::None);
    w.set_role(Role::Button);
    w.set_label_source(LabelSource::Text);
    CHECK(std::string(role_name(w.role())) == "button");
    CHECK(std::string(label_source_name(w.label_source())) == "text");
}

TEST_CASE("widget/s0: 三段失效版本号——贵的连带便宜的，便宜的绝不带贵的") {
    Widget w("w");
    std::uint32_t s = w.invalidation().structure;
    std::uint32_t m = w.invalidation().measure;
    std::uint32_t p = w.invalidation().paint;

    w.touch_paint();
    CHECK(w.invalidation().paint == p + 1);
    CHECK(w.invalidation().measure == m);   // 重画不该触发重排
    CHECK(w.invalidation().structure == s); // 更不该重建结构

    w.touch_measure();
    CHECK(w.invalidation().measure == m + 1);
    CHECK(w.invalidation().paint == p + 2);  // measure 连带 paint
    CHECK(w.invalidation().structure == s);

    w.touch_structure();
    CHECK(w.invalidation().structure == s + 1);
    CHECK(w.invalidation().measure == m + 2);
    CHECK(w.invalidation().paint == p + 3);

    // 首帧天然全失效：1 表示"还没算过"，所以 0 永远不会等于初值。
    const Invalidation fresh{};
    CHECK(fresh.structure == 1);
    CHECK(fresh.paint_changed(0));
}

TEST_CASE("widget/s0: path_to 给出 根→目标 的节点链，由 widget 层生成") {
    ProbeScreen screen;
    screen.set_handle(NodeHandle{1, 1});
    VBox mid("mid");
    mid.set_handle(NodeHandle{2, 1});
    Leaf leaf("leaf", NodeHandle{3, 1});
    mid.add(leaf);
    screen.add(mid);

    const std::vector<Widget*> path = screen.path_to_nodes(NodeHandle{3, 1});
    CHECK(path.size() == 3);
    CHECK(path[0] == &screen);
    CHECK(path[1] == &mid);
    CHECK(path[2] == &leaf);

    // 目标就是自己 → 单元素链。
    CHECK(screen.path_to_nodes(NodeHandle{1, 1}).size() == 1);
    // 不存在的句柄 → 空链（调用方据此判定"焦点落空"）。
    CHECK(screen.path_to_nodes(NodeHandle{9, 1}).empty());
    CHECK(screen.path_to_nodes(kNullNode).empty());

    // RouteNode 版本与 nodes 版本同长度同顺序（喂 dispatch_two_phase 用）。
    const std::vector<interaction::RouteNode*> routed = screen.path_to(NodeHandle{3, 1});
    CHECK(routed.size() == 3);
}

TEST_CASE("widget/s0: 连按 Tab 走一圈——闭环、跳过不可聚焦、回到起点") {
    ProbeScreen screen;
    VBox box("box");
    box.set_handle(NodeHandle{1, 1});
    screen.add(box);

    Leaf first("first", NodeHandle{2, 1});
    Leaf second("second", NodeHandle{3, 1});
    Leaf third("third", NodeHandle{4, 1});
    VBox inner("inner");  // 不可聚焦容器：本身不该占 Tab 站
    inner.set_handle(NodeHandle{5, 1});
    Leaf nested("nested", NodeHandle{6, 1});
    inner.add(nested);
    box.add(first);
    box.add(second);
    box.add(third);
    box.add(inner);

    // 从无焦点开始：Tab 落到树序第一个可聚焦节点。
    CHECK(screen.focus_next());
    CHECK(screen.focused_node() == NodeHandle(2, 1));
    CHECK(screen.focus_next());
    CHECK(screen.focused_node() == NodeHandle(3, 1));
    CHECK(screen.focus_next());
    CHECK(screen.focused_node() == NodeHandle(4, 1));
    CHECK(screen.focus_next());
    CHECK(screen.focused_node() == NodeHandle(6, 1));  // 跳过 inner 自身
    CHECK(screen.focus_next());
    CHECK(screen.focused_node() == NodeHandle(2, 1));  // 环绕回起点

    // 反向走同样闭环。
    CHECK(screen.focus_prev());
    CHECK(screen.focused_node() == NodeHandle(6, 1));

    // 焦点在最后一个时禁用 → 下一个落到首个，不会卡在已消失的节点上。
    screen.focus_node(NodeHandle{6, 1});
    nested.set_enabled(false);
    CHECK(screen.focus_next());
    CHECK(screen.focused_node() == NodeHandle(2, 1));
}

TEST_CASE("widget/s0: on_event 默认不消费 → 冒泡继续") {
    Leaf leaf("leaf", NodeHandle{1, 1});
    interaction::Event e{};
    CHECK_FALSE(leaf.on_event(e));  // 默认 false 才能让路由继续向父节点冒泡
}
