// fixtures.hpp —— 4D 图种统一样例：每个图种一份，供单测与 golden 共用
#ifndef TERMCHART_TESTS_UNIT_CHART_SPATIAL4D_FIXTURES_HPP
#define TERMCHART_TESTS_UNIT_CHART_SPATIAL4D_FIXTURES_HPP

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "include/termchart/chart/spatial4d/bubble4.hpp"
#include "include/termchart/chart/spatial4d/cell_shade.hpp"
#include "include/termchart/chart/spatial4d/cloud.hpp"
#include "include/termchart/chart/spatial4d/contour4.hpp"
#include "include/termchart/chart/spatial4d/density.hpp"
#include "include/termchart/chart/spatial4d/depth.hpp"
#include "include/termchart/chart/spatial4d/hopf_view.hpp"
#include "include/termchart/chart/spatial4d/hull_view.hpp"
#include "include/termchart/chart/spatial4d/hyperplane_arrangement.hpp"
#include "include/termchart/chart/spatial4d/hypersurface.hpp"
#include "include/termchart/chart/spatial4d/interference4.hpp"
#include "include/termchart/chart/spatial4d/isovolume.hpp"
#include "include/termchart/chart/spatial4d/lattice.hpp"
#include "include/termchart/chart/spatial4d/legend.hpp"
#include "include/termchart/chart/spatial4d/montage.hpp"
#include "include/termchart/chart/spatial4d/pairplot4.hpp"
#include "include/termchart/chart/spatial4d/parallel.hpp"
#include "include/termchart/chart/spatial4d/polytope_view.hpp"
#include "include/termchart/chart/spatial4d/projector.hpp"
#include "include/termchart/chart/spatial4d/quiver.hpp"
#include "include/termchart/chart/spatial4d/rotation_anim.hpp"
#include "include/termchart/chart/spatial4d/scene4d.hpp"
#include "include/termchart/chart/spatial4d/schlegel.hpp"
#include "include/termchart/chart/spatial4d/slice_view.hpp"
#include "include/termchart/chart/spatial4d/so4_orbit.hpp"
#include "include/termchart/chart/spatial4d/spherechart.hpp"
#include "include/termchart/chart/spatial4d/stream.hpp"
#include "include/termchart/chart/spatial4d/trajectory.hpp"
#include "include/termchart/chart/spatial4d/volume4.hpp"
#include "include/termchart/chart/spatial4d/wire.hpp"
#include "include/termchart/chart/spatial4d/zbuffer4.hpp"

namespace chart4d_fixture {

using namespace termchart;
using Out = chart::spatial3d::ChartOutput;
using Vec4 = math::vec::Vec4;
using Fixture = std::pair<std::string, std::function<Out()>>;

inline std::vector<Vec4> points() {
    std::vector<Vec4> p;
    for (int s = 0; s < 8; ++s) {
        p.push_back(Vec4{s & 1 ? 1.0 : -1.0, s & 2 ? 1.0 : -1.0, s & 4 ? 1.0 : -1.0,
                         s & 8 ? 0.5 : -0.5});
    }
    return p;
}

inline chart::spatial4d::View4Options view() {
    chart::spatial4d::View4Options v;
    v.cols = 40;
    v.rows = 16;
    return v;
}

inline std::vector<Fixture> all() {
    using namespace chart::spatial4d;
    const auto p = points();
    const auto v = view();
    std::vector<Fixture> f;
    const auto add = [&](const char* name, std::function<Out()> fn) {
        f.emplace_back(name, std::move(fn));
    };
    add("wire", [=] {
        Wire4dOpts wo;
        wo.cols = v.cols; wo.rows = v.rows;
        std::vector<chart::spatial4d::Edge> es{{0,1},{1,3},{3,2},{2,0},{4,5},{5,7},{7,6},{6,4},{0,4},{1,5},{2,6},{3,7}};
        const View4 view4 = make_view4(p, v);
        Out out;
        out.scene = chart::spatial4d::wire4d(p, es, wo, *view4.projector);
        return out;
    });
    add("cloud", [=] { CloudOpts o; o.cols = v.cols; o.rows = v.rows; return cloud4d(p, o); });
    add("bubble4", [=] {
        std::vector<Bubble4> bs;
        for (const auto& q : p) bs.push_back(Bubble4{q, 1.0, 0.5});
        Bubble4Opts o; o.cols = v.cols; o.rows = v.rows;
        return bubble4d(bs, o);
    });
    add("trajectory", [=] { Trajectory4Opts o; o.cols = v.cols; o.rows = v.rows; return trajectory4d(p, o); });
    add("hypersurface", [=] {
        HypersurfaceOpts o; o.cols = v.cols; o.rows = v.rows; o.res = 4;
        return hypersurface4d([](double x, double y, double z) { return x * y + z * 0.1; }, o);
    });
    add("slice_view", [=] {
        Slice4Opts o; o.cols = v.cols; o.rows = v.rows; o.res = 6;
        return slice_view4d([](double x, double y, double w) { return x + y + w; }, o);
    });
    add("isovolume", [=] {
        std::vector<std::array<std::uint32_t, 3>> fs{{0,1,2},{1,3,2}};
        IsoVolumeOpts o; o.cols = v.cols; o.rows = v.rows;
        return isovolume4d(p, fs, o);
    });
    add("polytope_view", [=] { PolytopeViewOpts o; o.cols = v.cols; o.rows = v.rows; return polytope_view4d(o); });
    add("schlegel", [=] { SchlegelOpts o; o.cols = v.cols; o.rows = v.rows; return schlegel4d(o); });
    add("hull_view", [=] {
        std::vector<std::array<std::uint32_t, 3>> fs{{0,1,2},{4,5,6}};
        HullViewOpts o; o.cols = v.cols; o.rows = v.rows;
        return hull_view4d(p, fs, o);
    });
    add("hyperplane_arrangement", [=] {
        std::vector<std::function<double(const Vec4&)>> planes{
            [](const Vec4& q) { return q[0] + q[3] - 0.1; }};
        HyperplaneArrangementOpts o; o.cols = v.cols; o.rows = v.rows; o.res = 4;
        return HyperplaneArrangement{}(planes, o);
    });
    add("volume4", [=] {
        std::vector<double> d(4 * 4 * 4 * 4, 0.1);
        Volume4Grid g{d, 4, 4, 4, 4};
        Volume4Opts o; o.cols = v.cols; o.rows = v.rows; o.w_steps = 4;
        return volume4d(g, o);
    });
    add("contour4", [=] {
        Contour4Opts o; o.cols = v.cols; o.rows = v.rows; o.res = 6; o.slices = 3;
        return contour4d([](double x, double y, double z, double w) { return x + y + z + w; }, o);
    });
    add("lattice", [=] { LatticeOpts o; o.cols = v.cols; o.rows = v.rows; o.per_side = 3; o.layers = 3; return lattice4d(o); });
    add("montage", [=] {
        MontageOpts o; o.cols = v.cols; o.rows = v.rows; o.panels_x = 2; o.panels_y = 2; o.thumb = 6;
        return montage4d([](double x, double y, double w) { return x * y + w; }, o);
    });
    add("density", [=] { Density4Opts o; o.cols = v.cols; o.rows = v.rows; return density4d(p, o); });
    add("pairplot4", [=] { PairPlot4Opts o; o.cols = v.cols; o.rows = v.rows; o.panel = 10; return pairplot4d(p, o); });
    add("quiver", [=] {
        std::vector<Vector4> field;
        for (const auto& q : p) field.push_back(Vector4{q, Vec4{0.2, 0.1, 0.0, 0.05}});
        Quiver4Opts o; o.cols = v.cols; o.rows = v.rows;
        return quiver4d(field, o);
    });
    add("stream", [=] {
        Stream4Opts o; o.cols = v.cols; o.rows = v.rows; o.seeds = 4; o.steps = 8;
        return stream4d([](const Vec4&) { return Vec4{0.2, 0.1, 0.0, 0.05}; }, o);
    });
    add("interference4", [=] {
        Interference4Opts o; o.cols = v.cols; o.rows = v.rows; o.res = 6; o.slices = 3;
        return interference4d(std::vector<Vec4>{Vec4{0,0,0,0}}, o);
    });
    add("parallel", [=] {
        Parallel4Opts o; o.cols = v.cols; o.rows = v.rows; o.width = 20; o.height = 10;
        return parallel4d(p, o);
    });
    add("spherechart", [=] {
        SphereChartOpts o; o.cols = v.cols; o.rows = v.rows; o.res = 6;
        return spherechart4d([](double x, double y, double) { return (x + y + 3.0) / 6.0; }, o);
    });
    add("hopf_view", [=] {
        HopfViewOpts o; o.cols = v.cols; o.rows = v.rows; o.fibers = 6; o.samples = 12;
        return hopf_view4d(o);
    });
    add("so4_orbit", [=] { So4OrbitOpts o; o.cols = v.cols; o.rows = v.rows; o.poses = 4; return so4_orbit4d(o); });
    return f;
}

// 7 个 4D 支撑件的 golden 样例。
inline std::vector<Fixture> support() {
    using namespace chart::spatial4d;
    std::vector<Fixture> f;
    const auto add = [&](const char* name, std::function<Out()> fn) {
        f.emplace_back(name, std::move(fn));
    };
    const auto one_rect = [](Color c) {
        Out out;
        out.scene.push(scene::FillOp{c});
        out.scene.push(scene::RectOp{Rect{3.0, 4.0, 6.0, 3.0}});
        return out;
    };
    add("projector", [=] {
        const auto v = view();
        const View4 view4 = make_view4(points(), v);
        Out out;
        const auto q = view4.project(points().front(), v);
        if (q.visible) {
            out.scene.push(scene::RectOp{Rect{q.x, q.y, 0.5, 0.5}});
        }
        return out;
    });
    add("zbuffer4", [=] {
        ZBuffer4 z(40, 16, 4);
        Out out;
        out.notes.set("buckets", std::to_string(z.buckets()));
        return one_rect(Color::rgb(90, 120, 180));
    });
    add("depth", [=] {
        const DepthKey k = depth_key(Vec4{0, 0, 0.5, 0.5}, 0, 1, 0, 1);
        return one_rect(chart::spatial3d::shade(static_cast<double>(k.z) / 65535.0));
    });
    add("cell_shade", [=] { return one_rect(cell_shade(0.5, 0.8, 1.0)); });
    add("legend", [=] {
        chart::spatial3d::RasterTarget t(40, 16);
        draw_legend4(t, -1.0, 1.0, Legend4Opts{2.0, 2.0, 10.0});
        return t.finish();
    });
    add("rotation_anim", [=] {
        const Mat5 r = rotation_at(0.5, true);
        const Vec4 q = r.transform(Vec4{1, 0, 0, 0});
        return one_rect(chart::spatial3d::shade(util::clamp<double>((q[1] + 1.0) * 0.5, 0.0, 1.0)));
    });
    add("scene4d", [=] {
        const auto v = view();
        Scene4D s(v);
        s.set_view(make_view4(points(), v));
        s.target().point(s.view().project(points().front(), v), Color::rgb(200, 120, 240), 0.6);
        return s.target().finish();
    });
    return f;
}

}  // namespace chart4d_fixture

#endif
