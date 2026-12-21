// test_generated_components.cpp —— 位置审查后填实的组件族（S11-S14）
#include <doctest.h>

#include <string>

#include "termchart/widget/form/button.hpp"
#include "termchart/widget/form/text_input.hpp"
#include "termchart/widget/form/form_group.hpp"

#include "termchart/backend/host/capability.hpp"
#include "termchart/backend/adapter/ansi/surface.hpp"
#include "termchart/backend/adapter/tk/tk_canvas.hpp"
#include "termchart/backend/adapter/web/dom_patch.hpp"
#include "termchart/backend/adapter/headless/matrix_runner.hpp"
#include "termchart/network/transport.hpp"
#include "termchart/plugin/discovery.hpp"
#include "termchart/util/polymorph/small_any.hpp"

using namespace termchart;

TEST_CASE("widget/components: 每个填实组件是可构建 Node IR 的真身") {
    kit::widget::form::ButtonComponent button(NodeHandle{1, 1});
    kit::widget::form::TextInputComponent input(NodeHandle{2, 1});
    kit::widget::form::FormGroupComponent flex(NodeHandle{3, 1});

    CHECK(std::string(kit::widget::form::ButtonComponent::registered_name()) == "button");
    CHECK(std::string(kit::widget::form::TextInputComponent::registered_name()) == "text_input");
    CHECK(std::string(kit::widget::form::FormGroupComponent::registered_name()) == "form_group");
    CHECK(button.handle() == NodeHandle{1, 1});

    widget::Node out;
    widget::BuildContext ctx;
    button.build(ctx, out);
    CHECK(out.role == widget::Role::Button);
    CHECK(out.label_source == widget::LabelSource::Text);

    // 不同组件的契约卡按人工语义表决定，不是千篇一律的空壳。
    CHECK(kit::widget::form::ButtonComponent::default_contract().tier == 'B');
    CHECK(kit::widget::form::FormGroupComponent::default_contract().tier == 'A');
    CHECK(std::string(kit::widget::form::FormGroupComponent::default_contract().containment) == "measure,hit,paint");
}

TEST_CASE("widget/components: 填实后的描述树产出唯一语义 Node IR") {
    kit::widget::form::ButtonComponent button(NodeHandle{31, 1});
    kit::widget::form::TextInputComponent input(NodeHandle{32, 1});

    widget::Node out;
    widget::BuildContext ctx;
    button.build(ctx, out);
    CHECK(out.children.size() == 1);
    CHECK(out.children[0].content == widget::ContentKind::Text);
    CHECK(out.role == widget::Role::Button);  // role 描述整个控件
    CHECK(out.children[0].content_version != 0);

    widget::Node input_node;
    input.build(ctx, input_node);
    CHECK(input_node.role == widget::Role::TextBox);
    CHECK(input_node.children.size() >= 1);  // 文本 + 光标 Fill
    CHECK(input_node.children[0].content == widget::ContentKind::Text);
    CHECK(input_node.content_version != 0);
}

TEST_CASE("S13/S14 端口组件：填实为真实组件，注册名与契约唯一") {
    kit::backend::host::CapabilityComponent capability(NodeHandle{10, 1});
    kit::backend::adapter::ansi::SurfaceComponent surface(NodeHandle{11, 1});
    kit::backend::adapter::tk::TkCanvasComponent canvas(NodeHandle{12, 1});
    kit::backend::adapter::web::DomPatchComponent dom_patch(NodeHandle{13, 1});
    kit::backend::adapter::headless::MatrixRunnerComponent runner(NodeHandle{14, 1});
    kit::network::TransportComponent transport(NodeHandle{15, 1});

    CHECK(std::string(kit::backend::host::CapabilityComponent::registered_name()) == "capability");
    CHECK(std::string(kit::backend::adapter::ansi::SurfaceComponent::registered_name()) == "surface");
    CHECK(std::string(kit::backend::adapter::web::DomPatchComponent::registered_name()) == "dom_patch");
    CHECK(std::string(kit::network::TransportComponent::registered_name()) == "transport");

    CHECK(capability.handle() == NodeHandle{10, 1});
    CHECK(capability.tier() == 'A');
    CHECK(surface.tier() == 'A');

    capability.reset_transient();
    canvas.reset_transient();
    dom_patch.reset_transient();
    runner.reset_transient();
    transport.reset_transient();
}
