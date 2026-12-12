// test_spatial3d_transform.cpp —— 3D 变换语义层单测
//
// 覆盖 quat / rotation / euler / affine3 / transform / transform_stack / pose 七个
// header-only 头。它们的共同点是"一个数学对象有多种表示"（四元数 ↔ 矩阵 ↔ 欧拉角、
// Affine3 ↔ Mat4、Pose ↔ Mat4），所以测试重点不是单个函数，而是**表示之间往返是否
// 自洽**：只要某条转换链错一个符号，往返比较就会失败。
#include <doctest.h>

#include <cmath>
#include <cstddef>

#include "termchart/math/spatial3d/affine3.hpp"
#include "termchart/math/spatial3d/euler.hpp"
#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/pose.hpp"
#include "termchart/math/spatial3d/quat.hpp"
#include "termchart/math/spatial3d/rotation.hpp"
#include "termchart/math/spatial3d/transform.hpp"
#include "termchart/math/spatial3d/transform_stack.hpp"

namespace {

using namespace termchart::math::spatial3d;

constexpr double kPi = 3.14159265358979323846;

bool close(double a, double b, double eps = 1e-9) noexcept { return std::fabs(a - b) <= eps; }

bool close_vec(const Vec3& a, const Vec3& b, double eps = 1e-9) noexcept {
    return close(a.x, b.x, eps) && close(a.y, b.y, eps) && close(a.z, b.z, eps);
}

// 矩阵逐元素比较：比单点变换更严格（能抓住"只在某一列上错"的 bug）。
bool close_mat(const Mat4& a, const Mat4& b, double eps = 1e-9) noexcept {
    for (int i = 0; i < 16; ++i) {
        if (!close(a.m[i], b.m[i], eps)) return false;
    }
    return true;
}

// 两个四元数是否表示同一个旋转（允许 q 与 -q）。用"作用在三个基向量上"判定，
// 比逐分量比更贴近语义：符号二义性、数值漂移都被自然吸收。
bool same_rotation(const Quat& a, const Quat& b, double eps = 1e-9) noexcept {
    for (const Vec3& v : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}}) {
        if (!close_vec(a.rotate(v), b.rotate(v), eps)) return false;
    }
    return true;
}

TEST_CASE("math/spatial3d/quat: 轴角构造、rotate 与 to_mat4 一致") {
    const Vec3 axis{1.0, 2.0, 3.0};
    const Quat q = Quat::from_axis_angle(axis, 0.9);
    CHECK(close(q.norm(), 1.0, 1e-12));

    // rotate() 是"无矩阵快速路径"，必须与 to_mat4().transform() 逐点一致。
    const Mat4 m = q.to_mat4();
    for (const Vec3& v : {Vec3{1, 2, 3}, Vec3{-0.5, 4, 0.25}, Vec3{0, 0, 1}}) {
        CHECK(close_vec(q.rotate(v), m.transform(v), 1e-12));
    }

    // 轴角读出：angle ∈ [0, π]，axis 为归一化轴。
    CHECK(close(q.angle(), 0.9, 1e-9));
    CHECK(close_vec(q.axis(), axis.normalized(), 1e-9));

    // 零轴 / 零角度都退化为单位四元数（不产生 NaN）。
    const Quat zero_axis = Quat::from_axis_angle(Vec3{0, 0, 0}, 1.0);
    CHECK(close_vec(zero_axis.rotate(Vec3{1, 2, 3}), Vec3{1, 2, 3}, 1e-12));
    const Quat zero_angle = Quat::from_axis_angle(axis, 0.0);
    CHECK(close_vec(zero_angle.rotate(Vec3{1, 2, 3}), Vec3{1, 2, 3}, 1e-12));

    // 约定：rotate() 不做归一化（每次旋转少一次 sqrt），非单位输入由调用方先
    // normalized()。这里把这条契约钉死：非单位四元数转出来的结果**不是**纯旋转。
    const Quat scaled{3.0, 6.0, 9.0, 0.0};
    CHECK_FALSE(close(scaled.rotate(Vec3{1, 2, 3}).length(), Vec3{1, 2, 3}.length(), 1e-6));
}

TEST_CASE("math/spatial3d/quat: 乘序、逆、双覆盖比较") {
    const Quat qx = Quat::from_axis_angle({1, 0, 0}, 0.3);
    const Quat qy = Quat::from_axis_angle({0, 1, 0}, -0.7);
    // qx * qy 表示"先 qy 再 qx"，与矩阵乘法同序。
    CHECK(close_mat((qx * qy).to_mat4(), qx.to_mat4() * qy.to_mat4(), 1e-12));

    const Quat q = Quat::from_axis_angle({1, 2, 3}, 1.1);
    CHECK(same_rotation(q * q.inverse(), Quat::identity(), 1e-12));
    CHECK(same_rotation(q.inverse() * q, Quat::identity(), 1e-12));
    CHECK(close(q.conjugate().angle(), q.angle(), 1e-12));

    // nearly_equal 按文档接受 ±q（同一个旋转的两种符号）。
    CHECK(Quat::nearly_equal(q, q));
    CHECK(Quat::nearly_equal(q, -q));
    CHECK_FALSE(Quat::nearly_equal(q, qx));
}

TEST_CASE("math/spatial3d/quat: slerp 端点、短弧与单位性") {
    const Quat a = Quat::from_axis_angle({1, 0, 0}, 0.2);
    const Quat b = Quat::from_axis_angle({0, 1, 0}, 1.4);

    CHECK(same_rotation(Quat::slerp(a, b, 0.0), a, 1e-12));
    CHECK(same_rotation(Quat::slerp(a, b, 1.0), b, 1e-12));
    const Quat mid = Quat::slerp(a, b, 0.5);
    CHECK(close(mid.norm(), 1.0, 1e-12));
    // 中点与两端夹等角：dot(a,mid) == dot(b,mid)。
    CHECK(close(a.normalized().dot(mid), b.normalized().dot(mid), 1e-9));

    // b 取成 -b 仍是同一个旋转，slerp 取短弧后结果应一致。
    CHECK(close_vec(Quat::slerp(a, -b, 0.5).rotate(Vec3{1, 2, 3}), mid.rotate(Vec3{1, 2, 3}), 1e-9));

    // 近平行输入走 nlerp 分支（d > 0.9995），仍必须是单位四元数。
    const Quat near_b = Quat::from_axis_angle({1, 0, 0}, 0.2 + 1e-6);
    CHECK(close(Quat::slerp(a, near_b, 0.5).norm(), 1.0, 1e-12));
}

TEST_CASE("math/spatial3d/quat: from_mat4 与 to_mat4 互逆") {
    const Quat qs[] = {
        Quat::identity(),
        Quat::from_axis_angle({1, 0, 0}, 2.5),   // trace≤0 且 m00 最大的分支
        Quat::from_axis_angle({0, 1, 0}, 2.5),   // m11 分支
        Quat::from_axis_angle({0, 0, 1}, 2.5),   // m22 分支
        Quat::from_axis_angle({1, 2, 3}, 0.77),  // trace>0 分支
    };
    for (const Quat& q : qs) {
        const Quat back = Quat::from_mat4(q.to_mat4());
        CHECK(same_rotation(back, q, 1e-12));
        CHECK(close(back.norm(), 1.0, 1e-12));
    }
    // 矩阵的平移位与第 4 行第 4 列被忽略：带平移的矩阵反解仍是纯旋转。
    const Mat4 with_t = Mat4::translate(5, 6, 7) * qs[4].to_mat4();
    CHECK(same_rotation(Quat::from_mat4(with_t), qs[4], 1e-12));
}

TEST_CASE("math/spatial3d/rotation: rotation_between 与反向兜底") {
    const Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};

    CHECK(close_vec(rotation_between(x, y).rotate(x), y, 1e-12));

    // 反向（夹角 180°）：最短弧不唯一，但必须真的把 from 转到 to。
    const Quat back = rotation_between(z, -z);
    CHECK(close_vec(back.rotate(z), -z, 1e-9));
    // +X 的反向走 helper 轴的另一条分支。
    const Quat back_x = rotation_between(x, -x);
    CHECK(close_vec(back_x.rotate(x), -x, 1e-9));

    // 同向 / 零向量：单位四元数，不产生 NaN。
    CHECK(same_rotation(rotation_between(x, x), Quat::identity(), 1e-12));
    CHECK(close(rotation_between(x, x).norm(), 1.0, 1e-12));
    CHECK(same_rotation(rotation_between({0, 0, 0}, y), Quat::identity(), 1e-12));
    CHECK(same_rotation(rotation_between(x, {0, 0, 0}), Quat::identity(), 1e-12));

    // 非单位输入按长度归一。
    CHECK(close_vec(rotation_between(x * 4.0, y * 0.5).rotate(x), y, 1e-12));
}

TEST_CASE("math/spatial3d/rotation: look_rotation 与退化上方向") {
    const Quat q = look_rotation({0, 0, 5}, {0, 0, 0});
    // 相机看向 -Z：forward 映射到 -Z 本身，up 保持 +Y，right 保持 +X。
    CHECK(close_vec(q.rotate({0, 0, -1}), Vec3{0, 0, -1}, 1e-9));
    CHECK(close_vec(q.rotate({0, 1, 0}), Vec3{0, 1, 0}, 1e-9));
    CHECK(close_vec(q.rotate({1, 0, 0}), Vec3{1, 0, 0}, 1e-9));

    // up 与视线平行（从正上方俯视）：自动换备用上方向，仍是合法旋转。
    const Quat degenerate = look_rotation({0, 5, 0}, {0, 0, 0}, {0, 1, 0});
    CHECK(close(degenerate.norm(), 1.0, 1e-12));
    CHECK(close_vec(degenerate.rotate({0, 0, -1}), Vec3{0, -1, 0}, 1e-9));

    // 侧视：eye 在 +X 看向原点，forward 应为 -X。
    CHECK(close_vec(look_rotation({3, 0, 0}, {0, 0, 0}).rotate({0, 0, -1}), Vec3{-1, 0, 0}, 1e-9));
}

TEST_CASE("math/spatial3d/rotation: 轴角矩阵、绕点旋转、正交基") {
    const Vec3 axis{1, 1, 0};
    CHECK(close_mat(axis_angle_mat4(axis, 0.6), Mat4::rotate_axis(axis, 0.6), 1e-12));

    // rotate_about：pivot 本身不动，其余点绕 pivot 转。
    const Vec3 pivot{1, -2, 0.5};
    const Mat4 about = rotate_about(pivot, {0, 0, 1}, kPi / 2.0);
    CHECK(close_vec(about.transform(pivot), pivot, 1e-12));
    CHECK(close_vec(about.transform(Vec3{2, -2, 0.5}), Vec3{1, -1, 0.5}, 1e-12));

    // orthonormal_basis：右手正交基，t⊥n、b⊥n、t⊥b。
    for (const Vec3& n : {Vec3{0, 0, 1}, Vec3{1, 1, 1}, Vec3{-4, 0, 3}}) {
        Vec3 t{}, b{};
        REQUIRE(orthonormal_basis(n, t, b));
        const Vec3 nn = n.normalized();
        CHECK(close(t.length(), 1.0, 1e-12));
        CHECK(close(b.length(), 1.0, 1e-12));
        CHECK(close(t.dot(nn), 0.0, 1e-12));
        CHECK(close(b.dot(nn), 0.0, 1e-12));
        CHECK(close(t.dot(b), 0.0, 1e-12));
        CHECK(close_vec(cross(t, b), nn, 1e-12));
    }
    Vec3 t{}, b{};
    CHECK_FALSE(orthonormal_basis({0, 0, 0}, t, b));
}

TEST_CASE("math/spatial3d/euler: to_quat 的顺序语义") {
    const double x = 0.3, y = -0.4, z = 0.55;
    // 文档约定：XYZ = "先 X、再 Y、最后 Z" = Rz·Ry·Rx（先作用者在右）。
    CHECK(close_mat(to_mat4({x, y, z, EulerOrder::XYZ}), rotate_z(z) * rotate_y(y) * rotate_x(x), 1e-12));
    CHECK(close_mat(to_mat4({x, y, z, EulerOrder::YXZ}), rotate_z(z) * rotate_x(x) * rotate_y(y), 1e-12));
    CHECK(close_mat(to_mat4({x, y, z, EulerOrder::ZYX}), rotate_x(x) * rotate_y(y) * rotate_z(z), 1e-12));
    CHECK(close_mat(to_mat4({x, y, z, EulerOrder::XZY}), rotate_y(y) * rotate_z(z) * rotate_x(x), 1e-12));
    CHECK(close_mat(to_mat4({x, y, z, EulerOrder::YZX}), rotate_x(x) * rotate_z(z) * rotate_y(y), 1e-12));
    CHECK(close_mat(to_mat4({x, y, z, EulerOrder::ZXY}), rotate_y(y) * rotate_x(x) * rotate_z(z), 1e-12));

    // 角度 -> 弧度只作用于三个角，顺序标记原样保留。
    const Euler deg = Euler::degrees(90, -45, 180, EulerOrder::ZYX);
    CHECK(close(deg.x, kPi / 2, 1e-12));
    CHECK(close(deg.y, -kPi / 4, 1e-12));
    CHECK(close(deg.z, kPi, 1e-12));
    CHECK(deg.order == EulerOrder::ZYX);
}

TEST_CASE("math/spatial3d/euler: 三种解析顺序的往返") {
    // 中间角（XYZ/ZYX 是 y，YXZ 是 x）必须落在 (-π/2, π/2] 内才可能被解析解唯一复现。
    const Euler cases[] = {
        {0.0, 0.0, 0.0, EulerOrder::XYZ},
        {-2.0, 0.6, 1.7, EulerOrder::XYZ},
        {0.6, -2.0, 1.7, EulerOrder::YXZ},   // YXZ 中间角在 x
        {0.1, 0.5, -3.0, EulerOrder::YXZ},
        {-2.0, 0.6, 1.7, EulerOrder::ZYX},
        {1.2, -1.4, 0.3, EulerOrder::ZYX},
    };
    for (const Euler& e : cases) {
        const Quat q = to_quat(e);
        const Euler back = to_euler(q, e.order);
        CHECK(back.order == e.order);
        // 主区间内角度唯一：三个角都应复现，比"旋转等价"更严格。
        CHECK(close(back.x, e.x, 1e-9));
        CHECK(close(back.y, e.y, 1e-9));
        CHECK(close(back.z, e.z, 1e-9));
        CHECK(same_rotation(to_quat(back), q, 1e-12));
    }
    // 默认顺序是 YXZ（相机常用）。
    CHECK(to_euler(to_quat(Euler{0.25, 0.5, -0.75, EulerOrder::YXZ})).order == EulerOrder::YXZ);
}

TEST_CASE("math/spatial3d/euler: 万向节的稳定往返") {
    // 中间角卡在 ±90° 时两个外侧角不可分离：只要求 to_quat(to_euler(q)) == q。
    struct Case {
        EulerOrder order;
        double middle;
    };
    const Case cases[] = {
        {EulerOrder::XYZ, kPi / 2},  {EulerOrder::XYZ, -kPi / 2},
        {EulerOrder::YXZ, kPi / 2},  {EulerOrder::YXZ, -kPi / 2},
        {EulerOrder::ZYX, kPi / 2},  {EulerOrder::ZYX, -kPi / 2},
    };
    for (const Case& c : cases) {
        Euler e{0.7, 0.0, -0.4, c.order};
        if (c.order == EulerOrder::YXZ) {
            e.x = c.middle;  // YXZ 的中间角是绕 X
        } else {
            e.y = c.middle;  // XYZ / ZYX 的中间角是绕 Y
        }
        const Quat q = to_quat(e);
        const Euler back = to_euler(q, c.order);
        CHECK(back.order == c.order);
        CHECK(same_rotation(to_quat(back), q, 1e-9));
        // 万向节处 roll 被记成 0（XYZ/YXZ 的 roll 是 z，ZYX 的 roll 是 x）。
        if (c.order == EulerOrder::ZYX) {
            CHECK(close(back.x, 0.0, 1e-9));
        } else {
            CHECK(close(back.z, 0.0, 1e-9));
        }
    }
}

TEST_CASE("math/spatial3d/euler: 无解析解的顺序退回 XYZ 且往返仍成立") {
    const EulerOrder unsupported[] = {EulerOrder::XZY, EulerOrder::YZX, EulerOrder::ZXY};
    for (EulerOrder order : unsupported) {
        const Quat q = to_quat(Euler{0.4, -0.6, 1.2, order});
        const Euler back = to_euler(q, order);
        // 不返回"套着错误 order 标签的角度"：order 被改写成 XYZ。
        CHECK(back.order == EulerOrder::XYZ);
        CHECK(same_rotation(to_quat(back), q, 1e-12));
    }
}

TEST_CASE("math/spatial3d/affine3: 拆装、逆与组合") {
    const Quat q = Quat::from_axis_angle({1, 1, 0}, 0.8);
    const Vec3 t{1.5, -2.0, 3.25};
    const Mat4 m = Mat4::translate(t.x, t.y, t.z) * q.to_mat4();

    const Affine3 a = Affine3::from_mat4(m);
    CHECK(close_mat(a.to_mat4(), m, 1e-12));
    CHECK(close_vec(a.translation, t, 1e-12));
    // linear 的平移位必须被清零，否则 to_mat4 会把平移叠加两次。
    CHECK(close(a.linear.at(0, 3), 0.0, 1e-12));
    CHECK(close(a.linear.at(3, 3), 1.0, 1e-12));

    const Vec3 p{0.5, -1.5, 2.0};
    CHECK(close_vec(a.apply(p), m.transform(p), 1e-12));
    // apply_vector 只走线性部分，不吃平移。
    CHECK(close_vec(a.apply_vector({1, 0, 0}), q.rotate(Vec3{1, 0, 0}), 1e-12));

    // 逆：a⁻¹∘a = 恒等（点位往返）。
    const Affine3 inv = a.inverse();
    CHECK(close_vec(inv.apply(a.apply(p)), p, 1e-12));
    CHECK(close_vec((a * inv).apply(p), p, 1e-12));

    // 旋转与缩放各自可复原。
    CHECK(same_rotation(a.rotation(), q, 1e-12));
    CHECK(close_vec(a.scale(), Vec3{1, 1, 1}, 1e-12));
    const Affine3 rs = Affine3::from_mat4(m * Mat4::scale(2, 3, 4));
    CHECK(close_vec(rs.scale(), Vec3{2, 3, 4}, 1e-12));
    CHECK(same_rotation(rs.rotation(), q, 1e-12));

    // 退化矩阵（行列式 ≈ 0）返回单位变换，不产生 inf/NaN。
    CHECK(Affine3::from_mat4(Mat4::scale(1, 0, 1)).inverse().apply(p) == p);

    // 两个工厂函数。
    CHECK(same_rotation(Affine3::from_rotation(q).rotation(), q, 1e-12));
    CHECK(Affine3::from_translation(t).apply(p) == p + t);
    CHECK(close_mat(Affine3::identity().to_mat4(), Mat4{}, 1e-12));
}

TEST_CASE("math/spatial3d/transform: compose 与 decompose 往返") {
    const Quat q = Quat::from_axis_angle({0.2, 1.0, -0.5}, 1.2);
    const Vec3 t{-3.0, 0.5, 7.0};
    const Vec3 s{2.0, 0.5, 1.5};

    const Mat4 m = compose(t, q, s);
    CHECK(close_mat(m, Mat4::translate(t.x, t.y, t.z) * q.to_mat4() * Mat4::scale(s.x, s.y, s.z), 1e-12));

    const Decomposed d = decompose(m);
    CHECK_FALSE(d.mirrored);
    CHECK(close_vec(d.translation, t, 1e-12));
    CHECK(close_vec(d.scale, s, 1e-12));
    // 用分解结果重建矩阵必须回到原矩阵——这是"分解真的对"的唯一硬标准。
    CHECK(close_mat(compose(d.translation, d.rotation, d.scale), m, 1e-12));

    // 镜像（行列式为负）：mirrored 置位、z 缩放记负、重建仍成立。
    const Mat4 mirrored = compose(t, q, Vec3{2.0, 0.5, -1.5});
    const Decomposed dm = decompose(mirrored);
    CHECK(dm.mirrored);
    CHECK(close(dm.scale.z, -1.5, 1e-12));
    CHECK(close_mat(compose(dm.translation, dm.rotation, dm.scale), mirrored, 1e-12));

    // 纯平移 / 纯缩放也要能分解。
    const Decomposed dt = decompose(Mat4::translate(1, 2, 3));
    CHECK(close_vec(dt.scale, Vec3{1, 1, 1}, 1e-12));
    CHECK(same_rotation(dt.rotation, Quat::identity(), 1e-12));
}

TEST_CASE("math/spatial3d/transform: 视图/投影构造与自动取景") {
    const Vec3 eye{0, 2, 6};
    CHECK(close_mat(view_matrix(eye, {0, 0, 0}, {0, 1, 0}), Mat4::look_at(eye, {0, 0, 0}, {0, 1, 0}), 1e-12));

    // perspective_deg 吃角度，内部转弧度：与自由函数 perspective 完全一致。
    CHECK(close_mat(perspective_deg(60.0, 1.6, 0.1, 100.0),
                    perspective(60.0 * kPi / 180.0, 1.6, 0.1, 100.0), 1e-12));
    CHECK(close_mat(ortho_extent(2.0, 1.0, 0.1, 10.0), Mat4::ortho(-2.0, 2.0, -1.0, 1.0, 0.1, 10.0),
                    1e-12));

    // fit_distance：半径 1、fovy 60°、正方形 → 1/sin(30°) = 2。
    CHECK(close(fit_distance(1.0, 60.0, 1.0), 2.0, 1e-12));
    // 宽画布横向视场更宽，仍由垂直方向决定 → 还是 2。
    CHECK(close(fit_distance(1.0, 60.0, 16.0 / 9.0), 2.0, 1e-12));
    // 窄画布横向视场更窄 → 距离必须变大，否则两侧会被裁掉。
    CHECK(fit_distance(1.0, 60.0, 0.5) > 2.0);
    // 半径线性、退化输入回 1。
    CHECK(close(fit_distance(3.0, 60.0, 1.0), 6.0, 1e-12));
    CHECK(close(fit_distance(0.0, 60.0, 1.0), 1.0, 1e-12));
    CHECK(close(fit_distance(-2.0, 60.0, 1.0), 1.0, 1e-12));
}

TEST_CASE("math/spatial3d/transform_stack: push/pop、RAII 与容量") {
    TransformStack st;
    CHECK(st.depth() == 0);
    CHECK(close_mat(st.current(), Mat4{}, 1e-12));
    CHECK(st.capacity() == TransformStack::kMaxDepth);

    const Mat4 t = Mat4::translate(1, 0, 0);
    const Mat4 s = Mat4::scale(2, 2, 2);
    st.push(t);
    CHECK(st.depth() == 1);
    CHECK(close_mat(st.current(), t, 1e-12));
    st.push(s);
    CHECK(st.depth() == 2);
    // push 是左乘：current = t · s。
    CHECK(close_mat(st.current(), t * s, 1e-12));
    CHECK(close_mat(st.world(), t * s, 1e-12));

    // push() 无参：只压栈不改变当前（作用域配对用）。
    st.push();
    CHECK(st.depth() == 3);
    CHECK(close_mat(st.current(), t * s, 1e-12));

    st.pop();
    st.pop();
    CHECK(close_mat(st.current(), t, 1e-12));
    st.pop();
    CHECK(st.depth() == 0);
    // 根层再 pop 是 no-op。
    st.pop();
    CHECK(st.depth() == 0);

    // RAII 作用域：离开作用域自动回退（含早退路径）。
    {
        const TransformScope scope(st, t);
        CHECK(st.depth() == 1);
        CHECK(close_mat(st.world(), t, 1e-12));
        {
            const TransformScope inner(st, s);
            CHECK(close_mat(st.world(), t * s, 1e-12));
        }
        CHECK(close_mat(st.world(), t, 1e-12));
    }
    CHECK(st.depth() == 0);

    // 栈满后 push 变成 no-op：不越界、不抛异常。
    for (int i = 0; i < 100; ++i) st.push(t);
    CHECK(st.depth() == TransformStack::kMaxDepth - 1);

    // reset 回到指定矩阵、深度归零。
    st.reset(s);
    CHECK(st.depth() == 0);
    CHECK(close_mat(st.current(), s, 1e-12));
}

TEST_CASE("math/spatial3d/pose: 正/反变换与朝向") {
    Pose pose;
    pose.position = Vec3{10.0, -2.0, 5.0};
    pose.orientation = Quat::from_axis_angle({0, 1, 0}, 1.0);
    pose.scale = Vec3{2.0, 3.0, 4.0};

    const Vec3 p{0.5, 1.0, -1.5};
    // transform_point 必须与 to_mat4() 的 T·R·S 一致（缩放先作用）。
    CHECK(close_vec(pose.transform_point(p), pose.to_mat4().transform(p), 1e-12));
    CHECK(close_vec(pose.inverse_point(pose.transform_point(p)), p, 1e-12));

    // transform_vector 不吃平移。
    CHECK(close_vec(pose.transform_vector({1, 0, 0}),
                    pose.orientation.rotate(Vec3{2, 0, 0}), 1e-12));

    // 零缩放不可逆：反变换按 0 处理，不产生 inf/NaN。
    Pose flat = pose;
    flat.scale = Vec3{0.0, 1.0, 1.0};
    const Vec3 inv_flat = flat.inverse_point(Vec3{0, 0, 0});
    CHECK(close(inv_flat.x, 0.0, 1e-12));
    CHECK((std::isfinite(inv_flat.y) && std::isfinite(inv_flat.z)));

    // 朝向基：任意旋转下 forward/up/right 必须两两正交且为单位长。
    const Vec3 f = pose.forward(), u = pose.up(), r = pose.right();
    CHECK(close(f.length(), 1.0, 1e-12));
    CHECK(close(f.dot(u), 0.0, 1e-12));
    CHECK(close(f.dot(r), 0.0, 1e-12));
    CHECK(close(u.dot(r), 0.0, 1e-12));
    CHECK(close_vec(cross(r, u), -f, 1e-12));  // 右手系：r × u = -forward

    // look_at 后 forward 指向目标方向。
    Pose cam;
    cam.position = Vec3{0, 0, 8};
    cam.look_at({0, 0, 0});
    CHECK(close_vec(cam.forward(), Vec3{0, 0, -1}, 1e-9));

    // move_forward 沿当前朝向前进给定距离。
    const Vec3 before = cam.position;
    cam.move_forward(3.0);
    CHECK(close_vec(cam.position - before, Vec3{0, 0, -3}, 1e-9));

    // 单位位姿是恒等变换。
    const Pose id = Pose::identity();
    CHECK(close_vec(id.transform_point(p), p, 1e-12));
    CHECK(close_vec(id.inverse_point(p), p, 1e-12));
}

}  // namespace
