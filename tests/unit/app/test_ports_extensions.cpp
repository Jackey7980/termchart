// test_ports_extensions.cpp —— S13 端口层 / S14 扩展机制
#include <doctest.h>

#include <cstdint>

#include "termchart/app/extension/registry.hpp"
#include "termchart/backend/host/host.hpp"
#include "termchart/util/polymorph/type_id.hpp"

using namespace termchart;
using namespace termchart::app;

TEST_CASE("widget/ports: 两形态只在 owns_loop 不同") {
    backend::HeadlessHost embedded(0);
    CHECK(embedded.form() == backend::HostForm::Embedded);
    CHECK_FALSE(embedded.owns_loop());
    CHECK_FALSE(embedded.has(backend::CapabilityBit::Mouse));
    CHECK(std::string(backend::fallback_for(backend::CapabilityBit::Mouse)) ==
          "keyboard-navigation");

    int ticks = 0;
    embedded.run([&] { ++ticks; });
    CHECK(embedded.has_pending());
    embedded.pump();
    CHECK(ticks == 1);
    CHECK_FALSE(embedded.has_pending());
}

TEST_CASE("widget/ports: 能力面位运算与降级矩阵非空") {
    const std::uint8_t caps = static_cast<std::uint8_t>(backend::CapabilityBit::Color) |
                              static_cast<std::uint8_t>(backend::CapabilityBit::Cpr);
    backend::HeadlessHost host(caps);
    CHECK(host.has(backend::CapabilityBit::Color));
    CHECK(host.has(backend::CapabilityBit::Cpr));
    CHECK_FALSE(host.has(backend::CapabilityBit::Clipboard));
    CHECK_FALSE(backend::fallback_for(backend::CapabilityBit::Color).empty());
}

TEST_CASE("widget/ext: 无 RTTI 类型标识与小容器") {
    using namespace termchart::util::polymorph;
    CHECK(type_id<int>() == type_id<int>());
    CHECK(type_id<int>() != type_id<long>());
    TypedScalar any{std::int64_t{42}};
    CHECK(any.is<std::int64_t>());
    CHECK_FALSE(any.is<int>());
    CHECK(any.value() == 42);
}

TEST_CASE("widget/ext: 注册表显式初始化与 Layout 档抽检") {
    auto& registry = ExtensionRegistry::instance();
    registry.clear();
    CustomNodeSpec spec;
    spec.id = "demo.leaf";
    spec.tier = ExtensionTier::Leaf;
    spec.intrinsic = [] {
        termchart::layout::core::Intrinsic out;
        out.max_content_w = termchart::core::CellLength::cell(4);
        return out;
    };
    spec.fit = [](termchart::layout::core::Constraints c) {
        return termchart::layout::core::Size{c.min_w, c.min_h};
    };
    CHECK(registry.add(std::move(spec)));
    CHECK(registry.size() == 1);
    CHECK(registry.find("demo.leaf") != nullptr);
    CHECK_FALSE(registry.add(spec));  // 重复 id
    CHECK(registry.validate_layout(*registry.find("demo.leaf")));

    CustomNodeSpec broken;
    broken.id = "";
    CHECK_FALSE(registry.add(std::move(broken)));  // 空 id / 缺函数被拒
    registry.clear();
}
