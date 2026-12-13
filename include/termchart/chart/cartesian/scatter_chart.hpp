// scatter_chart.hpp —— 散点图（可选气泡权重）
//
// 与折线图的唯一区别：**不连线**，每个点独立标记。点可以带"权重"（气泡图）：
// 权重被归一化后映射到四档标记字符（· ○ ● ◉），而不是浮点半径 —— 字符网格上
// 画不出真正的半径，硬做只会得到看起来随机的大小。
#ifndef TERMCHART_CHART_CARTESIAN_SCATTER_CHART_HPP
#define TERMCHART_CHART_CARTESIAN_SCATTER_CHART_HPP

#include <vector>

#include "termchart/chart/chart.hpp"
#include "termchart/chart/series.hpp"
#include "termchart/layout/box.hpp"
#include "termchart/layout/layout.hpp"

namespace termchart::chart {

class ScatterChart final : public Chart {
public:
    TERMCHART_API void add_series(Series series);
    // 气泡系列：weights 与 series.points 按下标对应，缺的按 0 处理。
    TERMCHART_API void add_bubble_series(Series series, std::vector<double> weights);
    // 替换语义（与 add_* 成对提供，见 line_chart.hpp 的同名注释）。
    // 注意：替换系列会一并清掉气泡权重——两者按下标一一对应，留下半套会错位。
    TERMCHART_API void set_series(std::vector<Series> series);
    [[nodiscard]] const std::vector<Series>& series() const noexcept { return series_; }

    void set_auto_domain(bool on, bool include_zero = false) {
        auto_domain_ = on;
        include_zero_ = include_zero;
    }
    void set_show_legend(bool on) { show_legend_ = on; }


    // 真实 Scene 输出：点标记走 TextOp（字符字形，气泡档位与 draw 一致）。
    using Chart::to_scene;  // 3 参便捷版不要被子类重载隐藏
    [[nodiscard]] bool to_scene(scene::Scene& out, std::uint32_t width,
                                std::uint32_t height, const SceneOptions& opts) const override;

    [[nodiscard]] const layout::PlotArea& last_area() const noexcept { return area_; }

private:
    std::vector<Series> series_;
    std::vector<std::vector<double>> weights_;  // 与 series_ 一一对应；空表示非气泡
    bool auto_domain_ = true;
    bool include_zero_ = false;
    bool show_legend_ = true;
    mutable layout::PlotArea area_{1, 1, layout::Margin{}, 0, 1, 0, 1};
};

}  // namespace termchart::chart

#endif  // TERMCHART_CHART_CARTESIAN_SCATTER_CHART_HPP
