// animation/stagger.hpp —— 组内交错延迟，6 策略（§8.1）
//
// 位置依据（style-motion-linkage 设计 v0.5 §4.1 目录落点）：stagger 是 L3
// 编排层的第一个交付件；落点是把 GroupProgress 展开成组内每元素的
// ElementProgress（§8.1"落点"）。Random 策略的随机源是 M8 的确定性
// hash（同一 seed 逐位可复现，R5）。
#ifndef TERMCHART_ANIMATION_STAGGER_HPP
#define TERMCHART_ANIMATION_STAGGER_HPP

#include <cstddef>
#include <cstdint>

#include "termchart/export.hpp"

namespace termchart::animation {

// 6 策略（§8.1 表）：延迟公式以 step 为间距。
enum class StaggerFrom : std::uint8_t {
    First,     // i·step                 从左到右依次
    Last,      // (n−1−i)·step           从右到左
    Center,    // |i−(n−1)/2|·step       从中间向两端
    Random,    // perm(i,seed)·step      随机顺序（固定 seed 可复现）
    Edges,     // min(i,n−1−i)·step      从两端向中间
    FromPoint, // dist(i,point)·step     从鼠标/焦点位置辐射
};

/// 交错配置：间距、策略与两个策略专属参数（§8.1）。
struct Stagger {
    double step = 0.03;    // 相邻元素延迟（秒）
    StaggerFrom from = StaggerFrom::First;
    std::uint64_t seed = 0;  // Random 用
    double origin_x = 0.5;   // FromPoint 用（归一化坐标）
    double origin_y = 0.5;
};

// 元素 i（共 n 个）的延迟（秒）。确定性：同参数同返回值；n==0 返回 0。
// FromPoint 的 dist(i, point)：把一维索引投影到归一化线 i/(n−1)，与
// origin 的欧氏距离（origin_y 参与，供"从焦点行辐射"的散点/地图用法）。
[[nodiscard]] TERMCHART_API double stagger_delay(const Stagger& s, std::size_t i,
                                                 std::size_t n) noexcept;

}  // namespace termchart::animation

#endif  // TERMCHART_ANIMATION_STAGGER_HPP
