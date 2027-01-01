// font_validate.hpp —— L06 字体写侧：字体结构校验（P5）
//
// 只报告不改写：输入字节流可以是 sfnt（TTF/OTF）、TTC/OTC、WOFF 1.0 或 WOFF 2.0。
// 校验项覆盖目录排序/越界/重叠、表长度、必需表、表校验和、head 魔数与
// checkSumAdjustment、loca/glyf/hmtx/maxp/hhea 的交叉约束、cmap 可解析性、
// TTC face 边界，以及 WOFF/WOFF2 容器头与目录。
// 与 font/parse 共享表定义（解析骨架委托 SfntReader / unwoff / unwoff2），
// 未知或损坏结构一律以 Error 级诊断报告，不静默修复。
#ifndef TERMCHART_FONT_TRANSFORM_FONT_VALIDATE_HPP
#define TERMCHART_FONT_TRANSFORM_FONT_VALIDATE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/export.hpp"

namespace termchart::font::transform {

/// 单条校验诊断的级别。
enum class FontIssueSeverity : std::uint8_t {
    Info = 0,
    Warning = 1,
    Error = 2,
};

/// 一条校验诊断。
struct FontIssue {
    FontIssueSeverity severity = FontIssueSeverity::Error;
    /// 关联表 tag；容器/全局问题为 0。
    std::uint32_t table_tag = 0;
    /// 人类可读诊断（中文，含具体数值）。
    std::string message{};
};

/// 校验结果汇总。
struct FontValidation {
    /// 识别出的容器/字体格式："TrueType" / "OpenType-CFF" / "TTC" / "OTC" /
    /// "WOFF 1.0" / "WOFF 2.0" / "Unknown"。
    std::string format{};
    /// 字体 face 数（TTC/OTC 为 face 数，其余为 1；无法识别为 0）。
    std::uint32_t face_count = 0;
    /// 全部诊断（按检查顺序）。
    std::vector<FontIssue> issues{};
    /// 是否无 Error 级诊断。
    bool ok = true;

    /// 诊断列表中是否存在 Error 级条目。
    [[nodiscard]] bool has_errors() const noexcept {
        for (const FontIssue& issue : issues) {
            if (issue.severity == FontIssueSeverity::Error) {
                return true;
            }
        }
        return false;
    }
};

/// 校验任意受支持容器/字体字节流。不抛异常，不修改输入。
[[nodiscard]] TERMCHART_API FontValidation validate_font(const std::uint8_t* data,
                                                         std::size_t size) noexcept;

/// 校验字节向量（便捷重载）。
[[nodiscard]] TERMCHART_API FontValidation validate_font(
    const std::vector<std::uint8_t>& bytes) noexcept;

/// 将诊断列表格式化为多行文本（每行 "E/W/I [tag] message"），便于日志/断言。
[[nodiscard]] TERMCHART_API std::string format_validation(const FontValidation& result);

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_FONT_VALIDATE_HPP
