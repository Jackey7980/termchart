// @concept C-06 —— 本文件落地：主题加载器（把主题文本载入键值表）
// theme_loader.hpp —— 主题加载器
//   调用：ThemeLoader::load()（载入主题文本；跳过注释与空行）。
//   拒绝：空输入走早退分支；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_THEME_LOADER_HPP
#define TERMCHART_WIDGET_THEME_THEME_LOADER_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::theme {

// 主题加载器：解析 key=value 文本。
class ThemeLoader {
public:
    // 载入主题文本；跳过注释与空行。
    std::unordered_map<std::string, std::string> load(std::string_view text) const {
        std::unordered_map<std::string, std::string> out;
        std::size_t pos = 0;
        while (pos < text.size()) {
            std::size_t end = text.find('\n', pos);
            if (end == std::string_view::npos) end = text.size();
            std::string_view line = text.substr(pos, end - pos);
            pos = end + 1;
            while (!line.empty() && (line.front()==' '||line.front()=='\t')) line.remove_prefix(1);
            if (line.empty() || line.front() == '#') continue;
            auto eq = line.find('=');
            if (eq != std::string_view::npos)
                out[std::string(line.substr(0, eq))] = std::string(line.substr(eq + 1));
        }
        return out;
    }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_THEME_LOADER_HPP
