#include "termchart/io/line_reader.hpp"

#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "termchart/util/file.hpp"

namespace termchart::io {
namespace {

constexpr std::size_t kChunk = 64u * 1024u;  // 64KB 块

// 行尾判定：'\n' 与单独的 '\r' 都是终止符；'\r\n' 由 skip_lf_ 在下次调用时吞掉 '\n'。
constexpr bool is_line_break(char c) noexcept { return c == '\n' || c == '\r'; }

}  // namespace

LineReader::~LineReader() noexcept { close(); }

LineReader::LineReader(LineReader&& other) noexcept
    : file_(other.file_),
      owned_(std::move(other.owned_)),
      owns_string_(other.owns_string_),
      buf_(std::move(other.buf_)),
      buf_len_(other.buf_len_),
      buf_pos_(other.buf_pos_),
      owned_pos_(other.owned_pos_),
      skip_lf_(other.skip_lf_) {
    other.file_ = nullptr;
    other.owns_string_ = false;
    other.buf_len_ = 0;
    other.buf_pos_ = 0;
    other.owned_pos_ = 0;
    other.skip_lf_ = false;
}

LineReader& LineReader::operator=(LineReader&& other) noexcept {
    if (this != &other) {
        close();
        file_ = other.file_;
        owned_ = std::move(other.owned_);
        owns_string_ = other.owns_string_;
        buf_ = std::move(other.buf_);
        buf_len_ = other.buf_len_;
        buf_pos_ = other.buf_pos_;
        owned_pos_ = other.owned_pos_;
        skip_lf_ = other.skip_lf_;
        other.file_ = nullptr;
        other.owns_string_ = false;
        other.buf_len_ = 0;
        other.buf_pos_ = 0;
        other.owned_pos_ = 0;
        other.skip_lf_ = false;
    }
    return *this;
}

Result<LineReader> LineReader::open(const std::string& path) noexcept {
    std::FILE* f = util::fopen_utf8(path, "rb");
    if (f == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::IoError);
    }
    LineReader reader;
    reader.file_ = f;
    reader.buf_.resize(kChunk);
    return Result<LineReader>(std::move(reader));
}

LineReader LineReader::from_string(std::string text) noexcept {
    LineReader reader;
    reader.owned_ = std::move(text);
    reader.owns_string_ = true;
    return reader;
}

void LineReader::close() noexcept {
    if (file_ != nullptr) {
        std::fclose(file_);
        file_ = nullptr;
    }
    owned_.clear();
    owns_string_ = false;  // close 之后 next() 一律 false
    buf_len_ = 0;
    buf_pos_ = 0;
    owned_pos_ = 0;
    skip_lf_ = false;
}

std::size_t LineReader::fill() noexcept {
    // 把未消费的残余 compact 到缓冲头，再续读一块。
    if (buf_pos_ > 0 && buf_pos_ < buf_len_) {
        std::move(buf_.begin() + static_cast<std::ptrdiff_t>(buf_pos_),
                  buf_.begin() + static_cast<std::ptrdiff_t>(buf_len_), buf_.begin());
        buf_len_ -= buf_pos_;
        buf_pos_ = 0;
    } else if (buf_pos_ >= buf_len_) {
        buf_len_ = 0;
        buf_pos_ = 0;
    }
    if (buf_.empty()) buf_.resize(kChunk);
    const std::size_t got =
        std::fread(buf_.data() + buf_len_, 1, buf_.size() - buf_len_, file_);
    buf_len_ += got;
    return got;
}

bool LineReader::next_from_owned(std::string_view& line) noexcept {
    if (skip_lf_ && owned_pos_ < owned_.size() && owned_[owned_pos_] == '\n') ++owned_pos_;
    skip_lf_ = false;
    if (owned_pos_ >= owned_.size()) return false;

    const std::size_t start = owned_pos_;
    std::size_t i = start;
    while (i < owned_.size() && !is_line_break(owned_[i])) ++i;
    line = std::string_view(owned_).substr(start, i - start);
    if (i < owned_.size()) {
        skip_lf_ = (owned_[i] == '\r');
        owned_pos_ = i + 1;
    } else {
        owned_pos_ = owned_.size();
    }
    return true;
}

bool LineReader::next(std::string_view& line) noexcept {
    if (owns_string_) return next_from_owned(line);
    if (file_ == nullptr) return false;

    // 上一行以 '\r' 结束：若下一字节是 '\n'，属于同一个行尾，先吞掉。
    if (skip_lf_) {
        skip_lf_ = false;
        if (buf_pos_ >= buf_len_ && fill() == 0) return false;
        if (buf_pos_ < buf_len_ && buf_[buf_pos_] == '\n') ++buf_pos_;
    }

    while (true) {
        std::size_t i = buf_pos_;
        while (i < buf_len_ && !is_line_break(buf_[i])) ++i;
        if (i < buf_len_) {  // 缓冲内已找到行尾
            line = std::string_view(buf_.data() + buf_pos_, i - buf_pos_);
            skip_lf_ = (buf_[i] == '\r');
            buf_pos_ = i + 1;
            return true;
        }
        // 缓冲内无行尾：缓冲满了先翻倍（行比块大），再续读。
        if (buf_len_ == buf_.size()) {
            buf_.resize(buf_.size() * 2);
            continue;
        }
        if (fill() == 0) {
            // EOF：缓冲里剩下的就是一整行（末行无行尾符）。
            if (buf_pos_ < buf_len_) {
                line = std::string_view(buf_.data() + buf_pos_, buf_len_ - buf_pos_);
                buf_pos_ = buf_len_;
                return true;
            }
            return false;
        }
    }
}

}  // namespace termchart::io
