// math/numeric/root_finding.hpp —— 二分 / 牛顿 / 割线 / Brent（header-only）
//
// 统一返回 RootResult 而不是裸 double：调用方必须能区分"收敛到根"和"跑了 100 轮
// 还在乱跳"。失败时 x 里是最后一次迭代点（best effort），converged == false。
//
// 失败长什么样（6 条黄金法则之八）：
//   * 区间法（bisect / brent）：两端同号 → 立即返回 converged=false，iterations=0；
//   * 导数法（newton）：导数恰为 0 或非有限 → 立即失败；步长把 x 推到 |x|>1e12 视为发散；
//   * 割线法：两次函数值相等（斜率 0）→ 失败；
//   * 任何一次函数求值返回 NaN/Inf → 失败。
#ifndef TERMCHART_MATH_NUMERIC_ROOT_FINDING_HPP
#define TERMCHART_MATH_NUMERIC_ROOT_FINDING_HPP

#include <cmath>
#include <limits>

namespace termchart::math::numeric {

struct RootResult {
    double x = 0.0;
    double f = 0.0;
    int iterations = 0;
    bool converged = false;
};

namespace detail {

inline bool usable(double v) noexcept { return std::isfinite(v); }

}  // namespace detail

// 二分：要求 f(a)、f(b) 异号。收敛判据取 |f| <= tol 或区间宽度 <= tol。
template <class F>
[[nodiscard]] RootResult bisect(F&& f, double a, double b, double tol = 1e-12, int max_iter = 200) {
    RootResult r;
    r.x = a;
    double fa = f(a);
    double fb = f(b);
    if (!detail::usable(fa) || !detail::usable(fb)) return r;
    if (fa == 0.0) {
        r.f = 0.0;
        r.converged = true;
        return r;
    }
    if (fb == 0.0) {
        r.x = b;
        r.f = 0.0;
        r.converged = true;
        return r;
    }
    if ((fa > 0.0) == (fb > 0.0)) return r;

    for (int it = 1; it <= max_iter; ++it) {
        const double mid = 0.5 * (a + b);
        const double fm = f(mid);
        r.iterations = it;
        r.x = mid;
        r.f = fm;
        if (!detail::usable(fm)) return r;
        if (std::abs(fm) <= tol || (b - a) <= tol) {
            r.converged = true;
            return r;
        }
        if ((fa > 0.0) == (fm > 0.0)) {
            a = mid;
            fa = fm;
        } else {
            b = mid;
            fb = fm;
        }
    }
    return r;
}

// 牛顿法：需要解析导数。步长超过 1e12 或点跑到 1e12 之外视为发散。
template <class F, class DF>
[[nodiscard]] RootResult newton(F&& f, DF&& df, double x0, double tol = 1e-12, int max_iter = 100) {
    RootResult r;
    r.x = x0;
    double fx = f(x0);
    r.f = fx;
    if (!detail::usable(fx)) return r;

    for (int it = 1; it <= max_iter; ++it) {
        const double slope = df(r.x);
        if (!detail::usable(slope) || slope == 0.0) return r;
        const double step = fx / slope;
        if (!detail::usable(step)) return r;
        r.x -= step;
        if (!detail::usable(r.x) || std::abs(r.x) > 1e12) return r;
        fx = f(r.x);
        r.iterations = it;
        r.f = fx;
        if (!detail::usable(fx)) return r;
        if (std::abs(step) <= tol || std::abs(fx) <= tol) {
            r.converged = true;
            return r;
        }
    }
    return r;
}

// 割线法：不需要导数，需要两个初始点。
template <class F>
[[nodiscard]] RootResult secant(F&& f, double x0, double x1, double tol = 1e-12, int max_iter = 100) {
    RootResult r;
    r.x = x1;
    double f0 = f(x0);
    double f1 = f(x1);
    if (!detail::usable(f0) || !detail::usable(f1)) return r;

    for (int it = 1; it <= max_iter; ++it) {
        const double denom = f1 - f0;
        if (denom == 0.0 || !detail::usable(denom)) return r;
        const double step = f1 * (x1 - x0) / denom;
        if (!detail::usable(step)) return r;
        const double x2 = x1 - step;
        if (!detail::usable(x2) || std::abs(x2) > 1e12) return r;
        const double f2 = f(x2);
        r.iterations = it;
        r.x = x2;
        r.f = f2;
        if (!detail::usable(f2)) return r;
        if (std::abs(step) <= tol || std::abs(f2) <= tol) {
            r.converged = true;
            return r;
        }
        x0 = x1;
        f0 = f1;
        x1 = x2;
        f1 = f2;
    }
    return r;
}

// Brent：反抛物线 + 割线 + 二分三者保底，是"无导数时的默认实现"（结构文档 5.7）。
template <class F>
[[nodiscard]] RootResult brent(F&& f, double a, double b, double tol = 1e-12, int max_iter = 100) {
    RootResult r;
    r.x = a;
    double fa = f(a);
    double fb = f(b);
    if (!detail::usable(fa) || !detail::usable(fb)) return r;
    if (fa == 0.0) {
        r.converged = true;
        return r;
    }
    if (fb == 0.0) {
        r.x = b;
        r.converged = true;
        return r;
    }
    if ((fa > 0.0) == (fb > 0.0)) return r;

    constexpr double eps = std::numeric_limits<double>::epsilon();
    double c = a;
    double fc = fa;
    double d = b - a;
    double e = d;

    for (int it = 1; it <= max_iter; ++it) {
        if ((fb > 0.0) == (fc > 0.0)) {
            c = a;
            fc = fa;
            d = b - a;
            e = d;
        }
        if (std::abs(fc) < std::abs(fb)) {
            a = b;
            b = c;
            c = a;
            fa = fb;
            fb = fc;
            fc = fa;
        }
        const double tol1 = 2.0 * eps * std::abs(b) + 0.5 * tol;
        const double xm = 0.5 * (c - b);
        if (std::abs(xm) <= tol1 || fb == 0.0) {
            r.x = b;
            r.f = fb;
            r.iterations = it;
            r.converged = true;
            return r;
        }
        if (std::abs(e) >= tol1 && std::abs(fa) > std::abs(fb)) {
            const double s = fb / fa;
            double p = 0.0;
            double q = 0.0;
            if (a == c) {  // 割线
                p = 2.0 * xm * s;
                q = 1.0 - s;
            } else {  // 反二次插值
                const double qa = fa / fc;
                const double rb = fb / fc;
                p = s * (2.0 * xm * qa * (qa - rb) - (b - a) * (rb - 1.0));
                q = (qa - 1.0) * (rb - 1.0) * (s - 1.0);
            }
            if (p > 0.0) {
                q = -q;
            } else {
                p = -p;
            }
            const double limit = 3.0 * xm * q - std::abs(tol1 * q);
            if (2.0 * p < (limit < std::abs(e * q) ? limit : std::abs(e * q))) {
                e = d;
                d = p / q;
            } else {
                d = xm;
                e = d;
            }
        } else {
            d = xm;
            e = d;
        }
        a = b;
        fa = fb;
        b += std::abs(d) > tol1 ? d : (xm > 0.0 ? tol1 : -tol1);
        fb = f(b);
        r.iterations = it;
        r.x = b;
        r.f = fb;
        if (!detail::usable(fb)) return r;
    }
    return r;
}

}  // namespace termchart::math::numeric

#endif  // TERMCHART_MATH_NUMERIC_ROOT_FINDING_HPP
