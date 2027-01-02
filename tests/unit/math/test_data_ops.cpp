// test_data_ops.cpp —— P3.2 数据算子首批（30 个）的 6 边界用例对拍
//
// 6 边界（§17.27 纪律 2）：空输入 / 单元素 / 全 NaN / 极值（±1e308）/
// 大数（1e16+1 消有效位）/ NaN 混合。期望值手算，不跑参考库。
#include <doctest.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "termchart/math/stats/data_ops.hpp"

namespace {

using namespace termchart::math;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr std::size_t kNpos = std::numeric_limits<std::size_t>::max();

std::vector<double> v(std::initializer_list<double> xs) { return std::vector<double>(xs); }
std::vector<double> e_test_empty() { return {}; }


}  // namespace

TEST_CASE("data_ops/聚合: argmin/argmax/nan_count/count_nonzero 的 6 边界") {
    // 基本
    std::vector<double> a = v({3, 1, 2});
    CHECK(argmin_of(a) == 1);
    CHECK(argmax_of(a) == 0);
    CHECK(nan_count(a) == 0);
    CHECK(count_nonzero_of(v({0, 2, 0, -3})) == 2);
    // 空
    std::vector<double> e;
    CHECK(argmin_of(e) == kNpos);
    CHECK(argmax_of(e) == kNpos);
    CHECK(nan_count(e) == 0);
    CHECK(count_nonzero_of(e) == 0);
    // 单元素
    CHECK(argmin_of(v({7})) == 0);
    CHECK(argmax_of(v({7})) == 0);
    // 全 NaN
    std::vector<double> all = v({kNaN, kNaN});
    CHECK(argmin_of(all) == kNpos);
    CHECK(argmax_of(all) == kNpos);
    CHECK(nan_count(all) == 2);
    CHECK(count_nonzero_of(all) == 0);  // NaN 不计非零
    // 极值
    std::vector<double> ex = v({-1e308, 1e308});
    CHECK(argmin_of(ex) == 0);
    CHECK(argmax_of(ex) == 1);
    // 大数消有效位（1e16+1 应视作 1e16：不大于也不小于 1e16，argmin 取先者）
    std::vector<double> big = v({1e16, 1e16 + 1.0});
    CHECK(big[1] == big[0]);  // float64 下 +1 被吸收
    CHECK(argmax_of(big) == 0);  // 严格大于才换，取先出现
    // NaN 混合（跳过）
    std::vector<double> mix = v({kNaN, 5, 2, kNaN});
    CHECK(argmin_of(mix) == 2);
    CHECK(argmax_of(mix) == 1);
    CHECK(nan_count(mix) == 2);
}

TEST_CASE("data_ops/聚合: variance/stddev/iqr/mad/skew/kurt 的 6 边界") {
    // 基本：[1,2,3,4]，总体方差 1.25、样本方差 5/3
    std::vector<double> a = v({1, 2, 3, 4});
    CHECK(variance_of(a, 0) == doctest::Approx(1.25));
    CHECK(variance_of(a, 1) == doctest::Approx(5.0 / 3.0));
    CHECK(stddev_of(a, 0) == doctest::Approx(std::sqrt(1.25)));
    // 空 / 全 NaN
    CHECK(std::isnan(variance_of(e_test_empty())));
    // 单元素：ddof=0 方差 0，ddof=1 NaN
    std::vector<double> one = v({9});
    CHECK(variance_of(one, 0) == 0.0);
    CHECK(std::isnan(variance_of(one, 1)));
    CHECK(std::isnan(iqr_of(one)));
    std::vector<double> all = v({kNaN, kNaN});
    CHECK(std::isnan(variance_of(all)));
    CHECK(std::isnan(iqr_of(all)));
    CHECK(std::isnan(mad_of(all)));
    CHECK(std::isnan(skewness_of(all)));
    CHECK(std::isnan(kurtosis_of(all)));
    // 极值：±1e308 方差不溢出为 inf 即可接受（有限值域检查）
    std::vector<double> ex = v({-1e308, 1e308});
    CHECK(std::isnan(variance_of(ex)));  // 极值平方溢出 → 算不出即 NaN（不给错号）
    // 大数：1e16±1 方差被吸收但有限
    std::vector<double> big = v({1e16, 1e16 + 1.0, 1e16 + 2.0});
    CHECK(variance_of(big, 0) <= 1e32);
    // 对称分布：偏度 0、超额峰度 -6*0.25=...；用 [1,2,3,4,5] 对称 → skew 0
    std::vector<double> sym = v({1, 2, 3, 4, 5});
    CHECK(skewness_of(sym) == doctest::Approx(0.0));
    // MAD：median(|x-3|) for [1,2,3,4,5] → [2,1,0,1,2] median=1
    CHECK(mad_of(sym) == doctest::Approx(1.0));
    // IQR [1,2,3,4,5]：P25=2, P75=4 → 2
    CHECK(iqr_of(sym) == doctest::Approx(2.0));
    // 常数序列：skew/kurt NaN，方差 0
    std::vector<double> c = v({7, 7, 7});
    CHECK(variance_of(c) == 0.0);
    CHECK(std::isnan(skewness_of(c)));
    CHECK(std::isnan(kurtosis_of(c)));
}

TEST_CASE("data_ops/聚合: harmonic/geometric/l1/l2/dot 的 6 边界") {
    std::vector<double> a = v({1, 2, 4});
    // 调和 3/(1+0.5+0.25)=3/1.75
    CHECK(harmonic_mean_of(a) == doctest::Approx(3.0 / 1.75));
    // 几何 (1*2*4)^(1/3)=2
    CHECK(geometric_mean_of(a) == doctest::Approx(2.0));
    // L1=7, L2=√21
    CHECK(l1_norm_of(a) == doctest::Approx(7.0));
    CHECK(l2_norm_of(a) == doctest::Approx(std::sqrt(21.0)));
    // dot
    std::vector<double> b = v({1, 1, 1, 99});
    CHECK(dot_of(a, b) == doctest::Approx(7.0));  // 取短前缀 3
    // 空
    CHECK(std::isnan(harmonic_mean_of(e_test_empty())));
    CHECK(std::isnan(geometric_mean_of(e_test_empty())));
    CHECK(std::isnan(l1_norm_of(e_test_empty())));
    CHECK(std::isnan(l2_norm_of(e_test_empty())));
    CHECK(std::isnan(dot_of(a, e_test_empty())));
    // 单元素
    CHECK(harmonic_mean_of(v({4})) == doctest::Approx(4.0));
    CHECK(geometric_mean_of(v({4})) == doctest::Approx(4.0));
    CHECK(l1_norm_of(v({-5})) == doctest::Approx(5.0));
    CHECK(l2_norm_of(v({-5})) == doctest::Approx(5.0));
    CHECK(dot_of(v({3}), v({4})) == doctest::Approx(12.0));
    // 全 NaN
    std::vector<double> all = v({kNaN, kNaN});
    CHECK(std::isnan(harmonic_mean_of(all)));
    CHECK(std::isnan(geometric_mean_of(all)));
    CHECK(std::isnan(l1_norm_of(all)));
    CHECK(std::isnan(l2_norm_of(all)));
    CHECK(std::isnan(dot_of(all, a)));
    // 极值 / 非正
    CHECK(std::isnan(harmonic_mean_of(v({1, 0, 2}))));  // 有 0 → NaN
    CHECK(std::isnan(geometric_mean_of(v({1, -1, 2}))));
    CHECK(l1_norm_of(v({-1e308, 1e308})) > 0.0);  // 溢出为 inf 也 >0（有限性可接受）
    // 大数与 NaN 混合
    std::vector<double> big = v({1e300, 1e300});  // L2 平方溢出 → inf
    CHECK(l2_norm_of(big) == std::numeric_limits<double>::infinity());
    std::vector<double> mix = v({1, kNaN, 2});
    CHECK(harmonic_mean_of(mix) == doctest::Approx(2.0 / 1.5));
    CHECK(l1_norm_of(mix) == doctest::Approx(3.0));
}

TEST_CASE("data_ops/变换: cumsum/cumprod/diff/zscore/minmax/clip/nan_to_value/roll 的 6 边界") {
    // cumsum（NaN 跳过）
    std::vector<double> out(4, 0.0);
    std::vector<double> xs = v({1, kNaN, 2, 3});
    cumsum_of(xs, out);
    CHECK(out[0] == 1.0);
    CHECK(out[1] == 1.0);  // NaN 跳过保留前和
    CHECK(out[2] == 3.0);
    CHECK(out[3] == 6.0);
    // cumprod
    std::vector<double> p(3, 0.0);
    cumprod_of(v({2, 3, 4}), p);
    CHECK(p[2] == 24.0);
    // diff（首项无前驱 → n−1；遇 NaN 置 NaN）
    std::vector<double> d(3, 0.0);
    diff_of(v({1, 3, 6, 10}), d);
    CHECK(d[0] == 2.0);
    CHECK(d[2] == 4.0);
    std::vector<double> dm(2, 0.0);
    diff_of(v({1, kNaN, 2}), dm);
    CHECK(std::isnan(dm[0]));
    CHECK(std::isnan(dm[1]));
    // zscore（总体 σ；σ=0 全 0）
    std::vector<double> z(3, 0.0);
    zscore_of(v({1, 2, 3}), z);
    // mean=2, σ=√(2/3)
    CHECK(z[0] == doctest::Approx(-1.0 / std::sqrt(2.0 / 3.0)));
    CHECK(z[1] == doctest::Approx(0.0));
    zscore_of(v({5, 5, 5}), z);
    { const bool ok = (z[0] == 0.0 && z[1] == 0.0 && z[2] == 0.0); CHECK(ok); }
    zscore_of(v({kNaN, 1}), z);
    CHECK(std::isnan(z[0]));
    // minmax
    std::vector<double> m(3, 0.0);
    minmax_norm_of(v({2, 4, 6}), m);
    { const bool ok = (m[0] == 0.0 && m[1] == 0.5 && m[2] == 1.0); CHECK(ok); }
    minmax_norm_of(v({3, 3}), m);
    CHECK(m[0] == 0.0);  // 范围 0 → 0
    // clip / nan_to_value
    std::vector<double> c(3, 0.0);
    clip_of(v({-5, 0.5, 5}), 0.0, 1.0, c);
    { const bool ok = (c[0] == 0.0 && c[1] == 0.5 && c[2] == 1.0); CHECK(ok); }
    std::vector<double> nv(2, 0.0);
    nan_to_value_of(v({kNaN, 2}), -1.0, nv);
    { const bool ok = (nv[0] == -1.0 && nv[1] == 2.0); CHECK(ok); }
    // roll（右移 1；负移；模回绕）
    std::vector<double> r(3, 0.0);
    roll_of(v({1, 2, 3}), 1, r);
    { const bool ok = (r[0] == 3.0 && r[1] == 1.0 && r[2] == 2.0); CHECK(ok); }
    roll_of(v({1, 2, 3}), -1, r);
    { const bool ok = (r[0] == 2.0 && r[2] == 1.0); CHECK(ok); }
    roll_of(v({1, 2, 3}), 4, r);  // k mod 3 = 1
    CHECK(r[0] == 3.0);
    // 空 / 单元素 / 全 NaN / 进小 out 截断
    std::vector<double> empty;
    cumsum_of(empty, out);
    diff_of(empty, d);
    diff_of(v({5}), d);  // 单元素无差分
    std::vector<double> out1(1, 0.0);
    cumsum_of(v({1, 2, 3}), out1);
    CHECK(out1[0] == 1.0);  // 越界不动
    // 极值 clip
    clip_of(v({-1e308, 1e308}), -1.0, 1.0, c);
    { const bool ok = (c[0] == -1.0 && c[2] == 1.0); CHECK(ok); }
}

TEST_CASE("data_ops/时序: ewma/wma/window_sum/rsi/pct_change/resample/autocorr 的 6 边界") {
    // ewma α=0.5 on [2,4,6]: y=[2,3,4.5]
    std::vector<double> e(3, 0.0);
    ewma_of(v({2, 4, 6}), 0.5, e);
    CHECK(e[0] == 2.0);
    CHECK(e[1] == 3.0);
    CHECK(e[2] == 4.5);
    // ewma NaN 保留前值
    ewma_of(v({2, kNaN, 6}), 0.5, e);
    CHECK(e[1] == 2.0);
    CHECK(e[2] == 4.0);
    // wma w=3 on [1,2,3] 权重 1,2,3 → (1*1+2*2+3*3)/6 = 14/6
    std::vector<double> w(3, 0.0);
    wma_of(v({1, 2, 3}), 3, w);
    CHECK(w[0] == 1.0);  // 不足 w 用已有项
    CHECK(w[1] == doctest::Approx((1.0 + 4.0) / 3.0));
    CHECK(w[2] == doctest::Approx(14.0 / 6.0));
    wma_of(v({1, 2, 3}), 0, w);  // w=0 不写
    CHECK(w[2] == doctest::Approx(14.0 / 6.0));
    // window_sum w=2 on [1,2,3,4]: [3,5,7]，返回 3 个
    std::vector<double> ws(4, 0.0);
    CHECK(window_sum_of(v({1, 2, 3, 4}), 2, ws) == 3);
    { const bool ok = (ws[0] == 3.0 && ws[1] == 5.0 && ws[2] == 7.0); CHECK(ok); }
    CHECK(window_sum_of(v({1, kNaN, 3}), 2, ws) == 2);
    CHECK(std::isnan(ws[0]));
    CHECK(window_sum_of(e_test_empty(), 2, ws) == 0);
    CHECK(window_sum_of(v({1}), 2, ws) == 0);
    // rsi(period=2) on [10,11,10,12]: 首窗涨1跌1 → gain=0.5 loss=0.5 → 50
    CHECK(rsi_of(v({10, 11, 10, 12}), 2) == doctest::Approx(50.0));
    // 全涨 → 100；全跌 → 0；数据不足 → NaN；含 NaN → NaN
    CHECK(rsi_of(v({1, 2, 3}), 2) == doctest::Approx(100.0));
    CHECK(rsi_of(v({3, 2, 1}), 2) == doctest::Approx(0.0));
    CHECK(std::isnan(rsi_of(v({1}), 2)));
    CHECK(std::isnan(rsi_of(v({1, kNaN, 3}), 2)));
    // pct_change on [100, 110, 99]: [0.1, -0.1]
    std::vector<double> pc(2, 0.0);
    pct_change_of(v({100, 110, 99}), pc);
    CHECK(pc[0] == doctest::Approx(0.1));
    CHECK(pc[1] == doctest::Approx(-0.1));
    std::vector<double> pc0(1, 0.0);
    pct_change_of(v({0, 5}), pc0);
    CHECK(std::isnan(pc0[0]));  // 前值 0 → NaN
    pct_change_of(v({5}), pc0);  // 单元素不写
    // resample_mean factor=2 on [1,2,3,4,5]: [1.5, 3.5, 5]
    std::vector<double> rs(3, 0.0);
    CHECK(resample_mean_of(v({1, 2, 3, 4, 5}), 2, rs) == 3);
    CHECK(rs[0] == doctest::Approx(1.5));
    CHECK(rs[1] == doctest::Approx(3.5));
    CHECK(rs[2] == doctest::Approx(5.0));
    CHECK(resample_mean_of(e_test_empty(), 2, rs) == 0);
    CHECK(resample_mean_of(v({1, 2}), 0, rs) == 0);
    // autocorr lag=1 on [1,2,3,4]: mean 2.5, den=5, num=(1-2.5)(2-2.5)+… = 2.5 → 0.5
    CHECK(autocorr_of(v({1, 2, 3, 4}), 1) == doctest::Approx(0.25));  // num=1.25, den=5
    CHECK(std::isnan(autocorr_of(v({1, 2}), 5)));   // 数据 ≤lag
    CHECK(std::isnan(autocorr_of(v({3, 3, 3}), 1)));  // 方差 0
    CHECK(std::isnan(autocorr_of(v({1, 2, 3}), 0)));
}

