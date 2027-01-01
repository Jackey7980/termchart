// instance.hpp —— L06 字体写侧：可变字体静态实例固化（P6）
//
// 对标 FontTools varLib.instancer：把 fvar/gvar/avar/HVAR 可变字体（glyf 路径）
// 与 fvar/VarStore blend 可变字体（CFF2 路径）在给定轴坐标处"烤干"为静态字体。
// 产物不含任何可变表；默认实例行为与静态字体一致。
// 规程（docs/design/font_layer.md §6.13.2）：坐标语义与读侧一致（用户坐标按 fvar
// 轴范围钳制、经 avar 修正）；钉住轴必须与 fvar 轴一一对应（缺轴/多轴
// InvalidArgument，不做局部实例化）；glyf 走保留曲线通道重建 glyf/loca/hmtx，
// CFF2 按 coords blend 后重建 CFF1；解析复用 font/parse 唯一真源，打包复用
// sfnt_writer。
#ifndef TERMCHART_FONT_TRANSFORM_INSTANCE_HPP
#define TERMCHART_FONT_TRANSFORM_INSTANCE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/font/parse/font_backend.hpp"

namespace termchart::font::transform {

/// 实例化请求。
struct InstanceRequest {
    /// 集合字体（TTC/OTC）中选择的 face 索引，默认 0。
    std::uint32_t face_index = 0;
    /// 钉住坐标：键为 4 字节轴 tag、值为用户坐标；必须覆盖 fvar 全部轴（缺轴/
    /// 多轴 InvalidArgument）。空 coords + 存在 fvar 轴同样缺轴报错。
    /// 字段名与 LoadOptions::variations 一致。
    parse::VariationCoords variations{};
    /// 非空时以该家族名重建 name 表；空则原样保留源 name 表。
    std::string family_name{};
    /// CFF2 路径保留（CFF1 输出保留三次曲线，无三次→二次近似）；当前无生效点，
    /// 预留与 font_convert 同名的容差语义。
    double cubic_tolerance = 0.5;
};

/// 实例化报告。
struct InstanceReport {
    /// 输入格式："TrueType-glyf" / "OpenType-CFF2"。
    std::string source_format{};
    /// 成功钉住的轴 tag（按输入 coords 顺序）。
    std::vector<std::uint32_t> pinned_axes{};
    /// 实例化中丢弃的源表 tag（可变表 + hinting 表 + DSIG 等，按源表顺序）。
    std::vector<std::uint32_t> dropped_tables{};
    /// CFF2 路径恒 0（保留三次曲线）；预留与 font_convert 同名的统计语义。
    std::uint32_t approximated_glyphs = 0;
};

/// 将可变字体在给定坐标处固化为静态字体字节流。
///
/// 输出：glyf 路径 → sfnt 版本 0x00010000（glyf/loca 长格式重建，head 按实例
/// bbox 重算，hmtx 按 HVAR 增量后 advances + 实例轮廓 xMin 重建）；CFF2 路径 →
/// 'OTTO'（CFF1 重建，hmtx 同上）。cmap/name/OS/2/post 原样保留（name 受
/// family_name 控制）。
///
/// 失败语义：非可变字体（无 fvar）→ Unsupported；coords 缺轴/多轴/值非有限 →
/// InvalidArgument；face_index 越界 → OutOfRange；容器/表损坏 → ParseError；
/// 字形曲线提取失败或点数超 maxp 容量 → 透传底层错误码 / OutOfRange。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> instantiate_font(
    const std::uint8_t* data, std::size_t size, const InstanceRequest& request = {},
    InstanceReport* report = nullptr) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_INSTANCE_HPP
