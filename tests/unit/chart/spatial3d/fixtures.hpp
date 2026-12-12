// fixtures.hpp —— 3D 图种统一样例：每个图种一份，供单测与 golden 共用
#ifndef TERMCHART_TESTS_UNIT_CHART_SPATIAL3D_FIXTURES_HPP
#define TERMCHART_TESTS_UNIT_CHART_SPATIAL3D_FIXTURES_HPP

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "include/termchart/chart/spatial3d/annotation.hpp"
#include "include/termchart/chart/spatial3d/axis.hpp"
#include "include/termchart/chart/spatial3d/band.hpp"
#include "include/termchart/chart/spatial3d/bar.hpp"
#include "include/termchart/chart/spatial3d/billboard.hpp"
#include "include/termchart/chart/spatial3d/box.hpp"
#include "include/termchart/chart/spatial3d/camera_path.hpp"
#include "include/termchart/chart/spatial3d/clipbox.hpp"
#include "include/termchart/chart/spatial3d/common.hpp"
#include "include/termchart/chart/spatial3d/compare3.hpp"
#include "include/termchart/chart/spatial3d/compass.hpp"
#include "include/termchart/chart/spatial3d/contour.hpp"
#include "include/termchart/chart/spatial3d/density3.hpp"
#include "include/termchart/chart/spatial3d/depth_sort.hpp"
#include "include/termchart/chart/spatial3d/error_bar.hpp"
#include "include/termchart/chart/spatial3d/exploded.hpp"
#include "include/termchart/chart/spatial3d/fog.hpp"
#include "include/termchart/chart/spatial3d/ghost.hpp"
#include "include/termchart/chart/spatial3d/ghost_trail.hpp"
#include "include/termchart/chart/spatial3d/glyph.hpp"
#include "include/termchart/chart/spatial3d/hedgehog.hpp"
#include "include/termchart/chart/spatial3d/hist_surface.hpp"
#include "include/termchart/chart/spatial3d/histogram3.hpp"
#include "include/termchart/chart/spatial3d/hlr.hpp"
#include "include/termchart/chart/spatial3d/implicit.hpp"
#include "include/termchart/chart/spatial3d/iso_stack.hpp"
#include "include/termchart/chart/spatial3d/isosurface_view.hpp"
#include "include/termchart/chart/spatial3d/label.hpp"
#include "include/termchart/chart/spatial3d/legend.hpp"
#include "include/termchart/chart/spatial3d/lic.hpp"
#include "include/termchart/chart/spatial3d/mesh.hpp"
#include "include/termchart/chart/spatial3d/particle.hpp"
#include "include/termchart/chart/spatial3d/polar3.hpp"
#include "include/termchart/chart/spatial3d/projector.hpp"
#include "include/termchart/chart/spatial3d/quiver.hpp"
#include "include/termchart/chart/spatial3d/raster_target.hpp"
#include "include/termchart/chart/spatial3d/ribbon.hpp"
#include "include/termchart/chart/spatial3d/ribbon_sankey.hpp"
#include "include/termchart/chart/spatial3d/scatter.hpp"
#include "include/termchart/chart/spatial3d/scene3d.hpp"
#include "include/termchart/chart/spatial3d/slice_view.hpp"
#include "include/termchart/chart/spatial3d/stem.hpp"
#include "include/termchart/chart/spatial3d/stream.hpp"
#include "include/termchart/chart/spatial3d/stream_surface.hpp"
#include "include/termchart/chart/spatial3d/surface.hpp"
#include "include/termchart/chart/spatial3d/surface_param.hpp"
#include "include/termchart/chart/spatial3d/terrain.hpp"
#include "include/termchart/chart/spatial3d/trajectory.hpp"
#include "include/termchart/chart/spatial3d/tree_map3.hpp"
#include "include/termchart/chart/spatial3d/tube.hpp"
#include "include/termchart/chart/spatial3d/vector_surface.hpp"
#include "include/termchart/chart/spatial3d/violin.hpp"
#include "include/termchart/chart/spatial3d/volume_view.hpp"
#include "include/termchart/chart/spatial3d/voxel_view.hpp"
#include "include/termchart/chart/spatial3d/waterfall.hpp"
#include "include/termchart/chart/spatial3d/wire.hpp"
#include "include/termchart/chart/spatial3d/zbuffer.hpp"

namespace chart3d_fixture {

using namespace termchart;
using Out = chart::spatial3d::ChartOutput;
using Vec3 = math::vec::Vec3;
using Edge = std::pair<std::uint32_t, std::uint32_t>;
using Fixture = std::pair<std::string, std::function<Out()>>;

inline std::vector<Vec3> points() {
    return {Vec3{-1, -1, 0}, Vec3{1, -1, 0.2}, Vec3{1, 1, 0.4}, Vec3{-1, 1, 0.6},
            Vec3{0, 0, 1.0}, Vec3{0.4, -0.3, 0.8}};
}

inline std::vector<Edge> edges() {
    return {Edge{0, 1}, Edge{1, 2}, Edge{2, 3}, Edge{3, 0}, Edge{4, 5}};
}

inline chart::spatial3d::ViewOptions view() {
    chart::spatial3d::ViewOptions v;
    v.cols = 40;
    v.rows = 16;
    return v;
}

inline std::vector<Fixture> all() {
    using namespace chart::spatial3d;
    const auto p = points();
    const auto e = edges();
    const auto view_opts = view();
    std::vector<Fixture> f;
    const auto add = [&](const char* name, std::function<Out()> fn) {
        f.emplace_back(name, std::move(fn));
    };
    add("scatter", [=] { return Scatter{}(p, Scatter3dOpts{}); });
    add("trajectory", [=] { return trajectory3d(p, TrajectoryOpts{}); });
    add("particle", [=] {
        std::vector<Velocity> vel;
        for (const auto& q : p) {
            (void)q;
            vel.push_back(Velocity{Vec3{0.2, 0.1, 0.3}});
        }
        return particle3d(p, vel, ParticleOpts{});
    });
    add("wire", [=] { return wire3d(p, e, WireOpts{}); });
    add("tube", [=] { return tube3d(p, TubeOpts{}); });
    add("ribbon", [=] { return ribbon3d(p, p, RibbonOpts{}); });
    add("surface", [=] {
        return Surface{}([](double x, double y) { return x * x + y * y; }, -1, 1, -1, 1);
    });
    add("surface_param", [=] {
        return surface_param3d([](double u, double v) { return Vec3{u, v, u * v}; }, -1, 1, -1, 1,
                               SurfaceParamOpts{});
    });
    add("terrain", [=] {
        return terrain3d([](double x, double y) { return std::sin(x) + std::cos(y); }, -2, 2, -2, 2);
    });
    add("mesh", [=] {
        std::vector<std::array<std::uint32_t, 3>> faces{{0, 1, 4}, {1, 2, 4}, {2, 3, 4}};
        return mesh3d(p, faces, MeshOpts{});
    });
    add("band", [=] {
        std::vector<Vec3> upper = p;
        for (auto& q : upper) q.z += 0.3;
        return band3d(p, upper, BandOpts{});
    });
    add("waterfall", [=] {
        std::vector<std::vector<Vec3>> slices{p, p};
        return waterfall3d(slices, WaterfallOpts{});
    });
    add("bar", [=] {
        std::vector<Bar3> bars{Bar3{p[0], 0.8}, Bar3{p[1], 0.5}};
        return bar3d(bars, BarOpts{});
    });
    add("stem", [=] { return stem3d(p, StemOpts{}); });
    add("box", [=] {
        std::vector<Box3> boxes{Box3{{1, 2, 3, 4, 5}, p[0], 0.5}};
        return box3d(boxes, BoxOpts{});
    });
    add("violin", [=] {
        std::vector<Violin3> gs{Violin3{{1, 2, 3, 4, 5}, p[0], 0.5}};
        return violin3d(gs, ViolinOpts{});
    });
    add("histogram3", [=] { return histogram3d(std::vector<double>{0.1, 0.4, 0.7, 0.9}, Histogram3Opts{}); });
    add("error_bar", [=] {
        std::vector<ErrorBar3> bs{ErrorBar3{p[0], Vec3{0.2, 0.2, 0.3}}};
        return error_bar3d(bs, ErrorBarOpts{});
    });
    add("density3", [=] { return density3d(p, Density3Opts{}); });
    add("hist_surface", [=] {
        std::vector<Point2> xy{{0.1, 0.2}, {0.4, 0.7}, {0.8, 0.3}};
        return hist_surface3d(xy, HistSurfaceOpts{});
    });
    add("polar3", [=] {
        std::vector<Polar3Value> pv{{0.0, 1.0, 0.5}, {1.0, 1.0, 0.8}, {2.0, 1.0, 0.3}};
        return polar3d(pv, Polar3Opts{});
    });
    add("tree_map3", [=] {
        std::vector<TreeValue> tv{{2, 0.6}, {1, 0.3}, {1, 0.2}};
        return tree_map3d(tv, TreeMap3Opts{});
    });
    add("contour", [=] {
        return contour3d([](double x, double y) { return x * x + y * y; }, -1, 1, -1, 1);
    });
    add("iso_stack", [=] {
        std::vector<double> th{0.2, 0.5, 0.8};
        return iso_stack3d([](double x, double y) { return std::sin(x) * std::cos(y); }, -2, 2, -2, 2,
                           th, IsoStackOpts{});
    });
    add("isosurface_view", [=] {
        std::vector<std::array<std::uint32_t, 3>> faces{{0, 1, 4}};
        return isosurface3d(p, faces, IsoSurfaceOpts{});
    });
    add("implicit", [=] {
        return implicit3d([](const Vec3& q) { return q.length() - 0.7; }, ImplicitOpts{});
    });
    add("voxel_view", [=] {
        std::vector<double> d(12 * 12 * 12, 0.0);
        d[6 * 144 + 6 * 12 + 6] = 1.0;
        return VoxelView{}(d, VoxelViewOpts{});
    });
    add("volume_view", [=] {
        std::vector<double> d(8 * 8 * 8, 0.5);
        VolumeGrid3 g{d, 8, 8, 8, Vec3{0, 0, 0}, Vec3{1, 1, 1}};
        VolumeViewOpts vo;
        vo.cols = 24; vo.rows = 8; vo.steps = 8;
        return VolumeView{}(g, vo);
    });
    add("slice_view", [=] {
        std::vector<double> d(8 * 8 * 8, 0.3);
        VolumeGrid3 g{d, 8, 8, 8, Vec3{0, 0, 0}, Vec3{1, 1, 1}};
        SliceViewOpts so;
        so.cols = 24; so.rows = 8;
        return slice_view3d(g, so);
    });
    add("lic", [=] {
        return lic3d([](double, double) { return Vec3{1.0, 0.5, 0.0}; }, -1, 1, -1, 1, LicOpts{});
    });
    add("quiver", [=] {
        std::vector<Vector3> field;
        for (const auto& q : p) field.push_back(Vector3{q, Vec3{0.2, 0.1, 0.3}});
        return quiver3d(field, QuiverOpts{});
    });
    add("stream", [=] {
        return stream3d([](const Vec3&) { return Vec3{0.2, 0.1, 0.0}; }, Vec3{-1,-1,-1}, Vec3{1,1,1},
                        StreamOpts{});
    });
    add("glyph", [=] {
        std::vector<TensorGlyph> gs{TensorGlyph{p[0]}};
        return glyph3d(gs, GlyphOpts{});
    });
    add("hedgehog", [=] {
        std::vector<Vector3> field;
        for (const auto& q : p) field.push_back(Vector3{q, Vec3{0.2, 0.1, 0.3}});
        return hedgehog3d(field, HedgehogOpts{});
    });
    add("vector_surface", [=] {
        return vector_surface3d([](double u, double v) { return Vec3{u, v, u * v}; },
                                [](const Vec3&) { return Vec3{1, 0, 0}; }, VectorSurfaceOpts{});
    });
    add("stream_surface", [=] {
        return stream_surface3d([](double u, double v) { return Vec3{u, v, u * v}; },
                                [](const Vec3&) { return Vec3{1, 0, 0}; }, StreamSurfaceOpts{});
    });
    add("ribbon_sankey", [=] {
        std::vector<SankeyLink> links{SankeyLink{p[0], p[1], 1.0}, SankeyLink{p[1], p[2], 0.5}};
        return ribbon_sankey3d(links, RibbonSankeyOpts{});
    });
    add("hlr", [=] {
        HlrOpts ho;
        ho.enabled = true;
        RasterTarget filled(view_opts.cols, view_opts.rows);
        filled.line(proj2(5, 5, 0.1), proj2(30, 12, 0.8), Color::rgb(255, 255, 255));
        return Hlr{}(p, filled, ho);
    });
    add("exploded", [=] {
        std::vector<Part3> parts{Part3{p}};
        return exploded3d(parts, ExplodedOpts{});
    });
    add("ghost", [=] { return ghost3d(p, p, GhostOpts{}); });
    add("ghost_trail", [=] {
        std::vector<std::vector<Vec3>> frames{p, p};
        return ghost_trail3d(frames, GhostTrailOpts{});
    });
    add("compare3", [=] {
        std::vector<std::vector<Vec3>> surfaces{p, p};
        return compare3d(surfaces, CompareOpts{});
    });
    add("annotation", [=] {
        std::vector<Annotation3> an{Annotation3{p[0], "here"}};
        return annotate3d(p, an, AnnotationOpts{});
    });
    add("compass", [=] { return compass3d(CompassOpts{}); });
    (void)view_opts;
    return f;
}

// 13 个支撑件的 golden 样例：只验证共用管线的外观契约。
inline std::vector<Fixture> support() {
    using namespace chart::spatial3d;
    std::vector<Fixture> f;
    const auto add = [&](const char* name, std::function<Out()> fn) {
        f.emplace_back(name, std::move(fn));
    };
    const auto one_line = [](Color c) {
        Out out;
        out.scene.push(scene::StrokeOp{c, 1.0});
        out.scene.push(scene::MoveTo{Point{2.0, 3.0}});
        out.scene.push(scene::LineTo{Point{18.0, 9.0}});
        return out;
    };
    add("common", [=] { return one_line(shade(0.4)); });
    add("projector", [=] {
        Out out;
        const Projector3D p{make_camera(40, 16, 35, 22, 55, Vec3{}, 1.0)};
        const auto q = p.project(Vec3{1, 1, 1}, 40, 16);
        if (q.visible) out.scene.push(scene::RectOp{Rect{q.x, q.y, 0.5, 0.5}});
        return out;
    });
    add("zbuffer", [=] {
        Out out;
        ZBuffer z(40, 16);
        out.notes.set("depth", std::to_string(ZBuffer::quantize_depth(0.3)));
        out.scene.push(scene::RectOp{Rect{1, 1, 2, 1}});
        (void)z;
        return out;
    });
    add("raster_target", [=] {
        RasterTarget t(40, 16);
        t.line(proj2(2, 3, 0.2), proj2(18, 9, 0.8), Color::rgb(255, 90, 60));
        return t.finish();
    });
    add("axis", [=] {
        RasterTarget t(40, 16);
        const ViewOptions o = view();
        const View3 v = make_view(points(), o, nullptr);
        AxisOptions ao;
        ao.ticks = 2;
        draw_axes(t, *v.proj, v.lo, v.hi, ao);
        return t.finish();
    });
    add("legend", [=] {
        RasterTarget t(40, 16);
        draw_legend(t, 0.0, 1.0, LegendOptions{2.0, 2.0, 10.0, 6, false});
        return t.finish();
    });
    add("label", [=] {
        RasterTarget t(40, 16);
        draw_labels(t, {Label3{proj2(5, 5, 0.1), "A"}, Label3{proj2(5, 5, 0.8), "B"}});
        return t.finish();
    });
    add("billboard", [=] {
        RasterTarget t(40, 16);
        billboard(t, proj2(10, 8, 0.3), 2.0, 1.0, Color::rgb(100, 180, 240));
        return t.finish();
    });
    add("fog", [=] { return one_line(apply_fog(Color::rgb(255, 100, 80), 0.8)); });
    add("depth_sort", [=] {
        std::vector<Face3> faces{Face3{{Vec3{0,0,0}, Vec3{1,0,0}, Vec3{0,1,0}}, 0.8, 0, Color::rgb(255,0,0)},
                                 Face3{{Vec3{0,0,0}, Vec3{1,0,0}, Vec3{0,1,0}}, 0.2, 1, Color::rgb(0,255,0)}};
        depth_sort(faces);
        return one_line(faces.front().color);
    });
    add("camera_path", [=] {
        const CameraKey a{0.0, Vec3{1,0,0}, Vec3{}, Vec3{0,1,0}};
        const CameraKey b{1.0, Vec3{0,0,1}, Vec3{}, Vec3{0,1,0}};
        return one_line(shade(sample_camera({a, b}, 0.5).fovy_deg / 90.0));
    });
    add("scene3d", [=] {
        Scene3D s(40, 16);
        s.add_layer(LayerOptions{true, true, 1.0, 1});
        s.target().line(proj2(2, 3, 0.3), proj2(20, 10, 0.7), Color::rgb(120, 200, 160));
        return s.finish();
    });
    add("clipbox", [=] {
        ClipBox box{Vec3{-1, -1, -1}, Vec3{1, 1, 1}};
        const auto seg = box.clip(Vec3{-2, 0, 0}, Vec3{2, 0, 0});
        Out out;
        out.notes.set("clip", seg ? "hit" : "miss");
        out.scene.push(scene::RectOp{Rect{1, 1, 3, 1}});
        return out;
    });
    return f;
}

}  // namespace chart3d_fixture

#endif
