// font_database.cpp —— 字体发现（平台默认目录 + 用户路径）与解析缓存
#include "termchart/font/font_database.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <system_error>
#include <utility>

namespace termchart::font {
namespace {

namespace fs = std::filesystem;

std::string lower_ascii(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

// u8string → std::string（char8_t 与 char 是不同类型，逐字节拷贝）。
std::string to_utf8(const fs::path& p) {
    const std::u8string s = p.u8string();
    return std::string(reinterpret_cast<const char*>(s.data()), s.size());
}

// 路径规范化：绝对 + 词法归一，作为缓存键（同一文件不同写法不该重复解析）。
std::string normalize(const std::string_view path) {
    std::error_code ec;
    const fs::path p{std::u8string(path.begin(), path.end())};
    const fs::path abs = fs::absolute(p, ec);
    if (ec) {
        return std::string(path);
    }
    return to_utf8(abs.lexically_normal());
}

std::string stem_of(const std::string_view path) {
    const fs::path p{std::u8string(path.begin(), path.end())};
    return to_utf8(p.stem());
}

bool is_font_file(const fs::path& p) {
    const std::string ext = lower_ascii(to_utf8(p.extension()));
    return ext == ".ttf" || ext == ".ttc" || ext == ".otf";
}

// 平台默认搜索目录。只在 .cpp 里做平台分支——公开头零 #ifdef 是硬约束。
std::vector<std::string> platform_dirs() {
    std::vector<std::string> dirs;
#if defined(_WIN32)
    dirs.emplace_back("C:/Windows/Fonts");
    if (const char* local = std::getenv("LOCALAPPDATA"); local != nullptr) {
        dirs.emplace_back(std::string(local) + "/Microsoft/Windows/Fonts");
    }
#elif defined(__APPLE__)
    dirs.emplace_back("/System/Library/Fonts");
    dirs.emplace_back("/System/Library/Fonts/Supplemental");
    dirs.emplace_back("/Library/Fonts");
    if (const char* home = std::getenv("HOME"); home != nullptr) {
        dirs.emplace_back(std::string(home) + "/Library/Fonts");
    }
#else
    dirs.emplace_back("/usr/share/fonts");
    dirs.emplace_back("/usr/local/share/fonts");
    if (const char* home = std::getenv("HOME"); home != nullptr) {
        dirs.emplace_back(std::string(home) + "/.fonts");
        dirs.emplace_back(std::string(home) + "/.local/share/fonts");
    }
#endif
    return dirs;
}

// 平台默认字体候选（按优先级）。中文优先，其次拉丁，最后等宽。
std::vector<std::string> platform_candidates() {
    std::vector<std::string> out;
#if defined(_WIN32)
    for (const char* name : {"msyh.ttc", "msyhl.ttc", "simhei.ttf", "simsun.ttc", "segoeui.ttf",
                             "arial.ttf", "consola.ttf"}) {
        out.emplace_back(std::string("C:/Windows/Fonts/") + name);
    }
#elif defined(__APPLE__)
    for (const char* path : {"/System/Library/Fonts/PingFang.ttc",
                             "/System/Library/Fonts/Helvetica.ttc",
                             "/System/Library/Fonts/Supplemental/Arial.ttf"}) {
        out.emplace_back(path);
    }
#else
    for (const char* path : {"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                             "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
                             "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
                             "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf"}) {
        out.emplace_back(path);
    }
#endif
    return out;
}

}  // namespace

FontDatabase::FontDatabase() : search_paths_(platform_dirs()) {}

FontDatabase& FontDatabase::instance() {
    static FontDatabase db;
    return db;
}

void FontDatabase::add_search_path(std::string directory) {
    if (directory.empty()) {
        return;
    }
    if (std::find(search_paths_.begin(), search_paths_.end(), directory) == search_paths_.end()) {
        search_paths_.push_back(std::move(directory));
    }
}

void FontDatabase::set_search_paths(std::vector<std::string> directories) {
    search_paths_ = std::move(directories);
}

const std::vector<std::string>& FontDatabase::search_paths() const noexcept { return search_paths_; }

Result<FontFace> FontDatabase::load(std::string_view path) {
    if (path.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const std::string key = normalize(path);
    if (const auto it = cache_.find(key); it != cache_.end()) {
        return it->second;
    }
    auto face = FontFace::load_file(path);
    if (!face) {
        return Unexpected<ErrorCode>(face.error());
    }
    face.value().set_name(stem_of(path));
    auto [it, inserted] = cache_.emplace(key, std::move(face.value()));
    (void)inserted;
    return it->second;
}

Result<FontFace> FontDatabase::find_family(std::string_view family) {
    if (family.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const std::string needle = lower_ascii(std::string(family));

    // 一层目录遍历：字体目录通常扁平；递归遍历 /usr/share/fonts 在容器里会走很久。
    for (const auto& dir : search_paths_) {
        std::error_code ec;
        const fs::path d{std::u8string(dir.begin(), dir.end())};
        if (!fs::is_directory(d, ec)) {
            continue;
        }
        for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
            if (!it->is_regular_file(ec) || !is_font_file(it->path())) {
                continue;
            }
            if (lower_ascii(to_utf8(it->path().stem())).find(needle) != std::string::npos) {
                return load(to_utf8(it->path()));
            }
        }
    }
    return Unexpected<ErrorCode>(ErrorCode::IoError);
}

Result<FontFace> FontDatabase::default_font() {
    if (!default_path_.empty()) {
        if (const auto it = cache_.find(default_path_); it != cache_.end()) {
            return it->second;
        }
    }
    for (const auto& candidate : platform_candidates()) {
        auto face = load(candidate);
        if (face) {
            default_path_ = normalize(candidate);
            return face;
        }
    }
    return Unexpected<ErrorCode>(ErrorCode::IoError);
}

std::vector<std::string> FontDatabase::loaded_paths() const {
    std::vector<std::string> out;
    out.reserve(cache_.size());
    for (const auto& [path, face] : cache_) {
        (void)face;
        out.push_back(path);
    }
    std::sort(out.begin(), out.end());
    return out;
}

void FontDatabase::clear_cache() noexcept {
    cache_.clear();
    default_path_.clear();
}

std::size_t FontDatabase::cached_count() const noexcept { return cache_.size(); }

}  // namespace termchart::font
