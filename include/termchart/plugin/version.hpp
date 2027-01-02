// @concept C-07 —— 本文件落地：插件版本（解析与比较三段版本号）
// version.hpp —— 插件版本
//   调用：VersionCompare::compare()。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_VERSION_HPP
#define TERMCHART_PLUGIN_VERSION_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::plugin {

// 三段版本号。
struct Version {
    std::uint32_t major = 0, minor = 0, patch = 0;
};

// 版本比较：a 小于 b 返回 -1，相等 0，大于返回 1。
class VersionCompare {
public:
    static int compare(const Version& a, const Version& b) {
        if (a.major != b.major) return a.major < b.major ? -1 : 1;
        if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
        if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
        return 0;
    }
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_VERSION_HPP
