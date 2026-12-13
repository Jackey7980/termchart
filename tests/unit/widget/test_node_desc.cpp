// test_node_desc.cpp —— 结构描述语言与组件构成模型（S6，规格 1.22.5–1.22.9 / 3.0.9–3.0.13）
//
// 16 条不变式是这套设计的密度所在：字段之间不许违反的关系全部编译期可判，
// 错的结构描述根本进不了 build()。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <sstream>
#include <string>
#include <type_traits>

#include "termchart/widget/composite_widget.hpp"
#include "termchart/widget/element.hpp"
#include "termchart/widget/node_desc.hpp"

using namespace termchart;
using namespace termchart::widget;

namespace {

NodeDesc leaf(NodeType t = NodeType::Text, std::string_view key = "leaf") {
    NodeDesc d{};
    d.type = t;
    d.key = key;
    d.flags = kFlagVisible | kFlagEnabled | kFlagPointerEvents;
    return d;
}
NodeDesc container(NodeType t, std::span<const NodeDesc> kids) {
    NodeDesc d{};
    d.type = t;
    d.flags = kFlagVisible | kFlagEnabled | kFlagPointerEvents;
    d.children = kids;
    return d;
}

// consteval 工厂的实参必须在静态存储期：局部 constexpr 数组的地址不是常量表达式。
constexpr NodeDesc const_leaf() {
    NodeDesc d{};
    d.type = NodeType::Text;
    d.flags = kFlagVisible | kFlagEnabled;
    d.key = "leaf";
    return d;
}
constexpr NodeDesc kConstKids[1]{const_leaf()};
constexpr NodeDesc kConstTree = make_column(kConstKids, "root");
static_assert(valid_desc(kConstTree));

}  // namespace

TEST_CASE("widget/desc: 14 元语与 flags 封闭集合") {
    static_assert(kPrimitiveCount == 14);
    static_assert(static_cast<std::uint8_t>(NodeType::Slot) == 7);
    static_assert(static_cast<std::uint8_t>(NodeType::Overlay) == 13);
    for (std::uint8_t i = 0; i < kPrimitiveCount; ++i) {
        const auto t = static_cast<NodeType>(i);
        CHECK(is_layout(t) != is_content(t));  // 两类互斥且完备
    }
    CHECK(has_flag(leaf(), kFlagVisible));
    CHECK_FALSE(has_flag(leaf(), kFlagFocusable));
}

TEST_CASE("widget/desc: 16 条不变式逐条守（编译期可判的 14 条）") {
    const NodeDesc text = leaf();
    const std::array<NodeDesc, 1> one{text};

    // #1 Slot 无 key
    NodeDesc d = leaf(NodeType::Slot, "");
    CHECK_FALSE(valid_desc(d));
    // #2 Scroll 不是恰好 1 子
    CHECK_FALSE(valid_desc(container(NodeType::Scroll, std::span<const NodeDesc>())));
    CHECK(valid_desc(container(NodeType::Scroll, std::span<const NodeDesc>(one))));
    // #3 Stack gap 必须为 0
    d = container(NodeType::Stack, std::span<const NodeDesc>(one));
    d.gap = termchart::core::CellLength::cell(1);
    CHECK_FALSE(valid_desc(d));
    // #4 Grid 列跨度越界
    d = container(NodeType::Grid, std::span<const NodeDesc>(one));
    d.grid_columns = 2;
    d.grid_col_span = 3;
    CHECK_FALSE(valid_desc(d));
    // #5 内容节点不许带 children
    d = text;
    d.children = std::span<const NodeDesc>(one);
    CHECK_FALSE(valid_desc(d));
    // #6 容器不许空
    CHECK_FALSE(valid_desc(container(NodeType::Row, std::span<const NodeDesc>())));
    // #8 min > max
    d = container(NodeType::Row, std::span<const NodeDesc>(one));
    d.width.min = termchart::core::CellLength::cell(10);
    d.width.max = termchart::core::CellLength::cell(2);
    CHECK_FALSE(valid_desc(d));
    // #9 文本专有标志不得出现在别处
    d = container(NodeType::Row, std::span<const NodeDesc>(one));
    d.flags |= kFlagEllipsis;
    CHECK_FALSE(valid_desc(d));
    // #11 可聚焦必须有 role
    d = leaf();
    d.flags |= kFlagFocusable;
    CHECK_FALSE(valid_desc(d));
    d.a11y.role = Role::Button;
    CHECK(valid_desc(d));
    // #13 bind 与 data 互斥
    d = leaf();
    d.bind = 7;
    d.data = "x";
    CHECK_FALSE(valid_desc(d));
    // #15 tab_order != 0 必须可聚焦
    d = leaf();
    d.a11y.role = Role::Button;
    d.tab_order = 1;
    CHECK_FALSE(valid_desc(d));
    // #7 margin/gap 叠加取 max 不求和
    using termchart::core::CellLength;
    CHECK(effective_gap(CellLength::cell(1), CellLength::cell(2), CellLength::cell(3)) ==
          CellLength::cell(3));
}

TEST_CASE("widget/desc: #14 同作用域 key 唯一，不同分支可同名") {
    const NodeDesc a = leaf(NodeType::Text, "same");
    const NodeDesc b = leaf(NodeType::Text, "same");
    const std::array<NodeDesc, 2> dup{a, b};
    CHECK_FALSE(valid_desc(container(NodeType::Row, std::span<const NodeDesc>(dup))));

    const std::array<NodeDesc, 1> branch_a{a};
    const std::array<NodeDesc, 1> branch_b{b};
    const std::array<NodeDesc, 2> row{container(NodeType::Column, std::span<const NodeDesc>(branch_a)),
                                      container(NodeType::Column, std::span<const NodeDesc>(branch_b))};
    CHECK(valid_desc(container(NodeType::Row, std::span<const NodeDesc>(row))));
}

TEST_CASE("widget/desc: #12 Overlay 只能在根或 Slot 内") {
    const NodeDesc overlay = leaf(NodeType::Overlay, "o");
    const std::array<NodeDesc, 1> kids{overlay};
    CHECK(valid_tree(overlay, true));
    CHECK_FALSE(valid_tree(overlay, false));
    NodeDesc slot = container(NodeType::Slot, std::span<const NodeDesc>(kids));
    slot.key = "anchor";  // #1：Slot 必须能被引用
    CHECK(valid_tree(slot, false));  // 根下 Slot 内的 Overlay 合法
}

TEST_CASE("widget/desc: 指纹只看结构，样式与几何不入") {
    const NodeDesc base = leaf();
    NodeDesc styled = base;
    styled.cls = "brand-accent";
    styled.test_id = "changed-id";
    styled.padding.left = termchart::core::CellLength::cell(3);
    styled.gap = termchart::core::CellLength::cell(2);
    CHECK(fingerprint(base) == fingerprint(styled));  // 改样式不需要 relock golden

    NodeDesc structural = base;
    structural.key = "other";
    CHECK(fingerprint(base) != fingerprint(structural));
    structural = base;
    structural.flags |= kFlagFocusable;
    CHECK(fingerprint(base) != fingerprint(structural));

    const std::array<NodeDesc, 1> a{base};
    const std::array<NodeDesc, 1> b{styled};
    CHECK(fingerprint(container(NodeType::Row, std::span<const NodeDesc>(a))) ==
          fingerprint(container(NodeType::Row, std::span<const NodeDesc>(b))));
}

TEST_CASE("widget/desc: consteval 工厂 + dump 缩进树") {
    std::ostringstream os;
    dump(os, kConstTree);
    const std::string text = os.str();
    CHECK(text.find("key=root") != std::string::npos);
    CHECK(text.find("key=leaf") != std::string::npos);
    CHECK(text.find("  ") != std::string::npos);  // 子层缩进
}

TEST_CASE("widget/desc: 契约卡 13 字段与档位规则") {
    WidgetContract a;
    a.tier = 'A';
    a.containment = "layout,paint";
    CHECK(valid_contract(a));  // 容器必须 layout + paint

    WidgetContract b;
    b.tier = 'B';
    CHECK_FALSE(valid_contract(b));  // B 档必须 measure + hit
    b.has_measure = true;
    b.has_hit = true;
    b.role = Role::Button;
    CHECK_FALSE(valid_contract(b));  // 有 role 必须有可读名来源
    b.label_source = LabelSource::Text;
    CHECK(valid_contract(b));

    WidgetContract c;
    c.tier = 'C';
    c.budget = 2000;
    CHECK_FALSE(valid_contract(c));  // 叶子必须 contain:size
    c.containment = "size";
    CHECK(valid_contract(c));
}

TEST_CASE("widget/element: 唯一基类继承深度为 1；状态七位可导出") {
    static_assert(std::is_base_of_v<Element, CompositeWidget>);
    static_assert(!std::is_base_of_v<CompositeWidget, Element>);
    CHECK(state_name(kStateDisabled) == "disabled");
    CHECK(state_name(kStateFocusWithin) == "focus-within");
    CHECK(propagates_down(kStateDisabled));
    CHECK(propagates_down(kStateFocusWithin));
    CHECK_FALSE(propagates_down(kStateHover));  // hover/pressed 不传播
    CHECK_FALSE(propagates_down(kStatePressed));
}

TEST_CASE("widget/composite: 驱动 desc、状态向下传播、瞬态可复位") {
    const NodeDesc text = leaf();
    const std::array<NodeDesc, 1> kids{text};
    const NodeDesc root = container(NodeType::Row, std::span<const NodeDesc>(kids));

    WidgetContract contract;
    contract.tier = 'A';
    contract.containment = "layout,paint";
    contract.role = Role::Group;
    contract.label_source = LabelSource::ChildrenText;

    CompositeWidget widget(NodeHandle{1, 1}, std::span<const NodeDesc>(&root, 1), contract);
    CHECK(widget.validate());
    CHECK(widget.contract().tier == 'A');

    Node out;
    BuildContext ctx;
    ctx.inherited_state = kStateHover;
    widget.build(ctx, out);
    REQUIRE(out.children.size() == 1);
    CHECK((out.state & kStateHover) != 0);
    CHECK((out.children[0].state & kStateHover) != 0);  // 只有可向下传播的位才继承
    CHECK(out.content_version == static_cast<std::uint32_t>(fingerprint(root)));

    std::ostringstream os;
    dump_node(os, out);
    CHECK(os.str().find("content=") != std::string::npos);

    CHECK(widget.hit(Point{1, 1}) == &widget);  // pointer-events 打开
    NodeDesc no_hit = root;
    no_hit.flags &= static_cast<std::uint16_t>(~kFlagPointerEvents);
    CompositeWidget deco(NodeHandle{2, 1}, std::span<const NodeDesc>(&no_hit, 1), contract);
    CHECK(deco.hit(Point{1, 1}) == nullptr);  // 装饰层不吃命中
}
