// ingest/type_infer/missing_detect.hpp —— 缺失值识别（L3）
//
// 防雷（文档 4.4）：内置标记（"" / NA / NaN / NULL / null / nil / N/A / - ...）
// 预先 FNV-1a 散列成常量集合，匹配时先 O(1) 查 hash，再比长度/字符串防碰撞。
// 自定义标记数量通常很小，线性扫描即可，但同样先比 hash。
#ifndef TERMCHART_INGEST_TYPE_INFER_MISSING_DETECT_HPP
#define TERMCHART_INGEST_TYPE_INFER_MISSING_DETECT_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/export.hpp"

namespace termchart::ingest {

struct MissingOptions {
    bool empty_is_missing = true;        // 空串 / 全空白
    bool builtins_enabled = true;        // NA / NaN / NULL / null / nil / N/A / <NA> / -
    std::vector<std::string> extra_tokens;  // 大小写不敏感
};

[[nodiscard]] TERMCHART_API bool is_missing(std::string_view text,
                                            const MissingOptions& options = {}) noexcept;

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_TYPE_INFER_MISSING_DETECT_HPP
