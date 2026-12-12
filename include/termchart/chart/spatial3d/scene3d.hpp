// scene3d.hpp —— 3D 场景容器：图层、合成顺序、缓冲按需分配与复用
//
// 图层顺序 = 数据序 = 绘制序；depth_test/depth_write 两个布尔表达全部组合。
// 尺寸不变时复用同一 RasterTarget（深度缓冲不清零重分配），动画帧才跑得动。
#ifndef TERMCHART_CHART_SPATIAL3D_SCENE3D_HPP
#define TERMCHART_CHART_SPATIAL3D_SCENE3D_HPP

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

class Scene3D {
public:
    Scene3D(double cols, double rows) : target_(cols, rows) {}

    void add_layer(LayerOptions layer) { target_.add_layer(std::move(layer)); }
    [[nodiscard]] RasterTarget& target() noexcept { return target_; }
    [[nodiscard]] const RasterTarget& target() const noexcept { return target_; }

    // 帧间复用：尺寸变化才整块重建，尺寸不变只清深度与指令。
    void begin_frame(double cols, double rows) {
        if (cols != target_.cols() || rows != target_.rows()) {
            target_ = RasterTarget(cols, rows);
        } else {
            target_.reset();
        }
    }

    [[nodiscard]] ChartOutput finish() { return target_.finish(); }

private:
    RasterTarget target_{};
};

}  // namespace termchart::chart::spatial3d

#endif
