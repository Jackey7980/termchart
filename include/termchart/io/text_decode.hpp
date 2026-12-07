// io/text_decode.hpp —— 字节 → 文本（L2）
//
// 只做一件事：判断这段字节是不是合法 UTF-8，并给出**可以直接读的文本视图**。
// 不做 Unicode 排版、不做归一化、不做 BOM 语义（BOM 由 csv/json 各自按需跳过）。
//
// 零拷贝口径（性能关键）：
//   * 合法 UTF-8 → `DecodedText::text` 直接指向入参 bytes，**不拷进 std::string**；
//   * 非法序列 → 按 U+FFFD 替换写进调用方给的 scratch，text 指向 scratch。
// 因此返回值里的 view 有效期 = min(bytes, scratch) 的有效期，调用方负责别提前释放。
//
// 严格模式（DecodeMode::Strict）遇到非法序列返回 ErrorCode::MalformedUtf8，
// 用于「必须干净」的输入（配置文件、DSL 源）；默认是 Replace，因为真实 CSV 里
// 乱码很常见，崩掉不如替换成 U+FFFD 并在诊断里说明。
// bytes 与 scratch 可以是同一个 std::string（内部会检测别名并先复制，绝不返回悬垂视图）。
//
// 实现复用 util/utf8.hpp 的解码器：UTF-8 的边界规则（超长编码、代理区、截断）
// 只允许有一份实现，本文件不重复实现解码。
#ifndef TERMCHART_IO_TEXT_DECODE_HPP
#define TERMCHART_IO_TEXT_DECODE_HPP

#include <cstddef>
#include <string>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::io {

enum class DecodeMode : unsigned char {
    Replace = 0,  // 非法序列 → U+FFFD（默认）
    Strict = 1,   // 非法序列 → MalformedUtf8
};

struct DecodedText {
    std::string_view text;      // 合法时指向输入；替换时指向 scratch
    bool replaced = false;      // 是否发生过替换（有替换就说明数据有脏字节）
    std::size_t replaced_count = 0;  // 替换了几处（每一处 = 一个 U+FFFD）
};

// 纯 ASCII 快路径：整段都 < 0x80 时无需走 UTF-8 解码（常见于数字表）。
[[nodiscard]] TERMCHART_API bool is_ascii(std::string_view bytes) noexcept;

// 是否整体合法（转发 util::utf8::is_valid，保留本层调用入口，不重复实现）。
[[nodiscard]] TERMCHART_API bool is_valid_utf8(std::string_view bytes) noexcept;

// 解码。严格模式下非法返回 MalformedUtf8；替换模式下永不失败（scratch 用作中转）。
[[nodiscard]] TERMCHART_API Result<DecodedText> decode_text(
    std::string_view bytes, std::string& scratch,
    DecodeMode mode = DecodeMode::Replace) noexcept;

}  // namespace termchart::io

#endif  // TERMCHART_IO_TEXT_DECODE_HPP
