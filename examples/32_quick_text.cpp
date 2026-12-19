// 32_quick_text.cpp —— 零配置文本输出（不画图）
//
// 展示 api::hello / print_line：无需了解 CellBuffer、Renderer、SGR。
// 真正的图表一行式（api::plot / bar / scatter）见 59_quick_plot.cpp。
#include <cstdio>

#include "termchart/api/quick.hpp"
#include "termchart/core/style.hpp"
#include "termchart/api/opts.hpp"

int main() {
    using namespace termchart;
    api::init_core();  // call_once 守卫，重复调用无害

    if (api::hello() != ErrorCode::Ok) {
        std::fprintf(stderr, "文本输出失败\n");
        return 1;
    }

    Style warning;
    warning.set_fg(Color::rgb(246, 193, 90)).set_attr(Attr::Bold);
    api::ApiOptions opts;
    opts.width(40).height(1).newline(true).reset_at_end(true);
    return api::print_line("quick text done", warning, opts) == ErrorCode::Ok ? 0 : 1;
}
