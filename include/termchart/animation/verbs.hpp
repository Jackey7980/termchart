// animation/verbs.hpp —— 8 个几何算子的接口占位（§7.0 / M0 交付）
//
// 位置依据（style-motion-linkage 设计 v0.5 §14.3.1）：组合层的动词文件。
// §7.0：1,028 个动画归根到底只动八种东西——clip / scale / translate / alpha /
// morph / texture / path / light；"结束判定只在算子层写 8 份"（R16）。
//
// M0 口径（§12 里程碑 M0）：本文件是**接口占位**——枚举、锚点与元数据表
// 已定；几何施加在 M1 起按算子逐个填实（scale/clip 的柱生长与线截断目前
// 由 chart/scene_animation.cpp 的既有路径承担）。占位不是空壳：元数据表
// 提供每个算子的名字与结束语义（`end_restores`），供配方表与测试消费。
#ifndef TERMCHART_ANIMATION_VERBS_HPP
#define TERMCHART_ANIMATION_VERBS_HPP

#include <cstdint>

#include "termchart/export.hpp"

namespace termchart::animation {

// 8 个几何算子（§7.0 表，按覆盖比例排序）。
enum class VerbOp : std::uint8_t {
    Clip,      // 截断（X / Y / 半径 / 角度 / 遮罩）——约 26%
    Scale,     // 生长 / 收缩（从锚点）——约 18%
    Translate, // 平移——约 14%
    Alpha,     // 透明度（cell 域映射为密度）——约 16%
    Morph,     // 顶点 / 形状 / 颜色空间变形——约 12%
    Texture,   // 纹理 / 图案 / 色调——约 7%
    Path,      // 沿路径行进（轨迹运动）——约 4%
    Light,     // 亮度 / 发光 / 阴影 / 高光——约 3%
};

// 变换锚点（§7.2 / §14.3.1）。
enum class Anchor : std::uint8_t {
    Baseline,
    Center,
    TopLeft,
    BottomLeft,
    TopRight,
    BottomRight,
    Custom,
};

// 场景相位（§7.2：ElementSpec.phase 的取值域）。
enum class Phase : std::uint8_t {
    Enter,
    Exit,
    Update,
    Transition,
    Emphasis,
    Camera,
    Ambient,
};

// 算子元数据（结束语义的单一真源，R16：结束判定收敛在算子层）。
struct VerbOpInfo {
    VerbOp op;
    const char* name;         // 稳定小写名（配方表 / 日志用）
    bool end_restores;        // 结束帧 == 无动画（progress ≥ 1 原样返回）
};

// 8 算子元数据表（顺序即 VerbOp 枚举序）。
[[nodiscard]] TERMCHART_API const VerbOpInfo* verb_op_table() noexcept;
/// 表长（与 VerbOp 枚举项数一致；枚举扩编时这里同步）。
[[nodiscard]] constexpr int verb_op_count() noexcept { return 8; }

// 按枚举取元数据；越界返回 nullptr。
[[nodiscard]] TERMCHART_API const VerbOpInfo* verb_op_info(VerbOp op) noexcept;

}  // namespace termchart::animation

#endif  // TERMCHART_ANIMATION_VERBS_HPP
