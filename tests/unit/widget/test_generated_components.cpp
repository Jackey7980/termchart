// test_generated_components.cpp —— 机读清单驱动的组件族（S11-S14）
#include <doctest.h>

#include <string>

#include "termchart/widget/form/button.hpp"
#include "termchart/widget/form/text_input.hpp"
#include "termchart/widget/layout/flex.hpp"

#include "termchart/backend/host/capability.hpp"
#include "termchart/backend/adapter/ansi/sgr.hpp"
#include "termchart/backend/adapter/tk/tk_canvas.hpp"
#include "termchart/backend/adapter/web/dom_patch.hpp"
#include "termchart/backend/adapter/png/png_encode.hpp"
#include "termchart/backend/adapter/headless/matrix_runner.hpp"
#include "termchart/backend/web/transport.hpp"
#include "termchart/plugin/discovery.hpp"
#include "termchart/util/polymorph/small_any.hpp"

using namespace termchart;

TEST_CASE("widget/generated: 每个组件是组合式真身，可构建 Node IR") {
    kit::widget::form::ButtonComponent button(NodeHandle{1, 1});
    kit::widget::form::TextInputComponent input(NodeHandle{2, 1});
    kit::widget::layout::FlexComponent flex(NodeHandle{3, 1});

    CHECK(std::string(kit::widget::form::ButtonComponent::registered_name()) == "button");
    CHECK(std::string(kit::widget::form::TextInputComponent::registered_name()) == "text_input");
    CHECK(std::string(kit::widget::layout::FlexComponent::registered_name()) == "flex");
    CHECK(button.handle() == NodeHandle{1, 1});

    widget::Node out;
    widget::BuildContext ctx;
    button.build(ctx, out);
    CHECK(out.role == widget::Role::Button);
    CHECK(out.label_source == widget::LabelSource::ChildrenText);

    // 不同组件的默认契约卡按分组推导，不是千篇一律的空壳。
    CHECK(kit::widget::form::ButtonComponent::default_contract().tier == 'B');
    CHECK(kit::widget::layout::FlexComponent::default_contract().tier == 'A');
    CHECK(std::string(kit::widget::layout::FlexComponent::default_contract().containment) == "layout,paint");
}

TEST_CASE("widget/generated: 填实后的描述树产出非空语义 Node IR") {
    kit::widget::form::ButtonComponent button(NodeHandle{31, 1});
    kit::widget::form::TextInputComponent input(NodeHandle{32, 1});

    widget::Node out;
    widget::BuildContext ctx;
    button.build(ctx, out);
    CHECK(out.role == widget::Role::Button);
    CHECK(out.children.size() == 1);  // 壳把描述树转成一个子节点
    CHECK(out.children[0].content == widget::ContentKind::Text);  // 内容节点真身
    CHECK(out.children[0].content_version != 0);  // 结构指纹非空壳

    widget::Node input_node;
    input.build(ctx, input_node);
    CHECK(input_node.children.size() == 1);
    CHECK(input_node.children[0].role == kit::widget::form::TextInputComponent::default_contract().role);
    CHECK(input_node.children[0].content_version != 0);
}

TEST_CASE("S13/S14 端口组件：零 widget 依赖的端口壳") {
    kit::backend::host::CapabilityComponent capability(NodeHandle{10, 1});
    kit::backend::adapter::ansi::SgrComponent sgr(NodeHandle{11, 1});
    kit::backend::adapter::tk::TkCanvasComponent canvas(NodeHandle{12, 1});
    kit::backend::adapter::web::DomPatchComponent dom_patch(NodeHandle{13, 1});
    kit::backend::adapter::png::PngEncodeComponent png(NodeHandle{14, 1});
    kit::backend::adapter::headless::MatrixRunnerComponent runner(NodeHandle{15, 1});
    kit::backend::web::TransportComponent transport(NodeHandle{16, 1});
    kit::plugin::DiscoveryComponent discovery(NodeHandle{17, 1});
    kit::util::polymorph::SmallAnyComponent small_any(NodeHandle{18, 1});

    CHECK(std::string(kit::backend::host::CapabilityComponent::registered_name()) == "capability");
    CHECK(std::string(kit::backend::adapter::ansi::SgrComponent::registered_name()) == "sgr");
    CHECK(std::string(kit::backend::adapter::tk::TkCanvasComponent::registered_name()) == "tk_canvas");
    CHECK(std::string(kit::backend::adapter::web::DomPatchComponent::registered_name()) == "dom_patch");
    CHECK(std::string(kit::backend::adapter::png::PngEncodeComponent::registered_name()) == "png_encode");
    CHECK(std::string(kit::backend::adapter::headless::MatrixRunnerComponent::registered_name()) == "matrix_runner");
    CHECK(std::string(kit::backend::web::TransportComponent::registered_name()) == "transport");
    CHECK(std::string(kit::plugin::DiscoveryComponent::registered_name()) == "discovery");
    CHECK(std::string(kit::util::polymorph::SmallAnyComponent::registered_name()) == "small_any");

    CHECK(capability.handle() == NodeHandle{10, 1});
    CHECK(small_any.handle() == NodeHandle{18, 1});
    CHECK(std::string(kit::backend::adapter::ansi::SgrComponent::concept_tag()) == "C-08 C-09");
    CHECK(kit::backend::adapter::ansi::SgrComponent::capabilities() == 0x1F);
    CHECK(sgr.has(0x01));  // Color
    CHECK(std::string(kit::backend::adapter::ansi::SgrComponent::fallback()) == "sgr-bold-reverse");
    CHECK(std::string(kit::backend::adapter::png::PngEncodeComponent::endpoint()) == "png");
    CHECK(sgr.state() == kit::backend::adapter::ansi::SgrComponent::State::Unbound);
    sgr.activate();
    CHECK(sgr.state() == kit::backend::adapter::ansi::SgrComponent::State::Active);
    sgr.degrade();
    CHECK(sgr.state() == kit::backend::adapter::ansi::SgrComponent::State::Degraded);
    sgr.reset_transient();
    CHECK(sgr.state() == kit::backend::adapter::ansi::SgrComponent::State::Unbound);
    capability.reset_transient();
    sgr.reset_transient();
    CHECK(canvas.handle() == NodeHandle{12, 1});
    CHECK(dom_patch.handle() == NodeHandle{13, 1});
    CHECK(png.handle() == NodeHandle{14, 1});
    CHECK(runner.handle() == NodeHandle{15, 1});
    CHECK(transport.handle() == NodeHandle{16, 1});
    CHECK(discovery.handle() == NodeHandle{17, 1});
}
