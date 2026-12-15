// test_component.cpp —— 统一组件壳（S11.1）
#include <doctest.h>

#include <array>
#include <cstdint>

#include "termchart/widget/core/component.hpp"

using namespace termchart;
using namespace termchart::widget;

namespace {
constexpr NodeDesc make_leaf() {
    NodeDesc d{};
    d.type = NodeType::Text;
    d.key = "label";
    d.flags = kFlagVisible | kFlagEnabled;
    return d;
}
constexpr NodeDesc kLeaf = make_leaf();
}  // namespace

TEST_CASE("widget/core: 统一组件壳持有句柄/登记名/契约卡") {
    WidgetContract contract;
    contract.tier = 'A';
    contract.containment = "layout,paint";
    contract.role = Role::Button;
    contract.label_source = LabelSource::Text;

    termchart::widget::core::Component component(NodeHandle{7, 1}, "button", contract,
                              std::span<const NodeDesc>(&kLeaf, 1));
    CHECK(component.handle() == NodeHandle{7, 1});
    CHECK(component.registered_name() == "button");
    CHECK(component.contract().tier == 'A');
    CHECK(termchart::widget::core::valid_registered_name("button"));
    CHECK_FALSE(termchart::widget::core::valid_registered_name(""));
}

TEST_CASE("widget/core: build 委托 desc 驱动，瞬态可复位") {
    WidgetContract contract;
    contract.tier = 'A';
    contract.containment = "layout,paint";
    contract.role = Role::Button;
    contract.label_source = LabelSource::Text;
    termchart::widget::core::Component component(NodeHandle{7, 1}, "button", contract,
                              std::span<const NodeDesc>(&kLeaf, 1));

    Node out;
    BuildContext ctx;
    component.build(ctx, out);
    CHECK(out.role == Role::Button);
    CHECK(out.label_source == LabelSource::Text);
    REQUIRE(out.children.size() == 1);
    CHECK(out.children[0].content == ContentKind::Text);

    component.set_transient(0xFF);
    CHECK(component.transient() == 0xFF);
    component.reset_transient();
    CHECK(component.transient() == 0);
}
