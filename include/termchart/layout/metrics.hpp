// @concept C-09 C-08
// metrics.hpp —— 度量表与跨单位族换算（规格 1.5.1 / 1.5.3）
//
// 这一层存在的唯一理由：**单位层零常数**。
// `core/unit.hpp` 里没有 8、没有 16、也没有"某台机器的 cell_px"——那些数值
// 全部来自这里。于是换一台 9×18 的终端只是换一份 `Metrics`，不需要重编。
//
// 三条硬规则：
//   1. 同族换档用 `termchart::core::len_cast`（编译期、零误差）；**跨族只能过本头**。
//   2. 跨族换算的进制是**运行期数据**，结果可能不精确：返回 `Converted`，
//      用 `exact` 显式告诉调用方"这次换算有没有丢精度"，不许静默取整。
//   3. 度量缺失（`cell_px_* == 0` / `font_px == 0`）时**不塞默认值假装知道**，
//      返回 `ErrorCode::CapabilityMissing`，由调用方降级（规格 6.29）。
//
// 本头是纯头（无虚表、无状态），跨族换算全部 inline，故登记在
// `cmake/header_only.txt`。
#ifndef TERMCHART_LAYOUT_METRICS_HPP
#define TERMCHART_LAYOUT_METRICS_HPP

#include <cmath>
#include <cstdint>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/core/unit.hpp"
#include "termchart/font/font_face.hpp"

namespace termchart::layout {

// 度量表：单位层只认这个接口（规格 1.5.3 原文结构体，另加 `dpi`）。
//
// `dpi` 是唯一相对原文新增的字段：pt / mm 是**物理长度**，没有 DPI 就无法换成
// px。默认 96（CSS 基准），GUI 端应由端能力探测填入真实值。
struct Metrics {
    const font::FontFace* face = nullptr;  // UPEM / units_per_em 的来源
    float font_px = 0.f;                   // 当前字号（px）
    float cell_px_x = 0.f;                 // 终端实测格宽；查不到留 0
    float cell_px_y = 0.f;                 // 0 表示"只有格，没有像素"
    float dpi = 96.f;                      // 物理单位（pt / mm）换算用

    [[nodiscard]] constexpr bool has_cell_px_x() const noexcept { return cell_px_x > 0.f; }
    [[nodiscard]] constexpr bool has_cell_px_y() const noexcept { return cell_px_y > 0.f; }
    [[nodiscard]] constexpr bool has_font_px() const noexcept { return font_px > 0.f; }
    // "能否把 px 落成格"的单一判据：所有 px/排版族 → 格的换算都先问它。
    [[nodiscard]] constexpr bool has_cell_px() const noexcept { return has_cell_px_x(); }
};

// 换算结果：值 + 是否无损。
// `exact == false` 不是错误——把 48px 落成 8×16 格必然带余数，但调用方必须
// **显式**表态（断言、取整、或继续用亚格），不能靠沉默。
struct Converted {
    termchart::core::CellLength cells{};
    bool exact = false;
};

namespace detail {

// 定点 int32 → 有符号 64 位后按比例缩放，再回到 1/64 定点。
// 全程 double 只用于**一次**乘除，最终量化为 1/64 整数，因此不会累积漂移。
struct Scaled {
    std::int32_t fixed = 0;
    bool exact = false;
    bool overflow = false;
};

inline Scaled scale_fixed(std::int32_t fixed, double factor) noexcept {
    const double scaled = static_cast<double>(fixed) * factor;
    if (!std::isfinite(scaled)) {
        return Scaled{0, false, true};
    }
    const double rounded = std::round(scaled);
    if (rounded > 2147483647.0 || rounded < -2147483648.0) {
        return Scaled{0, false, true};
    }
    Scaled out;
    out.fixed = static_cast<std::int32_t>(rounded);
    // 精确到 1/64 才算无损（缩放后仍落在定点网格上）。
    out.exact = std::fabs(scaled - rounded) < 1e-9;
    return out;
}

}  // namespace detail

// ---- 排版族 → 像素族 -----------------------------------------------------
// em：1em = font_px；pt：1pt = 1/72 英寸 = dpi/72 px；mm：1mm = 1/25.4 英寸。
inline Result<termchart::core::PxLength> to_px(termchart::core::EmLength value, const Metrics& m) noexcept {
    if (!m.has_font_px()) {
        return Unexpected<ErrorCode>(ErrorCode::CapabilityMissing);
    }
    const detail::Scaled s = detail::scale_fixed(value.fixed(), static_cast<double>(m.font_px));
    if (s.overflow) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    return termchart::core::PxLength::from_fixed(s.fixed);
}

inline Result<termchart::core::PxLength> to_px(termchart::core::PtLength value, const Metrics& m) noexcept {
    const detail::Scaled s =
        detail::scale_fixed(value.fixed(), static_cast<double>(m.dpi) / 72.0);
    if (s.overflow) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    return termchart::core::PxLength::from_fixed(s.fixed);
}

inline Result<termchart::core::PxLength> to_px(termchart::core::MmLength value, const Metrics& m) noexcept {
    const detail::Scaled s =
        detail::scale_fixed(value.fixed(), static_cast<double>(m.dpi) / 25.4);
    if (s.overflow) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    return termchart::core::PxLength::from_fixed(s.fixed);
}

// ---- px → 格（终端布局的唯一入口）--------------------------------------
// 格是原子的：结果按 1/64 格量化，`exact` 表示"px 恰好是格宽的整数倍"。
inline Result<Converted> to_cells(termchart::core::PxLength value, const Metrics& m) noexcept {
    if (!m.has_cell_px()) {
        return Unexpected<ErrorCode>(ErrorCode::CapabilityMissing);
    }
    const double ratio = 1.0 / static_cast<double>(m.cell_px_x);
    const detail::Scaled s = detail::scale_fixed(value.fixed(), ratio);
    if (s.overflow) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    Converted out;
    out.cells = termchart::core::CellLength::from_fixed(s.fixed);
    // "无损"在这里的含义是**整格**：只有整格才在等宽终端里真正稳定。
    out.exact = out.cells.is_cell_exact();
    return out;
}

// ---- 排版族 → 格（两跳，但仍然是显式的一步）----------------------------
inline Result<Converted> to_cells(termchart::core::EmLength value, const Metrics& m) noexcept {
    auto px = to_px(value, m);
    if (!px) {
        return Unexpected<ErrorCode>(px.error());
    }
    return to_cells(*px, m);
}

inline Result<Converted> to_cells(termchart::core::PtLength value, const Metrics& m) noexcept {
    auto px = to_px(value, m);
    if (!px) {
        return Unexpected<ErrorCode>(px.error());
    }
    return to_cells(*px, m);
}

inline Result<Converted> to_cells(termchart::core::MmLength value, const Metrics& m) noexcept {
    auto px = to_px(value, m);
    if (!px) {
        return Unexpected<ErrorCode>(px.error());
    }
    return to_cells(*px, m);
}

// ---- 反向：格 → px（GUI / 位图导出需要，同样可能缺度量）-----------------
inline Result<termchart::core::PxLength> to_px(termchart::core::CellLength value, const Metrics& m) noexcept {
    if (!m.has_cell_px()) {
        return Unexpected<ErrorCode>(ErrorCode::CapabilityMissing);
    }
    const detail::Scaled s = detail::scale_fixed(value.fixed(), static_cast<double>(m.cell_px_x));
    if (s.overflow) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    return termchart::core::PxLength::from_fixed(s.fixed);
}

}  // namespace termchart::layout

#endif  // TERMCHART_LAYOUT_METRICS_HPP
