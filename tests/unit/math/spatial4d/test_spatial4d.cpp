// test_spatial4d.cpp —— Vec4 / Mat5 / 6 旋转平面 / 4D→3D 透视投影 / SO(4) / rotor / 包围盒 / 超平面
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/math/spatial4d/bounds4.hpp"
#include "termchart/math/spatial4d/camera4.hpp"
#include "termchart/math/spatial4d/cross4.hpp"
#include "termchart/math/spatial4d/hyperplane.hpp"
#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/spatial4d/polytope4.hpp"
#include "termchart/math/spatial4d/projection4d.hpp"
#include "termchart/math/spatial4d/rotor4.hpp"
#include "termchart/math/spatial4d/slice4.hpp"
#include "termchart/math/spatial4d/so4.hpp"
#include "termchart/math/spatial4d/so4_sampling.hpp"
#include "termchart/math/vec/vec4.hpp"

namespace {
using namespace termchart::math::spatial4d;  // Vec4 / Mat5 / translate / scale / rotate_* 自由函数

constexpr double kPi = 3.14159265358979323846;

[[nodiscard]] bool neard(double a, double b) { return std::fabs(a - b) < 1e-9; }
[[nodiscard]] bool vnear(const Vec4& a, const Vec4& b) {
    return neard(a[0], b[0]) && neard(a[1], b[1]) && neard(a[2], b[2]) && neard(a[3], b[3]);
}
}  // namespace

TEST_CASE("math/spatial4d/vec4: 基本运算") {
    const Vec4 a{1, 2, 3, 4};
    const Vec4 b{4, 3, 2, 1};
    const Vec4 s = a + b;
    CHECK((s[0] == 5 && s[1] == 5 && s[2] == 5 && s[3] == 5));
    const Vec4 d = a - b;
    CHECK((d[0] == -3 && d[1] == -1 && d[2] == 1 && d[3] == 3));
    CHECK(neard(a.dot(b), 20.0));  // 1*4+2*3+3*2+4*1
    const Vec4 m = a * 2.0;
    CHECK((m[0] == 2 && m[3] == 8));
    const Vec4 q = a / 2.0;
    CHECK(q[3] == 2);
    CHECK(neard(a.length(), std::sqrt(30.0)));
    CHECK(a == Vec4{1, 2, 3, 4});
    CHECK(a != b);
    CHECK((-a) == Vec4{-1, -2, -3, -4});
    const Vec4 n = Vec4{3, 0, 0, 4}.normalized();
    CHECK(neard(n.length(), 1.0));
    CHECK((neard(n[0], 0.6) && neard(n[3], 0.8)));
}

TEST_CASE("math/spatial4d/mat5: 单位阵恒等 + 齐次占位") {
    const Mat5 I;
    const Vec4 p{1, -2, 3, -4};
    CHECK(I.transform(p) == p);  // 精确：单位阵是精确值
    CHECK((neard(I.at(0, 0), 1.0) && neard(I.at(4, 4), 1.0)));
    CHECK(neard(I.at(0, 4), 0.0));  // 非对角为 0
}

TEST_CASE("math/spatial4d/mat5: 4D 平移与缩放走齐次最后一列/对角线") {
    const Vec4 p{1, 2, 3, 4};
    const Vec4 t = translate(1, 1, 1, 1).transform(p);
    CHECK(t == Vec4{2, 3, 4, 5});
    const Vec4 sc = scale(2, 2, 2, 2).transform(p);
    CHECK(sc == Vec4{2, 4, 6, 8});
}

TEST_CASE("math/spatial4d/mat5: 6 个旋转平面各把首轴送到次轴（90°）") {
    // rotate_plane(i,j) 正角把 e_i 转向 e_j；逐个钉住方向与符号。
    CHECK(vnear(rotate_xy(kPi / 2).transform(Vec4{1, 0, 0, 0}), Vec4{0, 1, 0, 0}));
    CHECK(vnear(rotate_xz(kPi / 2).transform(Vec4{1, 0, 0, 0}), Vec4{0, 0, 1, 0}));
    CHECK(vnear(rotate_xw(kPi / 2).transform(Vec4{1, 0, 0, 0}), Vec4{0, 0, 0, 1}));
    CHECK(vnear(rotate_yz(kPi / 2).transform(Vec4{0, 1, 0, 0}), Vec4{0, 0, 1, 0}));
    CHECK(vnear(rotate_yw(kPi / 2).transform(Vec4{0, 1, 0, 0}), Vec4{0, 0, 0, 1}));
    CHECK(vnear(rotate_zw(kPi / 2).transform(Vec4{0, 0, 1, 0}), Vec4{0, 0, 0, 1}));
    CHECK(vnear(rotate_xw(0.0).transform(Vec4{1, 2, 3, 4}), Vec4{1, 2, 3, 4}));  // 0° 恒等
}

TEST_CASE("math/spatial4d/mat5: 旋转保长度 + 合成=依次变换") {
    const Vec4 v{1, -1, 2, -2};
    const Mat5 r = rotate_xw(0.7) * rotate_yz(1.3);
    CHECK(neard(r.transform(v).length(), v.length()));  // 旋转是正交变换
    const Vec4 composed = r.transform(v);
    const Vec4 sequential = rotate_xw(0.7).transform(rotate_yz(1.3).transform(v));
    CHECK(vnear(composed, sequential));  // (A*B)·v == A·(B·v)
}

TEST_CASE("math/spatial4d/camera4: 透视除以 W（近大远小）") {
    Camera4 cam;
    cam.distance = 3.0;
    cam.focal = 2.0;
    cam.near = 0.1;
    // w=0 → w_view=3, k=2/3, x = 2*2/3 = 4/3
    const auto p = cam.project(Vec4{2, 0, 0, 0});
    CHECK(p.visible);
    CHECK(neard(p.xyz.x, 4.0 / 3.0));
    CHECK((neard(p.xyz.y, 0.0) && neard(p.xyz.z, 0.0)));
    CHECK(neard(p.w_view, 3.0));
    // w=1 → 更靠近相机（w_view=2）→ 同一 x 投影更大（k=1）
    const auto q = cam.project(Vec4{2, 0, 0, 1});
    CHECK(q.visible);
    CHECK(neard(q.xyz.x, 2.0));
    CHECK(q.xyz.x > p.xyz.x);  // 近大远小
}

TEST_CASE("math/spatial4d/camera4: 相机处/后方/近裁剪内不可见") {
    Camera4 cam;
    cam.distance = 1.0;
    cam.focal = 2.0;
    cam.near = 0.1;
    CHECK_FALSE(cam.project(Vec4{0, 0, 0, 1.0}).visible);   // w_view=0（相机处）
    CHECK_FALSE(cam.project(Vec4{0, 0, 0, 2.0}).visible);   // w_view=-1（后方）
    CHECK_FALSE(cam.project(Vec4{0, 0, 0, 0.95}).visible);  // w_view=0.05 < near
    CHECK(cam.project(Vec4{0, 0, 0, 0.5}).visible);         // w_view=0.5 > near
}

TEST_CASE("math/spatial4d/camera4: focal_from_fov_deg 与 3D 同式") {
    // f = 1/tan(fov/2)：60° → 1/tan30° = √3 ≈ 1.732；90° → 1。
    CHECK(neard(focal_from_fov_deg(60.0), std::sqrt(3.0)));
    CHECK(neard(focal_from_fov_deg(90.0), 1.0));
    CHECK(focal_from_fov_deg(30.0) > focal_from_fov_deg(60.0));  // 视野越小焦距越大
}

namespace {
// 4×4 左上块的正交性偏差 max|MᵀM − I|；顺带对比行列式符号（应为 +1）。
struct OrthoCheck {
    double dev = 0.0;
    double det = 0.0;
};
[[nodiscard]] OrthoCheck ortho_check(const Mat5& m) {
    OrthoCheck out;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            double s = 0.0;
            for (int k = 0; k < 4; ++k) s += m.at(k, i) * m.at(k, j);
            out.dev = std::fmax(out.dev, std::fabs(s - (i == j ? 1.0 : 0.0)));
        }
    }
    // 4×4 行列式（Laplace 展开第一行）
    double a[4][4] = {};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) a[i][j] = m.at(i, j);
    }
    auto d3 = [&](const double b[4][4], int skip, int r0, int r1, int r2) {
        double c[3][3] = {};
        int col = 0;
        for (int j = 0; j < 4; ++j) {
            if (j == skip) continue;
            c[0][col] = b[r0][j];
            c[1][col] = b[r1][j];
            c[2][col] = b[r2][j];
            ++col;
        }
        return c[0][0] * (c[1][1] * c[2][2] - c[1][2] * c[2][1]) -
               c[0][1] * (c[1][0] * c[2][2] - c[1][2] * c[2][0]) +
               c[0][2] * (c[1][0] * c[2][1] - c[1][1] * c[2][0]);
    };
    double det = 0.0;
    for (int j = 0; j < 4; ++j) {
        const double term = a[0][j] * d3(a, j, 1, 2, 3);
        det += (j % 2 == 0) ? term : -term;
    }
    out.det = det;
    return out;
}
}  // namespace

TEST_CASE("math/spatial4d/so4: exp 与 rotate_plane 符号一致") {
    // 单平面：so4_exp({a,0,0,0,0,0}) 必须是 rotate_xy(a)，不翻号。
    const Vec4 p{0.3, -1.2, 2.0, 0.7};
    double e1[6] = {0.42, 0, 0, 0, 0, 0};
    CHECK(vnear(so4_exp(e1).transform(p), rotate_xy(0.42).transform(p)));
    double e6[6] = {0, 0, 0, 0, 0, -0.8};
    CHECK(vnear(so4_exp(e6).transform(p), rotate_zw(-0.8).transform(p)));
}

TEST_CASE("math/spatial4d/so4: exp/log 往返 200 组随机旋转") {
    So4Sampler s;
    double worst_mat = 0.0;
    for (int n = 0; n < 200; ++n) {
        double ang[6] = {};
        for (double& a : ang) a = (s.uniform() * 2.0 - 1.0) * 1.5;  // ±1.5 rad
        const Mat5 r = so4_exp(ang);
        const OrthoCheck oc = ortho_check(r);
        CHECK(oc.dev < 1e-9);
        CHECK(oc.det > 0.0);  // SO(4) 而不是 O(4)
        double back[6] = {};
        REQUIRE(so4_log(r, back));
        const Mat5 rr = so4_exp(back);
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) worst_mat = std::fmax(worst_mat, std::fabs(r.at(i, j) - rr.at(i, j)));
        }
    }
    CHECK(worst_mat < 1e-9);
}

TEST_CASE("math/spatial4d/so4: 双旋转分解给出两个角与各自的平面") {
    // xy(0.3)·zw(0.7)：角按升序给出 {0.3, 0.7}，第一个平面纯 xy、第二个纯 zw。
    const Mat5 r = rotate_xy(0.3) * rotate_zw(0.7);
    const DoubleRotation dr = so4_decompose(r);
    REQUIRE(dr.ok);
    CHECK(neard(dr.angle[0], 0.3));
    CHECK(neard(dr.angle[1], 0.7));
    auto is_plane = [](const Vec4& u, int a, int b) {
        for (int i = 0; i < 4; ++i) {
            const bool zero_ok = (i != a && i != b);
            if (zero_ok && std::fabs(u[static_cast<std::size_t>(i)]) > 1e-9) return false;
        }
        return true;
    };
    CHECK((is_plane(dr.basis[0][0], 0, 1) || is_plane(dr.basis[0][1], 0, 1)));
    CHECK((is_plane(dr.basis[1][0], 2, 3) || is_plane(dr.basis[1][1], 2, 3)));
    // 重建：exp(log(R)) 必须回到 R（分解信息完整）
    double ang[6] = {};
    REQUIRE(so4_log(r, ang));
    const Mat5 rebuilt = so4_exp(ang);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) CHECK(neard(rebuilt.at(i, j), r.at(i, j)));
    }
}

TEST_CASE("math/spatial4d/so4: 等角双旋转（两角相等）不退化") {
    const Mat5 r = rotate_xy(0.5) * rotate_zw(0.5);
    const DoubleRotation dr = so4_decompose(r);
    REQUIRE(dr.ok);
    CHECK(neard(dr.angle[0], 0.5));
    CHECK(neard(dr.angle[1], 0.5));
    double ang[6] = {};
    REQUIRE(so4_log(r, ang));
    CHECK(vnear(so4_exp(ang).transform(Vec4{1, 2, 3, 4}), r.transform(Vec4{1, 2, 3, 4})));
}

TEST_CASE("math/spatial4d/so4: slerp 端点、半程走相对旋转一半") {
    const Mat5 a = rotate_xy(0.2) * rotate_zw(-0.4);
    const Mat5 b = rotate_xw(1.1) * rotate_yz(0.6);
    const Vec4 p{0.5, -0.3, 1.7, -0.9};
    CHECK(vnear(so4_slerp(a, b, 0.0).transform(p), a.transform(p)));
    const Mat5 one = so4_slerp(a, b, 1.0);
    CHECK(vnear(one.transform(p), b.transform(p)));
    // 参考：A · exp(0.5 · log(AᵀB))，不是 exp((logA+logB)/2)（SO(4) 非交换）
    double ang[6] = {};
    REQUIRE(so4_log(so4_transpose(a) * b, ang));
    for (double& x : ang) x *= 0.5;
    const Mat5 ref = a * so4_exp(ang);
    const Mat5 mid = so4_slerp(a, b, 0.5);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) CHECK(neard(mid.at(i, j), ref.at(i, j)));
    }
    // 中间结果仍是旋转
    CHECK(ortho_check(mid).dev < 1e-9);
}

TEST_CASE("math/spatial4d/so4_sampling: S³ 采样是单位向量，左右乘矩阵互逆一致") {
    So4Sampler s;
    for (int n = 0; n < 50; ++n) {
        const Vec4 q = so4_sample_s3(s);
        CHECK(neard(q.length(), 1.0));
        // 同一 q 的左右乘矩阵都是旋转
        CHECK(ortho_check(so4_left_matrix(q)).dev < 1e-9);
        CHECK(ortho_check(so4_right_matrix(q)).dev < 1e-9);
    }
    // 单位四元数 → 单位阵
    const Mat5 id = so4_from_quaternion_pair(Vec4{1, 0, 0, 0}, Vec4{1, 0, 0, 0});
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) CHECK(neard(id.at(i, j), (i == j) ? 1.0 : 0.0));
    }
    // 双覆盖的极端：qL·qR* 与 (-qL)·(-qR)* 给出同一旋转
    const Vec4 ql{0.5, 0.5, 0.5, 0.5};
    const Vec4 qr{0.6, -0.8, 0.0, 0.0};
    const Mat5 m1 = so4_from_quaternion_pair(ql, qr);
    const Mat5 m2 = so4_from_quaternion_pair(ql * -1.0, qr * -1.0);
    CHECK(vnear(m1.transform(Vec4{1, 2, 3, 4}), m2.transform(Vec4{1, 2, 3, 4})));
    // 零四元数退化 → 单位阵（不产生 NaN）
    const Mat5 degenerate = so4_from_quaternion_pair(Vec4{0, 0, 0, 0}, qr);
    CHECK(neard(degenerate.at(0, 0), 1.0));
}

TEST_CASE("math/spatial4d/so4_sampling: Haar 均匀采样仍是旋转，双角密度在等角处为零") {
    So4Sampler s;
    for (int n = 0; n < 50; ++n) {
        const Mat5 r = so4_uniform(s);
        const OrthoCheck oc = ortho_check(r);
        CHECK(oc.dev < 1e-9);
        CHECK(oc.det > 0.0);
    }
    // 同种子可复现
    So4Sampler a{12345}, b{12345};
    const Mat5 ra = so4_uniform(a);
    const Mat5 rb = so4_uniform(b);
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) CHECK(neard(ra.at(i, j), rb.at(i, j)));
    }
    // 密度：等角 (θ,θ) 恒为零；两角不同为正
    CHECK(neard(so4_haar_density(0.7, 0.7), 0.0));
    CHECK(so4_haar_density(0.4, 1.1) > 0.0);
}

TEST_CASE("math/spatial4d/rotor4: 四元数乘法/共轭/归一化") {
    const Vec4 i{0, 1, 0, 0}, j{0, 0, 1, 0}, k{0, 0, 0, 1};
    CHECK(vnear(quat_mul(i, j), k));       // ij = k
    CHECK(vnear(quat_mul(j, i), k * -1.0));  // ji = −k
    CHECK(vnear(quat_mul(i, i), Vec4{-1, 0, 0, 0}));
    const Vec4 q = quat_normalize(Vec4{2, 0, 0, 0});
    CHECK(vnear(q, Vec4{1, 0, 0, 0}));
    CHECK(neard(quat_normalize(Vec4{0, 0, 0, 0})[0], 1.0));  // 零向量退化 → 单位
    CHECK(vnear(quat_conj(Vec4{1, 2, 3, 4}), Vec4{1, -2, -3, -4}));
}

TEST_CASE("math/spatial4d/rotor4: apply 与矩阵口径一致、复合与逆自洽") {
    const Rotor4 r{Vec4{0.5, 0.5, 0.5, 0.5}, Vec4{0.6, -0.8, 0.0, 0.0}};
    const Vec4 p{1.0, -2.0, 0.5, 3.0};
    // rotor4_apply 与 so4_from_quaternion_pair 的矩阵作用必须一致
    const Mat5 m = rotor4_to_mat5(r);
    CHECK(vnear(rotor4_apply(r, p), m.transform(p)));
    CHECK(ortho_check(m).dev < 1e-9);
    // 逆作用回到原点
    CHECK(vnear(rotor4_apply(rotor4_inverse(r), rotor4_apply(r, p)), p));
    // 复合：先 b 再 a
    const Rotor4 a{Vec4{0.7071067811865476, 0.7071067811865476, 0, 0}, Vec4{1, 0, 0, 0}};
    const Rotor4 b{Vec4{1, 0, 0, 0}, Vec4{0.7071067811865476, 0, 0, 0.7071067811865476}};
    CHECK(vnear(rotor4_apply(rotor4_mul(a, b), p), rotor4_apply(a, rotor4_apply(b, p))));
}

TEST_CASE("math/spatial4d/rotor4: slerp 端点与半程仍是旋转") {
    const Rotor4 a = rotor4_normalized(Rotor4{Vec4{1, 0, 0, 0}, Vec4{1, 0, 0, 0}});
    const Rotor4 b = rotor4_normalized(Rotor4{Vec4{0.3, 0.4, 0.5, 0.6}, Vec4{0.6, 0.0, 0.8, 0.0}});
    const Vec4 p{0.2, 1.1, -0.7, 0.4};
    CHECK(vnear(rotor4_apply(rotor4_slerp(a, b, 0.0), p), rotor4_apply(a, p)));
    const Rotor4 one = rotor4_slerp(a, b, 1.0);
    CHECK(vnear(rotor4_apply(one, p), rotor4_apply(b, p)));
    const Rotor4 mid = rotor4_slerp(a, b, 0.5);
    CHECK(neard(mid.l.length(), 1.0));
    CHECK(neard(mid.r.length(), 1.0));
    CHECK(ortho_check(rotor4_to_mat5(mid)).dev < 1e-9);
}

TEST_CASE("math/spatial4d/projection4d: 透视除以 (d − w)，近大远小") {
    Projection4d proj;
    proj.distance = 3.0;
    proj.scale = 1.0;
    // w=0：k = 3/3 = 1 → 原样
    const Projected4d p0 = project4d(proj, Vec4{2, 0, 0, 0});
    REQUIRE(p0.visible);
    CHECK(neard(p0.point.x, 2.0));
    // w=1：k = 3/2 → x 变大（更靠近观察者）
    const Projected4d p1 = project4d(proj, Vec4{2, 0, 0, 1});
    REQUIRE(p1.visible);
    CHECK(neard(p1.point.x, 3.0));
    CHECK(p1.point.x > p0.point.x);
    // 观察者处 w=d 与身后 w>d 不可见
    CHECK_FALSE(project4d(proj, Vec4{0, 0, 0, 3.0}).visible);
    CHECK_FALSE(project4d(proj, Vec4{0, 0, 0, 5.0}).visible);
}

TEST_CASE("math/spatial4d/projection4d: 正交模式直接丢 w，screen 只取 xy") {
    Projection4d proj;
    proj.perspective = false;
    proj.scale = 2.0;
    const Projected4d p = project4d(proj, Vec4{1, 2, 3, 99.0});
    REQUIRE(p.visible);           // 正交无视 w，永远可见
    CHECK(neard(p.point.x, 2.0));  // 1 * scale
    CHECK(neard(p.point.z, 6.0));
    const Vec2 s = project4d_screen(p, 0.5);
    CHECK(neard(s.x, 1.0));
    CHECK(neard(s.y, 2.0));
}

TEST_CASE("math/spatial4d/projection4d: 线段近裁剪只保留可见区间") {
    Projection4d proj;
    proj.distance = 1.0;
    double t0 = 0.0, t1 = 1.0;
    // 全在可见侧
    REQUIRE(clip_segment4d(proj, Vec4{0, 0, 0, 0}, Vec4{1, 0, 0, 0.5}, t0, t1));
    CHECK((neard(t0, 0.0) && neard(t1, 1.0)));
    // 全在身后
    CHECK_FALSE(clip_segment4d(proj, Vec4{0, 0, 0, 2}, Vec4{0, 0, 0, 3}, t0, t1));
    // a 可见 (f=1)、b 在观察者处 (f=0)：fa=1, fb=0 → t1 = fa/(fa−fb) = 1
    REQUIRE(clip_segment4d(proj, Vec4{0, 0, 0, 0}, Vec4{0, 0, 0, 1}, t0, t1));
    CHECK(t1 <= 1.0);
    // 跨越边界：a 可见 f=1，b 身后 f=-1 → t1 = 1/(1-(-1)) = 0.5
    REQUIRE(clip_segment4d(proj, Vec4{0, 0, 0, 0}, Vec4{0, 0, 0, 2}, t0, t1));
    CHECK(neard(t0, 0.0));
    CHECK(neard(t1, 0.5));
}

TEST_CASE("math/spatial4d/bounds4: 累积、中心、尺寸与测度") {
    Bounds4 b;
    CHECK(b.empty());
    b.expand(Vec4{-1, 0, 2, -3});
    b.expand(Vec4{3, 2, -2, 1});
    CHECK_FALSE(b.empty());
    CHECK(vnear(b.center(), Vec4{1, 1, 0, -1}));
    CHECK(vnear(b.size(), Vec4{4, 2, 4, 4}));
    CHECK(neard(b.hypervolume(), 4.0 * 2.0 * 4.0 * 4.0));
    // 表面积（8 个 3D 面）：2(yzw + xzw + xyw + xyz)
    const double s = b.surface_volume();
    CHECK(neard(s, 2.0 * (2.0 * 4.0 * 4.0 + 4.0 * 4.0 * 4.0 + 4.0 * 2.0 * 4.0 + 4.0 * 2.0 * 4.0)));
    CHECK(b.contains(Vec4{1, 1, 0, -1}));
    CHECK_FALSE(b.contains(Vec4{9, 1, 0, -1}));
    CHECK((b.longest_axis() == 0 || b.longest_axis() == 2 || b.longest_axis() == 3));
}

TEST_CASE("math/spatial4d/bounds4: 16 角点、重叠/相交与变换后重算") {
    Bounds4 a;
    a.expand(Vec4{0, 0, 0, 0});
    a.expand(Vec4{1, 1, 1, 1});
    const auto corners = a.corners();
    CHECK(corners.size() == 16);
    for (const Vec4& c : corners) CHECK(a.contains(c));  // 角点必在盒内
    Bounds4 b;
    b.expand(Vec4{0.5, 0.5, 0.5, 0.5});
    b.expand(Vec4{2, 2, 2, 2});
    CHECK(a.overlaps(b));
    const Bounds4 inter = a.intersection(b);
    CHECK(vnear(inter.min, Vec4{0.5, 0.5, 0.5, 0.5}));
    CHECK(vnear(inter.max, Vec4{1, 1, 1, 1}));
    Bounds4 far;
    far.expand(Vec4{5, 5, 5, 5});
    far.expand(Vec4{6, 6, 6, 6});
    CHECK_FALSE(a.overlaps(far));
    // 45° 旋转 xy：变换后必须靠 16 角点重算，得到 ±√2/2 而不是 ±1 的偏心盒
    const Bounds4 center_box = [] {
        Bounds4 t;
        t.expand(Vec4{-1, -1, -1, 0});
        t.expand(Vec4{1, 1, 1, 0});
        return t;
    }();
    const Bounds4 rot = center_box.transformed(rotate_xy(kPi / 4));
    CHECK(neard(rot.max[0], std::sqrt(2.0)));
    CHECK(neard(rot.max[3], 0.0));  // w 轴不受影响
}

TEST_CASE("math/spatial4d/hyperplane: 点法式、四点式与距离/投影") {
    // w = 0 超平面
    const Hyperplane4 h = hyperplane_from_point_normal(Vec4{0, 0, 0, 0}, Vec4{0, 0, 0, 5});
    CHECK(vnear(h.normal, Vec4{0, 0, 0, 1}));  // 归一化
    CHECK(neard(h.offset, 0.0));
    CHECK(neard(hyperplane_signed_distance(h, Vec4{1, 2, 3, 4}), 4.0));
    CHECK(neard(hyperplane_signed_distance(h, Vec4{1, 2, 3, -4}), -4.0));
    CHECK(vnear(hyperplane_project(h, Vec4{1, 2, 3, 4}), Vec4{1, 2, 3, 0}));
    // 四点式：x+y+z+w = 0 的三个基方向 + 原点邻域
    Hyperplane4 hp{};
    REQUIRE(hyperplane_from_points(Vec4{1, -1, 0, 0}, Vec4{0, 1, -1, 0}, Vec4{0, 0, 1, -1},
                                   Vec4{0, 0, 0, 0}, hp));
    CHECK(vnear(hp.normal, Vec4{0.5, 0.5, 0.5, 0.5}));  // 平面 x+y+z+w=0
    CHECK(neard(hyperplane_signed_distance(hp, Vec4{1, 1, 1, 1}), 2.0));
    CHECK(neard(hyperplane_signed_distance(hp, Vec4{1, -1, 0, 0}), 0.0));
    // 四点共面（全部 w=0）→ 退化，返回 false
    Hyperplane4 bad{};
    CHECK_FALSE(hyperplane_from_points(Vec4{0, 0, 0, 0}, Vec4{1, 0, 0, 0}, Vec4{0, 1, 0, 0},
                                       Vec4{1, 1, 0, 0}, bad));
}

TEST_CASE("math/spatial4d/hyperplane: 线段求交、正交基与半空间裁剪") {
    const Hyperplane4 h = hyperplane_from_point_normal(Vec4{0, 0, 0, 0}, Vec4{0, 0, 0, 1});
    double t = -1.0;
    REQUIRE(hyperplane_intersect_segment(h, Vec4{1, 1, 1, -2}, Vec4{1, 1, 1, 2}, t));
    CHECK(neard(t, 0.5));
    CHECK_FALSE(hyperplane_intersect_segment(h, Vec4{0, 0, 0, 1}, Vec4{0, 0, 0, 2}, t));  // 同侧
    // 基：3 个向量、两两正交、都在平面内（与法向正交）
    Vec4 basis[3] = {};
    REQUIRE(hyperplane_basis(h, basis) == 3);
    for (int i = 0; i < 3; ++i) {
        CHECK(neard(basis[i].length(), 1.0));
        CHECK(neard(basis[i].dot(h.normal), 0.0));
        for (int j = i + 1; j < 3; ++j) CHECK(neard(basis[i].dot(basis[j]), 0.0));
    }
    // 半空间裁剪：n·p ≤ offset 侧保留
    const std::vector<Vec4> pts{{0, 0, 0, -1}, {0, 0, 0, 0}, {0, 0, 0, 1}};
    const std::vector<Vec4> kept = hyperplane_clip_points(h, pts);
    REQUIRE(kept.size() == 2);
    CHECK(neard(kept[1][3], 0.0));
}

TEST_CASE("math/spatial4d/cross4: 三重叉积正交性、模长与退化判据") {
    const Vec4 e0{1, 0, 0, 0}, e1{0, 1, 0, 0}, e2{0, 0, 1, 0};
    const Vec4 n = cross4(e0, e1, e2);

    // 垂直于 span(e0,e1,e2) 的只有 ±e3；方向由右手约定决定，测试只认"是哪条轴"
    CHECK(neard(n[0], 0.0));
    CHECK(neard(n[1], 0.0));
    CHECK(neard(n[2], 0.0));
    CHECK(neard(std::fabs(n[3]), 1.0));

    // 与三条输入向量全正交
    CHECK(neard(n.dot(e0), 0.0));
    CHECK(neard(n.dot(e1), 0.0));
    CHECK(neard(n.dot(e2), 0.0));

    // 模长 = 三向量张成的平行六面体 3-体积；正交单位向量给出 1
    CHECK(neard(n.length(), 1.0));

    // 缩放一个输入 → 体积按比例缩放
    CHECK(neard(cross4(e0 * 2.0, e1, e2).length(), 2.0));

    // 退化：三向量共面（e2 换成 e0+e1）→ 零向量
    CHECK(neard(cross4(e0, e1, Vec4{1, 1, 0, 0}).length(), 0.0));

    // canonical_normal4：n 与 −n 是同一张平面，规范化后必须相同
    const Vec4 a = canonical_normal4(Vec4{-0.5, -0.5, -0.5, -0.5});
    CHECK(vnear(a, Vec4{0.5, 0.5, 0.5, 0.5}));
    CHECK(vnear(canonical_normal4(a), a));          // 幂等
    CHECK(vnear(canonical_normal4(Vec4{0, 0, -1, 0}), Vec4{0, 0, 1, 0}));  // 首个非零分量转正

    // normal4_from_edges：成功路径与退化路径
    Vec4 out{};
    REQUIRE(normal4_from_edges(e0, e1, e2, out));
    CHECK(neard(out.length(), 1.0));
    CHECK(neard(std::fabs(out[3]), 1.0));
    CHECK(!normal4_from_edges(e0, e1, Vec4{1, 1, 0, 0}, out));  // 共面 → false
}

TEST_CASE("math/spatial4d/polytope4: 四个正多胞体的顶点数/边数/正则性与尺度") {
    const auto check_polytope = [](const Polytope4& p, std::size_t nv, std::size_t ne,
                                   std::uint32_t degree, double edge) {
        CHECK(p.vertex_count() == nv);
        CHECK(p.edge_count() == ne);

        // 正则性：每个顶点度数相同
        const std::vector<std::uint32_t> deg = p.degrees();
        REQUIRE(deg.size() == nv);
        for (std::uint32_t d : deg) CHECK(d == degree);

        // 每条边索引合法、无自环、first < second（去重后天然成立）
        for (const Edge4& e : p.edges) {
            CHECK(e.first < e.second);
            CHECK(e.second < nv);
        }

        // 所有边长都等于 edge（同一尺度）
        for (const Edge4& e : p.edges) {
            double d2 = 0.0;
            for (int k = 0; k < 4; ++k) {
                const double d = p.vertices[e.first][static_cast<std::size_t>(k)] -
                                 p.vertices[e.second][static_cast<std::size_t>(k)];
                d2 += d * d;
            }
            CHECK(neard(std::sqrt(d2), edge));
        }

        // 质心在原点（四个正多胞体都是中心对称/对称的）
        Vec4 c{0, 0, 0, 0};
        for (const Vec4& v : p.vertices) c = c + v;
        CHECK(std::fabs(c[0]) < 1e-9);
        CHECK(std::fabs(c[1]) < 1e-9);
        CHECK(std::fabs(c[2]) < 1e-9);
        CHECK(std::fabs(c[3]) < 1e-9);
    };

    check_polytope(tesseract4(), 16, 32, 4, 2.0);   // {4,3,3}
    check_polytope(simplex4(), 5, 10, 4, 2.0);      // {3,3,3}，完全图 K₅
    check_polytope(cell16_4(), 8, 24, 6, 2.0);      // {3,3,4}，超八面体
    check_polytope(cell24_4(), 24, 96, 8, 2.0);     // {3,4,3}

    // edge_length 参数真的改了尺度（默认 2.0 → 此处 3.5）
    const Polytope4 t = tesseract4(3.5);
    REQUIRE(t.edge_count() == 32);
    for (const Edge4& e : t.edges) {
        double d2 = 0.0;
        for (int k = 0; k < 4; ++k) {
            const double d = t.vertices[e.first][static_cast<std::size_t>(k)] -
                             t.vertices[e.second][static_cast<std::size_t>(k)];
            d2 += d * d;
        }
        CHECK(neard(std::sqrt(d2), 3.5));
    }

    // 超立方体顶点关于原点成对出现（(x,y,z,w) 与其相反数都在表里）
    const Polytope4 t2 = tesseract4();
    for (const Vec4& v : t2.vertices) {
        const Vec4 neg{-v[0], -v[1], -v[2], -v[3]};
        bool found = false;
        for (const Vec4& u : t2.vertices) {
            if (vnear(u, neg)) {
                found = true;
                break;
            }
        }
        CHECK(found);
    }
}

TEST_CASE("math/spatial4d/slice4: 超平面切片交点集（贴平面/跨越/单侧/越界）") {
    const Polytope4 t = tesseract4();  // 顶点 (±1,±1,±1,±1)

    // w = 0：8 条沿 w 的边各贡献一个交点，(x,y,z) 恰好是 8 个 (±1,±1,±1)
    const std::vector<Vec4> w0 = slice_polytope_axis4(t, 3, 0.0);
    REQUIRE(w0.size() == 8);
    for (const Vec4& p : w0) {
        CHECK(neard(p[3], 0.0));
        CHECK(neard(std::fabs(p[0]), 1.0));
        CHECK(neard(std::fabs(p[1]), 1.0));
        CHECK(neard(std::fabs(p[2]), 1.0));
    }

    // 沿 x 对称：同样 8 个交点
    CHECK(slice_polytope_axis4(t, 0, 0.0).size() == 8);

    // w = 0.5：仍切过那 8 条沿 w 的边，交点 w 分量全是 0.5
    const std::vector<Vec4> w05 = slice_polytope_axis4(t, 3, 0.5);
    REQUIRE(w05.size() == 8);
    for (const Vec4& p : w05) CHECK(neard(p[3], 0.5));

    // w = 2：整个多胞体都在一侧，没有交点
    CHECK(slice_polytope_axis4(t, 3, 2.0).empty());

    // 轴越界返回空集，不抛异常
    CHECK(slice_polytope_axis4(t, 4, 0.0).empty());
    CHECK(slice_polytope_axis4(t, -1, 0.0).empty());

    // 16-cell 的 x=0 恰好穿过 6 个顶点（另 2 个顶点在两侧），交点集就是这 6 点
    const std::vector<Vec4> sx = slice_polytope_axis4(cell16_4(), 0, 0.0);
    REQUIRE(sx.size() == 6);
    for (const Vec4& p : sx) CHECK(neard(p[0], 0.0));

    // 任意超平面：u=(1,1,1,1)/2 的 0-平面穿过超立方体 6 个顶点（两正两负），无严格跨越边
    Hyperplane4 h{};
    h.normal = Vec4{0.5, 0.5, 0.5, 0.5};
    h.offset = 0.0;
    const std::vector<Vec4> su = slice_polytope4(t, h);
    REQUIRE(su.size() == 6);
    for (const Vec4& p : su) CHECK(neard(p[0] + p[1] + p[2] + p[3], 0.0));

    // 退化输入：空顶点表 / 越界边索引都要安全返回
    const std::vector<Vec4> none;
    CHECK(slice_wire4(none, {}, h).empty());
    const std::vector<Vec4> two{Vec4{0, 0, 0, -1}, Vec4{0, 0, 0, 1}};
    const std::vector<Edge4> bad{{0, 9}};
    CHECK(slice_wire4(two, bad, h).empty());
}
