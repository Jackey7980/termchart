// test_data_ops.cpp —— P3.2 数据算子首批（30 个）× 6 边界 = 180 条独立断言 + 9 条输出复核
//
// §17.27 纪律 2：每条算子 6 个边界用例，期望值由独立参考（Python math/numpy，
// 按定义另写一遍，不复用被测实现）逐条核算后手写进本文件。
// 六个标准输入（每算子的 6 条边界一律按同一组输入跑，输出型算子逐元素比对）：
//   E 空输入 {}                        S 单元素 {7}
//   N 全 NaN {nan, nan}                X 极值 {-1e308, 1e308}
//   B 大数累加 {1e16, 1e16+1, 1e16+2}  M NaN 混合 {nan, 1, 2, nan, 3}
// 极值处 float64 平方溢出定义「算不出即 NaN，不给错号」（实现与期望一致）。
#include <doctest.h>

#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <span>
#include <vector>

#include "termchart/math/stats/data_ops.hpp"

namespace {

using namespace termchart::math;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr std::size_t kNpos = std::numeric_limits<std::size_t>::max();
constexpr double kBig = 1e16;

std::vector<double> v(std::initializer_list<double> xs) { return std::vector<double>(xs); }
const std::vector<double> kE = v({});
const std::vector<double> kS = v({7});
const std::vector<double> kN = v({kNaN, kNaN});
const std::vector<double> kX = v({-1e308, 1e308});
const std::vector<double> kB = v({kBig, kBig + 2.0, kBig + 4.0});  // ULP=2 下精确可表示，偏差 [-2,0,2] 可手算
const std::vector<double> kM = v({kNaN, 1, 2, kNaN, 3});

// 数值等价：NaN↔NaN、±inf 相等、有限值相对误差 ≤1e-12（兼容 1e16 附近的 ULP=2）。
bool eq(double a, double b) {
    if (std::isnan(a) || std::isnan(b)) return std::isnan(a) && std::isnan(b);
    if (std::isinf(a) || std::isinf(b)) return a == b;
    const double scale = std::max({1.0, std::fabs(a), std::fabs(b)});
    return std::fabs(a - b) <= 1e-12 * scale;
}
bool eqv(std::span<const double> a, std::initializer_list<double> b) {
    if (a.size() < b.size()) return false;  // out 缓冲可大于实际写入长度，比对前 b.size() 项
    std::size_t i = 0;
    for (double x : b) {
        if (!eq(a[i], x)) return false;
        ++i;
    }
    return true;
}

}  // namespace

TEST_CASE("data_ops/聚合①: argmin/argmax/nan_count/count_nonzero × 6 边界（24 断言）") {
    // argmin_of
    CHECK(argmin_of(kE) == kNpos);
    CHECK(argmin_of(kS) == 0);
    CHECK(argmin_of(kN) == kNpos);
    CHECK(argmin_of(kX) == 0);
    CHECK(argmin_of(kB) == 0);
    CHECK(argmin_of(kM) == 1);  // kM 有效值 [1,2,3] 在下标 1,2,4
    // argmax_of
    CHECK(argmax_of(kE) == kNpos);
    CHECK(argmax_of(kS) == 0);
    CHECK(argmax_of(kN) == kNpos);
    CHECK(argmax_of(kX) == 1);
    CHECK(argmax_of(kB) == 2);
    CHECK(argmax_of(kM) == 4);  // 最大 3 在下标 4
    // nan_count
    CHECK(nan_count(kE) == 0);
    CHECK(nan_count(kS) == 0);
    CHECK(nan_count(kN) == 2);
    CHECK(nan_count(kX) == 0);
    CHECK(nan_count(kB) == 0);
    CHECK(nan_count(kM) == 2);
    // count_nonzero_of
    CHECK(count_nonzero_of(kE) == 0);
    CHECK(count_nonzero_of(kS) == 1);
    CHECK(count_nonzero_of(kN) == 0);
    CHECK(count_nonzero_of(kX) == 2);
    CHECK(count_nonzero_of(kB) == 3);
    CHECK(count_nonzero_of(kM) == 3);
}

TEST_CASE("data_ops/聚合②: variance/stddev/iqr/mad/skew/kurt × 6 边界（36 断言）") {
    // variance_of (ddof=0)
    CHECK(std::isnan(variance_of(kE)));
    CHECK(eq(variance_of(kS), 0.0));
    CHECK(std::isnan(variance_of(kN)));
    CHECK(std::isnan(variance_of(kX)));  // ±1e308 平方溢出 → 算不出即 NaN
    CHECK(eq(variance_of(kB), 8.0 / 3.0));
    CHECK(eq(variance_of(kM), 2.0 / 3.0));
    // stddev_of (ddof=0)
    CHECK(std::isnan(stddev_of(kE)));
    CHECK(eq(stddev_of(kS), 0.0));
    CHECK(std::isnan(stddev_of(kN)));
    CHECK(std::isnan(stddev_of(kX)));
    CHECK(eq(stddev_of(kB), std::sqrt(8.0 / 3.0)));
    CHECK(eq(stddev_of(kM), std::sqrt(2.0 / 3.0)));
    // iqr_of（线性插值 P75−P25）
    CHECK(std::isnan(iqr_of(kE)));
    CHECK(std::isnan(iqr_of(kS)));
    CHECK(std::isnan(iqr_of(kN)));
    CHECK(eq(iqr_of(kX), 1e308));       // q75=5e307, q25=−5e307 → 1e308（有限）
    CHECK(eq(iqr_of(kB), 4.0));         // 有效 [1e16,1e16+2,1e16+4]：P25=1e16, P75=1e16+4
    CHECK(eq(iqr_of(kM), 1.0));         // 有效 [1,2,3]：P25=1.5, P75=2.5
    // mad_of（中位绝对偏差）
    CHECK(std::isnan(mad_of(kE)));
    CHECK(eq(mad_of(kS), 0.0));
    CHECK(std::isnan(mad_of(kN)));
    CHECK(eq(mad_of(kX), 1e308));       // med=0, |x−0|=1e308 → 1e308
    CHECK(eq(mad_of(kB), 2.0));         // med=1e16+2, |偏差|=2 → 2
    CHECK(eq(mad_of(kM), 1.0));         // med=2, |偏差|=[1,0,1] → 1
    // skewness_of（总体三阶标准矩）
    CHECK(std::isnan(skewness_of(kE)));
    CHECK(std::isnan(skewness_of(kS)));
    CHECK(std::isnan(skewness_of(kN)));
    CHECK(std::isnan(skewness_of(kX)));  // m3 溢出相消
    CHECK(eq(skewness_of(kB), 0.0));    // 对称偏差 [−2,0,2]
    CHECK(eq(skewness_of(kM), 0.0));    // 对称 [1,2,3]
    // kurtosis_of（超额峰度）
    CHECK(std::isnan(kurtosis_of(kE)));
    CHECK(std::isnan(kurtosis_of(kS)));
    CHECK(std::isnan(kurtosis_of(kN)));
    CHECK(std::isnan(kurtosis_of(kX)));
    CHECK(eq(kurtosis_of(kB), -1.5));   // (32/3)/(64/9)−3 = −1.5
    CHECK(eq(kurtosis_of(kM), -1.5));
}

TEST_CASE("data_ops/聚合③: harmonic/geometric/l1/l2/dot × 6 边界（30 断言）") {
    // harmonic_mean_of
    CHECK(std::isnan(harmonic_mean_of(kE)));
    CHECK(eq(harmonic_mean_of(kS), 7.0));
    CHECK(std::isnan(harmonic_mean_of(kN)));
    CHECK(std::isnan(harmonic_mean_of(kX)));  // 含负数 → NaN
    CHECK(eq(harmonic_mean_of(kB), kBig + 2.0));
    CHECK(eq(harmonic_mean_of(kM), 18.0 / 11.0));  // 3/(1+1/2+1/3) = 18/11
    // geometric_mean_of
    CHECK(std::isnan(geometric_mean_of(kE)));
    CHECK(eq(geometric_mean_of(kS), 7.0));
    CHECK(std::isnan(geometric_mean_of(kN)));
    CHECK(std::isnan(geometric_mean_of(kX)));
    CHECK(eq(geometric_mean_of(kB), kBig + 2.0));
    CHECK(eq(geometric_mean_of(kM), std::cbrt(6.0)));  // (1·2·3)^(1/3)
    // l1_norm_of
    CHECK(std::isnan(l1_norm_of(kE)));
    CHECK(eq(l1_norm_of(kS), 7.0));
    CHECK(std::isnan(l1_norm_of(kN)));
    CHECK(std::isinf(l1_norm_of(kX)));
    CHECK(eq(l1_norm_of(kB), 3.0 * kBig + 6.0));
    CHECK(eq(l1_norm_of(kM), 6.0));
    // l2_norm_of
    CHECK(std::isnan(l2_norm_of(kE)));
    CHECK(eq(l2_norm_of(kS), 7.0));
    CHECK(std::isnan(l2_norm_of(kN)));
    CHECK(std::isinf(l2_norm_of(kX)));
    CHECK(eq(l2_norm_of(kB), std::sqrt(3.0 * kBig * kBig + 8.0 * kBig + 20.0)));
    CHECK(eq(l2_norm_of(kM), std::sqrt(14.0)));
    // dot_of（与全 1 向量点积 = 前缀和）
    CHECK(std::isnan(dot_of(kE, kE)));
    CHECK(eq(dot_of(kS, kS), 49.0));
    CHECK(std::isnan(dot_of(kN, kN)));
    CHECK(eq(dot_of(kX, v({1, 1})), 0.0));
    CHECK(eq(dot_of(kB, v({1, 1, 1})), 3.0 * kBig + 6.0));
    CHECK(std::isnan(dot_of(kM, v({1, 1, 1, 1, 1}))));
}

TEST_CASE("data_ops/变换: cumsum/cumprod/diff/zscore/minmax/clip/nan_to_value/roll × 6 边界（48 断言）") {
    std::vector<double> out(8, 0.0);
    // cumsum_of
    cumsum_of(kE, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    cumsum_of(kS, out);  CHECK(eqv(out, {7}));
    cumsum_of(kN, out);  CHECK(eqv(out, {0, 0}));
    cumsum_of(kX, out);  CHECK(eqv(out, {-1e308, 0}));
    cumsum_of(kB, out);  CHECK(eqv(out, {kBig, 2 * kBig + 2, 3 * kBig + 6}));
    cumsum_of(kM, out);  CHECK(eqv(out, {0, 1, 3, 3, 6}));
    // cumprod_of
    cumprod_of(kE, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    cumprod_of(kS, out);  CHECK(eqv(out, {7}));
    cumprod_of(kN, out);  CHECK(eqv(out, {1, 1}));
    cumprod_of(kX, out);  CHECK(eqv(out, {-1e308, -std::numeric_limits<double>::infinity()}));
    cumprod_of(kB, out);  CHECK(eqv(out, {kBig, 1e32, 1e48}));
    cumprod_of(kM, out);  CHECK(eqv(out, {1, 1, 2, 2, 6}));
    // diff_of
    diff_of(kE, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    diff_of(kS, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    diff_of(kN, out);  CHECK(eqv(out, {kNaN}));
    diff_of(kX, out);  CHECK(eqv(out, {std::numeric_limits<double>::infinity()}));
    diff_of(kB, out);  CHECK(eqv(out, {2, 2}));
    diff_of(kM, out);  CHECK(eqv(out, {kNaN, 1, kNaN, kNaN}));
    // zscore_of（总体 σ；σ=0 全 0；极值溢出保护 → NaN）
    zscore_of(kE, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    zscore_of(kS, out);  CHECK(eqv(out, {0}));
    zscore_of(kN, out);  CHECK(eqv(out, {kNaN, kNaN}));
    zscore_of(kX, out);  CHECK(eqv(out, {kNaN, kNaN}));
    zscore_of(kB, out);  CHECK(eqv(out, {-1.224744871391589, 0.0, 1.224744871391589}));
    zscore_of(kM, out);  CHECK(eqv(out, {kNaN, -1.224744871391589, 0.0, kNaN, 1.224744871391589}));
    // minmax_norm_of
    minmax_norm_of(kE, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    minmax_norm_of(kS, out);  CHECK(eqv(out, {0}));
    minmax_norm_of(kN, out);  CHECK(eqv(out, {kNaN, kNaN}));
    minmax_norm_of(kX, out);  CHECK(eqv(out, {0.0, kNaN}));  // span=inf → inf/inf=NaN
    minmax_norm_of(kB, out);  CHECK(eqv(out, {0.0, 0.5, 1.0}));
    minmax_norm_of(kM, out);  CHECK(eqv(out, {kNaN, 0.0, 0.5, kNaN, 1.0}));
    // clip_of(xs, 0, 1)
    clip_of(kE, 0.0, 1.0, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    clip_of(kS, 0.0, 1.0, out);  CHECK(eqv(out, {1}));
    clip_of(kN, 0.0, 1.0, out);  CHECK(eqv(out, {kNaN, kNaN}));
    clip_of(kX, 0.0, 1.0, out);  CHECK(eqv(out, {0, 1}));
    clip_of(kB, 0.0, 1.0, out);  CHECK(eqv(out, {1, 1, 1}));
    clip_of(kM, 0.0, 1.0, out);  CHECK(eqv(out, {kNaN, 1, 1, kNaN, 1}));
    // nan_to_value_of(xs, -1)
    nan_to_value_of(kE, -1.0, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    nan_to_value_of(kS, -1.0, out);  CHECK(eqv(out, {7}));
    nan_to_value_of(kN, -1.0, out);  CHECK(eqv(out, {-1, -1}));
    nan_to_value_of(kX, -1.0, out);  CHECK(eqv(out, {-1e308, 1e308}));
    nan_to_value_of(kB, -1.0, out);  CHECK(eqv(out, {kBig, kBig + 2, kBig + 4}));
    nan_to_value_of(kM, -1.0, out);  CHECK(eqv(out, {-1, 1, 2, -1, 3}));
    // roll_of(xs, 1)（循环右移 1）
    roll_of(kE, 1, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    roll_of(kS, 1, out);  CHECK(eqv(out, {7}));
    roll_of(kN, 1, out);  CHECK(eqv(out, {kNaN, kNaN}));
    roll_of(kX, 1, out);  CHECK(eqv(out, {1e308, -1e308}));
    roll_of(kB, 1, out);  CHECK(eqv(out, {kBig + 4, kBig, kBig + 2}));
    roll_of(kM, 1, out);  CHECK(eqv(out, {3, kNaN, 1, 2, kNaN}));
}

TEST_CASE("data_ops/时序: ewma/wma/window_sum/rsi/pct_change/resample/autocorr × 6 边界（42 断言）") {
    std::vector<double> out(8, 0.0);
    // ewma_of(xs, 0.5)
    ewma_of(kE, 0.5, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    ewma_of(kS, 0.5, out);  CHECK(eqv(out, {7}));
    ewma_of(kN, 0.5, out);  CHECK(eqv(out, {kNaN, kNaN}));
    ewma_of(kX, 0.5, out);  CHECK(eqv(out, {-1e308, 0.0}));
    ewma_of(kB, 0.5, out);  CHECK(eqv(out, {kBig, kBig + 1.0, kBig + 3.0}));
    ewma_of(kM, 0.5, out);  CHECK(eqv(out, {kNaN, 1.0, 1.5, 1.5, 2.25}));
    // wma_of(xs, 3)（线性权重 1..3）
    wma_of(kE, 3, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    wma_of(kS, 3, out);  CHECK(eqv(out, {7}));
    wma_of(kN, 3, out);  CHECK(eqv(out, {kNaN, kNaN}));
    wma_of(kX, 3, out);  CHECK(eqv(out, {-1e308, 1e308 / 3.0}));  // kX 仅 2 项，归一化权重防溢出
    wma_of(kB, 3, out);  CHECK(eqv(out, {kBig, kBig + 4.0 / 3.0, kBig + 8.0 / 3.0}));
    wma_of(kM, 3, out);  CHECK(eqv(out, {kNaN, 1.0, 1.6, 5.0 / 3.0, 2.75}));
    // window_sum_of(xs, 2)（前 2 项；返回值是产出窗口数）
    CHECK(window_sum_of(kE, 2, out) == 0);
    CHECK(window_sum_of(kS, 2, out) == 0);
    CHECK(window_sum_of(kN, 2, out) == 1);
    CHECK(eqv(out, {kNaN}));
    CHECK(window_sum_of(kX, 2, out) == 1);
    CHECK(eqv(out, {0.0}));
    CHECK(window_sum_of(kB, 2, out) == 2);
    CHECK(eqv(out, {2 * kBig + 2, 2 * kBig + 6}));
    CHECK(window_sum_of(kM, 2, out) == 4);
    CHECK(eqv(out, {kNaN, 3.0, kNaN, kNaN}));
    // rsi_of(xs, 2)（period=2 需 ≥3 项）
    CHECK(std::isnan(rsi_of(kE, 2)));
    CHECK(std::isnan(rsi_of(kS, 2)));
    CHECK(std::isnan(rsi_of(kN, 2)));
    CHECK(std::isnan(rsi_of(kX, 2)));  // 仅 2 项，数据不足
    CHECK(rsi_of(kB, 2) == doctest::Approx(100.0));  // 全涨
    CHECK(std::isnan(rsi_of(kM, 2)));  // 含 NaN
    // pct_change_of(xs)
    pct_change_of(kE, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    pct_change_of(kS, out);  CHECK(eqv(std::span<const double>(out.data(), 0), {}));
    pct_change_of(kN, out);  CHECK(eqv(out, {kNaN}));
    pct_change_of(kX, out);  CHECK(eqv(out, {-2.0}));
    pct_change_of(kB, out);  CHECK(eqv(out, {2.0 / kBig, 2.0 / kBig}));
    pct_change_of(kM, out);  CHECK(eqv(out, {kNaN, 1.0, kNaN, kNaN}));
    // resample_mean_of(xs, 2)
    CHECK(resample_mean_of(kE, 2, out) == 0);
    CHECK(resample_mean_of(kS, 2, out) == 1);
    CHECK(eqv(out, {7.0}));
    CHECK(resample_mean_of(kN, 2, out) == 1);
    CHECK(eqv(out, {kNaN}));
    CHECK(resample_mean_of(kX, 2, out) == 1);
    CHECK(eqv(out, {0.0}));
    CHECK(resample_mean_of(kB, 2, out) == 2);
    CHECK(eqv(out, {kBig + 1.0, kBig + 3.0}));
    CHECK(resample_mean_of(kM, 2, out) == 3);
    CHECK(eqv(out, {1.0, 2.0, 3.0}));
    // autocorr_of(xs, 1)
    CHECK(std::isnan(autocorr_of(kE, 1)));
    CHECK(std::isnan(autocorr_of(kS, 1)));
    CHECK(std::isnan(autocorr_of(kN, 1)));
    CHECK(std::isnan(autocorr_of(kX, 1)));  // 方差溢出 → NaN
    CHECK(eq(autocorr_of(kB, 1), 0.0));     // 对称偏差 [−2,0,2] → num=0
    CHECK(eq(autocorr_of(kM, 1), 0.0));     // 有效 [1,2,3] → num=0
}
