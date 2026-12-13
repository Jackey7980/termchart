// pca.hpp —— 主成分投影（协方差与特征分解在 math::numeric::pca）
//
// 字符化策略：样本经 top-2 主成分投影后以 '●' 落格，轴即 PC1/PC2。统计口径
// 由 math/numeric/pca.hpp 统一给出（协方差 + 对称特征分解 + 符号规范化），
// 本图只做"展平样本 → 取前两个主方向 → 投影落格"。投影退化（单点）时给
// 单位跨度；有效样本 <2 或维度 0 时不绘制。
#ifndef TERMCHART_CHART_STATISTICAL_PCA_HPP
#define TERMCHART_CHART_STATISTICAL_PCA_HPP

#include <cstddef>
#include <vector>

#include "termchart/chart/chart.hpp"
#include "termchart/core/point.hpp"
#include "termchart/layout/box.hpp"
#include "termchart/layout/layout.hpp"

namespace termchart::chart {

// 特征分解已由 math::numeric::pca 的 Jacobi 对称算法完成，不再有迭代旋钮；
// 结构体保留以维持既有调用方的源码兼容。
struct PcaOptions {
    int max_iter = 100;  // 保留字段：当前实现不读取
    double tol = 1e-12;  // 保留字段：当前实现不读取
};

class PcaChart final : public Chart {
public:
    // rows：n 个样本，每个 d 维（以首行维度为准，长度不符或含非有限值的行剔除）。
    TERMCHART_API void set_data(std::vector<std::vector<double>> rows);

    void set_options(PcaOptions options) { options_ = options; }


    using Chart::to_scene;  // 3 参便捷版不要被子类重载隐藏
    [[nodiscard]] bool to_scene(scene::Scene& out, std::uint32_t width,
                                std::uint32_t height, const SceneOptions& opts) const override;

    [[nodiscard]] const layout::PlotArea& last_area() const noexcept { return area_; }
    // 投影后的 2D 点（与有效样本一一对应；未拟合时为空）。
    [[nodiscard]] const std::vector<Point>& projected() const noexcept { return projected_; }
    // [PC1, PC2] 的解释方差比（未拟合时为空）。
    [[nodiscard]] const std::vector<double>& explained_ratio() const noexcept {
        return ratio_;
    }

private:
    void fit();

    std::vector<std::vector<double>> rows_;
    PcaOptions options_{};
    std::vector<Point> projected_;
    std::vector<double> ratio_;
    Color color_ = default_color(DefaultColor::Neutral);
    mutable layout::PlotArea area_{1, 1, layout::Margin{}, 0, 1, 0, 1};
};

}  // namespace termchart::chart

#endif  // TERMCHART_CHART_STATISTICAL_PCA_HPP
