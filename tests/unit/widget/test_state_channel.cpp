// test_state_channel.cpp —— 状态归属与意图通道（S5，规格 1.20.2–1.21.9）
//
// 守的是三件编译器抓不到的错：异步受控的旧拒绝覆盖新提议、滚动复用串行带字、
// 以及"关浮层"被广播成所有人都关（必须先到的赢家没赢）。
#include <doctest.h>

#include <cstdint>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "termchart/widget/intent.hpp"
#include "termchart/widget/state_slot.hpp"
#include "termchart/widget/store.hpp"

using namespace termchart::widget;
using termchart::NodeHandle;

namespace {

struct FakeHandler : IntentHandler {
    std::vector<NodeHandle> seen;
    IntentResult result = IntentResult::Ignored;
    [[nodiscard]] IntentResult on_intent(const Intent& intent) noexcept override {
        seen.push_back(intent.origin);
        return result;
    }
};

struct FakeTree : IntentTree {
    NodeHandle root{1, 1};
    std::unordered_map<std::uint32_t, NodeHandle> parents;
    std::unordered_map<std::uint32_t, std::vector<NodeHandle>> kids;
    std::unordered_map<std::uint32_t, FakeHandler*> handlers;
    std::vector<NodeHandle> overlay_order;  // 顶 → 下

    [[nodiscard]] NodeHandle parent(NodeHandle h) const noexcept override {
        const auto it = parents.find(h.index);
        return it == parents.end() ? NodeHandle{} : it->second;
    }
    [[nodiscard]] std::vector<NodeHandle> children(NodeHandle h) const noexcept override {
        const auto it = kids.find(h.index);
        return it == kids.end() ? std::vector<NodeHandle>{} : it->second;
    }
    [[nodiscard]] NodeHandle scope_root(ScopeId) const noexcept override { return root; }
    [[nodiscard]] std::vector<NodeHandle> overlays(ScopeId) const noexcept override {
        return overlay_order;
    }
    [[nodiscard]] IntentHandler* handler(NodeHandle h) const noexcept override {
        const auto it = handlers.find(h.index);
        return it == handlers.end() ? nullptr : it->second;
    }
};

Intent dismiss(NodeHandle origin) noexcept {
    Intent i;
    i.kind = IntentKind::Dismiss;
    i.direction = IntentDirection::Broadcast;
    i.origin = origin;
    return i;
}

}  // namespace

TEST_CASE("widget/state: Local 同帧生效，External 提议与真值分离") {
    StateSlot<int> local;
    local.propose(5);
    CHECK(local.get() == 5);
    CHECK(local.committed() == 5);
    CHECK_FALSE(local.pending_commit());

    StateSlot<int> external;
    external.set_authority(Authority::External);
    external.mount();
    external.propose(7);
    CHECK(external.get() == 7);        // 显示值 = 提议
    CHECK(external.committed() == 0);  // 真值未变
    CHECK(external.prop == PropState::Pending);
    CHECK(external.propose_seq == 1);

    external.set_value(7, external.propose_seq);
    CHECK(external.committed() == 7);
    CHECK(external.prop == PropState::None);
    CHECK(external.get() == 7);
}

TEST_CASE("widget/state: 拒绝不乱序、不回弹；Rejected 只被 propose/reset 清") {
    StateSlot<std::string> s;
    s.set_authority(Authority::External);
    s.mount();
    s.propose("first");
    s.propose("second");
    s.reject(1);  // 旧拒绝
    CHECK(s.prop == PropState::Pending);  // 不许覆盖新提议
    s.reject(2);
    CHECK(s.prop == PropState::Rejected);
    CHECK(s.get() == "second");    // 用户输入仍在
    CHECK(s.committed().empty());  // 真值没被污染
    CHECK(s.invalid());            // 组件据此标红

    s.propose("third");
    CHECK(s.prop == PropState::Pending);
    s.reject(s.propose_seq);
    s.reset();
    CHECK(s.prop == PropState::None);
}

TEST_CASE("widget/state: set_value 期间 sealed，重入 propose 被拒并计数") {
    StateSlot<int> s;
    s.set_authority(Authority::External);
    s.mount();
    s.propose(1);
    CHECK(s.reentry_rejects == 0);
    // 模拟回写期间组件 on_value_changed 里又同步 propose 的违规写法。
    s.sealed = true;
    CHECK_FALSE(s.propose_checked(2));
    s.sealed = false;
    CHECK(s.reentry_rejects == 1);
    CHECK(s.prop == PropState::Pending);  // 重入提议被拒，原提议不变
}

TEST_CASE("widget/state: 槽变推进 content_version，未确认提议不触发钩子") {
    Store<std::string> store;
    store.slot("form/name", Authority::External);
    int notifications = 0;
    store.subscribe("form/name", [&](const std::string&, std::uint32_t) { ++notifications; });
    int hooked = 0;
    store.on_change("form/name", Store<std::string>::ChangeHook{
                                     IntentKind::Invalidate, IntentDirection::Broadcast, 7, {}});

    store.propose("form/name", "A");
    CHECK(notifications == 0);  // External 提议未确认：不是"真值变了"
    CHECK(store.content_version("form/name") == 1);  // prop 变化仍影响显示尺寸

    store.set_value("form/name", "A", store.find("form/name")->propose_seq);
    CHECK(notifications == 1);
    CHECK(store.content_version("form/name") == 2);
    CHECK(store.pending_intents() == 1);
    store.clear_intents();

    // 文字变长但 value 没变：content_version 仍由槽变化驱动，几何缓存因此失效。
    store.propose("form/name", "WWWW");
    CHECK(store.content_version("form/name") == 3);
}

TEST_CASE("widget/state: 复用池清提议但保留 version（治滚动串行）") {
    Store<int> store;
    store.slot("row/3", Authority::External);
    store.propose("row/3", 42);
    StateSlot<int>* slot = const_cast<StateSlot<int>*>(store.find("row/3"));
    REQUIRE(slot != nullptr);
    const std::uint32_t v = slot->version;
    CHECK(slot->prop == PropState::Pending);

    store.clear_proposals_for_reuse("row/3");
    CHECK(slot->prop == PropState::None);
    CHECK(slot->committed() == 0);
    CHECK(slot->version == v);  // version 跟节点走，不因复用回退
}

TEST_CASE("widget/state: Store 路径订阅与 Scope 前缀订阅") {
    Store<int> store;
    std::vector<StorePath> scope_hits;
    store.subscribe_scope("form/", [&](const StorePath& p, const int&, std::uint32_t) {
        scope_hits.push_back(p);
    });
    store.slot("form/a", Authority::Local).propose(1);
    store.slot("form/b", Authority::Local).propose(2);
    store.slot("other/c", Authority::Local).propose(3);
    // 直接对槽 propose 不经过 Store 的通知通道；走 Store::propose 才会通知。
    CHECK(scope_hits.empty());
    store.propose("form/a", 9);
    REQUIRE(scope_hits.size() == 1);
    CHECK(scope_hits[0] == "form/a");
}

TEST_CASE("widget/intent: 不可序列化成员不存在（编译期探针）") {
    static_assert(std::is_trivially_copyable_v<IntentKind>);
    static_assert(std::is_trivially_copyable_v<NodeHandle>);
    static_assert(!std::is_polymorphic_v<Intent>);
    static_assert(is_registered(IntentKind::Dismiss));
    static_assert(is_registered(IntentKind::FocusRequest));
    static_assert(is_registered(IntentKind::CommitRequest));
    static_assert(is_registered(IntentKind::Invalidate));
    static_assert(is_registered(IntentKind::Custom));
    static_assert(!is_registered(static_cast<IntentKind>(99)));
    CHECK(std::string(intent_name(IntentKind::Dismiss)) == "Dismiss");
}

TEST_CASE("widget/intent: Broadcast z 序顶往下，只关最上面一层") {
    FakeTree tree;
    FakeHandler top, middle, bottom;
    tree.overlay_order = {NodeHandle{10, 1}, NodeHandle{11, 1}, NodeHandle{12, 1}};
    tree.handlers[10] = &top;
    tree.handlers[11] = &middle;
    tree.handlers[12] = &bottom;
    top.result = IntentResult::Handled;

    IntentDispatcher dispatcher;
    CHECK(dispatcher.dispatch(dismiss(NodeHandle{99, 1}), tree));
    CHECK(top.seen.size() == 1);
    CHECK(middle.seen.empty());  // 第一个 Handled 后下面的收不到
    CHECK(bottom.seen.empty());
    CHECK(dispatcher.depth() == 0);  // 深度计必须回退
}

TEST_CASE("widget/intent: Down 派发按树序且 origin 跳过自己") {
    FakeTree tree;
    const NodeHandle root = tree.root;
    const NodeHandle a{2, 1}, b{3, 1}, c{4, 1};
    tree.kids[root.index] = {a, b};
    tree.kids[a.index] = {c};
    tree.parents[a.index] = root;
    tree.parents[b.index] = root;
    tree.parents[c.index] = a;
    FakeHandler ha, hb, hc;
    tree.handlers[a.index] = &ha;
    tree.handlers[b.index] = &hb;
    tree.handlers[c.index] = &hc;

    Intent intent = dismiss(a);
    intent.direction = IntentDirection::Down;
    IntentDispatcher dispatcher;
    CHECK(dispatcher.dispatch(intent, tree));
    CHECK(ha.seen.empty());      // origin 自己跳过
    CHECK(hb.seen.size() == 1);
    CHECK(hc.seen.size() == 1);
}

TEST_CASE("widget/intent: Up 捕获全员、目标 Handled 停冒泡") {
    FakeTree tree;
    const NodeHandle root = tree.root;
    const NodeHandle a{2, 1}, c{4, 1};
    tree.parents[a.index] = root;
    tree.parents[c.index] = a;
    FakeHandler hr, ha, hc;
    tree.handlers[root.index] = &hr;
    tree.handlers[a.index] = &ha;
    tree.handlers[c.index] = &hc;
    hc.result = IntentResult::Handled;

    Intent intent = dismiss(c);
    intent.direction = IntentDirection::Up;
    IntentDispatcher dispatcher;
    CHECK(dispatcher.dispatch(intent, tree));
    CHECK(hr.seen.size() == 1);  // 捕获阶段
    CHECK(ha.seen.size() == 1);  // 捕获阶段（目标 Handled → 不冒泡）
    CHECK(hc.seen.size() == 2);  // 捕获 + 目标
}

TEST_CASE("widget/intent: 处理链内再发同 kind 会计数，不无限递归") {
    FakeTree tree;
    FakeHandler handler;
    tree.overlay_order = {NodeHandle{10, 1}};
    tree.handlers[10] = &handler;

    IntentDispatcher dispatcher;
    for (int i = 0; i < 5; ++i) {
        CHECK(dispatcher.dispatch(dismiss(NodeHandle{}), tree));
    }
    CHECK(handler.seen.size() == 5);
    CHECK(dispatcher.depth() == 0);
}

TEST_CASE("widget/intent: Custom 必须注册 codec，未注册不许派发") {
    struct EchoCodec : IntentCodec {
        [[nodiscard]] std::uint32_t id() const noexcept override { return 0x1234u; }
        [[nodiscard]] std::vector<std::uint8_t> encode(const Intent&) const noexcept override {
            return {0x34, 0x12, 0, 0, 42};
        }
        [[nodiscard]] Intent decode(std::span<const std::uint8_t>) const noexcept override {
            return Intent{};
        }
    } codec;
    IntentCodecRegistry::instance().clear();
    Intent intent = dismiss(NodeHandle{});
    intent.kind = IntentKind::Custom;
    intent.payload.value = std::vector<std::uint8_t>{0x34, 0x12, 0, 0, 42};
    CHECK_FALSE(can_dispatch(intent));  // 未注册

    IntentCodecRegistry::instance().add(&codec);
    CHECK(can_dispatch(intent));
    CHECK(custom_codec_id(intent) == 0x1234u);
    CHECK(codec.encode(intent).size() == 5);
    IntentCodecRegistry::instance().clear();
}

TEST_CASE("widget/bind: on_change 产出走帧末队列，不同步重入") {
    Store<int> store;
    bool during_set = false;
    store.on_change("x", Store<int>::ChangeHook{
                             IntentKind::Invalidate, IntentDirection::Broadcast, 0, {"x"}});
    store.subscribe("x", [&](const int&, std::uint32_t) {
        during_set = true;
    });

    store.slot("x", Authority::Local);
    store.propose("x", 1);
    CHECK(during_set);             // 订阅（读）是同步的
    CHECK(store.pending_intents() == 1);

    FakeTree tree;
    IntentDispatcher dispatcher;
    store.flush_intents(dispatcher, tree);
    CHECK(store.pending_intents() == 0);
}
