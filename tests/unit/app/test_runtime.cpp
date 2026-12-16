// test_runtime.cpp —— App 运行时与命令层（S12）
#include <doctest.h>

#include <cstdint>
#include <string>

#include "termchart/app/command/registry.hpp"
#include "termchart/app/runtime/lifecycle.hpp"

using namespace termchart::app;

TEST_CASE("widget/runtime: 生命周期状态机与构造前注册窗口") {
    runtime::Lifecycle life;
    CHECK(life.phase() == runtime::AppPhase::Constructing);
    int mounts = 0;
    life.register_before_construct(runtime::HookPoint::OnMount, [&] { ++mounts; });
    life.freeze_registries();
    life.register_before_construct(runtime::HookPoint::OnMount, [&] { ++mounts; });
    CHECK(life.hook_count() == 1);  // 冻结后再注册无效

    CHECK(life.transition(runtime::AppPhase::Ready));
    CHECK(mounts == 1);
    CHECK(life.transition(runtime::AppPhase::Running));
    CHECK_FALSE(life.transition(runtime::AppPhase::Ready));  // 不许倒退
    CHECK(life.transition(runtime::AppPhase::Suspended));
    CHECK(life.history_size() == 4);
}

TEST_CASE("widget/runtime: 命令注册、作用域与撤销") {
    command::Registry registry;
    int count = 0;
    command::Command add;
    add.id = "add";
    add.scope = 1;
    add.execute = [&] { ++count; };
    add.undo = [&] { --count; };
    CHECK(registry.add(std::move(add)));
    CHECK_FALSE(registry.add(add));  // 重复 id 被拒
    CHECK_FALSE(registry.invoke("add", 0));  // 作用域不够
    CHECK(registry.invoke("add", 1));
    CHECK(count == 1);
    CHECK(registry.undo());
    CHECK(count == 0);
    CHECK_FALSE(registry.undo());  // 栈空
}
