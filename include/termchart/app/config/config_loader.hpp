// @concept C-02 —— 本文件落地：配置文本加载器（把 key=value 文本载入配置表，跳过注释与空行）
// config_loader.hpp —— 配置文本加载器
//   调用：ConfigLoader::load()（从文本载入配置；无等号的非法行计入 skipped 而非报错）。
//   拒绝：非法行计入 skipped 而非报错；空输入走早退分支；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_CONFIG_LOADER_HPP
#define TERMCHART_APP_CONFIG_CONFIG_LOADER_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::config {

// 配置加载结果：键值表与解析时跳过的行数。
struct LoadResult {
    std::unordered_map<std::string, std::string> values;
    std::size_t skipped = 0;
};

// 纯文本配置加载器：# 开头为注释，等号分割键值，去首尾空格。
class ConfigLoader {
public:
    // 从文本载入配置；无等号的非法行计入 skipped 而非报错。
    LoadResult load(std::string_view text) const {
        LoadResult out;
        std::size_t pos = 0;
        while (pos < text.size()) {
            std::size_t end = text.find('\n', pos);
            if (end == std::string_view::npos) end = text.size();
            std::string_view line = text.substr(pos, end - pos);
            pos = end + 1;
            auto trimmed = trim(line);
            if (trimmed.empty() || trimmed.front() == '#') continue;
            auto eq = trimmed.find('=');
            if (eq == std::string_view::npos) { ++out.skipped; continue; }
            out.values[std::string(trim(trimmed.substr(0, eq)))] =
                std::string(trim(trimmed.substr(eq + 1)));
        }
        return out;
    }
private:
    // 去首尾空白（空格、制表、回车）。
    static std::string_view trim(std::string_view s) noexcept {
        while (!s.empty() && (s.front()==' '||s.front()=='\t'||s.front()=='\r')) s.remove_prefix(1);
        while (!s.empty() && (s.back()==' '||s.back()=='\t'||s.back()=='\r')) s.remove_suffix(1);
        return s;
    }
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_CONFIG_LOADER_HPP
