// point_cloud.hpp —— 点云基础算子（header-only）
//
// 四件事：法线估计（PCA）、体素下采样、统计离群滤波、ICP 配准。
//
// 邻域一律用**暴力 kNN**，不建 KD 树：这里的输入规模是"终端能可视化的点云"（万级以内），
// 暴力 O(n·k) 的常数比建树 + 指针追逐更小，且完全无状态、无随机、可复现。真要百万点
// 请上 `kd_tree.hpp`，那是另一条路径。
//
// ICP 的旋转用 **Horn 四元数法**求闭式最优解：对 4×4 对称矩阵做幂迭代取主特征向量，
// 避免引入 SVD。代价是极少数近简并构型（输入共线/共面且权重退化）收敛慢，实现里用
// 固定迭代上限兜底，并把最终 rms 交回调用方判断可信度。
#ifndef TERMCHART_MATH_SPATIAL3D_POINT_CLOUD_HPP
#define TERMCHART_MATH_SPATIAL3D_POINT_CLOUD_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

// 索引 kNN 的结果：下标 + 平方距离，按距离升序。
struct NearestNeighbors {
    std::vector<std::uint32_t> indices;
    std::vector<double> squared_distances;
};

namespace detail {

// 暴力 kNN。exclude_self 为真时跳过 i 自身（同一数组内查询时用）。
inline NearestNeighbors knn_bruteforce(const std::vector<Vec3>& points, const Vec3& query, int k,
                                       std::uint32_t exclude_index = 0xffffffffu) {
    NearestNeighbors out;
    if (k <= 0 || points.empty()) return out;
    const std::size_t kk = static_cast<std::size_t>(k);

    // 小顶堆改为"维持容量 k 的最大堆"，省一次全排序。
    std::vector<std::pair<double, std::uint32_t>> heap;
    heap.reserve(kk + 1);
    const auto cmp = [](const auto& a, const auto& b) { return a.first < b.first; };

    for (std::uint32_t i = 0; i < points.size(); ++i) {
        if (i == exclude_index) continue;
        const Vec3 d = points[i] - query;
        const double dist2 = d.dot(d);
        if (heap.size() < kk) {
            heap.emplace_back(dist2, i);
            std::push_heap(heap.begin(), heap.end(), cmp);
        } else if (dist2 < heap.front().first) {
            std::pop_heap(heap.begin(), heap.end(), cmp);
            heap.back() = {dist2, i};
            std::push_heap(heap.begin(), heap.end(), cmp);
        }
    }

    std::sort_heap(heap.begin(), heap.end(), cmp);
    out.indices.reserve(heap.size());
    out.squared_distances.reserve(heap.size());
    for (const auto& [d2, idx] : heap) {
        out.squared_distances.push_back(d2);
        out.indices.push_back(idx);
    }
    return out;
}

// 3×3 对称矩阵最小特征值对应的特征向量。
// 用 (trace·I − C) 的最大特征向量代替：它的谱平移后仍半正定，主特征向量与 C 的最小
// 特征向量重合，且不需要做完整特征分解。
inline Vec3 smallest_eigenvector_3x3(const std::array<double, 6>& c) {
    // c = {xx, yy, zz, xy, xz, yz}
    const double trace = c[0] + c[1] + c[2];
    std::array<std::array<double, 3>, 3> a{};
    a[0][0] = trace - c[0];
    a[1][1] = trace - c[1];
    a[2][2] = trace - c[2];
    a[0][1] = a[1][0] = -c[3];
    a[0][2] = a[2][0] = -c[4];
    a[1][2] = a[2][1] = -c[5];

    Vec3 v{1.0, 0.37, -0.61};  // 确定性初值，避免与主方向正交
    for (int iter = 0; iter < 64; ++iter) {
        const Vec3 next{a[0][0] * v.x + a[0][1] * v.y + a[0][2] * v.z,
                        a[1][0] * v.x + a[1][1] * v.y + a[1][2] * v.z,
                        a[2][0] * v.x + a[2][1] * v.y + a[2][2] * v.z};
        const double len = next.length();
        if (!(len > 1e-300)) break;
        v = Vec3{next.x / len, next.y / len, next.z / len};
    }
    return v;
}

}  // namespace detail

// 法线估计：k 邻域协方差的最小特征向量。
// viewpoint 为 {0,0,0} 时按"背离点云质心"定向（开放曲面的常用启发式），
// 非零时统一朝向 viewpoint（闭合物体扫描的标准做法）。
inline std::vector<Vec3> estimate_normals(const std::vector<Vec3>& points, int k = 8,
                                          const Vec3& viewpoint = Vec3{0.0, 0.0, 0.0}) {
    std::vector<Vec3> normals(points.size(), Vec3{0.0, 0.0, 1.0});
    if (points.empty()) return normals;

    Vec3 centroid{0.0, 0.0, 0.0};
    for (const Vec3& p : points) centroid += p;
    const double inv_n = 1.0 / static_cast<double>(points.size());
    centroid = Vec3{centroid.x * inv_n, centroid.y * inv_n, centroid.z * inv_n};

    const bool use_viewpoint = viewpoint.length() > 1e-12;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const NearestNeighbors nb =
            detail::knn_bruteforce(points, points[i], k, static_cast<std::uint32_t>(i));
        std::array<double, 6> cov{};
        if (nb.indices.empty()) {
            normals[i] = Vec3{0.0, 0.0, 1.0};
            continue;
        }
        Vec3 mean{0.0, 0.0, 0.0};
        for (std::uint32_t idx : nb.indices) mean += points[idx];
        const double inv_m = 1.0 / static_cast<double>(nb.indices.size());
        mean = Vec3{mean.x * inv_m, mean.y * inv_m, mean.z * inv_m};
        for (std::uint32_t idx : nb.indices) {
            const Vec3 d = points[idx] - mean;
            cov[0] += d.x * d.x;
            cov[1] += d.y * d.y;
            cov[2] += d.z * d.z;
            cov[3] += d.x * d.y;
            cov[4] += d.x * d.z;
            cov[5] += d.y * d.z;
        }
        Vec3 n = detail::smallest_eigenvector_3x3(cov);
        const Vec3 orient = use_viewpoint ? (viewpoint - points[i]) : (points[i] - centroid);
        if (n.dot(orient) < 0.0) n = Vec3{-n.x, -n.y, -n.z};
        normals[i] = n;
    }
    return normals;
}

// 体素下采样：每个体素取质心。voxel_size ≤ 0 时原样返回（不猜默认值）。
inline std::vector<Vec3> voxel_downsample(const std::vector<Vec3>& points, double voxel_size) {
    if (!(voxel_size > 0.0) || points.empty()) return points;

    std::map<std::array<std::int64_t, 3>, std::pair<Vec3, std::size_t>> buckets;
    for (const Vec3& p : points) {
        const std::array<std::int64_t, 3> key{
            static_cast<std::int64_t>(std::floor(p.x / voxel_size)),
            static_cast<std::int64_t>(std::floor(p.y / voxel_size)),
            static_cast<std::int64_t>(std::floor(p.z / voxel_size))};
        auto it = buckets.find(key);
        if (it == buckets.end()) {
            buckets.emplace(key, std::make_pair(p, std::size_t{1}));
        } else {
            it->second.first += p;
            ++it->second.second;
        }
    }

    std::vector<Vec3> out;
    out.reserve(buckets.size());
    for (const auto& [key, acc] : buckets) {
        (void)key;
        const double inv = 1.0 / static_cast<double>(acc.second);
        out.push_back(Vec3{acc.first.x * inv, acc.first.y * inv, acc.first.z * inv});
    }
    return out;  // map 有序 ⇒ 输出按体素坐标排序，稳定可复现
}

// 统计离群滤波：kNN 平均距离超过 mean + std_ratio·std 的点被剔除。
inline std::vector<Vec3> statistical_outlier_remove(const std::vector<Vec3>& points, int k = 8,
                                                    double std_ratio = 2.0) {
    if (points.empty() || k <= 0) return points;

    std::vector<double> mean_dist(points.size(), 0.0);
    for (std::size_t i = 0; i < points.size(); ++i) {
        const NearestNeighbors nb =
            detail::knn_bruteforce(points, points[i], k, static_cast<std::uint32_t>(i));
        if (nb.squared_distances.empty()) continue;
        double sum = 0.0;
        for (double d2 : nb.squared_distances) sum += std::sqrt(d2);
        mean_dist[i] = sum / static_cast<double>(nb.squared_distances.size());
    }

    double mean = 0.0;
    for (double d : mean_dist) mean += d;
    mean /= static_cast<double>(points.size());
    double var = 0.0;
    for (double d : mean_dist) {
        const double delta = d - mean;
        var += delta * delta;
    }
    var /= static_cast<double>(points.size());
    const double threshold = mean + std_ratio * std::sqrt(var);

    std::vector<Vec3> out;
    out.reserve(points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (mean_dist[i] <= threshold) out.push_back(points[i]);
    }
    return out;
}

struct IcpResult {
    Mat4 transform;      // src → dst 的刚体变换
    int iterations = 0;
    double rms = 0.0;    // 最终对应点的均方根距离
    int correspondences = 0;
    bool converged = false;
};

namespace detail {

// Horn 四元数法：给定已去心的两组点，返回最优旋转（行主序 4×4 的 3×3 部分）。
inline Mat4 horn_rotation(const std::vector<Vec3>& src, const std::vector<Vec3>& dst) {
    std::array<double, 9> s{};  // S = Σ src · dstᵀ
    for (std::size_t i = 0; i < src.size(); ++i) {
        const double px = src[i].x, py = src[i].y, pz = src[i].z;
        const double qx = dst[i].x, qy = dst[i].y, qz = dst[i].z;
        s[0] += px * qx; s[1] += px * qy; s[2] += px * qz;
        s[3] += py * qx; s[4] += py * qy; s[5] += py * qz;
        s[6] += pz * qx; s[7] += pz * qy; s[8] += pz * qz;
    }
    const double sxx = s[0], sxy = s[1], sxz = s[2];
    const double syx = s[3], syy = s[4], syz = s[5];
    const double szx = s[6], szy = s[7], szz = s[8];

    // 对称 4×4：主特征向量即最优四元数 (w, x, y, z)。
    const std::array<std::array<double, 4>, 4> n{{
        {{sxx + syy + szz, syz - szy, szx - sxz, sxy - syx}},
        {{syz - szy, sxx - syy - szz, sxy + syx, szx + sxz}},
        {{szx - sxz, sxy + syx, -sxx + syy - szz, syz + szy}},
        {{sxy - syx, szx + sxz, syz + szy, -sxx - syy + szz}},
    }};

    // N 的特征值可正可负，|λ| 接近时会正负振荡（各向同性/对称点云上必现），
    // 所以先做 Gershgorin 谱平移 A = N + σI：半正定、主特征向量不变、幂迭代单调收敛。
    double sigma = 0.0;
    for (std::size_t r = 0; r < 4; ++r) {
        double row_abs = 0.0;
        for (std::size_t c = 0; c < 4; ++c) row_abs += std::fabs(n[r][c]);
        sigma = std::fmax(sigma, row_abs);
    }

    std::array<double, 4> q{1.0, 0.3, -0.2, 0.7};
    double norm = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (double& v : q) v /= norm;
    for (int iter = 0; iter < 256; ++iter) {
        std::array<double, 4> next{};
        for (std::size_t r = 0; r < 4; ++r) {
            double acc = sigma * q[r];
            for (std::size_t c = 0; c < 4; ++c) acc += n[r][c] * q[c];
            next[r] = acc;
        }
        const double len = std::sqrt(next[0] * next[0] + next[1] * next[1] + next[2] * next[2] +
                                    next[3] * next[3]);
        if (!(len > 1e-300)) break;
        for (double& v : next) v /= len;
        q = next;
    }

    const double w = q[0], x = q[1], y = q[2], z = q[3];
    Mat4 r;
    r.at(0, 0) = 1.0 - 2.0 * (y * y + z * z);
    r.at(0, 1) = 2.0 * (x * y - w * z);
    r.at(0, 2) = 2.0 * (x * z + w * y);
    r.at(1, 0) = 2.0 * (x * y + w * z);
    r.at(1, 1) = 1.0 - 2.0 * (x * x + z * z);
    r.at(1, 2) = 2.0 * (y * z - w * x);
    r.at(2, 0) = 2.0 * (x * z - w * y);
    r.at(2, 1) = 2.0 * (y * z + w * x);
    r.at(2, 2) = 1.0 - 2.0 * (x * x + y * y);
    r.at(3, 3) = 1.0;
    return r;
}

inline Vec3 centroid_of(const std::vector<Vec3>& pts) {
    if (pts.empty()) return Vec3{0.0, 0.0, 0.0};
    Vec3 sum{0.0, 0.0, 0.0};
    for (const Vec3& p : pts) sum += p;
    const double inv = 1.0 / static_cast<double>(pts.size());
    return Vec3{sum.x * inv, sum.y * inv, sum.z * inv};
}

// 刚体变换作用于点（只取左上 3×4，齐次坐标末位固定 1）。
inline Vec3 apply_rigid(const Mat4& m, const Vec3& p) {
    return Vec3{m.at(0, 0) * p.x + m.at(0, 1) * p.y + m.at(0, 2) * p.z + m.at(0, 3),
                m.at(1, 0) * p.x + m.at(1, 1) * p.y + m.at(1, 2) * p.z + m.at(1, 3),
                m.at(2, 0) * p.x + m.at(2, 1) * p.y + m.at(2, 2) * p.z + m.at(2, 3)};
}

}  // namespace detail

// ICP（point-to-point）：每轮找最近点 → Horn 求闭式最优刚体变换 → 累积。
// max_correspondence_distance 用于剔除坏对应（如 2 倍体素边长）；为 0 表示不限。
inline IcpResult icp(const std::vector<Vec3>& src, const std::vector<Vec3>& dst,
                     int max_iterations = 30, double tolerance = 1e-7,
                     double max_correspondence_distance = 0.0) {
    IcpResult result;
    result.transform = Mat4{};
    result.transform.at(0, 0) = result.transform.at(1, 1) = result.transform.at(2, 2) =
        result.transform.at(3, 3) = 1.0;
    if (src.empty() || dst.empty() || max_iterations <= 0) return result;

    std::vector<Vec3> current = src;
    const double max_dist2 =
        (max_correspondence_distance > 0.0) ? max_correspondence_distance * max_correspondence_distance
                                            : std::numeric_limits<double>::infinity();

    for (int iter = 0; iter < max_iterations; ++iter) {
        std::vector<Vec3> from;
        std::vector<Vec3> to;
        std::vector<Vec3> from_raw;
        from.reserve(current.size());
        to.reserve(current.size());
        from_raw.reserve(current.size());
        for (const Vec3& p : current) {
            const NearestNeighbors nb = detail::knn_bruteforce(dst, p, 1);
            if (nb.indices.empty()) continue;
            if (nb.squared_distances[0] > max_dist2) continue;
            from_raw.push_back(p);
            to.push_back(dst[nb.indices[0]]);
        }
        if (from_raw.size() < 3) break;  // 有效对应太少，解退化

        // 逐步：是"当前点 → 目标点"的增量变换，再与累积变换复合。
        const Vec3 cs = detail::centroid_of(from_raw);
        const Vec3 cd = detail::centroid_of(to);
        for (std::size_t i = 0; i < from_raw.size(); ++i) {
            from.push_back(from_raw[i] - cs);
        }
        std::vector<Vec3> to_centered;
        to_centered.reserve(to.size());
        for (const Vec3& p : to) to_centered.push_back(p - cd);

        const Mat4 rotation = detail::horn_rotation(from, to_centered);
        // t = cd − R·cs
        const Vec3 rotated_cs{rotation.at(0, 0) * cs.x + rotation.at(0, 1) * cs.y + rotation.at(0, 2) * cs.z,
                              rotation.at(1, 0) * cs.x + rotation.at(1, 1) * cs.y + rotation.at(1, 2) * cs.z,
                              rotation.at(2, 0) * cs.x + rotation.at(2, 1) * cs.y + rotation.at(2, 2) * cs.z};
        Mat4 step = rotation;
        step.at(0, 3) = cd.x - rotated_cs.x;
        step.at(1, 3) = cd.y - rotated_cs.y;
        step.at(2, 3) = cd.z - rotated_cs.z;

        for (Vec3& p : current) p = detail::apply_rigid(step, p);
        result.transform = step * result.transform;

        // 收敛判据：本轮位移能量（含旋转）足够小即停。
        double movement = 0.0;
        for (std::size_t i = 0; i < from_raw.size(); ++i) {
            const Vec3 d = detail::apply_rigid(step, from_raw[i]) - from_raw[i];
            movement += d.dot(d);
        }
        movement = std::sqrt(movement / static_cast<double>(from_raw.size()));
        result.iterations = iter + 1;
        if (movement < tolerance) {
            result.converged = true;
            break;
        }
    }

    // 最终 rms + 对应点数（用累积变换后的点重新查一遍）。
    double sum2 = 0.0;
    int count = 0;
    for (const Vec3& p : current) {
        const NearestNeighbors nb = detail::knn_bruteforce(dst, p, 1);
        if (nb.indices.empty() || nb.squared_distances[0] > max_dist2) continue;
        sum2 += nb.squared_distances[0];
        ++count;
    }
    result.correspondences = count;
    result.rms = (count > 0) ? std::sqrt(sum2 / static_cast<double>(count)) : 0.0;
    return result;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_POINT_CLOUD_HPP
