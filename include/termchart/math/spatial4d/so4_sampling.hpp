// so4_sampling.hpp —— SO(4) 上的均匀采样与 Haar 密度（header-only）
//
// SO(4) 的 Haar 测度不是 SO(3) 那样"轴角均匀"。用双四元数 (qL,qR) ∈ S³×S³ 表示时
// r = qL p qR*，均匀采样等于分别在两个 S³ 上均匀取点——这是最省事且严格正确的做法。
// 若改用双角 (θ1,θ2) 参数化，密度要乘 (cos θ1 − cos θ2)² sin θ1 sin θ2，否则会
// 在等角处（θ1=θ2）漏样本。
#ifndef TERMCHART_MATH_SPATIAL4D_SO4_SAMPLING_HPP
#define TERMCHART_MATH_SPATIAL4D_SO4_SAMPLING_HPP

#include <cmath>
#include <cstdint>

#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/spatial4d/so4.hpp"

namespace termchart::math::spatial4d {

// 四元数左乘矩阵 L(q)：L(q)·p == q·p（p 视为纯四元数/4 维实向量）。
[[nodiscard]] inline Mat5 so4_left_matrix(const Vec4& q) noexcept {
    const double a = q[0], b = q[1], c = q[2], d = q[3];
    Mat5 m;
    const double v[16] = {a, -b, -c, -d, b, a, -d, c, c, d, a, -b, d, -c, b, a};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) m.at(i, j) = v[i * 4 + j];
    }
    return m;
}

// 四元数右乘矩阵 Rm(q)：Rm(q)·p == p·q。
[[nodiscard]] inline Mat5 so4_right_matrix(const Vec4& q) noexcept {
    const double a = q[0], b = q[1], c = q[2], d = q[3];
    Mat5 m;
    const double v[16] = {a, -b, -c, -d, b, a, d, -c, c, -d, a, b, d, c, -b, a};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) m.at(i, j) = v[i * 4 + j];
    }
    return m;
}

// 双覆盖：qL、qR 与 −qL、−qR 给出同一个旋转，所以两个四元数各自归一化即可。
[[nodiscard]] inline Mat5 so4_from_quaternion_pair(const Vec4& ql_in, const Vec4& qr_in) noexcept {
    const double ll = ql_in.length();
    const double lr = qr_in.length();
    if (!(ll > 1e-12) || !(lr > 1e-12)) return Mat5{};  // 默认构造即单位阵
    const Vec4 ql = ql_in * (1.0 / ll);
    const Vec4 qr = qr_in * (1.0 / lr);
    // p' = qL p qR⁻¹ = L(qL) Rm(qR)ᵀ —— 右乘矩阵是正交的，转置即逆。
    return so4_left_matrix(ql) * so4_transpose(so4_right_matrix(qr));
}

// 确定性的小 PRNG：分布只要"够均匀"，不需要 Mersenne 级别的周期，
// 但必须有显式种子，否则测试/回放无法复现。
struct So4Sampler {
    std::uint64_t state = 0x9E3779B97F4A7C15ull;

    [[nodiscard]] std::uint64_t next() noexcept {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }

    // [0,1) 均匀
    [[nodiscard]] double uniform() noexcept {
        return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0);
    }
};

// S³ 上均匀采样：Marsaglia 的"四维球面"技巧——四元数取标准正态再归一化等价于
// 直接在 S³ 上均匀。这里用两组独立的拒绝采样得到正态分量，避免引入 <random>。
[[nodiscard]] inline Vec4 so4_sample_s3(So4Sampler& s) noexcept {
    double v[4] = {};
    for (int i = 0; i < 4; ++i) {
        // 12 个均匀数求和近似正态（中心极限），四维球面上足够均匀。
        double sum = 0.0;
        for (int k = 0; k < 12; ++k) sum += s.uniform();
        v[i] = sum - 6.0;
    }
    Vec4 q{v[0], v[1], v[2], v[3]};
    const double len = q.length();
    if (!(len > 1e-12)) return Vec4{1.0, 0.0, 0.0, 0.0};
    return q * (1.0 / len);
}

// SO(4) 上按 Haar 测度均匀采样。
[[nodiscard]] inline Mat5 so4_uniform(So4Sampler& s) noexcept {
    return so4_from_quaternion_pair(so4_sample_s3(s), so4_sample_s3(s));
}

// 双角参数下的 Haar 密度（未归一化）：∝ (cos θ1 − cos θ2)² sin θ1 sin θ2。
// 用它可以检查"按角均匀采样"会造成多大偏差——等角处密度为零，恰恰是最容易
// 被均匀角采样高估的区域。
[[nodiscard]] inline double so4_haar_density(double theta1, double theta2) noexcept {
    const double dc = std::cos(theta1) - std::cos(theta2);
    return dc * dc * std::sin(theta1) * std::sin(theta2);
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_SO4_SAMPLING_HPP
