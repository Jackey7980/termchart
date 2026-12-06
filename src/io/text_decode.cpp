#include "termchart/io/text_decode.hpp"

#include <cstddef>

#include "termchart/util/utf8.hpp"

namespace termchart::io {

bool is_ascii(std::string_view bytes) noexcept {
    for (const char c : bytes) {
        // 必须按无符号比较：char 在多数平台是 signed，>= 0x80 的字节转 int 后是负数。
        if (static_cast<unsigned char>(c) >= 0x80u) return false;
    }
    return true;
}

bool is_valid_utf8(std::string_view bytes) noexcept {
    // ASCII 快路径：数字表、日志这类输入占绝大多数，跳过解码器整体校验。
    if (is_ascii(bytes)) return true;
    return util::is_valid(bytes);
}

Result<DecodedText> decode_text(std::string_view bytes, std::string& scratch,
                                DecodeMode mode) noexcept {
    if (is_valid_utf8(bytes)) {
        return DecodedText{bytes, false, 0};
    }
    if (mode == DecodeMode::Strict) {
        return Unexpected<ErrorCode>(ErrorCode::MalformedUtf8);
    }

    scratch.clear();
    scratch.reserve(bytes.size());
    std::size_t replaced = 0;
    std::size_t pos = 0;
    while (pos < bytes.size()) {
        const util::Utf8Decode decoded = util::decode(bytes, pos);
        if (decoded.consumed == 0) {
            // 理论上只会在越界时出现；防御性收尾，避免死循环。
            break;
        }
        if (decoded.ok) {
            scratch.append(bytes.data() + pos, static_cast<std::size_t>(decoded.consumed));
        } else {
            util::append(scratch, util::kReplacementChar);
            ++replaced;
        }
        pos += static_cast<std::size_t>(decoded.consumed);
    }
    return DecodedText{std::string_view(scratch), replaced > 0, replaced};
}

}  // namespace termchart::io
