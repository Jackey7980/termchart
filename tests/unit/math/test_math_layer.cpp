// tests/unit/math/test_math_layer.cpp —— L03 数学库全量单元测试
//
// 覆盖口径：策略 A 的 Unit<Dim,Scalar> 四组主力预实例化 + 冷门组合隐式实例化；
// 9 个子模块的每个结构点都有真调用，不写"占位测试"。
#include <doctest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <vector>

#include "termchart/math/scalar/approx.hpp"
#include "termchart/math/geom/aabb.hpp"
#include "termchart/math/geom/arc.hpp"
#include "termchart/math/geom/bezier.hpp"
#include "termchart/math/geom/circle.hpp"
#include "termchart/math/geom/ellipse.hpp"
#include "termchart/math/geom/plane.hpp"
#include "termchart/math/geom/polygon.hpp"
#include "termchart/math/geom/ray.hpp"
#include "termchart/math/geom/segment.hpp"
#include "termchart/math/geom/spline.hpp"
#include "termchart/math/interpolate/interp_1d.hpp"
#include "termchart/math/interpolate/interp_2d.hpp"
#include "termchart/math/matrix/mat2x3.hpp"
#include "termchart/math/matrix/mat_decompose.hpp"
#include "termchart/math/matrix/mat2.hpp"
#include "termchart/math/matrix/mat3.hpp"
#include "termchart/math/mesh/mesh_prim.hpp"
#include "termchart/math/mesh/mesh_utils.hpp"
#include "termchart/math/random/random.hpp"
#include "termchart/math/random/random_distro.hpp"
#include "termchart/math/scalar/scalar_base.hpp"
#include "termchart/math/signal/signal_deriv_integral.hpp"
#include "termchart/math/signal/signal_window.hpp"
#include "termchart/math/scalar/special_scalar.hpp"
#include "termchart/math/stats/stats.hpp"
#include "termchart/math/stats/stats_filter.hpp"
#include "termchart/math/stats/stats_fit.hpp"
#include "termchart/math/stats/stats_histogram.hpp"
#include "termchart/math/scalar/trig_ext.hpp"
#include "termchart/math/vec/vec_swizzle.hpp"
#include "termchart/math/vec/unit.hpp"
#include "termchart/math/vec/vec_utils.hpp"

using namespace termchart::math;

namespace {

template <std::size_t N>
std::span<const double> values(const std::array<double, N>& xs) noexcept {
    return std::span<const double>(xs.data(), xs.size());
}

}  // namespace

TEST_CASE("math: Unit<Dim,Scalar> 布局、命名成员与 constexpr 运算") {
    using vec::Unit;
    using vec::Vec;
    static_assert(std::is_same_v<Vec<2, float>, Unit<2, float>>);  // Vec 是别名，不是新类型
    static_assert(sizeof(Unit<2, float>) == 2 * sizeof(float));
    static_assert(sizeof(Unit<3, float>) == 3 * sizeof(float));  // 不强加 alignas
    static_assert(sizeof(Unit<2, double>) == 2 * sizeof(double));

    constexpr Unit<2, float> a{1.0f, 2.0f};
    constexpr Unit<2, float> b{3.0f, 4.0f};
    static_assert(a.x == 1.0f && a.y == 2.0f);
    static_assert(a[0] == 1.0f && a[1] == 2.0f);
    static_assert((a + b).x == 4.0f);
    static_assert((b - a).y == 2.0f);
    static_assert((a * 2.0f).y == 4.0f);
    static_assert(a.dot(b) == 11.0f);
    static_assert(a == Unit<2, float>{1.0f, 2.0f});
    constexpr Unit<3, double> c{1.0, 2.0, 3.0};
    static_assert(c.z == 3.0 && c[2] == 3.0);
    static_assert(vec::cross(Unit<3, double>{1, 0, 0}, Unit<3, double>{0, 1, 0}).z == 1.0);

    Unit<2, int> cold{1, 2};  // 无 extern template 的冷门组合照常实例化
    cold += Unit<2, int>{3, 4};
    CHECK(cold.x == 4);
    CHECK(cold.y == 6);
    CHECK(Unit<4, float>{}.size() == 4);  // 主模板任意维度，零初始化
}

TEST_CASE("math: distance 四组主力预实例化 + 向量工具") {
    using namespace vec;
    CHECK(distance(Unit<2, float>{0, 0}, Unit<2, float>{3, 4}) == doctest::Approx(5.0f));
    CHECK(distance(Unit<2, double>{0, 0}, Unit<2, double>{3, 4}) == doctest::Approx(5.0));
    CHECK(distance(Unit<3, float>{0, 0, 0}, Unit<3, float>{1, 2, 2}) == doctest::Approx(3.0f));
    CHECK(distance(Unit<3, double>{0, 0, 0}, Unit<3, double>{1, 2, 2}) == doctest::Approx(3.0));
    CHECK(distance(Unit<2, int>{0, 0}, Unit<2, int>{3, 4}) == doctest::Approx(5));  // 冷门组合

    CHECK((swizzle<1, 0>(Unit<2, double>{3, 7}) == Unit<2, double>{7, 3}));
    CHECK((xy(Unit<3, double>{1, 2, 3}) == Unit<2, double>{1, 2}));
    CHECK(lerp(Unit<2, double>{0, 0}, Unit<2, double>{10, 20}, 0.5).y == 10.0);
    CHECK(clamp_length(Unit<2, double>{3, 4}, 2.0).length() == doctest::Approx(2.0));
    CHECK((reflect(Unit<2, double>{1, -1}, Unit<2, double>{0, 1}) == Unit<2, double>{1, 1}));
    CHECK((refract(Unit<2, double>{0, -1}, Unit<2, double>{0, 1}, 1.0) == Unit<2, double>{0, -1}));
    CHECK((project(Unit<2, double>{3, 4}, Unit<2, double>{1, 0}) == Unit<2, double>{3, 0}));
    CHECK((orthogonal(Unit<2, double>{3, 4}, Unit<2, double>{1, 0}) == Unit<2, double>{0, 4}));
    CHECK((Unit<2, double>{0, 0}.normalized() == Unit<2, double>{}));  // 零向量保护
}

TEST_CASE("math: scalar / trig / approx / special_scalar") {
    using namespace scalar;
    CHECK(sign(-3.0) == -1);
    CHECK(approx_eq(1.0, 1.0 + 1e-12));
    CHECK_FALSE(approx_eq(1.0, 1.1));
    CHECK(clamp(5.0, 0.0, 3.0) == 3.0);
    CHECK(wrap(5.0, 0.0, 3.0) == doctest::Approx(2.0));
    CHECK(remap(5.0, 0.0, 10.0, 0.0, 100.0) == doctest::Approx(50.0));
    CHECK(frac(-1.25) == doctest::Approx(0.75));
    CHECK(safe_div(1.0, 0.0, -1.0) == -1.0);

    CHECK(trig::deg_to_rad(180.0) == doctest::Approx(trig::kPi));
    CHECK(trig::rad_to_deg(trig::kPi) == doctest::Approx(180.0));
    CHECK(trig::wrap_angle(trig::kPi + 0.1) == doctest::Approx(-trig::kPi + 0.1));
    CHECK(trig::pingpong(3.0, 2.0) == 1.0);
    CHECK(trig::sawtooth(5.0, 2.0) == 1.0);
    CHECK(trig::triangle_wave(0.0, 2.0) == doctest::Approx(-1.0));

    CHECK(approx::fast_sqrt(144.0f) == doctest::Approx(12.0f).epsilon(1e-3));
    CHECK(approx::fast_atan(1.0) == doctest::Approx(0.7854).epsilon(1e-2));

    CHECK(special::sigmoid(0.0) == doctest::Approx(0.5));
    CHECK(special::logit(0.5) == doctest::Approx(0.0));
    CHECK(special::softplus(0.0) == doctest::Approx(std::log(2.0)));
    CHECK(special::sinc(0.0) == 1.0);
    CHECK(special::factorial(5) == doctest::Approx(120.0));
    CHECK(special::binomial(6, 2) == doctest::Approx(15.0));
    CHECK(special::binomial(6, 5) == doctest::Approx(6.0));
}

TEST_CASE("math: 矩阵/仿射/分解") {
    using namespace matrix;
    Mat2<double> m{};
    m(0, 0) = 4; m(1, 1) = 2;
    CHECK(determinant(m) == doctest::Approx(8.0));
    Mat2<double> inv{};
    REQUIRE(inverse(m, inv));
    CHECK(inv(0, 0) == doctest::Approx(0.25));
    Mat2<double> singular{};
    CHECK_FALSE(inverse(singular, inv));

    Mat3<double> eye{};
    eye(0, 0) = eye(1, 1) = eye(2, 2) = 1.0;
    CHECK(determinant(eye) == doctest::Approx(1.0));
    Mat3<double> eye_inv{};
    REQUIRE(inverse(eye, eye_inv));
    CHECK(eye_inv(1, 1) == doctest::Approx(1.0));

    const Matrix<2, 3, double> a{{{1, 2, 3}, {4, 5, 6}}};
    const Matrix<3, 2, double> b{{{7, 8}, {9, 10}, {11, 12}}};
    const auto product = a * b;
    CHECK(product(0, 0) == doctest::Approx(58.0));
    CHECK(a.transposed()(2, 1) == doctest::Approx(6.0));

    const auto affine = translation(5.0, 7.0) * scaling(2.0, 3.0);
    CHECK((transform_point(affine, vec::Unit<2, double>{1, 1}) == vec::Unit<2, double>{7, 10}));
    const auto decomposed = decompose_affine(affine);
    CHECK(decomposed.valid);
    CHECK(decomposed.translation.x == doctest::Approx(5.0));
    CHECK(decomposed.scale.x == doctest::Approx(2.0));
}

TEST_CASE("math: 几何原语 10 类") {
    using namespace geom;
    Aabb2 box;
    box.expand({0, 0});
    box.expand({2, 4});
    CHECK(box.contains({1, 1}));
    CHECK((box.center() == Point2{1, 2}));
    Aabb2 other;
    other.expand({3, 3});
    CHECK_FALSE(box.intersects(other));

    const Segment2 segment{{0, 0}, {4, 0}};
    CHECK(segment.distance({2, 3}) == doctest::Approx(3.0));
    double t = 0, u = 0;
    REQUIRE(intersects(segment, Segment2{{2, -1}, {2, 1}}, t, u));
    CHECK(t == doctest::Approx(0.5));
    CHECK(u == doctest::Approx(0.5));

    const Ray2 ray{{0, 0}, {1, 0}};
    CHECK(intersects(ray, Segment2{{2, -1}, {2, 1}}, t));
    CHECK(t == doctest::Approx(2.0));

    const Circle circle{{0, 0}, 2.0};
    CHECK(circle.contains({1, 1}));
    CHECK(circle.area() == doctest::Approx(4.0 * 3.14159265358979323846));
    CHECK(intersects(segment, circle));

    const Plane2 plane{{0, 1}, 0.0};
    CHECK(plane.signed_distance({3, 5}) == doctest::Approx(5.0));
    CHECK((plane.project({3, 5}) == Point2{3, 0}));

    const Ellipse ellipse{{0, 0}, 2.0, 1.0};
    CHECK(ellipse.contains({1, 0}));
    CHECK_FALSE(ellipse.contains({0, 2}));

    const Point2 p0{0, 0}, p1{1, 2}, p2{2, 0};
    CHECK((bezier2(p0, p1, p2, 0.0) == p0));
    CHECK((bezier2(p0, p1, p2, 1.0) == p2));
    CHECK(bezier2_bounds(p0, p1, p2).contains({1, 1}));
    CHECK(bezier_length(p0, p1, p2, 64) > 2.0);

    const Point2 q0{0, 0}, q1{1, 1}, q2{2, 1}, q3{3, 0};
    CHECK((catmull_rom(q0, q1, q2, q3, 0.0) == q1));
    CHECK((catmull_rom(q0, q1, q2, q3, 1.0) == q2));
    CHECK(hermite(q0, {1, 0}, q2, {-1, 0}, 0.5).x == doctest::Approx(1.25));

    const std::array<Point2, 4> polygon{{Point2{0, 0}, Point2{2, 0}, Point2{2, 2}, Point2{0, 2}}};
    CHECK(polygon_area(polygon) == doctest::Approx(4.0));
    CHECK((centroid(polygon) == Point2{1, 1}));
    CHECK(point_in_polygon(polygon, Point2{1, 1}));
    CHECK_FALSE(point_in_polygon(polygon, Point2{3, 1}));

    const Arc arc{Circle{{0, 0}, 1.0}, 0.0, 3.14159265358979323846};
    CHECK(arc.length() == doctest::Approx(3.14159));
    CHECK(arc.sector_area() == doctest::Approx(1.5708));
    CHECK(arc.sample(4).size() == 5);
    CHECK(sample_ellipse_arc(ellipse, 0.0, 1.0, 4).size() == 5);
}

TEST_CASE("math: 随机与几何采样可复现") {
    random::Rng rng(42);
    random::Rng same(42);
    CHECK(rng.next_u64() == same.next_u64());
    CHECK(rng.uniform_real(2.0, 3.0) >= 2.0);
    CHECK(rng.uniform_real(2.0, 3.0) < 3.0);
    CHECK(rng.uniform_int(5, 5) == 5);
    CHECK(rng.exponential(2.0) >= 0.0);
    CHECK(rng.poisson(0.0) == 0);
    CHECK(std::isfinite(rng.gaussian()));

    CHECK(random::sample_disk(rng).length() <= 1.0);
    const auto annulus = random::sample_annulus(rng, 1.0, 2.0);
    CHECK(annulus.length() >= 1.0);
    CHECK(annulus.length() <= 2.0);
    CHECK(random::sample_sphere(rng).length() == doctest::Approx(1.0));
    CHECK(random::sample_hemisphere(rng).z >= 0.0);

    const std::array<geom::Point2, 4> polygon{{geom::Point2{0, 0}, geom::Point2{2, 0},
                                               geom::Point2{2, 2}, geom::Point2{0, 2}}};
    const auto sampled = random::sample_polygon(rng, polygon);
    CHECK(geom::point_in_polygon(polygon, sampled));
}

TEST_CASE("math: 统计滤波/直方图/拟合与子命名空间") {
    const std::array<double, 5> xs{1, 2, 3, 4, 5};
    CHECK(stats::mean(values(xs)) == doctest::Approx(3.0));
    CHECK(termchart::math::stats::median(values(xs)) == doctest::Approx(3.0));

    const auto smoothed = stats::moving_average(values(xs), 3);
    CHECK(smoothed[2] == doctest::Approx(3.0));
    CHECK(stats::gaussian_smooth(values(xs), 1.0).size() == xs.size());
    CHECK(stats::median_filter(values(xs), 3)[2] == doctest::Approx(3.0));

    const auto hist = stats::histogram(values(xs), 5, 0.0, 6.0);  // [lo,hi) 右开区间
    CHECK(hist.total() == 5);
    CHECK(hist.density().size() == 5);
    CHECK(stats::histogram_auto(values(xs)).counts.size() >= 1);

    const std::array<double, 4> lx{0, 1, 2, 3};
    const std::array<double, 4> ly{1, 3, 5, 7};
    const auto fit = stats::linear_fit(values(lx), values(ly));
    REQUIRE(fit.valid);
    CHECK(fit.slope == doctest::Approx(2.0));
    CHECK(fit.intercept == doctest::Approx(1.0));
    CHECK(stats::r_squared(values(lx), values(ly), fit) == doctest::Approx(1.0));
    const auto poly = stats::polynomial_fit(values(lx), values(ly), 1);
    REQUIRE(poly.size() == 2);
    CHECK(poly[0] == doctest::Approx(1.0));
}

TEST_CASE("math: 插值/信号/网格") {
    const std::array<double, 4> xs{0, 1, 2, 3};
    const std::array<double, 4> ys{0, 10, 20, 30};
    CHECK(interpolate::linear_at(values(xs), values(ys), 1.5) == doctest::Approx(15.0));
    CHECK(interpolate::PchipSpline(values(xs), values(ys)).at(1.5) == doctest::Approx(15.0));

    const std::array<double, 4> grid{0, 1, 2, 3};  // 2x2
    CHECK(interpolate2d::bilinear(grid, 2, 2, 0.5, 0.5) == doctest::Approx(1.5));
    CHECK(interpolate2d::bicubic(grid, 2, 2, 0.5, 0.5) == doctest::Approx(1.5));

    const auto hann = signal::window(signal::WindowType::Hann, 5);
    CHECK(hann.size() == 5);
    CHECK(hann[2] == doctest::Approx(1.0));
    CHECK(signal::window_value(signal::WindowType::Rectangular, 0, 5) == 1.0);
    const auto deriv = signal::derivative(values(xs), 2.0);
    CHECK(deriv[0] == doctest::Approx(0.5));
    CHECK(signal::total_integral(values(xs), 1.0) == doctest::Approx(4.5));

    const auto plane = mesh::grid_plane(2, 2, 2.0, 2.0);
    CHECK(plane.vertices.size() == 9);
    CHECK(plane.indices.size() == 24);
    const auto sphere = mesh::uv_sphere(8, 4, 2.0);
    CHECK(sphere.vertices.size() == 45);
    CHECK(mesh::compute_normals(sphere).size() == sphere.vertices.size());
    CHECK(mesh::compute_tangents(sphere).size() == sphere.vertices.size());
    CHECK(mesh::bounds_xy(plane).valid);
    CHECK(mesh::remove_degenerate(plane).indices.size() == plane.indices.size());
    CHECK(mesh::cylinder(8).vertices.size() == 18);
    CHECK(mesh::torus(8, 4).vertices.size() == 45);
}
