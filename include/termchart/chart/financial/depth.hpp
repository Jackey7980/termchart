// depth.hpp —— 深度图（订单簿买卖两侧阶梯填充）
//
// 字符化策略：买盘（bid）与卖盘（ask）各自按 (price, qty) 画阶梯，
// 阶梯线下方到量基线之间填 ░，两侧同框、以中间价自然分界。
#ifndef TERMCHART_CHART_FINANCIAL_DEPTH_HPP
#define TERMCHART_CHART_FINANCIAL_DEPTH_HPP

#include <vector>

#include "termchart/chart/chart.hpp"
#include "termchart/core/style.hpp"

namespace termchart::chart {

struct DepthOptions {
    Color bid = default_color(DefaultColor::Accent);  // 买盘（绿）
    Color ask = default_color(DefaultColor::Warn);  // 卖盘（红）
};

class DepthChart final : public Chart {
public:
    void set_book(std::vector<double> bid_price, std::vector<double> bid_qty,
                  std::vector<double> ask_price, std::vector<double> ask_qty);


    using Chart::to_scene;  // 3 参便捷版不要被子类重载隐藏
    [[nodiscard]] bool to_scene(scene::Scene& out, std::uint32_t width,
                                std::uint32_t height, const SceneOptions& opts) const override;

    DepthOptions options;

    [[nodiscard]] const layout::PlotArea& last_area() const noexcept { return area_; }

private:
    std::vector<double> bid_price_;
    std::vector<double> bid_qty_;
    std::vector<double> ask_price_;
    std::vector<double> ask_qty_;
    mutable layout::PlotArea area_{1, 1, layout::Margin{}, 0, 1, 0, 1};
};

}  // namespace termchart::chart

#endif  // TERMCHART_CHART_FINANCIAL_DEPTH_HPP
