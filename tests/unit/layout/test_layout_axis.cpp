// test_layout_axis.cpp —— layout 坐标轴几何与刻度格式化
#include <doctest.h>

#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/core/point.hpp"
#include "termchart/layout/auto_margin.hpp"
#include "termchart/layout/axis.hpp"
#include "termchart/layout/box.hpp"
#include "termchart/layout/label.hpp"
#include "termchart/layout/layout.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/scale/linear.hpp"
#include "termchart/scale/ticks.hpp"

namespace {

using namespace termchart;
using namespace termchart::layout;

TEST_CASE("layout: format_tick 短标签且无尾零") {
    CHECK(format_tick(0.0) == "0");
    CHECK(format_tick(1.0) == "1");
    CHECK(format_tick(0.5) == "0.5");
    CHECK(format_tick(2.5) == "2.5");
    CHECK(format_tick(100.0) == "100");
    CHECK(format_tick(12.0) == "12");
    CHECK(format_tick(-3.0) == "-3");
    // -0.0 与 0 同标签，避免坐标轴出现 "-0"。
    CHECK(format_tick(-0.0) == "0");
}

TEST_CASE("layout: format_tick 极大/极小值用紧凑科学计数") {
    // 现实中的大额金额（2e20）曾按 %.0f 输出 21 位数字，被 7 列标签区裁成 "0000000"。
    CHECK(format_tick(2e20).size() <= 7);
    CHECK(format_tick(2e20) == "2e+20");
    CHECK(format_tick(1e8) == "1e+08");
    CHECK(format_tick(-1.25e9) == "-1e+09");  // 负数超 7 列时降为 1 位有效数字
    CHECK(format_tick(12345678.0).size() <= 7);
    CHECK(format_tick(1e6) == "1000000");  // 7 列放得下就仍用定点
    // 极小值原本会被四舍五入成 "0"，与真 0 无法区分。
    CHECK(format_tick(0.0000123) == "1.2e-05");
    CHECK(format_tick(0.0005) == "0.0005");
}

TEST_CASE("layout: PlotArea 内框与比例尺方向") {
    const PlotArea area(40.0, 12.0, Margin{1, 1, 3, 8}, 0.0, 10.0, 0.0, 1.0);
    const Rect inner = area.inner_rect();
    CHECK(inner.x == doctest::Approx(8.0));
    CHECK(inner.y == doctest::Approx(1.0));
    CHECK(inner.w == doctest::Approx(31.0));
    CHECK(inner.bottom() == doctest::Approx(9.0));
    // x 正向 → 列增长
    CHECK(area.cell_of(0.0, 0.0).x == doctest::Approx(8.0));
    CHECK(area.cell_of(10.0, 0.0).x == doctest::Approx(39.0));
    // y 正向 → 行减小（向上）
    CHECK(area.cell_of(0.0, 0.0).y == doctest::Approx(9.0));
    CHECK(area.cell_of(0.0, 1.0).y == doctest::Approx(1.0));
}

TEST_CASE("layout: 坐标轴画出角点与轴线字符") {
    canvas::Canvas canvas(40, 12);
    const PlotArea area(40.0, 12.0, Margin{1, 1, 3, 8}, 0.0, 10.0, 0.0, 1.0);
    const std::vector<double> xticks = scale::ticks_for(area.x_scale());
    const std::vector<double> yticks = scale::ticks_for(area.y_scale());

    draw_axis_x(canvas, area, xticks, "x");
    draw_axis_y(canvas, area, yticks, "y");

    // 左下角 └ 必须保住：y 的最小值刻度与 x 轴同行，但其刻度钩会被跳过
    CHECK(canvas.at(8, 9).cp == U'\u2514');
    // x 轴线水平段 ─（取非刻度列，刻度列会被 ┴ 覆盖）
    CHECK(canvas.at(17, 9).cp == U'\u2500');
    // 刻度在 x=4 处落在列 20，画成 ┴
    CHECK(canvas.at(20, 9).cp == U'\u2534');
    // y 轴线竖段 │：取非刻度行（y 刻度落在 1/2/4/5/7 行，第 6 行无线段覆盖）
    CHECK(canvas.at(8, 6).cp == U'\u2502');
    // 刻度行上的钩子覆盖竖线
    CHECK(canvas.at(8, 5).cp == U'\u2524');
}

TEST_CASE("layout: 标题居中绘制") {
    canvas::Canvas canvas(40, 12);
    draw_title(canvas, "hello", Rect{0, 0, 40, 1}, HAlign::Center);
    // 标题应落在首行某处（不要求精确居中，只确认写进了字符）
    bool wrote = false;
    for (std::uint32_t x = 0; x < 40; ++x) {
        if (canvas.at(x, 0).cp != U'\u0020') {
            wrote = true;
            break;
        }
    }
    CHECK(wrote);
}

TEST_CASE("layout: 右轴与 x 轴的连接角朝左") {
    canvas::Canvas canvas(40, 12);
    const PlotArea area(40.0, 12.0, Margin{1, 1, 3, 8}, 0.0, 10.0, 0.0, 1.0);
    const std::vector<double> xticks = scale::ticks_for(area.x_scale());
    const std::vector<double> yticks = scale::ticks_for(area.y_scale());
    draw_axis_x(canvas, area, xticks);
    draw_axis_y_right(canvas, area, yticks);

    // inner.right()=39；右轴底端必须是 ┘，沿用 └ 会画成朝右连接。
    CHECK(canvas.at(39, 9).cp == U'\u2518');
    // 右轴刻度钩朝左（├），不能跟着左轴用 ┤。
    CHECK(canvas.at(39, 5).cp == U'\u251c');
    CHECK(canvas.at(39, 6).cp == U'\u2502');
}

TEST_CASE("layout: 轴名竖排且按显示宽度定位") {
    canvas::Canvas canvas(40, 12);
    const Rect inner{10.0, 1.0, 20.0, 8.0};  // bottom=9，中线=5
    draw_axis_label(canvas, "数值", inner, Side::Left);
    // 无刻度时：列 = x-3-(max_width-1) = 10-3-1 = 6；两字竖排在 5、6 行。
    CHECK(canvas.at(6, 5).cp == U'数');
    CHECK(canvas.at(6, 6).cp == U'值');
    CHECK(canvas.at(5, 5).cp == U'\u0020');  // 不再横排挤进刻度带

    canvas::Canvas canvas2(40, 12);
    draw_title(canvas2, "中文", Rect{0, 0, 40, 1}, HAlign::Center);
    CHECK(canvas2.at(18, 0).cp == U'中');  // (41-4)/2=18，按字节数会算成 37
}

TEST_CASE("layout: y 轴名不覆盖 y=0 的刻度标签") {
    canvas::Canvas canvas(40, 12);
    const PlotArea area(40.0, 12.0, Margin{1, 1, 3, 8}, 0.0, 10.0, -1.0, 1.0);
    const std::vector<double> yticks = scale::ticks_for(area.y_scale());
    draw_axis_y(canvas, area, yticks, "y");

    // y=0 落在第 5 行，刻度 "0" 右对齐到 x-2=6；轴名竖排在刻度带左侧 x-3-4=1。
    CHECK(canvas.at(6, 5).cp == U'0');
    CHECK(canvas.at(1, 5).cp == U'y');
    CHECK(canvas.at(5, 5).cp == U'\u0020');

    // 中文轴名同样竖排在刻度带之外：宽字符占 2 列，起点 x-3-4-(2-1)=0。
    canvas::Canvas cn(40, 12);
    draw_axis_y(cn, area, yticks, "数值");
    CHECK(cn.at(0, 5).cp == U'数');
    CHECK(cn.at(0, 6).cp == U'值');
    CHECK(cn.at(6, 5).cp == U'0');

    // 右轴同理：轴名在 right+3+tick_width 之后，不压刻度数字。
    canvas::Canvas right(40, 12);
    const PlotArea right_area(40.0, 12.0, Margin{1, 8, 3, 8}, 0.0, 10.0, -1.0, 1.0);
    draw_axis_y_right(right, right_area, yticks, "值");
    CHECK(right.at(39, 5).cp == U'值');  // inner.right()=32，32+3+4=39
    CHECK(right.at(33, 5).cp == U'0');
}

TEST_CASE("layout: 自动留白为轴名预留列") {
    MarginInputs in;
    in.y_tick_label_width = 3;
    in.y_axis_label_width = 6;
    CHECK(compute_margins(in).left == doctest::Approx(8.0));  // padding 1 + 6 + gap 1

    const Margin m = compute_margins_for({"1", "2", "3"}, {"0", "1"}, {}, "数值");
    CHECK(m.left == doctest::Approx(6.0));  // 轴名 4 列 > 刻度 1 列
    CHECK(compute_margins_for({}, {}, {}, {}, "数值").right == doctest::Approx(8.0));
}

}  // namespace
