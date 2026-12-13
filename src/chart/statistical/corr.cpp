// corr.cpp —— 相关矩阵实现：Pearson r 量化 5 档字符 + 符号前景色
#include "termchart/chart/statistical/corr.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string_view>

#include "termchart/chart/scene_sink.hpp"

#include "termchart/layout/title.hpp"
#include "termchart/math/stats/stats.hpp"
#include "termchart/util/utf8.hpp"

namespace termchart::chart {
namespace {

// 符号色：近零暗灰（档位字符已足够弱），正青、负红。
Color sign_color(double r) noexcept {
    const double a = r < 0.0 ? -r : r;
    if (a < 0.15) {
        return default_color(DefaultColor::Muted);
    }
    return r > 0.0 ? default_color(DefaultColor::Cyan) : default_color(DefaultColor::Warn);
}

// 按码点截断（UTF-8）；残缺/非法序列直接丢弃，避免画出非法字节。
std::string_view clip_utf8(std::string_view s, std::size_t max_chars) noexcept {
    std::size_t chars = 0;
    std::size_t pos = 0;
    while (pos < s.size() && chars < max_chars) {
        const util::Utf8Decode d = util::decode(s, pos);
        if (d.consumed == 0 || !d.ok) {
            break;
        }
        pos += static_cast<std::size_t>(d.consumed);
        ++chars;
    }
    return s.substr(0, pos);
}

}  // namespace

void CorrMatrixChart::set_matrix(std::vector<std::string> names,
                                 std::vector<std::vector<double>> columns) {
    names_ = std::move(names);
    columns_ = std::move(columns);
    const std::size_t n = columns_.size();
    r_.assign(n, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            if (i == j) {
                r_[i][j] = 1.0;
                continue;
            }
            // math::pearson 对常数列报 NaN（无定义），图表口径按"无相关"落 0。
            const double r = math::pearson(columns_[i], columns_[j]);
            r_[i][j] = std::isnan(r) ? 0.0 : r;
        }
    }
}

bool CorrMatrixChart::to_scene(scene::Scene& out, std::uint32_t width,
                                std::uint32_t height, const SceneOptions& opts) const {
    const std::size_t n = r_.size();
    if (n == 0) {
        return true;
    }
    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    const Rect inner{
        m.left, m.top,
        static_cast<double>(width) - m.left - m.right,
        static_cast<double>(height) - m.top - m.bottom};
    if (inner.w < 1.0 || inner.h < 1.0) {
        return true;
    }
    const double nw = inner.w / static_cast<double>(n);
    const double nh = inner.h / static_cast<double>(n);
    const double cw = (nw >= options_.cell_w) ? options_.cell_w : (nw >= 1.0 ? nw : 1.0);
    const double ch = (nh >= options_.cell_h) ? options_.cell_h : (nh >= 1.0 ? nh : 1.0);

    SceneSink sink(out, opts);
    scene::SceneBuilder& b = sink.builder();
    b.begin_group(0);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            const double r = r_[i][j];
            b.fill(sign_color(r));
            b.rect(Rect{inner.x + static_cast<double>(j) * cw,
                        inner.y + static_cast<double>(i) * ch, cw, ch});
        }
    }
    b.end_group(0);

    // 行名写在左侧留白区（截到 margin_left - 1 格）。
    if (!names_.empty()) {
        const std::size_t max_chars =
            static_cast<std::size_t>(m.left >= 1.0 ? static_cast<std::size_t>(m.left) - 1 : 0);
        if (max_chars > 0) {
            for (std::size_t i = 0; i < n && i < names_.size(); ++i) {
                if (names_[i].empty()) {
                    continue;
                }
                sink.text(Point{0.0, inner.y + static_cast<double>(i) * ch},
                          clip_utf8(names_[i], max_chars),
                          Style{}.set_fg(default_color(DefaultColor::Series)));
            }
        }
    }
    if (!title_.empty()) {
        layout::draw_title(sink, title_, Rect{inner.x, 0.0, inner.w, 1.0});
    }
    return true;
}

}  // namespace termchart::chart
