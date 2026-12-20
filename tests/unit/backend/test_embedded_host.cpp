// test_embedded_host.cpp —— S13.10 嵌入宿主五坑
// S13.7 的 19 个 term_*/protocol_* 端口壳已按位置审查删除（与手写 term/、
// protocol/、render/ 重复），对应用例随之移除。
#include <doctest.h>

#include <string>

#include "termchart/backend/host/embedded.hpp"

using namespace termchart;

TEST_CASE("S13.10: 宿主先销毁——弱 token 失效，回调不再触达") {
    backend::EmbeddedHost::DetachToken token;
    int calls = 0;
    {
        backend::EmbeddedHost host;
        token = host.token();
        CHECK(token.alive());
        backend::EmbeddedHost::invoke_if_alive(token, [&] { ++calls; });
        CHECK(calls == 1);
    }
    CHECK_FALSE(token.alive());
    backend::EmbeddedHost::invoke_if_alive(token, [&] { ++calls; });
    CHECK(calls == 1);
}

TEST_CASE("S13.10: 被动重绘——不自驱循环，只置脏并由宿主消费") {
    backend::EmbeddedHost host;
    CHECK_FALSE(host.consume_repaint());
    host.request_repaint();
    CHECK(host.consume_repaint());
    CHECK_FALSE(host.consume_repaint());

    int ticks = 0;
    host.run([&] { ++ticks; });
    CHECK(ticks == 0);
    host.pump_once();
    CHECK(ticks == 1);
    host.pump_once();
    CHECK(ticks == 1);
}

TEST_CASE("S13.10: 键盘焦点——失焦丢弃按键，聚焦才路由") {
    backend::EmbeddedHost host;
    std::string routed;
    host.set_key_sink([&](std::string_view key) { routed = key; });
    CHECK_FALSE(host.route_key("a"));
    host.set_focused(true);
    CHECK(host.focused());
    CHECK(host.route_key("Enter"));
    CHECK(routed == "Enter");
    host.set_focused(false);
    CHECK_FALSE(host.route_key("b"));
    CHECK(routed == "Enter");
}

TEST_CASE("S13.10: IME 坐标与 DPI——扣原点/滚动偏移后按缩放换算") {
    backend::EmbeddedHost host;
    host.set_ime_origin({10.0, 20.0});
    host.set_content_offset({2.0, 4.0});
    host.set_dpi_scale(2.0);
    CHECK(host.dpi_scale() == 2.0);
    CHECK(host.ime_to_local({16.0, 32.0}) == backend::EmbeddedPoint{2.0, 4.0});

    host.set_dpi_scale(0.0);
    CHECK(host.dpi_scale() == 2.0);
    host.on_dpi_changed(4.0);
    CHECK(host.dpi_scale() == 4.0);
    CHECK(host.consume_repaint());
    CHECK(host.ime_to_local({12.0, 24.0}) == backend::EmbeddedPoint{0.0, 0.0});
}
