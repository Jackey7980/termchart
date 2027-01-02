// math/roots/solve.hpp —— M4 内核：单调区间求根（牛顿 + 二分兜底）（纯函数）
//
// 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：CubicBezier 求值、
// Bounce 落点求根、§9.9 的逆缓动 time_at_x 全部共用这一份求根器，收敛口径
// 只有一份。
//
// 口径（§6.3）：牛顿迭代 3 次 + 二分兜底，保证导数退化（非单调段）也收敛；
// f 必须在 [lo,hi] 上连续，且 f(lo) 与 f(hi) 把 target 夹在中间，否则返回
// NaN（调用方先保证区间合法，不在热路径上做防御式展开）。
#ifndef TERMCHART_MATH_ROOTS_SOLVE_HPP
#define TERMCHART_MATH_ROOTS_SOLVE_HPP

#include <cmath>
#include <limits>
#include <type_traits>

namespace termchart::math {

// 在 [lo,hi] 上解 f(x) == target。
//   f  ：被求根函数；
//   df ：导数（传 nullptr → 纯二分；传可调用 → 牛顿 + 二分兜底）；
//   tol：x 精度；iter_max 兜底迭代上限。
// 返回根；区间不夹取目标时返回 NaN。
/// M4 入口：单调区间内牛顿 + 二分兜底求根（语义与限制见上方注释）。
template <typename F, typename Df>
/// M4 入口（见上方注释）：牛顿 + 二分兜底，df 传 nullptr 走纯二分。
[[nodiscard]] double solve_monotonic(F&& f, Df&& df, double target, double lo, double hi,
                                     double tol = 1e-14, int iter_max = 64) noexcept {
    constexpr bool kHasDerivative = !std::is_null_pointer_v<std::decay_t<Df>>;
    double a = lo;
    double b = hi;
    double fa = f(a) - target;
    double fb = f(b) - target;
    if (!std::isfinite(fa) || !std::isfinite(fb) || fa == 0.0) {
        return fa == 0.0 ? a : std::numeric_limits<double>::quiet_NaN();
    }
    if (fb == 0.0) {
        return b;
    }
    if ((fa < 0.0) == (fb < 0.0)) {
        return std::numeric_limits<double>::quiet_NaN();  // 未夹住：调用方传错区间
    }

    // 牛顿起点取中点；导数无效或越界时回退二分。
    double x = 0.5 * (a + b);
    for (int i = 0; i < iter_max; ++i) {
        const double e = f(x) - target;
        if (e == 0.0) {
            return x;
        }
        bool progressed = false;
        if constexpr (kHasDerivative) {
            const double d = df(x);
            if (std::isfinite(d) && d != 0.0) {
                const double xn = x - e / d;
                if (xn > a && xn < b) {
                    x = xn;
                    progressed = true;
                }
            }
        }
        if (!progressed) {
            // 二分兜底（含牛顿 3 次后仍未收敛的情形）。
            x = 0.5 * (a + b);
        }
        // 维持夹逼区间。
        const double fe = f(x) - target;
        if ((fe < 0.0) == (fa < 0.0)) {
            a = x;
            fa = fe;
        } else {
            b = x;
            fb = fe;
        }
        if (b - a <= tol) {
            return 0.5 * (a + b);
        }
    }
    return 0.5 * (a + b);
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_ROOTS_SOLVE_HPP
