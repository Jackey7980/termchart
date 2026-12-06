// 89_ui_runtime.cpp —— 阶段 10 UI 运行时一行走查
//
// 无 tty 可跑：把定时器、绑定、属性动画、Screen/Toast、Markdown 串成一段
// 最小应用，全部走库 API，不手写替代实现。
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

#include "termchart/app/animation.hpp"
#include "termchart/app/loop.hpp"
#include "termchart/app/test_pilot.hpp"
#include "termchart/canvas/canvas.hpp"
#include "termchart/widget/binding.hpp"
#include "termchart/widget/markdown.hpp"
#include "termchart/widget/screen.hpp"
#include "termchart/widget/theme_dark.hpp"
#include "termchart/widget/toast.hpp"

namespace {

class DemoScreen : public termchart::widget::Screen {
public:
    DemoScreen() : Screen("demo") {}
    void render(termchart::canvas::Canvas& canvas,
                const termchart::widget::ThemePalette& theme) override {
        termchart::widget::markdown(canvas, bounds(), "# termchart UI runtime\n- screen stack\n- toast overlay",
                                    theme);
    }
};

}  // namespace

int main() {
    using namespace termchart;

    double now = 0.0;
    app::Loop loop([&now]() { return now; });
    loop.set_max_delta(1.0);

    int ticks = 0;
    const std::uint64_t timer = loop.add_interval(0.1, [&ticks]() { ++ticks; });

    widget::Observable<int> bound(1);
    int mirrored = 0;
    const auto subscription = widget::bind(bound, [&mirrored](int v) { mirrored = v; });
    bound.set(42);

    double animated = 0.0;
    const std::uint64_t track =
        app::animate(loop, [&animated](double v) { animated = v; }, 0.0, 10.0, 0.5);
    for (int i = 0; i < 5; ++i) {
        now += 0.1;
        loop.run(1);
    }

    app::Pilot pilot(loop);
    pilot.post_task([&ticks]() { ++ticks; });
    const auto frames = pilot.await_idle();

    widget::ScreenStack screens;
    screens.push(std::make_unique<DemoScreen>());
    screens.top()->set_bounds(Rect{0, 0, 60, 6});
    canvas::Canvas canvas(60, 8);
    screens.render_all(canvas, widget::kDarkTheme);

    widget::ToastLayer toasts;
    toasts.notify("阶段 10 UI 运行时就绪", widget::ToastSeverity::Success, 0.5);
    toasts.tick(0.1);
    toasts.render(canvas, Rect{0, 6, 60, 2}, widget::kDarkTheme);

    const auto lines = widget::markdown_lines("# Title\n- item\n");
    std::printf("timer=%llu tick_id=%llu track_id=%llu frames=%llu\n",
                static_cast<unsigned long long>(ticks),
                static_cast<unsigned long long>(timer),
                static_cast<unsigned long long>(track),
                static_cast<unsigned long long>(frames));
    std::printf("bound=%d mirrored=%d animated=%.1f markdown_lines=%zu toasts=%zu\n",
                bound.get(), mirrored, animated, lines.size(), toasts.count());
    std::printf("canvas=%ux%u first_cp=U+%04X\n", canvas.width(), canvas.height(),
                static_cast<unsigned>(canvas.at(0, 0).cp));
    return 0;
}
