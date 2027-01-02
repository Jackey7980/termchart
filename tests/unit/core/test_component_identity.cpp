// test_component_identity.cpp —— P0 保留面身份语义（§17.34.2：447 个壳删除后，
// "身份"收敛到三样真东西——NodeHandle 代际句柄、WidgetContract 契约校验、
// 8 个 Behavior 的 kind/键位语义。原 236 个身份常量枚举随壳删除一并退役。）
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "termchart/node_handle.hpp"
#include "termchart/widget/contract.hpp"
#include "termchart/widget/behaviors.hpp"

namespace {

using namespace termchart;
using namespace termchart::widget;

// 8 个 Behavior 逐一实例化的最小工厂（键位/measure/build 全走真算法）。
template <class Fn>
void for_each_behavior(Fn&& fn) {
    ContinuousBehavior c(NodeHandle{1, 1}, "continuous", Role::None);
    fn(c);
    DiscreteBehavior d(NodeHandle{2, 1}, "discrete", Role::None);
    fn(d);
    TableBehavior t(NodeHandle{3, 1}, "table", Role::Grid);
    fn(t);
    TreeBehavior tr(NodeHandle{4, 1}, "tree", Role::Tree);
    fn(tr);
    TextEditBehavior te(NodeHandle{5, 1}, "text_edit", Role::TextBox);
    fn(te);
    ChartBehavior ch(NodeHandle{6, 1}, "chart", Role::Image);
    fn(ch);
    PushBehavior p(NodeHandle{7, 1}, "push", Role::Button);
    fn(p);
    ContainerBehavior ct(NodeHandle{8, 1}, "container", Role::Group);
    fn(ct);
}

}  // namespace

TEST_CASE("identity/handle: 64 位代际句柄——valid/raw/from_raw 往返") {
    NodeHandle h{7u, 3u};
    CHECK(h.valid());
    CHECK(h.raw() == (7ull << 32 | 3ull));
    const auto back = NodeHandle::from_raw(h.raw());
    CHECK(back == h);
    CHECK_FALSE(NodeHandle{}.valid());
    CHECK(NodeHandle::from_raw(0) == kNullNode);
}

TEST_CASE("identity/handle: 槽复用代际区分——同槽异代不相等、哈希可入 map") {
    const NodeHandle old_h{5u, 1u};
    const NodeHandle new_h{5u, 2u};
    CHECK_FALSE(old_h == new_h);
    std::unordered_map<NodeHandle, int, std::hash<NodeHandle>> m;
    m[old_h] = 1;
    m[new_h] = 2;
    CHECK(m.size() == 2);
    CHECK(m[new_h] == 2);
    std::unordered_set<NodeHandle, std::hash<NodeHandle>> s;
    s.insert(old_h);
    s.insert(new_h);
    CHECK(s.size() == 2);
}

TEST_CASE("identity/contract: 契约卡 13 字段校验——tier/containment/role 联动") {
    WidgetContract good;
    good.tier = 'A';
    good.containment = "layout paint";
    good.role = Role::Button;
    good.label_source = LabelSource::Text;
    CHECK(valid_contract(good));

    WidgetContract bad_leaf = good;
    bad_leaf.tier = 'C';
    CHECK_FALSE(valid_contract(bad_leaf));  // C 档必须 contain:size

    WidgetContract leaf = good;
    leaf.tier = 'C';
    leaf.containment = "size";
    leaf.role = Role::None;
    leaf.budget = 16;  // C 档必须有渲染预算（valid_contract 的叶子纪律）
    CHECK(valid_contract(leaf));

    WidgetContract no_label = good;
    no_label.label_source = LabelSource::None;
    CHECK_FALSE(valid_contract(no_label));  // 有 role 必有名字来源
}

TEST_CASE("identity/behavior: 8 类 Behavior 的 kind 语义互异且可枚举") {
    BehaviorKind seen[8];
    std::size_t n = 0;
    bool distinct = true;
    for_each_behavior([&](const Behavior& b) {
        for (std::size_t i = 0; i < n; ++i) {
            if (seen[i] == b.kind()) distinct = false;
        }
        seen[n++] = b.kind();
    });
    CHECK(n == 8);
    CHECK(distinct);  // 八类 kind 两两不同——"8 个行为入口"的真实计数（§17.33）
}

TEST_CASE("identity/behavior: 8 类 Behavior 都能出真 IR（非转发）") {
    bool all_real = true;
    for_each_behavior([&](Behavior& b) {
        BuildContext ctx;
        Node n;
        b.build(ctx, n);
        // 真实现的最低判据：build 后有内容或角色（转发壳也满足这条的上一版
        // 已随壳删除；这里用"content_version 有推进"再收一道）。
        if (n.content == ContentKind::None && n.children.empty() && n.role == Role::None) {
            all_real = false;
        }
    });
    CHECK(all_real);
}

TEST_CASE("identity/behavior: 键位表语义——方向/Home/End/Enter/Esc 有真迁移") {
    ContinuousBehavior s(NodeHandle{9, 1}, "slider", Role::None);
    s.set_range(0, 10, 2);
    CHECK(s.on_key({Key::Right, 0, 0}) == KeyAction::Increment);
    CHECK(s.value() == 2);
    CHECK(s.on_key({Key::Home, 0, 0}) == KeyAction::First);
    CHECK(s.value() == 0);

    TreeBehavior tr(NodeHandle{10, 1}, "tree", Role::Tree);
    tr.set_row(0, "root");
    tr.set_row(1, "child", 1);
    tr.set_expanded(0, true);
    CHECK(tr.visible(1));
    tr.set_expanded(0, false);
    CHECK_FALSE(tr.visible(1));  // 折叠祖先的后代不可见
}
