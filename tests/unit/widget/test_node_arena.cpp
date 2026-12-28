// test_node_arena.cpp —— 组件树所有权与生命周期（S3，规格 1.19.3–1.19.8）
//
// 这组测试守的是"为什么必须三条一起做"：块不搬迁保证一次调用栈内裸指针有效，
// 帧末销毁保证遍历中途不断链，跨帧句柄保证长期持有不悬空。任何一条退化，
// 虚拟化列表滚动时都会出现"焦点跳到别的行 / 偶发一条横线 / 悬空崩溃"。
#include <doctest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "termchart/widget/node_arena.hpp"

using namespace termchart;
using namespace termchart::widget;

namespace {

struct Recorder : DestroyObserver {
    std::vector<std::string> events;
    SubRect last_box;

    void record_old_box(NodeHandle h, SubRect box) noexcept override {
        last_box = box;
        events.push_back("old_box:" + std::to_string(h.index));
    }
    void reclaim_focus(NodeHandle h) noexcept override {
        events.push_back("focus:" + std::to_string(h.index));
    }
    void invalidate_intrinsic(NodeHandle h) noexcept override {
        events.push_back("intrinsic:" + std::to_string(h.index));
    }
    void a11y_removed(NodeHandle h, NodeHandle parent, std::uint32_t index) noexcept override {
        events.push_back("a11y:" + std::to_string(h.index) + ":p" +
                         std::to_string(parent.index) + ":i" + std::to_string(index));
    }
    void detach_from_parent(NodeHandle h, NodeHandle parent) noexcept override {
        events.push_back("detach:" + std::to_string(h.index) + ":p" +
                         std::to_string(parent.index));
    }
};

}  // namespace

TEST_CASE("widget/arena: 槽 0 保留、代际随回收递增、旧句柄不复活") {
    NodeArena arena;
    Widget a("a");
    Widget b("b");

    CHECK_FALSE(arena.adopt(nullptr, 1));
    const NodeHandle h1 = arena.adopt(&a, NodeArena::type_id<Widget>());
    REQUIRE(h1);
    CHECK(h1.index == 1);
    CHECK(arena.deref(h1) == &a);
    CHECK(arena.live_count() == 1);

    arena.queue_destroy(h1);
    CHECK(arena.pending_count() == 1);
    // 队列只是请求：帧末之前对象仍有效，遍历兄弟不会踩空。
    CHECK(arena.alive(h1));
    arena.flush_destroy();
    CHECK_FALSE(arena.alive(h1));
    CHECK(arena.deref(h1) == nullptr);
    CHECK(arena.live_count() == 0);

    const NodeHandle h2 = arena.adopt(&b, NodeArena::type_id<Widget>());
    CHECK(h2.index == h1.index);   // 槽复用
    CHECK(h2.version == h1.version + 1);
    CHECK(h1 != h2);
    CHECK(arena.deref(h1) == nullptr);  // 旧代句柄立即失效，不是 UB
    CHECK(arena.deref(h2) == &b);
}

TEST_CASE("widget/arena: 块不搬迁——存活节点地址跨多次分配稳定") {
    NodeArena arena;
    Widget first("first");
    const NodeHandle h = arena.adopt(&first, NodeArena::type_id<Widget>());
    Widget* stable = arena.deref(h);

    // Widget 禁止拷贝/移动（身份是地址），所以容器里必须放 unique_ptr。
    std::vector<std::unique_ptr<Widget>> crowd;
    crowd.reserve(NodeArena::kChunkSlots * 3);
    for (std::size_t i = 0; i < NodeArena::kChunkSlots * 3; ++i) {
        crowd.push_back(std::make_unique<Widget>("filler"));
        static_cast<void>(arena.adopt(crowd.back().get(), NodeArena::type_id<Widget>()));
    }
    CHECK(arena.deref(h) == stable);       // 指针没因扩容失效
    CHECK(stable == &first);
    CHECK(arena.live_count() == NodeArena::kChunkSlots * 3 + 1);
}

TEST_CASE("widget/arena: 销毁七步顺序（旧 box 在摘除前、焦点在归还前）") {
    NodeArena arena;
    Recorder rec;
    arena.set_observer(&rec);
    Widget parent("parent");
    Widget child("child");
    child.set_bounds({1, 2, 3, 4});

    const NodeHandle hp = arena.adopt(&parent, NodeArena::type_id<Widget>());
    const NodeHandle hc = arena.adopt(&child, NodeArena::type_id<Widget>(),
                                      kNullNode, hp, 2);
    arena.queue_destroy(hc);
    arena.flush_destroy(&rec);

    REQUIRE(rec.events.size() == 5);
    // 1→2：先标 dying 再取旧 box；old_box 必须早于 detach（否则 damage 漏残影）。
    CHECK(rec.events[0].rfind("old_box:", 0) == 0);
    CHECK(rec.events[1].rfind("focus:", 0) == 0);
    CHECK(rec.events[2].rfind("intrinsic:", 0) == 0);
    CHECK(rec.events[3] == "a11y:" + std::to_string(hc.index) + ":p" +
                            std::to_string(hp.index) + ":i2");
    CHECK(rec.events[4] == "detach:" + std::to_string(hc.index) + ":p" +
                            std::to_string(hp.index));
    // 旧 box 必须来自摘除前：与摘除前读到的 bounds 完全一致。
    CHECK(rec.last_box == child.bounds_sub());
}

TEST_CASE("widget/arena: owner 销毁时浮层同帧关闭（例外一）") {
    NodeArena arena;
    Recorder rec;
    Widget anchor("anchor");
    Widget overlay("overlay");
    const NodeHandle ha = arena.adopt(&anchor, NodeArena::type_id<Widget>());
    const NodeHandle ho = arena.adopt(&overlay, NodeArena::type_id<Widget>(), ha);

    CHECK(arena.alive(ho));
    arena.queue_destroy(ha);
    arena.flush_destroy(&rec);
    CHECK_FALSE(arena.alive(ha));
    CHECK_FALSE(arena.alive(ho));  // 不能留一帧"浮层挂在已消失的锚点上"
    // 子先父后：浮层的记录先出现。
    REQUIRE(rec.events.size() == 10);
    CHECK(rec.events[0].find(std::to_string(ho.index)) != std::string::npos);
}

TEST_CASE("widget/arena: 复用只换数据、句柄代际不变（S3.7）") {
    NodeArena arena;
    Widget a("a");
    Widget b("b");
    const NodeHandle h = arena.adopt(&a, NodeArena::type_id<Widget>());
    const std::size_t allocs = arena.alloc_count();

    REQUIRE(arena.reuse(h, &b));
    CHECK(arena.alloc_count() == allocs);       // 复用不是 release + alloc
    CHECK(arena.deref(h) == &b);
    CHECK(b.handle() == h);
    CHECK(arena.record(h)->version == h.version);
    CHECK(arena.record(h)->content_version == 1);  // 触发 intrinsic 重算
    CHECK(arena.alive(h));
    CHECK_FALSE(arena.reuse(kNullNode, &a));
}

TEST_CASE("widget/arena: deref_as 走 type id，不用 dynamic_cast（S3.6）") {
    struct Derived : Widget {
        explicit Derived(std::string id) : Widget(std::move(id)) {}
    };
    NodeArena arena;
    Widget base("base");
    Derived derived("derived");
    const NodeHandle hb = arena.adopt(&base, NodeArena::type_id<Widget>());
    const NodeHandle hd = arena.adopt(&derived, NodeArena::type_id<Derived>());

    CHECK(arena.deref_as<Widget>(hb) == &base);
    CHECK(arena.deref_as<Widget>(hd) == &derived);  // 单一继承可 static_cast
    CHECK(arena.deref_as<Derived>(hb) == nullptr);  // type id 不匹配
    CHECK(arena.deref_as<Derived>(hd) == &derived);
    CHECK(arena.deref_as<Derived>(kNullNode) == nullptr);
}

TEST_CASE("widget/arena: clear/reset 让旧句柄全部失效（例外二/三）") {
    NodeArena arena;
    Widget a("a");
    Widget b("b");
    const NodeHandle h1 = arena.adopt(&a, NodeArena::type_id<Widget>());
    arena.clear();
    CHECK_FALSE(arena.alive(h1));
    const NodeHandle h2 = arena.adopt(&b, NodeArena::type_id<Widget>());
    CHECK(h1 != h2);  // clear 推进了代际，旧句柄不能复活
    CHECK(arena.deref(h1) == nullptr);
    CHECK(arena.deref(h2) == &b);

    arena.reset();
    CHECK_FALSE(arena.alive(h2));
    CHECK(arena.alloc_count() == 0);
}

TEST_CASE("widget/arena: 滚动 100 次复用不涨 alloc（7.21 分配断言）") {
    NodeArena arena;
    constexpr std::size_t kVisible = 12;
    std::vector<std::unique_ptr<Widget>> rows;
    rows.reserve(kVisible);
    for (std::size_t i = 0; i < kVisible; ++i) {
        rows.push_back(std::make_unique<Widget>("row"));
    }
    std::vector<NodeHandle> handles;
    for (const auto& row : rows) {
        handles.push_back(arena.adopt(row.get(), NodeArena::type_id<Widget>()));
    }
    const std::size_t baseline = arena.alloc_count();

    for (int scroll = 0; scroll < 100; ++scroll) {
        // 每行被下一批数据复用：只改内容，句柄不变。
        for (std::size_t i = 0; i < kVisible; ++i) {
            CHECK(arena.reuse(handles[i], rows[i].get()));
        }
    }
    CHECK(arena.alloc_count() == baseline);
    CHECK(arena.alloc_count() <= (kVisible + 4) * 2);
}
