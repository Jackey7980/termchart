// raster_target.hpp —— 3D 渲染目标：深度 + 覆盖率 + 属性 + 图层，图种只往里灌几何
//
// 唯一出口仍是 scene::Scene（2D 指令）：线/三角形在子像素栅格上做深度测试，
// 连续的可见样本合并成一条子线段再发进 Scene（run-length，不做逐子像素图元）。
// 深度缓冲尺寸不变时不清零重分配；图层用 depth_test/depth_write 两个布尔表达。
#ifndef TERMCHART_CHART_SPATIAL3D_RASTER_TARGET_HPP
#define TERMCHART_CHART_SPATIAL3D_RASTER_TARGET_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "termchart/chart/spatial3d/common.hpp"
#include "termchart/chart/spatial3d/projector.hpp"
#include "termchart/chart/spatial3d/zbuffer.hpp"
#include "termchart/core/point.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/math/spatial3d/camera.hpp"
#include "termchart/scene/command.hpp"

namespace termchart::chart::spatial3d {

struct LayerOptions {
    bool depth_test = true;
    bool depth_write = true;
    double alpha = 1.0;
    std::uint32_t group_id = 0;  // 0 = 不分组
};

struct ViewOptions {
    double cols = 72.0;
    double rows = 28.0;
    double azimuth_deg = 35.0;
    double elevation_deg = 22.0;
    double fovy_deg = 55.0;
};

struct View3 {
    Vec3 lo{};
    Vec3 hi{};
    Vec3 center{};
    double radius = 1.0;
    Projector3D fallback{math::spatial3d::Camera{}};
    const IProjector* proj = nullptr;

    [[nodiscard]] Projected project(const Vec3& p, const ViewOptions& o) const noexcept {
        return proj->project(p, o.cols, o.rows);
    }
};

// 公共取景：按实际包围盒算 near/far（结构文档 5.6），注入投影器优先。
inline View3 make_view(std::span<const Vec3> pts, const ViewOptions& o,
                       const IProjector* injected = nullptr) {
    View3 view;
    Vec3 lo{1e100, 1e100, 1e100};
    Vec3 hi{-1e100, -1e100, -1e100};
    for (const Vec3& p : pts) {
        if (!valid(p)) continue;
        lo.x = std::min(lo.x, p.x);
        lo.y = std::min(lo.y, p.y);
        lo.z = std::min(lo.z, p.z);
        hi.x = std::max(hi.x, p.x);
        hi.y = std::max(hi.y, p.y);
        hi.z = std::max(hi.z, p.z);
    }
    if (lo.x > hi.x) {
        lo = Vec3{-1.0, -1.0, -1.0};
        hi = Vec3{1.0, 1.0, 1.0};
    }
    view.lo = lo;
    view.hi = hi;
    view.center = (lo + hi) * 0.5;
    view.radius = std::max(1e-3, (hi - lo).length() * 0.5);
    view.fallback = Projector3D{make_camera(o.cols, o.rows, o.azimuth_deg, o.elevation_deg,
                                            o.fovy_deg, view.center, view.radius)};
    view.proj = injected != nullptr ? injected : &view.fallback;
    return view;
}

class RasterTarget {
public:
    RasterTarget() = default;
    RasterTarget(double cols, double rows)
        : cols_(cols), rows_(rows), z_(static_cast<std::size_t>(cols), static_cast<std::size_t>(rows)) {}

    void add_layer(LayerOptions layer) { layer_ = layer; }
    [[nodiscard]] const LayerOptions& layer() const noexcept { return layer_; }
    [[nodiscard]] ZBuffer& zbuffer() noexcept { return z_; }
    [[nodiscard]] double cols() const noexcept { return cols_; }
    [[nodiscard]] double rows() const noexcept { return rows_; }

    void reset() {
        z_.clear();
        scene_ = scene::Scene{};
        notes_ = Notes{};
    }

    void line(const Projected& a, const Projected& b, Color color, double width = 1.0,
              double depth_bias = 0.0) {
        if (!a.visible || !b.visible) return;
        open_group();
        scene_.push(scene::StrokeOp{color, width});
        if (!layer_.depth_test) {
            emit(a, b);
            close_group();
            return;
        }
        const int x0 = ZBuffer::sub_x(a.x);
        const int y0 = ZBuffer::sub_y(a.y);
        const int x1 = ZBuffer::sub_x(b.x);
        const int y1 = ZBuffer::sub_y(b.y);
        const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        if (steps == 0) {
            accept_sub(x0, y0, a.depth, depth_bias);
            close_group();
            return;
        }
        // Bresenham 主方向步进；连续可见样本合并成一条子线段（run-length）。
        int run_start = -1;
        int run_y = 0;
        for (int i = 0; i <= steps; ++i) {
            const double t = static_cast<double>(i) / static_cast<double>(steps);
            const int sx = x0 + static_cast<int>(std::llround((x1 - x0) * t));
            const int sy = y0 + static_cast<int>(std::llround((y1 - y0) * t));
            const double d = a.depth + (b.depth - a.depth) * t + depth_bias;
            const bool ok = accept_sub(sx, sy, d);
            if (ok && run_start < 0) {
                run_start = sx;
                run_y = sy;
            } else if (!ok && run_start >= 0) {
                emit_sub(run_start, run_y, sx - 1, sy);
                run_start = -1;
            }
        }
        if (run_start >= 0) emit_sub(run_start, run_y, x1, y1);
        close_group();
    }

    // 扫描线三角形：重心测试 + 逐子像素深度，输出合并后的水平段。
    void triangle(const Projected& a, const Projected& b, const Projected& c, Color color,
                  bool wireframe = false) {
        if (!a.visible || !b.visible || !c.visible) return;
        open_group();
        scene_.push(scene::StrokeOp{color, 1.0});
        const int ax = ZBuffer::sub_x(a.x), ay = ZBuffer::sub_y(a.y);
        const int bx = ZBuffer::sub_x(b.x), by = ZBuffer::sub_y(b.y);
        const int cx = ZBuffer::sub_x(c.x), cy = ZBuffer::sub_y(c.y);
        const double area = static_cast<double>((bx - ax) * (cy - ay) - (cx - ax) * (by - ay));
        if (std::fabs(area) < 1e-12) {
            close_group();
            return;  // 退化面必须剔除，否则深度结果不稳定
        }
        const int xmin = std::max(0, std::min({ax, bx, cx}));
        const int xmax = std::min(static_cast<int>(z_.width()) - 1, std::max({ax, bx, cx}));
        const int ymin = std::max(0, std::min({ay, by, cy}));
        const int ymax = std::min(static_cast<int>(z_.height()) - 1, std::max({ay, by, cy}));
        for (int sy = ymin; sy <= ymax; ++sy) {
            int run = -1;
            for (int sx = xmin; sx <= xmax; ++sx) {
                const double w0 = static_cast<double>((bx - sx) * (cy - sy) - (cx - sx) * (by - sy)) / area;
                const double w1 = static_cast<double>((cx - sx) * (ay - sy) - (ax - sx) * (cy - sy)) / area;
                const double w2 = 1.0 - w0 - w1;
                const bool inside = w0 >= 0.0 && w1 >= 0.0 && w2 >= 0.0;
                const bool edge = std::min({w0, w1, w2}) <= 0.06;
                if (!inside || (wireframe && !edge)) {
                    if (run >= 0) {
                        emit_sub(run, sy, sx - 1, sy);
                        run = -1;
                    }
                    continue;
                }
                const double d = w0 * a.depth + w1 * b.depth + w2 * c.depth;
                if (layer_.depth_test && !z_.test_and_write(sx, sy, ZBuffer::quantize_depth(d),
                                                            layer_.depth_write)) {
                    if (run >= 0) {
                        emit_sub(run, sy, sx - 1, sy);
                        run = -1;
                    }
                    continue;
                }
                if (run < 0) run = sx;
            }
            if (run >= 0) emit_sub(run, sy, xmax, sy);
        }
        close_group();
    }

    void point(const Projected& p, Color color, double size_cells = 0.5) {
        if (!p.visible) return;
        const int sx = ZBuffer::sub_x(p.x);
        const int sy = ZBuffer::sub_y(p.y);
        if (layer_.depth_test &&
            !z_.test_and_write(sx, sy, ZBuffer::quantize_depth(p.depth), layer_.depth_write)) {
            return;
        }
        open_group();
        scene_.push(scene::FillOp{color});
        scene_.push(scene::RectOp{Rect{p.x - size_cells * 0.5, p.y - size_cells * 0.5, size_cells,
                                       size_cells}});
        close_group();
    }

    void text(const Projected& p, std::string value, Color color) {
        if (!p.visible || value.empty()) return;
        if (layer_.depth_test && !z_.test_and_write(ZBuffer::sub_x(p.x), ZBuffer::sub_y(p.y),
                                                   ZBuffer::quantize_depth(p.depth), false)) {
            return;
        }
        open_group();
        scene_.push(scene::TextOp{Point{p.x, p.y}, std::move(value),
                                  Style{}.set_fg(color)});
        close_group();
    }

    // 2D 覆盖层（图例、标签、罗盘）：不参与深度测试。
    void overlay_line(double x0, double y0, double x1, double y1, Color color, double width = 1.0) {
        scene_.push(scene::StrokeOp{color, width});
        scene_.push(scene::MoveTo{Point{x0, y0}});
        scene_.push(scene::LineTo{Point{x1, y1}});
    }
    void overlay_text(double x, double y, std::string value, Color color) {
        if (value.empty()) return;
        scene_.push(scene::TextOp{Point{x, y}, std::move(value), Style{}.set_fg(color)});
    }
    void overlay_rect(double x, double y, double w, double h, Color color) {
        scene_.push(scene::FillOp{color});
        scene_.push(scene::RectOp{Rect{x, y, w, h}});
    }

    void note(std::string key, std::string value) { notes_.set(std::move(key), std::move(value)); }
    [[nodiscard]] Notes notes() const { return notes_; }
    [[nodiscard]] const scene::Scene& scene() const noexcept { return scene_; }

    ChartOutput finish() {
        ChartOutput out;
        out.scene = scene_;
        out.notes = notes_;
        return out;
    }

private:
    bool accept_sub(int sx, int sy, double d, double bias = 0.0) {
        return !layer_.depth_test ||
               z_.test_and_write(sx, sy, ZBuffer::quantize_depth(d + bias), layer_.depth_write);
    }
    void emit(const Projected& a, const Projected& b) {
        scene_.push(scene::MoveTo{Point{a.x, a.y}});
        scene_.push(scene::LineTo{Point{b.x, b.y}});
    }
    void emit_sub(int x0, int y0, int x1, int y1) {
        scene_.push(scene::MoveTo{Point{ZBuffer::from_fixed(static_cast<std::int64_t>(x0) * 65536 *
                                                          kSubX),
                                        ZBuffer::from_fixed(static_cast<std::int64_t>(y0) * 65536 *
                                                          kSubY)}});
        scene_.push(scene::LineTo{Point{ZBuffer::from_fixed(static_cast<std::int64_t>(x1) * 65536 *
                                                          kSubX),
                                        ZBuffer::from_fixed(static_cast<std::int64_t>(y1) * 65536 *
                                                          kSubY)}});
    }
    void open_group() {
        if (layer_.group_id != 0) scene_.push(scene::GroupOp{layer_.group_id, true});
    }
    void close_group() {
        if (layer_.group_id != 0) scene_.push(scene::GroupOp{layer_.group_id, false});
    }

    double cols_ = 0.0;
    double rows_ = 0.0;
    ZBuffer z_{};
    scene::Scene scene_{};
    Notes notes_{};
    LayerOptions layer_{};
};

// ── 共用发射器：图种只负责造几何，可见性与 Scene 出口全走这里 ──────────────
inline void emit_points(RasterTarget& target, const View3& view, const ViewOptions& opts,
                        std::span<const Vec3> pts, double size = 0.5) {
    for (const Vec3& p : pts) {
        const auto pr = view.project(p, opts);
        target.point(pr, shade(pr.depth), size);
    }
}

inline void emit_lines(RasterTarget& target, const View3& view, const ViewOptions& opts,
                       std::span<const Vec3> pts, bool closed = false, Color color = Color::rgb(200, 210, 225)) {
    const std::size_t n = pts.size();
    if (n < 2) return;
    for (std::size_t i = 1; i < n; ++i) {
        const auto a = view.project(pts[i - 1], opts);
        const auto b = view.project(pts[i], opts);
        target.line(a, b, color);
    }
    if (closed) {
        target.line(view.project(pts.back(), opts), view.project(pts.front(), opts), color);
    }
}

inline void emit_triangles(RasterTarget& target, const View3& view, const ViewOptions& opts,
                           std::span<const Vec3> pts,
                           std::span<const std::array<std::uint32_t, 3>> faces,
                           bool wireframe = false) {
    for (const auto& f : faces) {
        if (f[0] >= pts.size() || f[1] >= pts.size() || f[2] >= pts.size()) continue;
        const auto a = view.project(pts[f[0]], opts);
        const auto b = view.project(pts[f[1]], opts);
        const auto c = view.project(pts[f[2]], opts);
        target.triangle(a, b, c, shade((a.depth + b.depth + c.depth) / 3.0), wireframe);
    }
}

template <class F>
inline void emit_grid(RasterTarget& target, const View3& view, const ViewOptions& opts,
                      std::size_t nx, std::size_t ny, F&& vertex, bool wireframe = true) {
    for (std::size_t j = 0; j < ny; ++j) {
        for (std::size_t i = 0; i + 1 < nx; ++i) {
            const auto a = view.project(vertex(i, j), opts);
            const auto b = view.project(vertex(i + 1, j), opts);
            target.line(a, b, shade((a.depth + b.depth) * 0.5));
        }
    }
    for (std::size_t i = 0; i < nx; ++i) {
        for (std::size_t j = 0; j + 1 < ny; ++j) {
            const auto a = view.project(vertex(i, j), opts);
            const auto b = view.project(vertex(i, j + 1), opts);
            target.line(a, b, shade((a.depth + b.depth) * 0.5));
        }
    }
    if (!wireframe) return;
    for (std::size_t j = 0; j + 1 < ny; ++j) {
        for (std::size_t i = 0; i + 1 < nx; ++i) {
            const auto a = view.project(vertex(i, j), opts);
            const auto b = view.project(vertex(i + 1, j + 1), opts);
            target.line(a, b, shade((a.depth + b.depth) * 0.5));
        }
    }
}

}  // namespace termchart::chart::spatial3d

#endif
