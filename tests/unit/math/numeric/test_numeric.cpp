// test_numeric.cpp —— 数值算法：求根/积分/ODE/稀疏/优化/PCA/RANSAC/矩阵分解
#include <doctest.h>

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/matrix/mat_eigen.hpp"
#include "termchart/math/matrix/matrix_solve.hpp"
#include "termchart/math/numeric/ode.hpp"
#include "termchart/math/numeric/optimize.hpp"
#include "termchart/math/numeric/pca.hpp"
#include "termchart/math/numeric/quadrature.hpp"
#include "termchart/math/numeric/ransac.hpp"
#include "termchart/math/numeric/root_finding.hpp"
#include "termchart/math/numeric/sparse.hpp"

namespace {

using namespace termchart::math;

double quadratic(double x) { return x * x - 2.0; }
double quadratic_derivative(double x) { return 2.0 * x; }

}  // namespace

TEST_CASE("numeric: 求根四种算法收敛到 sqrt(2)") {
    const numeric::RootResult brent = numeric::brent(quadratic, 1.0, 2.0, 1e-12);
    CHECK(brent.converged);
    CHECK(brent.x == doctest::Approx(std::sqrt(2.0)).epsilon(1e-10));

    const numeric::RootResult newton = numeric::newton(quadratic, quadratic_derivative, 1.0, 1e-12);
    CHECK(newton.converged);
    CHECK(newton.x == doctest::Approx(std::sqrt(2.0)).epsilon(1e-10));

    const numeric::RootResult secant = numeric::secant(quadratic, 1.0, 2.0, 1e-12);
    CHECK(secant.converged);
    CHECK(secant.x == doctest::Approx(std::sqrt(2.0)).epsilon(1e-10));

    const numeric::RootResult bisect = numeric::bisect(quadratic, 1.0, 2.0, 1e-12);
    CHECK(bisect.converged);
    CHECK(bisect.x == doctest::Approx(std::sqrt(2.0)).epsilon(1e-10));

    // 端点同号必须失败，而不是猜一个值。
    CHECK(!numeric::bisect(quadratic, 2.0, 3.0).converged);
}

TEST_CASE("numeric: 高斯-勒让德与自适应 Simpson") {
    const auto cube = [](double x) { return x * x * x; };
    const double gl = numeric::gauss_legendre(cube, 0.0, 1.0, 5);
    CHECK(gl == doctest::Approx(0.25).epsilon(1e-12));

    const double simpson = numeric::adaptive_simpson(cube, 0.0, 1.0, 1e-10);
    CHECK(simpson == doctest::Approx(0.25).epsilon(1e-8));

    const auto sine = [](double x) { return std::sin(x); };
    CHECK(numeric::gauss_legendre(sine, 0.0, 3.14159265358979323846, 8) ==
          doctest::Approx(2.0).epsilon(1e-10));
}

TEST_CASE("numeric: ODE 显式方法逼近 e^-1") {
    const auto rhs = [](double, std::span<const double> y, std::span<double> dy) { dy[0] = -y[0]; };
    std::vector<double> y{1.0};
    const numeric::OdeReport rk4 = numeric::integrate_rk4(rhs, 0.0, 1.0, 0.01, y);
    CHECK(rk4.ok);
    CHECK(y[0] == doctest::Approx(std::exp(-1.0)).epsilon(1e-6));

    std::vector<double> adaptive{1.0};
    const numeric::OdeReport report =
        numeric::rk45_adaptive(rhs, 0.0, 1.0, adaptive, 1e-8, 0.1, 10000);
    CHECK(report.ok);
    CHECK(adaptive[0] == doctest::Approx(std::exp(-1.0)).epsilon(1e-7));
}

TEST_CASE("numeric: 对称特征分解与排序") {
    // [[2,1],[1,2]] 特征值 1、3
    std::vector<double> a{2.0, 1.0, 1.0, 2.0};
    std::vector<double> values(2);
    std::vector<double> vectors(4);
    CHECK(matrix::symmetric_eigen(a, 2, values, vectors));
    matrix::sort_eigen_descending(values, vectors, 2);
    CHECK(values[0] == doctest::Approx(3.0).epsilon(1e-10));
    CHECK(values[1] == doctest::Approx(1.0).epsilon(1e-10));
}

TEST_CASE("numeric: LU / Cholesky / QR 最小二乘 / 薄 SVD") {
    // A = [[2,1],[1,3]]
    std::vector<double> a{2.0, 1.0, 1.0, 3.0};
    const matrix::LuFactors lu = matrix::lu_decompose(a, 2);
    CHECK(lu.ok);
    std::vector<double> b{5.0, 10.0};
    std::vector<double> x(2);
    CHECK(matrix::lu_solve(lu, b, x));
    CHECK(x[0] == doctest::Approx(1.0).epsilon(1e-10));
    CHECK(x[1] == doctest::Approx(3.0).epsilon(1e-10));

    std::vector<double> l(4);
    CHECK(matrix::cholesky(a, 2, l));
    // L Lᵀ = A：L₀₀ = √2，L₁₀ = 1/√2，L₁₁ = √(3 - 0.5)
    CHECK(l[0] == doctest::Approx(std::sqrt(2.0)).epsilon(1e-10));
    CHECK(l[2] == doctest::Approx(1.0 / std::sqrt(2.0)).epsilon(1e-10));
    std::vector<double> xc(2);
    CHECK(matrix::cholesky_solve(a, 2, b, xc));
    CHECK(xc[0] == doctest::Approx(1.0).epsilon(1e-10));
    CHECK(xc[1] == doctest::Approx(3.0).epsilon(1e-10));
    // 非正定必须失败
    std::vector<double> bad{1.0, 2.0, 2.0, 1.0};
    std::vector<double> lb(4);
    CHECK(!matrix::cholesky(bad, 2, lb));

    // 过 (0,0),(1,1),(2,2) 的直线 y = x
    std::vector<double> design{0.0, 1.0, 1.0, 1.0, 2.0, 1.0};
    std::vector<double> rhs{0.0, 1.0, 2.0};
    std::vector<double> coeff(2);
    CHECK(matrix::least_squares(design, 3, 2, rhs, coeff));
    CHECK(coeff[0] == doctest::Approx(1.0).epsilon(1e-10));
    CHECK(coeff[1] == doctest::Approx(0.0).epsilon(1e-10));

    std::vector<double> u(6);
    std::vector<double> s(2);
    std::vector<double> v(4);
    CHECK(matrix::thin_svd(design, 3, 2, u, s, v));
    CHECK(s[0] >= s[1]);
    // AᵀA = [[5,3],[3,3]] → σ² = 4 ± √10，σ₀ = √(4+√10)
    CHECK(s[0] == doctest::Approx(std::sqrt(4.0 + std::sqrt(10.0))).epsilon(1e-10));
    CHECK(s[1] == doctest::Approx(std::sqrt(4.0 - std::sqrt(10.0))).epsilon(1e-10));
}

TEST_CASE("numeric: CSR 组装与共轭梯度") {
    // [[4,1],[1,3]] x = [6,7] → x = (1, 2)
    const std::vector<numeric::Triplet> triplets{{0, 0, 4.0}, {0, 1, 1.0},
                                                 {1, 0, 1.0}, {1, 1, 3.0}};
    const numeric::CsrMatrix matrix = numeric::CsrMatrix::from_triplets(2, 2, triplets);
    CHECK(matrix.values.size() == 4);
    const std::vector<double> b{6.0, 7.0};
    std::vector<double> x{0.0, 0.0};
    CHECK(numeric::conjugate_gradient(matrix, b, x, 1e-12, 100));
    CHECK(x[0] == doctest::Approx(1.0).epsilon(1e-8));
    CHECK(x[1] == doctest::Approx(2.0).epsilon(1e-8));
}

TEST_CASE("numeric: 梯度下降与 LM 拟合") {
    const auto f = [](const std::vector<double>& p) { return (p[0] - 3.0) * (p[0] - 3.0); };
    const auto grad = [](std::span<const double> p, std::span<double> g) {
        g[0] = 2.0 * (p[0] - 3.0);
    };
    std::vector<double> x{0.0};
    const numeric::OptResult result = numeric::gradient_descent(f, grad, x, 1e-10, 1000, 0.1);
    CHECK(result.converged);
    CHECK(result.x[0] == doctest::Approx(3.0).epsilon(1e-6));

    // y = a * exp(b * t) 拟合
    const auto residual = [](const std::vector<double>& p, std::span<double> r) {
        for (int i = 0; i <= 10; ++i) {
            const double t = static_cast<double>(i) * 0.1;
            r[static_cast<std::size_t>(i)] = p[0] * std::exp(p[1] * t) - 2.0 * std::exp(0.5 * t);
        }
    };
    const auto jacobian = [](const std::vector<double>& p, std::span<double> j) {
        for (int i = 0; i <= 10; ++i) {
            const double t = static_cast<double>(i) * 0.1;
            j[static_cast<std::size_t>(i) * 2] = std::exp(p[1] * t);
            j[static_cast<std::size_t>(i) * 2 + 1] = p[0] * t * std::exp(p[1] * t);
        }
    };
    std::vector<double> params{1.0, 0.1};
    const numeric::LmResult lm = numeric::levenberg_marquardt(residual, jacobian, params, 11);
    CHECK(lm.converged);
    CHECK(lm.params[0] == doctest::Approx(2.0).epsilon(1e-6));
    CHECK(lm.params[1] == doctest::Approx(0.5).epsilon(1e-6));
}

TEST_CASE("numeric: PCA / 平面拟合 / OBB") {
    std::vector<double> samples;
    for (int i = 0; i < 40; ++i) {
        const double t = static_cast<double>(i);
        samples.push_back(t);
        samples.push_back(2.0 * t);
    }
    const numeric::PcaResult pca = numeric::pca(samples, 40, 2);
    CHECK(pca.ok);
    CHECK(pca.explained_variance_ratio[0] == doctest::Approx(1.0).epsilon(1e-9));
    CHECK(std::abs(pca.components[0]) == doctest::Approx(0.4472135955).epsilon(1e-6));

    std::vector<vec::Vec3> plane_points;
    for (int i = 0; i < 10; ++i) {
        for (int j = 0; j < 10; ++j) {
            plane_points.push_back(vec::Vec3{static_cast<double>(i), static_cast<double>(j),
                                             0.25 * static_cast<double>(i) - 0.5});
        }
    }
    const numeric::PlaneModel plane = numeric::fit_plane(plane_points);
    CHECK(plane.ok);
    CHECK(std::abs(plane.normal.z) == doctest::Approx(0.9701425001).epsilon(1e-6));
    CHECK(plane.rms == doctest::Approx(0.0).epsilon(1e-9));

    const numeric::ObbModel obb = numeric::fit_obb(plane_points);
    CHECK(obb.ok);
}

TEST_CASE("numeric: 确定性 RANSAC 直线与圆") {
    std::vector<vec::Vec2> line_points;
    for (int i = 0; i < 60; ++i) {
        const double t = static_cast<double>(i);
        line_points.push_back(vec::Vec2{t, 2.0 * t + 1.0});
    }
    // 20% 外点
    for (int i = 0; i < 15; ++i) {
        line_points.push_back(vec::Vec2{static_cast<double>(i) * 3.0, 50.0});
    }
    const numeric::Line2Model line = numeric::fit_line_2d(line_points, 0.01, 300, 12345);
    CHECK(line.ok);
    CHECK(line.inliers >= 60);
    CHECK(std::abs(line.direction.x) == doctest::Approx(0.4472135955).epsilon(1e-5));

    std::vector<vec::Vec2> circle_points;
    for (int i = 0; i < 72; ++i) {
        const double angle = 2.0 * 3.14159265358979323846 * static_cast<double>(i) / 72.0;
        circle_points.push_back(vec::Vec2{2.0 + 1.5 * std::cos(angle), -1.0 + 1.5 * std::sin(angle)});
    }
    const numeric::Circle2Model circle = numeric::fit_circle_2d(circle_points, 0.02, 300, 7);
    CHECK(circle.ok);
    CHECK(circle.inliers >= 70);
    CHECK(circle.center.x == doctest::Approx(2.0).epsilon(1e-3));
    CHECK(circle.radius == doctest::Approx(1.5).epsilon(1e-3));
}
