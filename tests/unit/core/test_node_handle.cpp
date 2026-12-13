// test_node_handle.cpp —— 64 位代际句柄（S0.2）
//
// 这一组断言守的是"句柄唯一的失效语义"：**槽被回收后旧句柄必须失配**。
// 32 位 id 的做法在虚拟化列表里每秒数百次复用，几秒内就撞车；这里用
// 代际把"同一个槽"和"同一个节点"区分开。
#include <doctest.h>

#include <cstdint>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include "termchart/core/node_handle.hpp"

using termchart::kNullNode;
using termchart::NodeHandle;

TEST_CASE("core/node_handle: 空句柄是 index 0 且唯一无效值") {
    CHECK_FALSE(kNullNode.valid());
    CHECK_FALSE(static_cast<bool>(kNullNode));
    CHECK(kNullNode == NodeHandle{});

    // index 非 0 即有效，与 version 无关（version 只用于失配判断）。
    CHECK(NodeHandle{1, 0}.valid());
    CHECK(NodeHandle{1, 1}.valid());
    CHECK(static_cast<bool>(NodeHandle{7, 3}));
}

TEST_CASE("core/node_handle: 同槽不同代际不相等") {
    const NodeHandle a{5, 1};
    const NodeHandle b{5, 2};
    CHECK(a != b);
    CHECK(a == NodeHandle{5, 1});
    // 不同槽相同代际也不相等（不能只比 version）。
    CHECK(a != NodeHandle{6, 1});
}

TEST_CASE("core/node_handle: raw 打包可无损往返") {
    const std::vector<NodeHandle> samples{
        {1, 0}, {1, 1}, {0xFFFFFFFFu, 0xFFFFFFFFu}, {12345, 67890}, {2, 0x80000000u}};
    for (const NodeHandle& h : samples) {
        const std::uint64_t packed = h.raw();
        CHECK(packed == (static_cast<std::uint64_t>(h.index) << 32 | h.version));
        const NodeHandle back = NodeHandle::from_raw(packed);
        CHECK(back == h);
    }
    // 空句柄打包成 0：日志里"0"就是没有焦点，不必再多一个约定。
    CHECK(kNullNode.raw() == 0);
}

TEST_CASE("core/node_handle: 可作 unordered_set 键且代际不串桶") {
    std::unordered_set<NodeHandle> set;
    for (std::uint32_t v = 0; v < 8; ++v) {
        set.insert(NodeHandle{3, v});
    }
    CHECK(set.size() == 8);  // 同槽 8 个代际必须是 8 个不同键
    CHECK(set.count(NodeHandle{3, 5}) == 1);
    CHECK(set.count(NodeHandle{3, 9}) == 0);
    CHECK(set.count(kNullNode) == 0);
}

TEST_CASE("core/node_handle: 强类型——不能拿整数隐式构造") {
    // 编译期契约：NodeHandle 没有 int 构造，焦点链因此不会悄悄退回 32 位 id。
    CHECK(std::is_constructible_v<NodeHandle, std::uint32_t, std::uint32_t>);
    CHECK_FALSE(std::is_constructible_v<NodeHandle, std::uint32_t>);
    CHECK_FALSE(std::is_convertible_v<std::uint32_t, NodeHandle>);
}
