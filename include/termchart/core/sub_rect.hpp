// sub_rect.hpp —— 亚格定点矩形（header-only）
//
// 为什么要第二套矩形，而不是直接把 `core::Rect` 改成定点：
//   `core::Rect` 是 double 浮点，被图表面板、SVG、命中测试等几十处当"值"用，
//   改它会引发全库连锁。而**布局与命中**真正需要的只是"零误差累加"这一条性质，
//   定点整数能给，double 给不了（3 个 1/3 格的子件累加会漂）。
//   于是分两层：`SubRect` 是布局/命中/脏区的**权威表示**，`Rect` 退化为
//   "跨模块传递的浮点投影"。转换只在这一个头里发生，别的文件不许手写 ×64。
//
// 约定（与 core::Rect 对齐，便于互相投影）：
//   * 单位：1 格 = 64 亚格（2^6，三条精度档都是 2 的幂，换档无损）。
//   * x/y 是左上角，w/h 非负；关系谓词一律闭-开区间（right/bottom 不含在内）。
//   * 右/下边界向下取整用于**绘制包围盒**（`cells()` 向上取整，保证覆盖），
//     两者都只在该头里实现一次。
//
// 三条纪律（1.13.5 / 1.14.7）：
//   1. 布局全程用 SubRect 累加，只在最终 arrange 时 snap 一次；
//   2. **绘制 snap、命中不 snap**：命中测试用亚格原值，否则框边半格会穿透；
//   3. 落笔按内容类型分级 snap：文本→整格、边框→1/4 格、位图→最近邻。
#ifndef TERMCHART_CORE_SUB_RECT_HPP
#define TERMCHART_CORE_SUB_RECT_HPP

#include <cstdint>

#include "termchart/core/point.hpp"
#include "termchart/core/rect.hpp"

namespace termchart {

// 1 格 = 64 亚格。选 2^6：小档 1/4、中档 1/2、大档 1 格全是它的整数因子，
// 换档（1/4 → 1/2 → 1）永远是整数乘除，零误差。
inline constexpr std::int32_t kSubPerCell = 64;
inline constexpr std::int32_t kSubPerQuarter = kSubPerCell / 4;
inline constexpr std::int32_t kSubPerHalf = kSubPerCell / 2;

namespace detail {

// 格（double）→ 亚格（int32），四舍五入到最近亚格，越界饱和。
// 不用 std::lround：它不是 constexpr，而这里的调用点全是编译期尺寸常量。
[[nodiscard]] constexpr std::int32_t sub_from_cells(double v) noexcept {
    const double scaled = v * static_cast<double>(kSubPerCell);
    const double rounded = scaled >= 0.0 ? scaled + 0.5 : scaled - 0.5;
    if (!(rounded > -2147483648.0)) {
        return -2147483647 - 1;
    }
    if (!(rounded < 2147483647.0)) {
        return 2147483647;
    }
    return static_cast<std::int32_t>(rounded);
}

// 格（double）→ 亚格（int32），**向下取整**：用于"点落在哪一亚格"。
// 命中测试必须用它而不是四舍五入——四舍五入会把框右边界外的 0.999 格
// 抬进框内，也会把框内 2.999 抬到 3.0 格边界外，两边都错半格。
[[nodiscard]] constexpr std::int32_t floor_sub_from_cells(double v) noexcept {
    const double scaled = v * static_cast<double>(kSubPerCell);
    if (!(scaled > -2147483648.0)) {
        return -2147483647 - 1;
    }
    if (!(scaled < 2147483647.0)) {
        return 2147483647;
    }
    // 先向零截断，再对负数补一格（C++ 的转换不做向下取整）。
    const std::int64_t truncated = static_cast<std::int64_t>(scaled);
    const bool need_floor = scaled < 0.0 && static_cast<double>(truncated) != scaled;
    return static_cast<std::int32_t>(need_floor ? truncated - 1 : truncated);
}

// 向下取整除法（负数也要向下，不能用 C++ 的向零截断）。
[[nodiscard]] constexpr std::int64_t floor_div(std::int64_t a, std::int64_t b) noexcept {
    return a >= 0 ? a / b : -(((-a) + b - 1) / b);
}
// 向上取整除法。
[[nodiscard]] constexpr std::int64_t ceil_div(std::int64_t a, std::int64_t b) noexcept {
    return a >= 0 ? (a + b - 1) / b : -((-a) / b);
}

}  // namespace detail

// 绘制端的吸附档：只在 adapter 落笔那一瞬用，绝不进布局累加。
enum class SnapMode : std::uint8_t {
    None,      // 不吸附（位图 / 抗锯齿端自己处理）
    Quarter,   // 吸附到 1/4 格（边框、盲文点）
    Half,      // 吸附到 1/2 格（半块字符）
    Cell,      // 吸附到整格（文本）
};

// 亚格矩形。与 core::Rect 同构（闭-开区间、退化即空集），只是坐标是 1/64 格整数。
struct SubRect {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t w = 0;
    std::int32_t h = 0;

    constexpr SubRect() noexcept = default;
    constexpr SubRect(std::int32_t px, std::int32_t py, std::int32_t pw,
                      std::int32_t ph) noexcept
        : x(px), y(py), w(pw), h(ph) {}

    // 构造函数只收亚格整数，**不提供 double 隐式入口**——想从格坐标进来必须显式
    // 走 from_cells()/from_rect()，这样"哪一步做了换算"在代码里看得见。
    [[nodiscard]] static constexpr SubRect from_cells(double px, double py, double pw,
                                                      double ph) noexcept {
        return SubRect{detail::sub_from_cells(px), detail::sub_from_cells(py),
                       detail::sub_from_cells(pw), detail::sub_from_cells(ph)};
    }
    [[nodiscard]] static constexpr SubRect from_rect(const Rect& r) noexcept {
        return from_cells(r.x, r.y, r.w, r.h);
    }
    // 从"整格 + 余数"构造：布局里最常用（第 c 列，再加 12 亚格偏移）。
    [[nodiscard]] static constexpr SubRect from_cell_units(std::int32_t cx, std::int32_t cy,
                                                           std::int32_t cw,
                                                           std::int32_t ch) noexcept {
        return SubRect{cx * kSubPerCell, cy * kSubPerCell, cw * kSubPerCell,
                       ch * kSubPerCell};
    }

    constexpr bool operator==(const SubRect&) const noexcept = default;
    constexpr bool operator!=(const SubRect&) const noexcept = default;

    [[nodiscard]] constexpr std::int32_t right() const noexcept { return x + w; }
    [[nodiscard]] constexpr std::int32_t bottom() const noexcept { return y + h; }
    [[nodiscard]] constexpr bool empty() const noexcept { return w <= 0 || h <= 0; }
    [[nodiscard]] constexpr std::int64_t area() const noexcept {
        return static_cast<std::int64_t>(w) * static_cast<std::int64_t>(h);
    }

    // 亚格精度投影：保持 1/64 格分辨率（落笔 / 亚格滚动 / 脏区用这个）。
    [[nodiscard]] constexpr Rect to_rect() const noexcept {
        constexpr double kInv = 1.0 / static_cast<double>(kSubPerCell);
        return Rect{static_cast<double>(x) * kInv, static_cast<double>(y) * kInv,
                    static_cast<double>(w) * kInv, static_cast<double>(h) * kInv};
    }

    // 整格包围盒投影：左上向下取整、右下向上取整，保证**覆盖**整个亚格矩形。
    // 布局与"这一块占了哪几格"的判断用它；四舍五入会造成半格漏画。
    //
    // 注意**逐轴独立**：w==0 的形态（"宽度待定、高度已定"）是布局的正常中间态，
    // 不能因为 `empty()` 就把另一个轴也清零——那样 `set_bounds({0,0,0,3})` 会
    // 变成 `{0,0,0,0}`，父布局随后读到 0 高度，整列塌成 0。
    [[nodiscard]] constexpr Rect cells() const noexcept {
        double cx = static_cast<double>(detail::floor_div(x, kSubPerCell));
        double cy = static_cast<double>(detail::floor_div(y, kSubPerCell));
        double cw = 0.0;
        double ch = 0.0;
        if (w > 0) {
            const std::int64_t x1 =
                detail::ceil_div(static_cast<std::int64_t>(x) + w, kSubPerCell);
            cw = static_cast<double>(x1) - cx;
        }
        if (h > 0) {
            const std::int64_t y1 =
                detail::ceil_div(static_cast<std::int64_t>(y) + h, kSubPerCell);
            ch = static_cast<double>(y1) - cy;
        }
        return Rect{cx, cy, cw, ch};
    }

    // 命中测试：p 是格坐标（double），**不做 snap**，只转成亚格后比较。
    // 点用向下取整定位到"它所在的那一亚格"：这样闭-开区间语义在亚格层面
    // 与在 double 层面完全一致（x=2.999 在 [1,3) 内，x=0.999 不在）。
    [[nodiscard]] constexpr bool contains(double px, double py) const noexcept {
        return contains_sub(detail::floor_sub_from_cells(px), detail::floor_sub_from_cells(py));
    }
    [[nodiscard]] constexpr bool contains(const Point& p) const noexcept {
        return contains(p.x, p.y);
    }
    [[nodiscard]] constexpr bool contains_sub(std::int32_t sx, std::int32_t sy) const noexcept {
        return !empty() && sx >= x && sx < right() && sy >= y && sy < bottom();
    }

    [[nodiscard]] constexpr bool intersects(const SubRect& o) const noexcept {
        return !empty() && !o.empty() && x < o.right() && o.x < right() && y < o.bottom() &&
               o.y < bottom();
    }

    [[nodiscard]] constexpr SubRect intersection(const SubRect& o) const noexcept {
        if (!intersects(o)) {
            return SubRect{};
        }
        const std::int32_t nx = x > o.x ? x : o.x;
        const std::int32_t ny = y > o.y ? y : o.y;
        return SubRect{nx, ny, (right() < o.right() ? right() : o.right()) - nx,
                       (bottom() < o.bottom() ? bottom() : o.bottom()) - ny};
    }

    [[nodiscard]] constexpr SubRect union_with(const SubRect& o) const noexcept {
        if (empty()) {
            return o;
        }
        if (o.empty()) {
            return *this;
        }
        const std::int32_t nx = x < o.x ? x : o.x;
        const std::int32_t ny = y < o.y ? y : o.y;
        return SubRect{nx, ny, (right() > o.right() ? right() : o.right()) - nx,
                       (bottom() > o.bottom() ? bottom() : o.bottom()) - ny};
    }

    // 平移到以 (dx,dy) 亚格为单位的位置（滚动偏移、布局游标）。
    [[nodiscard]] constexpr SubRect translated(std::int32_t dx, std::int32_t dy) const noexcept {
        return SubRect{x + dx, y + dy, w, h};
    }

    // 按档吸附（**绘制端专用**）。余数用四舍五入，调用方要保证总量守恒时
    // 走布局侧的最大余数分配，不要指望这里。
    [[nodiscard]] constexpr SubRect snapped(SnapMode mode) const noexcept {
        if (mode == SnapMode::None) {
            return *this;
        }
        const std::int32_t step = mode == SnapMode::Quarter  ? kSubPerQuarter
                                 : mode == SnapMode::Half    ? kSubPerHalf
                                                             : kSubPerCell;
        return SubRect{snap_value(x, step), snap_value(y, step), snap_value(w, step),
                       snap_value(h, step)};
    }

private:
    [[nodiscard]] static constexpr std::int32_t snap_value(std::int32_t v,
                                                           std::int32_t step) noexcept {
        const std::int32_t half = step / 2;
        if (v >= 0) {
            return ((v + half) / step) * step;
        }
        return -((((-v) + half) / step) * step);
    }
};

}  // namespace termchart

#endif  // TERMCHART_CORE_SUB_RECT_HPP
