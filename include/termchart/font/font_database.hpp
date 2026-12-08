// font_database.hpp —— 字体发现与加载缓存
//
// 职责边界：
//   * 找得到字体（平台默认目录 + 用户追加路径）；
//   * 同一路径只解析一次（解析是整份 TTF 读入 + 建 cmap，很贵）；
//   * 家族名 → 字体文件 的匹配**只做文件名级**（零依赖解析 name 表是低收益高成本）。
//
// 找不到就明确失败（IoError / ParseError），不做"随便挑一个"的静默降级——
// 与全库 registry 的 fail-loud 取向一致：字体缺失是调用方必须知道的事实。
#ifndef TERMCHART_FONT_FONT_DATABASE_HPP
#define TERMCHART_FONT_FONT_DATABASE_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "termchart/export.hpp"
#include "termchart/font/font_face.hpp"

namespace termchart::font {

class TERMCHART_API FontDatabase {
public:
    static FontDatabase& instance();

    // 追加/覆盖搜索目录（目录不存在不报错，查找时跳过）。
    void add_search_path(std::string directory);
    void set_search_paths(std::vector<std::string> directories);
    [[nodiscard]] const std::vector<std::string>& search_paths() const noexcept;

    // 路径可重复调用：命中缓存不重复解析。
    Result<FontFace> load(std::string_view path);

    // 按家族名找（大小写不敏感，匹配文件名主干，如 "msyh" / "DejaVuSans"）。
    Result<FontFace> find_family(std::string_view family);

    // 平台默认正文字体（Windows: msyh/segoeui；Linux: DejaVu/Noto；macOS: PingFang）。
    Result<FontFace> default_font();

    // 已加载的字体按 identity 排序返回（诊断 / 测试用）。
    [[nodiscard]] std::vector<std::string> loaded_paths() const;

    void clear_cache() noexcept;
    [[nodiscard]] std::size_t cached_count() const noexcept;

private:
    FontDatabase();

    std::vector<std::string> search_paths_{};
    std::unordered_map<std::string, FontFace> cache_{};
    std::string default_path_{};
};

}  // namespace termchart::font

#endif  // TERMCHART_FONT_FONT_DATABASE_HPP
