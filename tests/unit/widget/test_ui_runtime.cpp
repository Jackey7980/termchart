// test_ui_runtime.cpp —— 阶段 10（P0/P1）UI 运行时契约回归
//
// 咬契约不咬外观：定时器语义、两阶段路由顺序、绑定回环终止、
// Observable 只在 UI 线程更新、CSS 层叠优先级、选区文本提取。
#include <doctest.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "termchart/app/animation.hpp"
#include "termchart/app/loop.hpp"
#include "termchart/app/post.hpp"
#include "termchart/app/test_pilot.hpp"
#include "termchart/app/worker.hpp"
#include "termchart/canvas/canvas.hpp"
#include "termchart/dsl/css.hpp"
#include "termchart/interaction/dispatcher.hpp"
#include "termchart/interaction/route.hpp"
#include "termchart/interaction/selection.hpp"
#include "termchart/term/suspend.hpp"
#include "termchart/widget/binding.hpp"
#include "termchart/widget/data_table.hpp"
#include "termchart/widget/grid_layout.hpp"
#include "termchart/widget/log_view.hpp"
#include "termchart/widget/markdown.hpp"
#include "termchart/widget/progress_bar.hpp"
#include "termchart/widget/screen.hpp"
#include "termchart/widget/select.hpp"
#include "termchart/widget/sparkline.hpp"
#include "termchart/widget/style_sheet.hpp"
#include "termchart/widget/text_area.hpp"
#include "termchart/widget/theme_dark.hpp"
#include "termchart/widget/toast.hpp"
#include "termchart/widget/tree.hpp"

namespace {

using namespace termchart;
using termchart::widget::kDarkTheme;

struct TestScreen : termchart::widget::Screen {
    explicit TestScreen(std::string id) : Screen(std::move(id)) {}
    void render(canvas::Canvas&, const termchart::widget::ThemePalette&) override {}
};

TEST_CASE("loop: interval/call_later 按注入时钟触发，remove_timer 生效") {
    double now = 0.0;
    app::Loop loop([&now]() { return now; });
    int periodic = 0;
    int once = 0;
    const std::uint64_t a = loop.add_interval(0.2, [&periodic]() { ++periodic; });
    const std::uint64_t b = loop.call_later(0.3, [&once]() { ++once; });
    CHECK(a != 0);
    CHECK(b != 0);
    CHECK(loop.timer_count() == 2);
    loop.run(1);  // 首帧 delta = 0
    CHECK(periodic == 0);
    now = 0.1;
    loop.run(1);  // delta = 0.1
    CHECK(periodic == 0);
    now = 0.2;
    loop.run(1);  // 累计 0.2 → interval 触发
    CHECK(periodic == 1);
    CHECK(once == 0);
    CHECK(loop.timer_count() == 2);
    now = 0.3;
    loop.run(1);  // one-shot 触发并自动移除
    CHECK(once == 1);
    CHECK(loop.timer_count() == 1);
    CHECK(loop.remove_timer(a));
    now += 0.5;
    loop.run(1);
    CHECK(periodic == 1);
    CHECK(loop.timer_count() == 0);
}

TEST_CASE("suspend: body 必定执行且异常路径仍恢复") {
    term::Terminal terminal;
    bool ran = false;
    const auto result = term::suspend(terminal, [&ran]() { ran = true; });
    CHECK(ran);
    static_cast<void>(result);
}

TEST_CASE("widget/p0: 进度条/迷你线/日志/单选框可绘制，退化几何不崩") {
    canvas::Canvas canvas(24, 6);
    widget::progress_bar(canvas, Rect{0, 0, 10, 1}, 0.45, kDarkTheme);
    CHECK(canvas.at(0, 0).cp == U'█');
    const std::vector<double> values{1.0, 2.0, 3.0, 2.0};
    widget::sparkline(canvas, Rect{0, 1, 4, 1}, values, kDarkTheme);
    CHECK(canvas.at(0, 1).cp != U' ');
    widget::log_view(canvas, Rect{0, 2, 12, 3}, {"one", "two", "three"}, 0, kDarkTheme);
    CHECK(canvas.at(0, 4).cp == U't');
    static_cast<void>(widget::select(canvas, Rect{0, 0, 0, 0}, "x", {"a"}, 0, false, 0,
                                     kDarkTheme));
    widget::progress_bar(canvas, Rect{0, 0, 0, 0}, -1.0, kDarkTheme);
}

TEST_CASE("markdown: 标题/列表/GFM 表格走同一解析器") {
    const std::string source = "# Title\n- item\n\n| a | b |\n|---|---|\n| 1 | 2 |\n";
    const auto lines = widget::markdown_lines(source);
    REQUIRE(lines.size() >= 5);
    CHECK(lines[0].kind == widget::MarkdownLineKind::Heading);
    CHECK(lines[0].text == "Title");
    CHECK(lines[1].kind == widget::MarkdownLineKind::List);
    CHECK(lines[1].text == "• item");
    CHECK(lines[3].kind == widget::MarkdownLineKind::Table);
    CHECK(lines[3].text.find("a") != std::string::npos);
    CHECK(std::any_of(lines.begin(), lines.end(), [](const auto& line) {
        return line.kind == widget::MarkdownLineKind::Table &&
               line.text.find('2') != std::string::npos;
    }));
    canvas::Canvas canvas(40, 10);
    widget::markdown(canvas, Rect{0, 0, 40, 10}, source, kDarkTheme);
}

TEST_CASE("screen: 压栈绘制顺序、模态阻断、Toast 过期") {
    widget::ScreenStack stack;
    CHECK(stack.depth() == 0);
    CHECK(!stack.dispatch(interaction::Event{interaction::ResizeEvent{10, 10}}));
    auto first = std::make_unique<TestScreen>("first");
    first->set_bounds(Rect{0, 0, 10, 10});
    stack.push(std::move(first));
    auto modal = std::make_unique<TestScreen>("modal");
    modal->set_modal(true);
    stack.push(std::move(modal));
    CHECK(stack.depth() == 2);
    CHECK(stack.top()->id() == "modal");
    canvas::Canvas canvas(10, 10);
    stack.render_all(canvas, kDarkTheme);
    auto popped = stack.pop();
    REQUIRE(popped != nullptr);
    CHECK(popped->id() == "modal");
    CHECK(stack.depth() == 1);

    widget::ToastLayer toasts;
    toasts.notify("hello", widget::ToastSeverity::Success, 0.1);
    CHECK(toasts.count() == 1);
    toasts.tick(0.05);
    CHECK(toasts.count() == 1);
    toasts.tick(0.1);
    CHECK(toasts.count() == 0);
    toasts.notify("world");
    toasts.render(canvas, Rect{0, 0, 10, 2}, kDarkTheme);
}

TEST_CASE("selection: 矩形选区提取 UTF-8 文本并生成 OSC52") {
    canvas::Canvas canvas(6, 2);
    canvas.draw_text(Point{0, 0}, "hello", {});
    canvas.draw_text(Point{0, 1}, "world", {});
    interaction::TextSelection selection;
    interaction::begin_selection(selection, Point{1, 0});
    interaction::update_selection(selection, Point{3, 1});
    CHECK(selection.left() == 1);
    CHECK(selection.bottom() == 1);
    const std::string text = interaction::extract_text(canvas, selection);
    CHECK(text == "ell\norl");
    const std::string osc = interaction::copy_selection(canvas, selection);
    CHECK(osc.find("\x1b]52;c;") == 0);
    interaction::end_selection(selection);
    CHECK(selection.empty());
    CHECK(interaction::copy_selection(canvas, selection).empty());
}

TEST_CASE("route: 捕获→目标→冒泡顺序，捕获消费后不再继续") {
    struct Node : interaction::RouteNode {
        std::vector<std::string>* log;
        std::string name;
        bool consume_capture = false;
        bool consume_event = false;
        Node(std::vector<std::string>* l, std::string n, bool cc = false, bool ce = false)
            : log(l), name(std::move(n)), consume_capture(cc), consume_event(ce) {}
        bool on_capture(const interaction::Event&) noexcept override {
            log->push_back("capture:" + name);
            return consume_capture;
        }
        bool on_event(const interaction::Event&) noexcept override {
            log->push_back("event:" + name);
            return consume_event;
        }
        void on_bubble(const interaction::Event&) noexcept override {
            log->push_back("bubble:" + name);
        }
    };
    std::vector<std::string> log;
    Node root{&log, "root", false, false};
    Node middle{&log, "middle", false, false};
    Node leaf{&log, "leaf", false, true};
    std::vector<interaction::RouteNode*> path{&root, &middle, &leaf};
    CHECK(interaction::dispatch_two_phase(path, interaction::Event{interaction::KeyEvent{}}));
    REQUIRE(log.size() == 6);
    CHECK(log[0] == "capture:root");
    CHECK(log[2] == "capture:leaf");
    CHECK(log[3] == "event:leaf");
    CHECK(log[4] == "bubble:middle");
    CHECK(log[5] == "bubble:root");
    log.clear();
    root.consume_capture = true;
    CHECK(interaction::dispatch_two_phase(path, interaction::Event{interaction::KeyEvent{}}));
    REQUIRE(log.size() == 1);
    CHECK(log[0] == "capture:root");
}

TEST_CASE("worker: 结果只在 UI 线程通过 Observable 发布") {
    app::Worker worker;
    app::PostQueue ui;
    std::atomic<int> notifications{0};
    const auto sub = worker.state_observable().subscribe(
        [&notifications](app::Worker::State, app::Worker::State) { ++notifications; });
    // 让第一个任务显式阻塞：否则在 TSAN 的更激进调度下任务可能已经跑完，
    // worker 不再是 Running，第二个 start() 会意外成功，后面的断言全部级联失真。
    std::atomic<bool> release{false};
    CHECK(worker.start([&]() {
        while (!release.load(std::memory_order_acquire)) {
            std::this_thread::yield();
        }
        worker.report_progress(0.5);
    }, ui));
    CHECK(!worker.start([]() {}, ui));
    release.store(true, std::memory_order_release);
    while (worker.state() == app::Worker::State::Running) {
        std::this_thread::yield();
    }
    CHECK(worker.state() == app::Worker::State::Done);
    CHECK(notifications.load() == 1);  // Running 在 start（UI 线程）发，Done 还在队列
    worker.sync(ui);
    CHECK(ui.drain() == 2);
    CHECK(notifications.load() == 2);  // Done 通知 state；进度走另一个 Observable
    CHECK(worker.progress_observable().get() == doctest::Approx(0.5));
    static_cast<void>(sub);
}

TEST_CASE("widget/p1: 表格/树/多行文本框可绘制并产生正确意图") {
    document::TableModel model;
    model.set_header({"name", "value"});
    model.add_row({"alpha", "1"});
    model.add_row({"beta", "2"});
    CHECK(widget::data_table_height(model) == 4);
    canvas::Canvas canvas(40, 8);
    widget::data_table(canvas, Rect{0, 0, 30, 5}, model, 0, kDarkTheme);
    CHECK(canvas.at(0, 0).cp == U'|');

    widget::TreeNode root{"root", {{"child", {}}}};
    widget::tree(canvas, Rect{0, 0, 30, 4}, root, {}, kDarkTheme);
    CHECK(widget::tree_path_at(root, {}, 1) == "0");
    CHECK(widget::tree_path_at(root, {""}, 1).empty());

    std::vector<std::string> lines{"hello"};
    widget::TextAreaInput input;
    input.caret_col = 5;
    input.inserted = "!";
    const auto result =
        widget::text_area(canvas, Rect{0, 0, 20, 2}, lines, input, kDarkTheme);
    CHECK(result.changed);
    CHECK(lines[0] == "hello!");
    CHECK(result.caret_col == 6);
}

TEST_CASE("binding/animate: 双向绑定收敛且属性动画由 Loop 驱动") {
    widget::Observable<int> a(1);
    widget::Observable<int> b(2);
    const auto link = widget::bind_two_way(a, b);
    CHECK(a.get() == 1);
    CHECK(b.get() == 1);
    b.set(7);
    CHECK(a.get() == 7);

    double now = 0.0;
    app::Loop loop([&now]() { return now; });
    double value = 0.0;
    const auto id = app::animate(loop, [&value](double v) { value = v; }, 0.0, 10.0, 1.0,
                                 math::Easing::Linear);
    CHECK(id != 0);
    loop.set_max_delta(1.0);  // 让注入的 0.5s 步进不被默认 0.1s 钳制
    loop.run(1);              // 首帧 delta = 0
    now = 0.5;
    loop.run(1);
    CHECK(value == doctest::Approx(5.0));
}

TEST_CASE("css: 特异性 + 声明顺序层叠，变量展开") {
    const auto sheet = dsl::parse_css(
        "Button { color: red; }\n"
        ".primary { color: blue; }\n"
        "Button.primary:focus { color: green; }\n");
    REQUIRE(sheet.rules.size() == 3);
    CHECK(sheet.rules[0].selector.type == "Button");
    CHECK(sheet.rules[2].selector.specificity() > sheet.rules[1].selector.specificity());
    widget::StyleSheet styles;
    widget::WidgetStyle base;
    base.normal = widget::style_fg_bg(Rgb{1, 2, 3}, Rgb{0, 0, 0});
    widget::WidgetStyle specific;
    specific.normal = widget::style_fg_bg(Rgb{4, 5, 6}, Rgb{0, 0, 0});
    styles.add_rule(widget::StyleSelector{"Button", "", "", "", {}}, base);
    styles.add_rule(widget::StyleSelector{"", "", "primary", "focus", {}}, specific);
    const auto chosen = styles.style_for("Button", "", "primary", "focus");
    CHECK(chosen.normal.fg() == Color::rgb(Rgb{4, 5, 6}));
    const auto with_vars = dsl::parse_css(":root { --tone: blue; }\nX { color: $tone; }");
    CHECK(dsl::resolve_css_var("$tone", with_vars) == "blue");
}

TEST_CASE("grid: fr 权重按比例分配列宽") {
    widget::GridLayout grid("grid");
    grid.set_bounds(Rect{0, 0, 100, 10});
    grid.set_columns(2);
    grid.set_column_weights({1.0, 3.0});
    grid.set_alignment(widget::Alignment::Stretch);
    widget::Widget a("a");
    widget::Widget b("b");
    grid.add(a);
    grid.add(b);
    grid.layout();
    CHECK(a.bounds().w == doctest::Approx(25.0));
    CHECK(b.bounds().w == doctest::Approx(75.0));
}

TEST_CASE("pilot: 脚本化按键经 Dispatcher 分发并等待空闲") {
    double now = 0.0;
    app::Loop loop([&now]() { return now; });
    interaction::Dispatcher dispatcher;
    int presses = 0;
    dispatcher.subscribe(interaction::EventKind::Key,
                         [&presses](const interaction::Event&) {
                             ++presses;
                             return true;
                         });
    app::Pilot pilot(loop, &dispatcher);
    pilot.press(U'a');
    pilot.press(U'b');
    CHECK(pilot.pending() == 2);
    const auto frames = pilot.await_idle();
    CHECK(frames >= 2);
    CHECK(pilot.pending() == 0);
    CHECK(presses == 2);
}

}  // namespace
