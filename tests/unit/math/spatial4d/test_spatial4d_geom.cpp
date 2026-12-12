// test_spatial4d_geom.cpp —— 4D 单形 / 凸包 / Delaunay / Hopf / 插值 / 标量场 / 等值面
#include <doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/math/spatial4d/delaunay4.hpp"
#include "termchart/math/spatial4d/field4.hpp"
#include "termchart/math/spatial4d/field4_ops.hpp"
#include "termchart/math/spatial4d/hopf.hpp"
#include "termchart/math/spatial4d/hull4.hpp"
#include "termchart/math/spatial4d/interp4.hpp"
#include "termchart/math/spatial4d/marching4.hpp"
#include "termchart/math/spatial4d/simplex4.hpp"

namespace {

using namespace termchart::math::spatial4d;

[[nodiscard]] bool neard(double a, double b, double eps = 1e-9) {
    return std::fabs(a - b) <= eps;
}

[[nodiscard]] Vec4 axis4(std::size_t axis, double scale = 1.0) {
    Vec4 p{};
    p[axis] = scale;
    return p;
}

/// 线性场 f(x) = x0 + 2·x1 + 3·x2 + 4·x3。
[[nodiscard]] double linear4(const Vec4& p) {
    return p[0] + 2.0 * p[1] + 3.0 * p[2] + 4.0 * p[3];
}

/// 用 dims/spacing 生成一张格点上的场，取值由 fn 决定。
template <typename Fn>
[[nodiscard]] Field4Values make_lattice(const std::array<std::size_t, 4>& dims,
                                        const std::array<double, 4>& spacing, Fn&& fn) {
    Field4Values values = make_field4_values(dims, {}, spacing);
    for (std::size_t i = 0; i < dims[0]; ++i) {
        for (std::size_t j = 0; j < dims[1]; ++j) {
            for (std::size_t k = 0; k < dims[2]; ++k) {
                for (std::size_t l = 0; l < dims[3]; ++l) {
                    const Vec4 p{static_cast<double>(i) * spacing[0],
                                 static_cast<double>(j) * spacing[1],
                                 static_cast<double>(k) * spacing[2],
                                 static_cast<double>(l) * spacing[3]};
                    values.at(i, j, k, l) = fn(p);
                }
            }
        }
    }
    return values;
}

}  // namespace

TEST_CASE("math/spatial4d/simplex4: 体积 / 重心坐标 / 内外判定 / 面法向朝外") {
    const Simplex4 simplex = unit_simplex4();
    CHECK(neard(simplex.volume(), 1.0 / 24.0));

    const Vec4 centroid = simplex.centroid();
    std::array<double, 5> lambda{};
    REQUIRE(simplex.barycentric(centroid, lambda));
    double sum = 0.0;
    for (double value : lambda) {
        CHECK(neard(value, 0.2));
        sum += value;
    }
    CHECK(neard(sum, 1.0));

    CHECK(simplex.contains(centroid));
    CHECK(!simplex.contains(Vec4{1.0, 1.0, 1.0, 1.0}));

    // 面法向必须朝外：重心与被排除的那个顶点都落在面的负侧（单位法向）
    for (std::size_t i = 0; i < 5; ++i) {
        const Vec4 normal = simplex.facet_normal(i);
        const Vec4 origin = simplex.facet(i)[0];
        CHECK(neard(normal.length(), 1.0));
        CHECK(normal.dot(simplex.centroid() - origin) < 0.0);
        CHECK(normal.dot(simplex.v[i] - origin) < 0.0);
    }
    CHECK(neard(unit_simplex4(2.0).volume(), 16.0 / 24.0));
}

TEST_CASE("math/spatial4d/hull4: 单位超立方体 8 个面 / 体积 1 / 法向朝外") {
    std::vector<Vec4> cube;
    for (int mask = 0; mask < 16; ++mask) {
        cube.push_back(Vec4{static_cast<double>(mask & 1), static_cast<double>((mask >> 1) & 1),
                            static_cast<double>((mask >> 2) & 1),
                            static_cast<double>((mask >> 3) & 1)});
    }
    const ConvexHull4 hull = convex_hull4(cube);
    REQUIRE(hull.ok);
    CHECK(hull.facets.size() == 8);
    CHECK(neard(hull.volume(), 1.0, 1e-6));

    for (const Hull4Facet& facet : hull.facets) {
        CHECK(facet.vertices.size() == 8);                 // 4D 超立方体的 3 维面是立方体
        CHECK(neard(facet.volume(hull.points), 1.0, 1e-6));
        CHECK(hyperplane_signed_distance(facet.plane, hull.interior()) < 0.0);
    }
}

TEST_CASE("math/spatial4d/delaunay4: 单形一个单元 + 空球性") {
    std::vector<Vec4> points{Vec4{}, axis4(0), axis4(1), axis4(2), axis4(3)};
    const Delaunay4 triangulation = delaunay4(points);
    REQUIRE(triangulation.ok);
    REQUIRE(triangulation.cells.size() == 1);
    CHECK(neard(triangulation.volume(), 1.0 / 24.0));
    CHECK(neard(static_cast<double>(triangulation.points.size()), 5.0));

    // 空球性：单元的外接超球内不含其它输入点
    for (const auto& cell : triangulation.cells) {
        std::array<Vec4, 5> simplex{};
        for (std::size_t i = 0; i < 5; ++i) simplex[i] = triangulation.points[cell[i]];
        Vec4 center{};
        double radius2 = 0.0;
        REQUIRE(detail::circumsphere4(simplex, center, radius2));
        for (const Vec4& p : triangulation.points) {
            const Vec4 d = p - center;
            CHECK(d.dot(d) >= radius2 - 1e-9);
        }
    }
}

TEST_CASE("math/spatial4d/hopf: 保单位长度 / 纤维映射不变 / 逆映射回基点") {
    Vec4 p{0.3, -0.5, 0.7, 0.2};
    p = p / p.length();
    const Vec3s base = hopf_map(p);
    CHECK(neard(base.length(), 1.0));

    // (1,0,0,0) 是北极：h = (0,0,1)
    const Vec3s pole = hopf_map(Vec4{1.0, 0.0, 0.0, 0.0});
    CHECK(neard(pole[2], 1.0));
    CHECK(neard(pole[0], 0.0));
    CHECK(neard(pole[1], 0.0));

    for (double phase : {0.0, 0.7, 2.1, -1.3}) {
        const Vec4 rotated = hopf_rotate(p, phase);
        CHECK(neard(rotated.length(), 1.0));
        const Vec3s mapped = hopf_map(rotated);
        for (std::size_t c = 0; c < 3; ++c) CHECK(neard(mapped[c], base[c], 1e-12));

        const Vec4 back = hopf_fiber(base, phase);
        CHECK(neard(back.length(), 1.0));
        const Vec3s again = hopf_map(back);
        for (std::size_t c = 0; c < 3; ++c) CHECK(neard(again[c], base[c], 1e-12));
    }
}

TEST_CASE("math/spatial4d/interp4: 重心 / 格点 / IDW 精确复现线性函数") {
    const Simplex4 simplex = unit_simplex4(2.0);
    std::array<double, 5> values{};
    for (std::size_t i = 0; i < 5; ++i) values[i] = linear4(simplex.v[i]);
    double out = 0.0;
    const Vec4 inner = simplex.centroid();
    REQUIRE(barycentric_interp4(simplex, values, inner, out));
    CHECK(neard(out, linear4(inner)));

    // 格点三线性：线性场在任意位置精确
    const std::array<std::size_t, 4> dims{3, 3, 3, 3};
    const Field4Values lattice = make_lattice(dims, {1.0, 1.0, 1.0, 1.0}, linear4);
    REQUIRE(lattice4_interp(lattice.data, dims, Vec4{1.4, 0.6, 1.5, 0.25}, out));
    CHECK(neard(out, 1.4 + 2.0 * 0.6 + 3.0 * 1.5 + 4.0 * 0.25));
    // 尺寸与数据不匹配：返回 false 而不是读越界
    CHECK(!lattice4_interp(std::vector<double>{1.0}, dims, Vec4{}, out));

    // IDW：查询点与样本重合时直接返回该样本值
    const std::vector<Vec4> samples{Vec4{1.0, 0.0, 0.0, 0.0}, Vec4{0.0, 1.0, 0.0, 0.0}};
    REQUIRE(idw_interp4(samples, std::vector<double>{5.0, -3.0}, samples[0], out));
    CHECK(neard(out, 5.0));
    CHECK(!idw_interp4(samples, std::vector<double>{1.0}, Vec4{}, out));
}

TEST_CASE("math/spatial4d/field4: 采样 / 梯度 / 一阶二阶导 / 散度 / 旋度") {
    const std::array<std::size_t, 4> dims{7, 6, 5, 6};
    const std::array<double, 4> spacing{0.5, 0.7, 1.1, 0.3};
    const Field4Values values = make_lattice(dims, spacing, linear4);
    const Field4 field = values.view();
    REQUIRE(field.ok());

    // 四线性采样对线性场精确；越界钳制到边界
    const Vec4 p{1.23, 1.91, 2.37, 0.74};
    CHECK(neard(field.sample(p), linear4(p), 1e-12));
    CHECK(neard(field.sample(Vec4{-50.0, -50.0, -50.0, -50.0}), 0.0, 1e-12));
    CHECK(neard(field.sample(Vec4{50.0, 50.0, 50.0, 50.0}),
                linear4(Vec4{3.0, 3.5, 4.4, 1.5}), 1e-12));

    // 梯度远离边界时精确等于 (1,2,3,4)
    const Vec4 gradient = field.gradient(Vec4{1.5, 1.75, 2.2, 0.6});
    for (std::size_t axis = 0; axis < 4; ++axis) {
        CHECK(neard(gradient[axis], static_cast<double>(axis) + 1.0));
    }

    // 一阶导：线性场处处（含边界单侧）等于系数
    for (std::size_t axis = 0; axis < 4; ++axis) {
        const Field4Values derivative = field4_derivative_axis(field, axis);
        CHECK(neard(derivative.at(2, 2, 2, 2), static_cast<double>(axis) + 1.0));
        CHECK(neard(derivative.at(0, 0, 0, 0), static_cast<double>(axis) + 1.0));
    }

    // 二阶导/拉普拉斯：f = Σ x² ⇒ 每轴 2、总和 8，边界也精确
    const Field4Values quad =
        make_lattice(dims, spacing, [](const Vec4& q) { return q.dot(q); });
    const Field4Values laplacian = field4_laplacian(quad.view());
    double worst = 0.0;
    for (double value : laplacian.data) worst = std::max(worst, std::fabs(value - 8.0));
    CHECK(worst < 1e-9);

    // 常值场导数恒为 0
    const Field4Values constants = field4_map(field, [](double) { return 3.25; });
    for (double value : field4_derivative_axis(constants.view(), 0).data) {
        CHECK(neard(value, 0.0));
    }

    // 散度：v = (x0, 2x1, 3x2, 4x3) ⇒ 10
    std::array<Field4Values, 4> vector_parts{};
    Field4Vector vector_field{};
    for (std::size_t axis = 0; axis < 4; ++axis) {
        const double scale = static_cast<double>(axis) + 1.0;
        vector_parts[axis] = make_lattice(dims, spacing, [scale, axis](const Vec4& q) {
            return scale * q[axis];
        });
        vector_field.components[axis] = vector_parts[axis].view();
    }
    const Field4Values divergence = field4_divergence(vector_field);
    CHECK(neard(divergence.at(3, 3, 3, 3), 10.0));

    // 梯度场是保守场：旋度恒为 0（6 个分量全 0）
    const Field4MultiValues gradient_field = field4_gradient_field(quad.view());
    REQUIRE(gradient_field.ok());
    Field4Vector conservative{};
    for (std::size_t c = 0; c < 4; ++c) conservative.components[c] = gradient_field.component(c);
    const Field4MultiValues curl = field4_curl(conservative);
    REQUIRE(curl.ok());
    CHECK(curl.components.size() == 6);
    double curl_worst = 0.0;
    for (const auto& component : curl.components) {
        for (double value : component) curl_worst = std::max(curl_worst, std::fabs(value));
    }
    CHECK(curl_worst < 1e-9);
}

TEST_CASE("math/spatial4d/field4_ops: 逐点算子 / 归约 / 重采样") {
    const std::array<std::size_t, 4> dims{4, 3, 3, 3};
    Field4Values a = make_lattice(dims, {1.0, 1.0, 1.0, 1.0}, [](const Vec4& q) { return q.dot(q); });
    const Field4Values b = field4_map(a.view(), [](double) { return 2.0; });

    CHECK(neard(field4_add(a.view(), b.view()).at(1, 1, 1, 1), 4.0 + 2.0));
    CHECK(neard(field4_sub(a.view(), b.view()).at(1, 1, 1, 1), 2.0));
    CHECK(neard(field4_clamp(a.view(), 0.0, 3.0).at(3, 2, 2, 2), 3.0));
    // 网格不一致时拒绝，返回空
    const Field4Values mismatch =
        field4_add(a.view(), make_field4_values(std::array<std::size_t, 4>{2, 2, 2, 2}).view());
    CHECK(mismatch.data.empty());

    CHECK(neard(field4_reduce_all(a.view(), Field4Reduce::minimum), 0.0));
    CHECK(neard(field4_reduce_all(a.view(), Field4Reduce::maximum), 21.0));  // |(3,2,2,2)|²
    CHECK(neard(field4_reduce_all(a.view(), Field4Reduce::mean),
                field4_reduce_all(a.view(), Field4Reduce::sum) /
                    static_cast<double>(a.data.size())));

    // 沿轴 0 求平均：轴 0 尺寸变 1
    const Field4Values reduced = field4_reduce_axis(a.view(), 0, Field4Reduce::mean);
    REQUIRE(reduced.ok());
    CHECK(reduced.dims[0] == 1);
    // j=k=l=2 时每层是 i² + 12，i² 的均值 = (0+1+4+9)/4 = 3.5
    CHECK(neard(reduced.at(0, 2, 2, 2), 3.5 + 12.0));

    // 重采样保持物理范围：线性场被精确重建
    const std::array<double, 4> spacing{0.5, 1.0, 1.5, 2.0};
    const Field4Values linear = make_lattice(dims, spacing, linear4);
    const std::array<std::size_t, 4> new_dims{7, 5, 5, 4};
    const Field4Values resampled = field4_resample(linear.view(), new_dims);
    REQUIRE(resampled.ok());
    double resample_worst = 0.0;
    for (std::size_t i = 0; i < new_dims[0]; ++i) {
        for (std::size_t j = 0; j < new_dims[1]; ++j) {
            for (std::size_t k = 0; k < new_dims[2]; ++k) {
                for (std::size_t l = 0; l < new_dims[3]; ++l) {
                    const Vec4 q{resampled.origin[0] + static_cast<double>(i) * resampled.spacing[0],
                                 resampled.origin[1] + static_cast<double>(j) * resampled.spacing[1],
                                 resampled.origin[2] + static_cast<double>(k) * resampled.spacing[2],
                                 resampled.origin[3] +
                                     static_cast<double>(l) * resampled.spacing[3]};
                    resample_worst =
                        std::max(resample_worst, std::fabs(resampled.at(i, j, k, l) - linear4(q)));
                }
            }
        }
    }
    CHECK(resample_worst < 1e-9);
}

TEST_CASE("math/spatial4d/marching4: 顶点落在等值面 / 三角形非退化 / 退化输入返回空") {
    const std::array<std::size_t, 4> dims{6, 5, 4, 4};
    const std::array<double, 4> spacing{0.5, 0.7, 1.1, 0.3};
    const Field4Values values = make_lattice(dims, spacing, linear4);
    const Field4 field = values.view();
    const double iso = 5.0;

    const Mesh4 mesh = marching4(field, iso);
    CHECK(mesh.triangle_count() > 0);
    // 顶点按边插值、被相邻三角形共享，所以少于 3 倍三角形数
    CHECK(mesh.vertices.size() <= mesh.triangle_count() * 3);
    CHECK(mesh.indices.size() == mesh.triangle_count() * 3);

    // 线性场的等值面是超平面 ⇒ 顶点必须精确落在 f = iso 上
    double worst = 0.0;
    for (const Vec4& vertex : mesh.vertices) {
        worst = std::max(worst, std::fabs(linear4(vertex) - iso));
    }
    CHECK(worst < 1e-9);

    // 每个三角形的面积平方（Gram 行列式）必须为正
    for (std::size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
        const Vec4& a = mesh.vertices[mesh.indices[t]];
        const Vec4& b = mesh.vertices[mesh.indices[t + 1]];
        const Vec4& c = mesh.vertices[mesh.indices[t + 2]];
        const Vec4 ab = b - a;
        const Vec4 ac = c - a;
        const double gram = ab.dot(ab) * ac.dot(ac) - ab.dot(ac) * ab.dot(ac);
        CHECK(gram > 1e-18);
    }

    // 等值面在网格范围之外：空网格
    CHECK(marching4(field, 1e6).triangle_count() == 0);
    CHECK(marching4(field, -1e6).triangle_count() == 0);

    // 某一维不足 2：空网格
    const std::array<std::size_t, 4> flat{4, 4, 1, 4};
    const Field4Values flat_values = make_lattice(flat, spacing, linear4);
    CHECK(marching4(flat_values.view(), 1.0).triangle_count() == 0);
}
