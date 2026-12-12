// scene4d.hpp —— 4D 场景容器：投影器装配 + 图层 + 缓冲复用 + 共用发射器
//
// spatial4d 只依赖 spatial3d 的 common/projector/zbuffer（经 raster_target 间接），
// 不新开 canvas 旁路；所有图种最终都产出 2D scene::Scene。
#ifndef TERMCHART_CHART_SPATIAL4D_SCENE4D_HPP
#define TERMCHART_CHART_SPATIAL4D_SCENE4D_HPP

#include <algorithm>
#include <cmath>
#include <memory>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"
#include "termchart/chart/spatial4d/cell_shade.hpp"
#include "termchart/chart/spatial4d/projector.hpp"
#include "termchart/chart/spatial4d/rotation_anim.hpp"
#include "termchart/chart/spatial4d/zbuffer4.hpp"

namespace termchart::chart::spatial4d {

using spatial3d::add_note;
using spatial3d::ChartOutput;

struct View4Options : spatial3d::ViewOptions {
    double theta = 0.35;
    bool double_rotation_on = true;
};

struct View4 {
    std::shared_ptr<Projector4D> projector{};
    double wmin = -1.0;
    double wmax = 1.0;

    [[nodiscard]] Projected project(const Vec4& p, const View4Options& o) const noexcept {
        return projector->project(p, o.cols, o.rows);
    }
};

// 两阶段装配：4D 双旋转 + 透视除 W → 3D 点集 → 3D 轨道相机自动取景。
inline View4 make_view4(std::span<const Vec4> pts, const View4Options& o) {
    View4 view;
    double wmin = 1e100, wmax = -1e100;
    for (const Vec4& p : pts) {
        wmin = std::min(wmin, p[3]);
        wmax = std::max(wmax, p[3]);
    }
    if (!(wmax > wmin)) { wmin = -1.0; wmax = 1.0; }
    view.wmin = wmin;
    view.wmax = wmax;
    const Mat5 rot = rotation_at(o.theta, o.double_rotation_on);
    math::spatial4d::Camera4 cam4;
    cam4.distance = wmax + (wmax - wmin) * 2.0 + 1.0;
    cam4.focal = math::spatial4d::focal_from_fov_deg(55.0);
    cam4.near = 0.01;

    std::vector<Vec3> reduced;
    reduced.reserve(pts.size());
    for (const Vec4& p : pts) {
        const auto q = cam4.project(rot.transform(p));
        if (q.visible) reduced.push_back(q.xyz);
    }
    if (reduced.empty()) reduced.push_back(Vec3{});
    const spatial3d::View3 v3 = spatial3d::make_view(reduced, o, nullptr);
    auto inner = std::make_shared<spatial3d::Projector3D>(v3.fallback);
    view.projector = std::make_shared<Projector4D>(rot, cam4, std::move(inner));
    return view;
}

inline void emit4_points(spatial3d::RasterTarget& target, const View4& view, const View4Options& o,
                         std::span<const Vec4> pts, double size = 0.4) {
    for (const Vec4& p : pts) {
        const auto pr = view.project(p, o);
        target.point(pr, spatial3d::shade(pr.depth), size);
    }
}

inline void emit4_lines(spatial3d::RasterTarget& target, const View4& view, const View4Options& o,
                        std::span<const Vec4> pts, bool closed = false,
                        Color color = Color::rgb(200, 210, 225)) {
    if (pts.size() < 2) return;
    for (std::size_t i = 1; i < pts.size(); ++i) {
        target.line(view.project(pts[i - 1], o), view.project(pts[i], o), color);
    }
    if (closed) target.line(view.project(pts.back(), o), view.project(pts.front(), o), color);
}

inline void emit4_edges(spatial3d::RasterTarget& target, const View4& view, const View4Options& o,
                        std::span<const Vec4> pts,
                        std::span<const std::pair<std::uint32_t, std::uint32_t>> edges) {
    for (const auto& e : edges) {
        if (e.first >= pts.size() || e.second >= pts.size()) continue;
        const auto a = view.project(pts[e.first], o);
        const auto b = view.project(pts[e.second], o);
        target.line(a, b, spatial3d::shade((a.depth + b.depth) * 0.5));
    }
}

class Scene4D {
public:
    explicit Scene4D(const View4Options& o) : options_(o) {}
    void set_view(View4 view) { view_ = std::move(view); }
    [[nodiscard]] const View4& view() const noexcept { return view_; }
    [[nodiscard]] const View4Options& options() const noexcept { return options_; }
    [[nodiscard]] spatial3d::RasterTarget& target() noexcept { return target_; }

private:
    View4Options options_{};
    View4 view_{};
    spatial3d::RasterTarget target_{};
};

}  // namespace termchart::chart::spatial4d

#endif
