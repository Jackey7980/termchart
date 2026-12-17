// test_generated_components.cpp —— 机读清单驱动的组件族（S11-S14）
#include <doctest.h>

#include <string>

#include "termchart/widget/form/button.hpp"
#include "termchart/widget/form/text_input.hpp"
#include "termchart/widget/layout/flex.hpp"

using namespace termchart;

TEST_CASE("widget/generated: 每个组件是组合式真身，可构建 Node IR") {
    gen_widget::gen_form::ButtonComponent button(NodeHandle{1, 1});
    gen_widget::gen_form::TextInputComponent input(NodeHandle{2, 1});
    gen_widget::gen_layout::FlexComponent flex(NodeHandle{3, 1});

    CHECK(std::string(gen_widget::gen_form::ButtonComponent::registered_name()) == "button");
    CHECK(std::string(gen_widget::gen_form::TextInputComponent::registered_name()) == "text_input");
    CHECK(std::string(gen_widget::gen_layout::FlexComponent::registered_name()) == "flex");
    CHECK(button.handle() == NodeHandle{1, 1});

    widget::Node out;
    widget::BuildContext ctx;
    button.build(ctx, out);
    CHECK(out.role == widget::Role::Button);
    CHECK(out.label_source == widget::LabelSource::ChildrenText);

    // 不同组件的默认契约卡按分组推导，不是千篇一律的空壳。
    CHECK(gen_widget::gen_form::ButtonComponent::default_contract().tier == 'B');
    CHECK(gen_widget::gen_layout::FlexComponent::default_contract().tier == 'A');
    CHECK(std::string(gen_widget::gen_layout::FlexComponent::default_contract().containment) == "layout,paint");
}
